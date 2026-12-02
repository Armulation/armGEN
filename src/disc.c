/* Copyright (c) 2004-2025 ares team, Near et al
 * Copyright (c) 2026 Magnominus
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 * Ported from ares (ISC); see LICENSES/ISC-ares.txt. */
#include "disc.h"

#include <libchdr/chd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static inline u8 bcdEncode(unsigned value) {
	return (u8) ((value & 0xff) / 10 << 4 | (value & 0xff) % 10);
}

static inline u8 bcdDecode(u8 value) {
	return (u8) ((value >> 4) * 10 + (value & 15));
}

static inline bool bcdValid(u8 value) {
	return (value & 0x0f) <= 9 && (value >> 4) <= 9;
}

static u16 crc16(const u8* data, int size) {
	u16 crc = 0;
	while (size--) {
		crc ^= (u16) (*data++ << 8);
		for (int bit = 0; bit < 8; ++bit) {
			crc = (u16) (crc << 1 ^ (crc & 0x8000 ? 0x1021 : 0));
		}
	}
	return (u16) ~crc;
}

// An MSF that isn't one is 0:0 and frame 255 in ares.
void discMsfFromAba(i32 aba, u8 msf[3]) {
	i32 frames = aba;
	if (frames < 0) {
		frames = 100 * 60 * 75 + frames;
	}
	if (frames < 0 || frames >= 100 * 60 * 75) {
		msf[0] = 0, msf[1] = 0, msf[2] = 0xff;
		return;
	}
	msf[0] = (u8) (frames / (60 * 75) % 100);
	msf[1] = (u8) (frames / 75 % 60);
	msf[2] = (u8) (frames % 75);
}

void discMsfFromLba(i32 lba, u8 msf[3]) {
	discMsfFromAba(lba + DISC_TRACK1_PREGAP, msf);
}

static i32 abaFromMsf(unsigned minute, unsigned second, unsigned frame) {
	if (!(minute <= 99 && second <= 59 && frame <= 74)) {
		return DISC_INVALID_LBA;
	}
	i32 frames = (i32) minute * 60 * 75 + (i32) second * 75 + (i32) frame;
	if (minute >= 90 && minute <= 99) {
		frames -= 100 * 60 * 75;
	}
	return frames;
}

i32 discLbaFromMsf(unsigned minute, unsigned second, unsigned frame) {
	if (!(minute <= 99 && second <= 59 && frame <= 74)) {
		return DISC_INVALID_LBA;
	}
	return abaFromMsf(minute, second, frame) - DISC_TRACK1_PREGAP;
}

bool discInLeadIn(const struct DiscSession* s, i32 lba) {
	return discIndexValid(&s->leadIn) && lba >= s->leadIn.lba && lba <= s->leadIn.end;
}

bool discInLeadOut(const struct DiscSession* s, i32 lba) {
	return discIndexValid(&s->leadOut) && lba >= s->leadOut.lba && lba <= s->leadOut.end;
}

unsigned discInTrack(const struct DiscSession* s, i32 lba) {
	for (unsigned id = 1; id < 100; ++id) {
		const struct DiscTrack* track = &s->tracks[id];
		if (!discTrackValid(track) || track->firstIndex > 99 || track->lastIndex > 99) {
			continue;
		}
		if (lba >= track->indices[track->firstIndex].lba && lba <= track->indices[track->lastIndex].end) {
			return id;
		}
	}
	return 0;
}

static void sessionReset(struct DiscSession* s) {
	memset(s, 0, sizeof(*s));
	s->leadIn.lba = s->leadIn.end = DISC_INVALID_LBA;
	s->leadOut.lba = s->leadOut.end = DISC_INVALID_LBA;
	s->firstTrack = s->lastTrack = 0xff;
	for (int t = 0; t < 100; ++t) {
		s->tracks[t].control = 15;
		s->tracks[t].firstIndex = s->tracks[t].lastIndex = 0xff;
		for (int i = 0; i < 100; ++i) {
			s->tracks[t].indices[i].lba = s->tracks[t].indices[i].end = DISC_INVALID_LBA;
		}
	}
}

static inline void qFinish(u8* q) {
	u16 crc = crc16(q, 10);
	q[10] = (u8) (crc >> 8);
	q[11] = (u8) crc;
}

// The P and Q subchannels of the whole disc, as ares's Session::encode writes them.
static u8* sessionEncode(const struct DiscSession* s, u32 sectors) {
	i32 leadIn = abs(s->leadIn.lba);
	if (sectors < (u32) leadIn + (u32) s->leadOut.end + 1) {
		return NULL;
	}
	u8* data = calloc((size_t) sectors * 96 + 96, 1);  // a sector more, for P being a sector late
#define toP(lba) (&data[((lba) + leadIn + 1) * 96])
#define toQ(lba) (&data[((lba) + leadIn) * 96 + 12])
	u8 msf[3];

	// The lead-in: the table of contents, over and over.
	i32 lba = s->leadIn.lba;
	while (lba < 0) {
		for (unsigned trackID = 0; trackID < 100 && lba < 0; ++trackID) {
			for (int repeat = 0; repeat < 3; ++repeat) {
				const struct DiscTrack* track = &s->tracks[trackID];
				if (!discTrackValid(track)) {
					continue;
				}
				u8* q = toQ(lba);
				q[0] = (u8) (track->control << 4 | 1);
				q[1] = 0x00;
				q[2] = bcdEncode(trackID);
				discMsfFromLba(lba, msf);
				q[3] = bcdEncode(msf[0]), q[4] = bcdEncode(msf[1]), q[5] = bcdEncode(msf[2]);
				q[6] = 0x00;
				discMsfFromAba(track->indices[1].lba + DISC_TRACK1_PREGAP, msf);
				q[7] = bcdEncode(msf[0]), q[8] = bcdEncode(msf[1]), q[9] = bcdEncode(msf[2]);
				qFinish(q);
				if (++lba >= 0) {
					break;
				}
			}
		}
		// The first track, the last track and where the lead-out starts.
		for (int point = 0; point < 3 && lba < 0; ++point) {
			for (int repeat = 0; repeat < 3; ++repeat) {
				u8* q = toQ(lba);
				q[0] = 0x01;
				q[1] = 0x00;
				q[2] = (u8) (0xa0 + point);
				discMsfFromLba(lba, msf);
				q[3] = bcdEncode(msf[0]), q[4] = bcdEncode(msf[1]), q[5] = bcdEncode(msf[2]);
				q[6] = 0x00;
				if (point == 2) {
					discMsfFromAba(s->leadOut.lba + DISC_TRACK1_PREGAP, msf);
					q[7] = bcdEncode(msf[0]), q[8] = bcdEncode(msf[1]), q[9] = bcdEncode(msf[2]);
				} else {
					q[7] = bcdEncode(point == 0 ? s->firstTrack : s->lastTrack);
					q[8] = 0x00, q[9] = 0x00;
				}
				qFinish(q);
				if (++lba >= 0) {
					break;
				}
			}
		}
	}

	// The tracks, from the last index of the last back to the first.
	i32 end = s->leadOut.lba;
	for (int trackID = 99; trackID >= 0; --trackID) {
		const struct DiscTrack* track = &s->tracks[trackID];
		if (!discTrackValid(track)) {
			continue;
		}
		for (int indexID = 99; indexID >= 0; --indexID) {
			const struct DiscIndex* index = &track->indices[indexID];
			if (!discIndexValid(index)) {
				continue;
			}
			for (lba = index->lba; lba < end; lba++) {
				memset(toP(lba), indexID == 0 ? 0xff : 0x00, 12);
				u8* q = toQ(lba);
				q[0] = (u8) (track->control << 4 | 1);
				q[1] = bcdEncode((unsigned) trackID);
				q[2] = bcdEncode((unsigned) indexID);
				if (indexID == 0 && discIndexValid(&track->indices[1])) {
					i32 remaining = track->indices[1].lba - lba;
					discMsfFromAba(remaining < 0 ? 0 : remaining, msf);
				} else {
					i32 elapsed = lba - track->indices[1].lba;
					discMsfFromAba(elapsed < 0 ? 0 : elapsed, msf);
				}
				q[3] = bcdEncode(msf[0]), q[4] = bcdEncode(msf[1]), q[5] = bcdEncode(msf[2]);
				q[6] = 0x00;
				discMsfFromAba(lba + DISC_TRACK1_PREGAP, msf);
				q[7] = bcdEncode(msf[0]), q[8] = bcdEncode(msf[1]), q[9] = bcdEncode(msf[2]);
				qFinish(q);
			}
			end = index->lba;
		}
	}

	// The lead-out.
	for (i32 i = 0; i < DISC_TRACK1_PREGAP; ++i) {
		memset(toP(s->leadOut.lba - DISC_TRACK1_PREGAP + i), 0xff, 12);
	}
	for (i32 rel = 0; rel < (i32) sectors - leadIn - s->leadOut.lba; ++rel) {
		memset(toP(s->leadOut.lba + rel), rel < DISC_TRACK1_PREGAP ? 0x00 : (rel - DISC_TRACK1_PREGAP) / (75 >> 1) & 1 ? 0x00 : 0xff, 12);
		u8* q = toQ(s->leadOut.lba + rel);
		q[0] = 0x01;
		q[1] = 0xaa;
		q[2] = 0x01;
		discMsfFromAba(rel, msf);
		q[3] = bcdEncode(msf[0]), q[4] = bcdEncode(msf[1]), q[5] = bcdEncode(msf[2]);
		q[6] = 0x00;
		discMsfFromAba(s->leadOut.lba + rel + DISC_TRACK1_PREGAP, msf);
		q[7] = bcdEncode(msf[0]), q[8] = bcdEncode(msf[1]), q[9] = bcdEncode(msf[2]);
		qFinish(q);
	}
#undef toP
#undef toQ
	return data;
}

static inline bool qValid(const u8* q) {
	u16 crc = crc16(q, 10);
	return q[10] == (u8) (crc >> 8) && q[11] == (u8) crc;
}

// The session read back from the subchannel (96 bytes a sector), as ares's Session::decode reads it.
static bool sessionDecode(struct DiscSession* s, const u8* data, u32 sectors) {
	sessionReset(s);
	s->leadIn.lba = DISC_INVALID_LBA;
	for (i32 lba = 0; lba < DISC_LEAD_IN_SECTORS + DISC_TRACK1_PREGAP; ++lba) {
		if ((u32) lba >= sectors) {
			break;
		}
		const u8* q = &data[lba * 96 + 12];
		if (!qValid(q) || (q[0] & 15) != 1 || q[1] != 0) {
			continue;
		}
		s->leadIn.lba = lba - DISC_LEAD_IN_SECTORS + DISC_TRACK1_PREGAP;
		s->leadIn.end = -DISC_TRACK1_PREGAP - 1;
		break;
	}
	if (s->leadIn.lba == DISC_INVALID_LBA || s->leadIn.lba >= 0) {
		return false;
	}
	i32 leadIn = abs(s->leadIn.lba);
#define toQ(lba) ((u32) ((lba) + leadIn) < sectors ? &data[((lba) + leadIn) * 96 + 12] : NULL)

	s->leadOut.lba = DISC_INVALID_LBA;
	for (i32 lba = s->leadIn.lba; lba < 0; lba++) {
		const u8* q = toQ(lba);
		if (!q) {
			break;
		}
		if (!qValid(q) || (q[0] & 15) != 1 || q[1] != 0) {
			continue;
		}
		u8 control = q[0] >> 4, point = q[2];
		if (bcdValid(point) && bcdDecode(point) <= 99) {
			struct DiscTrack* track = &s->tracks[bcdDecode(point)];
			track->control = control;
			track->indices[1].lba = abaFromMsf(bcdDecode(q[7]), bcdDecode(q[8]), bcdDecode(q[9]));
			if (track->indices[1].lba != DISC_INVALID_LBA) {
				track->indices[1].lba -= DISC_TRACK1_PREGAP;
			} else {
				track->indices[1].lba = DISC_INVALID_LBA - DISC_TRACK1_PREGAP;
			}
		}
		if (point == 0xa0) {
			s->firstTrack = bcdDecode(q[7]);
		}
		if (point == 0xa1) {
			s->lastTrack = bcdDecode(q[7]);
		}
		if (point == 0xa2) {
			s->leadOut.lba = abaFromMsf(bcdDecode(q[7]), bcdDecode(q[8]), bcdDecode(q[9])) - DISC_TRACK1_PREGAP;
		}
	}
	if (s->leadOut.lba == DISC_INVALID_LBA) {
		return false;
	}

	for (i32 lba = 0; lba < s->leadOut.lba; lba++) {
		const u8* q = toQ(lba);
		if (!q) {
			break;
		}
		if (!qValid(q) || (q[0] & 15) != 1) {
			continue;
		}
		u8 trackID = bcdDecode(q[1]), indexID = bcdDecode(q[2]);
		if (trackID == 0 || trackID > 99 || indexID > 99) {
			continue;
		}
		struct DiscTrack* track = &s->tracks[trackID];
		if (!discTrackValid(track)) {
			continue;
		}
		struct DiscIndex* index = &track->indices[indexID];
		if (discIndexValid(index)) {
			continue;
		}
		index->lba = abaFromMsf(bcdDecode(q[7]), bcdDecode(q[8]), bcdDecode(q[9])) - DISC_TRACK1_PREGAP;
	}
#undef toQ
	if (discIndexValid(&s->tracks[1].indices[1]) && !discIndexValid(&s->tracks[1].indices[0])) {
		s->tracks[1].indices[0].lba = s->tracks[1].indices[1].lba - DISC_TRACK1_PREGAP;
	}

	// Where each index ends, and each track's first and last.
	if (discIndexValid(&s->leadIn) && s->leadIn.end == DISC_INVALID_LBA) {
		s->leadIn.end = -1;
	}
	i32 end = s->leadOut.lba - 1;
	for (int trackID = 99; trackID >= 0; --trackID) {
		struct DiscTrack* track = &s->tracks[trackID];
		if (!discTrackValid(track)) {
			continue;
		}
		for (int indexID = 99; indexID >= 0; --indexID) {
			if (discIndexValid(&track->indices[indexID])) {
				track->indices[indexID].end = end;
				end = track->indices[indexID].lba - 1;
			}
		}
		for (int indexID = 0; indexID < 100; ++indexID) {
			if (discIndexValid(&track->indices[indexID])) {
				track->firstIndex = (u8) indexID;
				break;
			}
		}
		for (int indexID = 99; indexID >= 0; --indexID) {
			if (discIndexValid(&track->indices[indexID])) {
				track->lastIndex = (u8) indexID;
				break;
			}
		}
	}
	s->leadOut.end = s->leadOut.lba - 1;  // (decoded with no lead-out sectors given)
	return true;
}

struct Disc* discOpen(const char* path) {
	chd_file* chd;
	if (chd_open(path, CHD_OPEN_READ, NULL, &chd) != CHDERR_NONE) {
		return NULL;
	}
	struct Disc* disc = calloc(1, sizeof(*disc));
	disc->file = chd;
	disc->hunkBytes = chd_get_header(chd)->hunkbytes;
	disc->hunkNumber = -1;
	if (disc->hunkBytes % 2448) {
		discClose(disc);
		return NULL;
	}
	disc->hunk = malloc(disc->hunkBytes);

	// The tracks, as ares's Decode::CHD lists them.
	u32 discLba = 0, chdLba = 0;
	while (disc->chdTrackCount < 100) {
		char metadata[256], type[256], subtype[256], pgtype[256] = "", pgsub[256];
		u32 size;
		int number, frames, pregap = 0, postgap = 0;
		if (chd_get_metadata(chd, CDROM_TRACK_METADATA2_TAG, disc->chdTrackCount, metadata, sizeof(metadata), &size, NULL, NULL) == CHDERR_NONE) {
			if (sscanf(metadata, CDROM_TRACK_METADATA2_FORMAT, &number, type, subtype, &frames, &pregap, pgtype, pgsub, &postgap) != 8) {
				discClose(disc);
				return NULL;
			}
		} else if (chd_get_metadata(chd, CDROM_TRACK_METADATA_TAG, disc->chdTrackCount, metadata, sizeof(metadata), &size, NULL, NULL) == CHDERR_NONE) {
			if (sscanf(metadata, CDROM_TRACK_METADATA_FORMAT, &number, type, subtype, &frames) != 4) {
				discClose(disc);
				return NULL;
			}
		} else {
			break;
		}
		if (!strstr(type, "_RAW") && !strstr(type, "AUDIO") && !strstr(type, "MODE1")) {
			discClose(disc);
			return NULL;
		}
		bool pregapInFile = pregap > 0 && pgtype[0] == 'V';
		int track1Pregap = number == 1 && !pregapInFile ? 2 * 75 : 0;
		struct DiscChdTrack* track = &disc->chdTracks[disc->chdTrackCount++];
		track->number = (u8) number;
		track->type = !strcmp(type, "AUDIO") ? 0 : !strcmp(type, "MODE1") ? 2 : 1;
#define ADD(n, first, last, at) track->indices[track->indexCount].number = (n), track->indices[track->indexCount].lba = (first), \
	track->indices[track->indexCount].end = (last), track->indices[track->indexCount++].chdLba = (at)
		if (pregap > 0 || track1Pregap > 0) {
			if (pregapInFile) {
				if (pregap > frames) {
					discClose(disc);
					return NULL;
				}
				ADD(0, (i32) discLba, (i32) discLba + pregap - 1, (i32) chdLba);
				discLba += (u32) pregap, chdLba += (u32) pregap, frames -= pregap;
			} else if (number == 1 && track1Pregap) {
				ADD(0, -track1Pregap, -1, -1);
			}
		}
		ADD(1, (i32) discLba, (i32) discLba + frames - 1, (i32) chdLba);
		discLba += (u32) frames;
		chdLba += (u32) frames;
		chdLba = (chdLba + 3) / 4 * 4;
		if (postgap > 0) {
			ADD(2, (i32) discLba, (i32) discLba + postgap - 1, -1);
			discLba += (u32) postgap;
		}
#undef ADD
	}

	// The session those make (nall's vfs::cdrom), its subchannel, and the session read back from that.
	struct DiscSession* made = malloc(sizeof(*made));
	sessionReset(made);
	made->leadIn.lba = -(DISC_LEAD_IN_SECTORS + DISC_TRACK1_PREGAP);
	made->leadIn.end = -DISC_TRACK1_PREGAP - 1;
	i32 lbaIndex = 0;
	for (u32 t = 0; t < disc->chdTrackCount; ++t) {
		const struct DiscChdTrack* track = &disc->chdTracks[t];
		if (track->number > 99) {
			continue;
		}
		made->tracks[track->number].control = track->type == 0 ? 0 : 4;
		for (u32 i = 0; i < track->indexCount; ++i) {
			made->tracks[track->number].indices[track->indices[i].number].lba = track->indices[i].lba;
			made->tracks[track->number].indices[track->indices[i].number].end = track->indices[i].end;
			lbaIndex = track->indices[i].end + 1;
		}
	}
	made->leadOut.lba = lbaIndex;
	made->leadOut.end = lbaIndex + DISC_LEAD_OUT_SECTORS - 1;
	for (unsigned t = 0; t < 100; ++t) {
		if (!discTrackValid(&made->tracks[t])) {
			continue;
		}
		if (made->firstTrack > 99) {
			made->firstTrack = (u8) t;
		}
		made->lastTrack = (u8) t;
	}
	disc->sectors = (u32) (DISC_LEAD_IN_SECTORS + DISC_TRACK1_PREGAP + lbaIndex + DISC_LEAD_OUT_SECTORS);
	disc->subchannel = sessionEncode(made, (u32) abs(made->leadIn.lba) + (u32) made->leadOut.end + 1);
	free(made);
	if (!disc->subchannel || !sessionDecode(&disc->session, disc->subchannel, disc->sectors)) {
		discClose(disc);
		return NULL;
	}
	return disc;
}

void discClose(struct Disc* disc) {
	if (!disc) {
		return;
	}
	if (disc->file) {
		chd_close(disc->file);
	}
	free(disc->hunk);
	free(disc->subchannel);
	free(disc);
}

void discRead(struct Disc* disc, i32 lba, u8 data[2352]) {
	memset(data, 0, 2352);
	for (u32 t = 0; t < disc->chdTrackCount; ++t) {
		const struct DiscChdTrack* track = &disc->chdTracks[t];
		for (u32 i = 0; i < track->indexCount; ++i) {
			if (track->indices[i].end < 0 || lba < track->indices[i].lba || lba > track->indices[i].end) {
				continue;
			}
			if (track->indices[i].chdLba < 0) {
				return;
			}
			u64 at = (u64) (lba - track->indices[i].lba + track->indices[i].chdLba) * 2448;
			i32 hunk = (i32) (at / disc->hunkBytes);
			if (hunk != disc->hunkNumber) {
				disc->hunkNumber = chd_read(disc->file, (u32) hunk, disc->hunk) == CHDERR_NONE ? hunk : -1;
				if (disc->hunkNumber < 0) {
					memset(disc->hunk, 0, disc->hunkBytes);
				}
			}
			const u8* source = disc->hunk + at % disc->hunkBytes;
			if (track->type == 0) {
				// Audio is the other way round in a CHD.
				for (int n = 0; n < 2352; n += 2) {
					data[n] = source[n + 1];
					data[n + 1] = source[n];
				}
			} else if (track->type == 1) {
				memcpy(data, source, 2352);
			} else {
				// 2048 bytes a sector: ares rebuilds the sync, the header and the error correction.
				// NOT DONE (the Reed-Solomon parity): the data is in place and the parity is left zero.
				static const u8 sync[12] = {0x00, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0x00};
				memcpy(data, sync, 12);
				u8 msf[3];
				discMsfFromAba(lba + DISC_TRACK1_PREGAP, msf);
				data[12] = bcdEncode(msf[0]), data[13] = bcdEncode(msf[1]), data[14] = bcdEncode(msf[2]);
				data[15] = 0x01;
				memcpy(data + 16, source, 2048);
			}
			return;
		}
	}
}

const u8* discSubchannel(const struct Disc* disc, i32 lba) {
	static const u8 none[96];
	i64 sector = (i64) lba + DISC_LEAD_IN_SECTORS + DISC_TRACK1_PREGAP;
	return sector >= 0 && sector < disc->sectors ? &disc->subchannel[sector * 96] : none;
}
