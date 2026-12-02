/* Copyright (c) 2026 Magnominus
 *
 * SPDX-License-Identifier: GPL-2.0-or-later */
#include "md.h"

#include <string.h>

// MD+: the CD audio a Terraonion MegaSD cartridge plays for games patched to ask for it. It is the
// cartridge's own doing, with no Mega CD involved: the game opens a window over the end of the fourth
// 64 KiB of the ROM and gives commands through it.
//
// Not from ares, which has none of this. Written from how the interface is described and used: by the
// games themselves (all of mine open it and send only "play", "play and loop", "pause", "resume",
// "volume" and "status", a third of them also "loop from a place"), and by open-source programs that
// talk to the cartridge or stand in for it. Terraonion's own manual for it is no longer published.
//
//   $3F7FA  a word written: $CD54 opens the window, anything else closes it. Open, it reads $CD54.
//   $3F7F6  open: the four letters "RATE"
//   $3F7FC  open: the result of the last command that gives one
//   $3F7FE  open: a word written is a command (its high byte) and a parameter (its low byte); reads 0
//   $3F800  open: 2 KiB that commands take more from and answer into
//
// A track's loop can also come from the cue sheet ("REM LOOP n", n sectors into the track; "REM NOLOOP").

#define s md.megasd

enum { STOPPED, PLAYING, PAUSED };

static const struct DiscFileTrack* fileTrack(unsigned number) {
	for (u32 t = 0; s.disc && t < s.disc->trackCount; ++t) {
		if (s.disc->tracks[t].number == number) {
			return &s.disc->tracks[t];
		}
	}
	return NULL;
}

static inline u32 bufferLong(u32 at) {
	return (u32) s.buffer[at] << 24 | s.buffer[at + 1] << 16 | s.buffer[at + 2] << 8 | s.buffer[at + 3];
}

static void fadeCancel(void) {
	if (s.fadeTotal) {
		s.volume = s.fadeVolume;
		s.fadeTotal = s.fadeLeft = 0;
	}
}

// Playing from "from" up to (not including) "end"; then back to "loop" if looping.
static void play(i32 from, i32 end, bool loop, i32 loopSector) {
	fadeCancel();
	s.sector = from;
	s.sample = 0;
	s.end = end;
	s.loop = loop;
	s.loopSector = loopSector;
	s.state = PLAYING;
}

static void playTrack(unsigned number, bool loop, i32 loopOffset) {
	const struct DiscTrack* track = s.disc && number >= 1 && number <= 99 ? &s.disc->session.tracks[number] : NULL;
	if (!track || !discTrackValid(track) || !discTrackIsAudio(track)) {
		return;
	}
	i32 start = track->indices[1].lba, end = track->indices[track->lastIndex].end + 1;
	i32 loopSector = start + loopOffset;
	if (loopSector < start || loopSector >= end) {
		loopSector = start;
	}
	// What the cue sheet says about the track's loop comes before what the game asks for.
	const struct DiscFileTrack* file = fileTrack(number);
	if (file && file->noLoop) {
		loop = false;
	} else if (file && file->loop >= 0) {
		loop = true;
		loopSector = start + file->loop < end ? start + file->loop : start;
	}
	play(start, end, loop, loopSector);
}

static void command(u16 data) {
	unsigned parameter = data & 0xff;
	switch (data >> 8) {
	case 0x10:  // what the cartridge is
		memcpy(s.buffer, "MEGASD\x01\x04\x07\x00\xff\xff\x12\x34\x56\x78", 16);
		break;
	case 0x11:  // play a track once
		playTrack(parameter, false, 0);
		break;
	case 0x12:  // play a track and loop it
		playTrack(parameter, true, 0);
		break;
	case 0x1a:  // play a track and loop it from so many sectors in
		playTrack(parameter, true, (i32) bufferLong(0));
		break;
	case 0x13:  // pause, at once or after fading out over so many 75ths of a second
		if (s.state != PLAYING) {
			break;
		}
		if (!parameter) {
			s.state = PAUSED;
		} else if (!s.fadeTotal) {
			s.fadeVolume = s.volume;
			s.fadeTotal = s.fadeLeft = parameter * 588;
		}
		break;
	case 0x14:  // resume
		if (s.state == PAUSED) {
			s.state = PLAYING;
		}
		break;
	case 0x15:  // volume, 0 to 255
		if (s.fadeTotal) {
			s.fadeVolume = (u16) (parameter * 0x400 / 255);
		} else {
			s.volume = (u16) (parameter * 0x400 / 255);
		}
		break;
	case 0x16:  // playing?
		s.result = s.state == PLAYING;
		break;
	case 0x1b: {  // play between two places on the disc, perhaps looping from a third
		if (!s.disc) {
			break;
		}
		i32 from = (i32) bufferLong(0) - 150, end = (i32) bufferLong(4) - 150, loopSector = (i32) bufferLong(8) - 150;
		unsigned number = discInTrack(&s.disc->session, from);
		if (!number) {
			break;
		}
		const struct DiscTrack* track = &s.disc->session.tracks[number];
		i32 trackEnd = track->indices[track->lastIndex].end + 1;
		if (from < track->indices[1].lba) {
			from = track->indices[1].lba;
		}
		if (end > s.disc->session.leadOut.lba) {
			end = s.disc->session.leadOut.lba;
		}
		if (end <= from) {
			end = trackEnd;
		}
		if (loopSector < track->indices[1].lba || loopSector >= trackEnd || loopSector >= end) {
			loopSector = track->indices[1].lba;
		}
		play(from, end, parameter & 1, loopSector);
		break;
	}
	case 0x1c: case 0x1d: case 0x1e: case 0x1f: case 0x20: case 0x21:  // files on the SD card: there is none
		s.result = 0;
		break;
	}
}

u16 mdMegasdRead(u32 address, u16 data) {
	if (!s.open || address < 0x03f7f6 || address > 0x03ffff) {
		return data;
	}
	if (address >= 0x03f800) {
		return (u16) (s.buffer[address & 0x7fe] << 8 | s.buffer[(address & 0x7fe) + 1]);
	}
	switch (address & ~1u) {
	case 0x03f7f6:
		return 'R' << 8 | 'A';
	case 0x03f7f8:
		return 'T' << 8 | 'E';
	case 0x03f7fa:
		return 0xcd54;
	case 0x03f7fc:
		return s.result;
	default:
		return 0;  // the command port: the command is done
	}
}

// True if the write was the cartridge's own.
bool mdMegasdWrite(unsigned upper, unsigned lower, u32 address, u16 data) {
	if (address < 0x03f7fa || address > 0x03ffff) {
		return false;
	}
	if (address == 0x03f7fa) {
		if (upper && lower) {
			s.open = data == 0xcd54;
		}
		return true;
	}
	if (!s.open) {
		return false;
	}
	if (address == 0x03f7fe) {
		if (upper && lower) {
			command(data);
		}
	} else if (address >= 0x03f800) {
		if (upper) {
			s.buffer[address & 0x7fe] = (u8) (data >> 8);
		}
		if (lower) {
			s.buffer[(address & 0x7fe) + 1] = (u8) data;
		}
	}
	return true;
}

// 44100 times a second.
void mdMegasdSample(void) {
	i32 left = 0, right = 0;
	if (s.state == PLAYING && s.disc) {
		if (s.sample == 0) {
			discRead(s.disc, s.sector, s.data);
		}
		left = (i16) (s.data[s.sample] | s.data[s.sample + 1] << 8);
		right = (i16) (s.data[s.sample + 2] | s.data[s.sample + 3] << 8);
		s.sample += 4;
		if (s.sample >= 2352) {
			s.sample = 0;
			if (++s.sector >= s.end) {
				if (s.loop) {
					s.sector = s.loopSector;
				} else {
					s.state = STOPPED;
				}
			}
		}
		u32 volume = s.volume;
		if (s.fadeTotal) {
			// Fading out evenly; then paused, with the volume as it was.
			volume = s.fadeLeft * (u32) s.fadeVolume / s.fadeTotal;
			if (!--s.fadeLeft) {
				s.fadeTotal = 0;
				s.volume = s.fadeVolume;
				if (s.state == PLAYING) {
					s.state = PAUSED;
				}
			}
		}
		left = left * (i32) volume / 0x400;
		right = right * (i32) volume / 0x400;
	} else if (s.fadeTotal) {
		fadeCancel();
	}
	if (md.megasdSample) {
		md.megasdSample(left / 32768.0, right / 32768.0);
	}
}

void mdMegasdPower(void) {
	struct Disc* disc = s.disc;
	memset(&s, 0, sizeof(s));
	s.disc = disc;
	s.volume = 0x400;
}
