/* Copyright (c) 2004-2025 ares team, Near et al
 * Copyright (c) 2026 Magnominus
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 * Ported from ares (ISC); see LICENSES/ISC-ares.txt. */
#define _GNU_SOURCE
#include "compactdisc.h"

#include "disc.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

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

// The session a list of tracks makes (as nall's vfs::cdrom makes one), its subchannel, and the session
// read back from that, which is what a drive gets.

// The session as the image lays it out: the two seconds before the first track and any other gap before
// a track are its index 0, and a postgap is index 2 (as ares has it: ECMA-130 gives a postgap no index).
static bool discFinish(struct CompactDisc* disc) {
	struct DiscSession* made = malloc(sizeof(*made));
	sessionReset(made);
	made->leadIn.lba = -(DISC_LEAD_IN_SECTORS + DISC_TRACK1_PREGAP);
	made->leadIn.end = -DISC_TRACK1_PREGAP - 1;
	struct Toc toc;
	discToc(disc->image, &toc);
	i32 lbaIndex = 0;
	for (int n = toc.first_track; n <= toc.last_track && n <= 99; ++n) {
		struct DiscTrackLayout layout;
		if (!discTrackLayout(disc->image, n, &layout)) {
			continue;
		}
		struct DiscTrack* track = &made->tracks[n];
		track->control = layout.control & 15;
		i32 before = layout.gap + layout.gapInImage;
		if (before) {
			track->indices[0].lba = layout.lba - before;
			track->indices[0].end = layout.lba - 1;
		}
		track->indices[1].lba = layout.lba;
		track->indices[1].end = layout.lba + layout.sectors - 1;
		lbaIndex = track->indices[1].end + 1;
		if (layout.postgap) {
			track->indices[2].lba = lbaIndex;
			track->indices[2].end = lbaIndex + layout.postgap - 1;
			lbaIndex += layout.postgap;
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
	return disc->subchannel && sessionDecode(&disc->session, disc->subchannel, disc->sectors);
}

struct CompactDisc* compactDiscOpen(const char* path) {
	struct Disc* image = discOpen(path);
	if (!image) {
		return NULL;
	}
	struct CompactDisc* disc = calloc(1, sizeof(*disc));
	disc->image = image;
	if (!discFinish(disc)) {
		compactDiscClose(disc);
		return NULL;
	}
	return disc;
}

void compactDiscClose(struct CompactDisc* disc) {
	if (!disc) {
		return;
	}
	discClose(disc->image);
	free(disc->subchannel);
	free(disc);
}

void discRead(struct CompactDisc* disc, i32 lba, u8 data[2352]) {
	if (lba < -DISC_TRACK1_PREGAP) {
		memset(data, 0, 2352);  // (the lead-in)
		return;
	}
	u8 sector[2352 + 96];
	discReadRaw(disc->image, lba, sector);
	memcpy(data, sector, 2352);
}

bool discLoop(struct CompactDisc* disc, unsigned track, i32* loop, bool* noLoop) {
	struct DiscTrackLayout layout;
	if (!discTrackLayout(disc->image, (int) track, &layout)) {
		return false;
	}
	*loop = layout.loop;
	*noLoop = layout.noLoop;
	return true;
}

const u8* discSubchannel(const struct CompactDisc* disc, i32 lba) {
	static const u8 none[96];
	i64 sector = (i64) lba + DISC_LEAD_IN_SECTORS + DISC_TRACK1_PREGAP;
	return sector >= 0 && sector < disc->sectors ? &disc->subchannel[sector * 96] : none;
}
