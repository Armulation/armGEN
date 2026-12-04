/* Copyright (c) 2004-2025 ares team, Near et al
 * Copyright (c) 2026 Magnominus
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 * Ported from ares (ISC); see LICENSES/ISC-ares.txt. */
#ifndef ARQ_GEN_DISC_H
#define ARQ_GEN_DISC_H

#include "common.h"
#include "discaudio.h"

// A compact disc as ares has one (nall/cd, nall/vfs/cdrom): 2352 bytes of data and 96 of subchannel for
// every sector from the start of the lead-in to the end of the lead-out, and the session read back
// from the lead-in's subchannel as a drive would read it. Sectors are numbered from the first of the
// first track (so the lead-in and the first pregap are below zero).

enum { DISC_INVALID_LBA = 100 * 60 * 75, DISC_LEAD_IN_SECTORS = 7500, DISC_LEAD_OUT_SECTORS = 6750, DISC_TRACK1_PREGAP = 150 };

struct DiscIndex {
	i32 lba, end;  // first and last sector
};

struct DiscTrack {
	u8 control;  // 4 bits
	struct DiscIndex indices[100];
	u8 firstIndex, lastIndex;
};

struct DiscSession {
	struct DiscIndex leadIn;
	struct DiscTrack tracks[100];  // 01-99
	struct DiscIndex leadOut;
	u8 firstTrack, lastTrack;
};

struct Disc {
	struct DiscSession session;
	u32 sectors;      // in the whole image, from the lead-in
	u8* subchannel;   // 96 bytes for each
	// Where the sectors are read from: a CHD, or the files a cue sheet names.
	void* chd;
	u32 hunkBytes;
	u8* hunk;
	i32 hunkNumber;
	void* files[100];  // FILE*
	struct DiscAudio* audio[100];  // the files that are compressed audio, decoded instead of read
	u32 fileCount;
	struct DiscFileTrack {
		u8 number, type;  // type: 0 audio, 1 raw data, 2 MODE1 (2048 bytes a sector)
		bool swap;        // audio kept high byte first (a CHD's)
		i32 loop;         // a cue sheet's "REM LOOP": the sector of the track to go back to (-1: none given)
		bool noLoop;      // a cue sheet's "REM NOLOOP"
		struct {
			u8 number;
			i32 lba, end;
			i32 chdLba;   // in the CHD, or -1
			i32 file;     // which of the files, or -1
			u64 offset;   // of the index's first sector in it
		} indices[4];
		u8 indexCount;
	} tracks[100];
	u32 trackCount;
};

// A .chd, or a .cue with the .bin or .wav files it names beside it. NULL if it can't be opened.
struct Disc* discOpen(const char* path);
void discClose(struct Disc* disc);
// A sector's data as it is in ares's image: zeros where the disc has none.
void discRead(struct Disc* disc, i32 lba, u8 data[2352]);
// A sector's subchannel: twelve bytes for each of the channels P to W.
void discMode1Parity(u8* sector);  // fills in bytes 2064 on of a 2352-byte Mode 1 sector
const u8* discSubchannel(const struct Disc* disc, i32 lba);

static inline bool discIndexValid(const struct DiscIndex* index) {
	return index->lba != DISC_INVALID_LBA;
}

static inline bool discTrackValid(const struct DiscTrack* track) {
	return discIndexValid(&track->indices[1]);
}

static inline bool discTrackIsAudio(const struct DiscTrack* track) {
	return (track->control & 12) == 0 || (track->control & 12) == 8;
}

static inline bool discTrackIsData(const struct DiscTrack* track) {
	return (track->control & 12) == 4;
}

bool discInLeadIn(const struct DiscSession* session, i32 lba);
bool discInLeadOut(const struct DiscSession* session, i32 lba);
// The track a sector is in, or 0.
unsigned discInTrack(const struct DiscSession* session, i32 lba);
// Minutes, seconds and frames of a sector, counted as ares's MSF::fromLBA and fromABA do.
void discMsfFromLba(i32 lba, u8 msf[3]);
void discMsfFromAba(i32 aba, u8 msf[3]);
// The sector of a time (DISC_INVALID_LBA if it isn't one).
i32 discLbaFromMsf(unsigned minute, unsigned second, unsigned frame);

#endif
