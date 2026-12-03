/* Copyright (c) 2026 Magnominus
 *
 * SPDX-License-Identifier: GPL-2.0-or-later */
#include "libretro.h"
#include "options.h"
#include "patch.h"

#include "disc.h"
#include "md/m32x.h"
#include "md/mcd.h"
#include "md/md.h"
#include "ms/ms.h"
#include "sg/sg.h"

#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

// The libretro core: a game for any of the systems, its controllers, the picture as ares shows it and
// the chips' sound mixed at one rate.

static retro_environment_t environment;
static retro_video_refresh_t videoRefresh;
static retro_audio_sample_batch_t audioBatch;
static retro_input_poll_t inputPoll;
static retro_input_state_t inputState;
static retro_log_printf_t logPrintf;

enum { SYSTEM_NONE, SYSTEM_MD, SYSTEM_MCD, SYSTEM_32X, SYSTEM_MS, SYSTEM_GG, SYSTEM_SG, SYSTEM_SC };
static int systemKind;
static bool loaded;
static struct Disc* disc;
static char gamePath[4096];

// Why a game didn't load, in the log and on screen.
static void loadError(const char* format, ...) {
	char text[512];
	va_list list;
	va_start(list, format);
	vsnprintf(text, sizeof(text), format, list);
	va_end(list);
	if (logPrintf) {
		logPrintf(RETRO_LOG_ERROR, "armGEN: %s\n", text);
	}
	struct retro_message message = {text, 360};
	environment(RETRO_ENVIRONMENT_SET_MESSAGE, &message);
}

static u8* readFile(const char* path, size_t* size) {
	FILE* f = fopen(path, "rb");
	if (!f) {
		return NULL;
	}
	u8* data = NULL;
	if (!fseek(f, 0, SEEK_END)) {
		long length = ftell(f);
		rewind(f);
		if (length > 0 && (data = malloc((size_t) length))) {
			*size = fread(data, 1, (size_t) length, f);
		}
	}
	fclose(f);
	return data;
}

// A file in the frontend's system folder.
static u8* systemFile(const char* name, size_t* size) {
	const char* directory = NULL;
	if (!environment(RETRO_ENVIRONMENT_GET_SYSTEM_DIRECTORY, &directory) || !directory) {
		return NULL;
	}
	char path[4096];
	snprintf(path, sizeof(path), "%s/%s", directory, name);
	return readFile(path, size);
}

static bool hasExtension(const char* path, const char* extension) {
	size_t length = strlen(path), wanted = strlen(extension);
	return length > wanted && path[length - wanted - 1] == '.' && !strcasecmp(path + length - wanted, extension);
}

// The game's path with another extension, if that file is there.
static bool sibling(const char* path, const char* extension, char* out, size_t size) {
	const char* dot = strrchr(path, '.');
	size_t base = dot ? (size_t) (dot - path) : strlen(path);
	if (base + strlen(extension) + 2 > size) {
		return false;
	}
	snprintf(out, size, "%.*s.%s", (int) base, path, extension);
	FILE* f = fopen(out, "rb");
	if (f) {
		fclose(f);
	}
	return f != NULL;
}

// Options.

static struct retro_core_option_v2_definition optionDefinitions[] = {
	{ "armgen_region", "Region", NULL,
		"The console's region: NTSC-U and NTSC-J at 60 frames a second, PAL at 50. Auto follows the game. "
		"Changing it restarts the game.",
		NULL, "system", { { "Auto", NULL }, { "NTSC-U", NULL }, { "NTSC-J", NULL }, { "PAL", NULL }, { NULL, NULL } }, "Auto" },
	{ "armgen_ms_model", "Master System Model", NULL,
		"The console Master System games run on. The Mark III and first Master System have the first VDP, "
		"with its quirks. Changing it restarts the game.",
		NULL, "system", { { "Master System", NULL }, { "Master System II", NULL }, { "Mark III", NULL }, { NULL, NULL } }, "Master System" },
	{ "armgen_bios", "Boot ROM", NULL,
		"The Master System's or Game Gear's BIOS (bios_U.sms, bios_E.sms or bios_J.sms by region, bios.gg) "
		"and the Mega Drive's TMSS (bios_MD.bin) from the system folder, run before the game. Changing it "
		"restarts the game.",
		NULL, "system", { { "Off", NULL }, { "On", NULL }, { NULL, NULL } }, "Off" },
	{ "armgen_six_button", "Six-Button Pads", NULL,
		"The Mega Drive's six-button pads in both ports, which a few games need and a few don't work with. "
		"Changing it restarts the game.",
		NULL, "input", { { "On", NULL }, { "Off", NULL }, { NULL, NULL } }, "On" },
	{ "armgen_borders", "Borders", NULL,
		"The border round the picture, as a TV showed some of it.",
		NULL, "video", { { "Hidden", NULL }, { "Shown", NULL }, { NULL, NULL } }, "Hidden" },
	{ "armgen_aspect", "Aspect Ratio", NULL,
		"The console's own pixel shape, 4:3 as a TV showed it, or square pixels.",
		NULL, "video", { { "Pixel shape", "Console pixels" }, { "4:3", NULL }, { "1:1", "Square pixels" }, { NULL, NULL } }, "Pixel shape" },
	{ "armgen_interlace", "Interlace Mode 2", NULL,
		"The Mega Drive's double-resolution interlaced mode: both fields woven together, or the one drawn last.",
		NULL, "video", { { "Double field", NULL }, { "Single field", NULL }, { NULL, NULL } }, "Double field" },
	{ "armgen_psg_volume", "PSG Volume", NULL, "The SN76489's volume.",
		NULL, "audio", { { "100%", NULL }, { "0%", NULL }, { "25%", NULL }, { "50%", NULL }, { "75%", NULL }, { "125%", NULL }, { "150%", NULL }, { "200%", NULL }, { NULL, NULL } }, "100%" },
	{ "armgen_fm_volume", "FM Volume", NULL, "The YM2612's (or the Master System's YM2413's) volume.",
		NULL, "audio", { { "100%", NULL }, { "0%", NULL }, { "25%", NULL }, { "50%", NULL }, { "75%", NULL }, { "125%", NULL }, { "150%", NULL }, { "200%", NULL }, { NULL, NULL } }, "100%" },
	{ "armgen_cd_volume", "CD Volume", NULL, "The Mega CD's PCM chip and its CD audio, and an MD+ game's tracks.",
		NULL, "audio", { { "100%", NULL }, { "0%", NULL }, { "25%", NULL }, { "50%", NULL }, { "75%", NULL }, { "125%", NULL }, { "150%", NULL }, { "200%", NULL }, { NULL, NULL } }, "100%" },
	{ "armgen_pwm_volume", "PWM Volume", NULL, "The 32X's sound.",
		NULL, "audio", { { "100%", NULL }, { "0%", NULL }, { "25%", NULL }, { "50%", NULL }, { "75%", NULL }, { "125%", NULL }, { "150%", NULL }, { "200%", NULL }, { NULL, NULL } }, "100%" },
	{ NULL, NULL, NULL, NULL, NULL, NULL, { { NULL, NULL } }, NULL },
};

static struct retro_core_option_v2_category categories[] = {
	{ "system", "System", "The console's region and model, and its boot ROM." },
	{ "video", "Video", "The picture's shape and edges." },
	{ "audio", "Audio", "Each chip's volume." },
	{ "input", "Input", "The controllers." },
	{ NULL, NULL, NULL },
};

static struct retro_core_options_v2 options = {categories, optionDefinitions};

static const struct OptionChoice percents[] = {
	{"0%", 0}, {"25%", 25}, {"50%", 50}, {"75%", 75}, {"100%", 100}, {"125%", 125}, {"150%", 150}, {"200%", 200},
};

static double psgVolume = 1, fmVolume = 1, cdVolume = 1, pwmVolume = 1;
static bool bordersShown, singleField;
static int aspect;  // 0 the console's pixels, 1 4:3, 2 square

static double percent(const char* key) {
	return optionChoice(environment, key, percents, sizeof(percents) / sizeof(percents[0]), 100) / 100.0;
}

static void readOptions(void) {
	optionsRefresh(environment);
	psgVolume = percent("armgen_psg_volume");
	fmVolume = percent("armgen_fm_volume");
	cdVolume = percent("armgen_cd_volume");
	pwmVolume = percent("armgen_pwm_volume");
	bordersShown = optionIs(environment, "armgen_borders", "Shown");
	singleField = optionIs(environment, "armgen_interlace", "Single field");
	aspect = optionIs(environment, "armgen_aspect", "4:3") ? 1 : optionIs(environment, "armgen_aspect", "1:1") ? 2 : 0;
}

// Sound: each chip's samples this frame, made into the frame's share at one rate and added together.

enum { RATE = 48000, STREAMS = 7 };
enum { STREAM_PSG, STREAM_FM, STREAM_PCM, STREAM_CDDA, STREAM_PWM, STREAM_MDPLUS, STREAM_OPLL };

struct Stream {
	float* samples;  // left and right in turn
	size_t count, capacity;
	float lastLeft, lastRight;
};

static struct Stream streams[STREAMS];
static double rateShare;  // the fraction of an output sample left over from the frames before
static double framesPerSecond = 60;
static i16 sound[2 * 4096];

static void streamAdd(int which, double left, double right) {
	struct Stream* s = &streams[which];
	if (s->count == s->capacity) {
		size_t capacity = s->capacity ? s->capacity * 2 : 8192;
		float* grown = realloc(s->samples, capacity * 2 * sizeof(float));
		if (!grown) {
			return;
		}
		s->samples = grown, s->capacity = capacity;
	}
	s->samples[s->count * 2] = (float) left;
	s->samples[s->count * 2 + 1] = (float) right;
	s->count++;
}

static void psgMono(double sample) {
	streamAdd(STREAM_PSG, sample, sample);
}

static void psgStereo(double left, double right) {
	streamAdd(STREAM_PSG, left, right);
}

static void opllMono(double sample) {
	streamAdd(STREAM_OPLL, sample, sample);
}

static void fmStereo(double left, double right) {
	streamAdd(STREAM_FM, left, right);
}

static void pcmStereo(double left, double right) {
	streamAdd(STREAM_PCM, left, right);
}

static void cddaStereo(double left, double right) {
	streamAdd(STREAM_CDDA, left, right);
}

static void pwmStereo(double left, double right) {
	streamAdd(STREAM_PWM, left, right);
}

static void mdplusStereo(double left, double right) {
	streamAdd(STREAM_MDPLUS, left, right);
}

// A stream's frame stretched or squeezed to "out" samples: each the average of the samples it covers when
// there are more of them, or between the two nearest when fewer; added into mix at its volume.
static void streamMix(struct Stream* s, float* mix, size_t out, double volume) {
	size_t in = s->count;
	if (!in) {
		for (size_t n = 0; n < out; ++n) {
			mix[n * 2] += s->lastLeft * (float) volume;
			mix[n * 2 + 1] += s->lastRight * (float) volume;
		}
		return;
	}
	double step = (double) in / (double) out;
	for (size_t n = 0; n < out; ++n) {
		double from = n * step, to = from + step;
		float left = 0, right = 0;
		if (step >= 1) {
			size_t a = (size_t) from, b = (size_t) to;
			b = b > in ? in : b;
			for (size_t k = a; k < b; ++k) {
				left += s->samples[k * 2], right += s->samples[k * 2 + 1];
			}
			if (b > a) {
				left /= (float) (b - a), right /= (float) (b - a);
			}
		} else {
			double at = from - 0.5 + step * 0.5;
			ptrdiff_t k = (ptrdiff_t) floor(at);
			float t = (float) (at - (double) k);
			float l0 = k < 0 ? s->lastLeft : s->samples[(size_t) k * 2], r0 = k < 0 ? s->lastRight : s->samples[(size_t) k * 2 + 1];
			size_t k1 = (size_t) (k + 1) < in ? (size_t) (k + 1) : in - 1;
			left = l0 + (s->samples[k1 * 2] - l0) * t;
			right = r0 + (s->samples[k1 * 2 + 1] - r0) * t;
		}
		mix[n * 2] += left * (float) volume;
		mix[n * 2 + 1] += right * (float) volume;
	}
	s->lastLeft = s->samples[(in - 1) * 2];
	s->lastRight = s->samples[(in - 1) * 2 + 1];
	s->count = 0;
}

static void soundFrame(void) {
	rateShare += RATE / framesPerSecond;
	size_t out = (size_t) rateShare;
	rateShare -= (double) out;
	out = out > 4096 ? 4096 : out;
	static float mix[2 * 4096];
	memset(mix, 0, out * 2 * sizeof(float));
	bool active[STREAMS] = {false};
	active[STREAM_PSG] = active[STREAM_FM] = systemKind != SYSTEM_SG && systemKind != SYSTEM_SC;
	active[STREAM_PSG] = true;
	active[STREAM_OPLL] = (systemKind == SYSTEM_MS) && ms.hasOpll;
	active[STREAM_FM] = systemKind == SYSTEM_MD || systemKind == SYSTEM_MCD || systemKind == SYSTEM_32X;
	active[STREAM_PCM] = active[STREAM_CDDA] = systemKind == SYSTEM_MCD;
	active[STREAM_PWM] = systemKind == SYSTEM_32X;
	active[STREAM_MDPLUS] = systemKind == SYSTEM_MD && md.megasd.disc;
	const double volumes[STREAMS] = {psgVolume, fmVolume, cdVolume, cdVolume, pwmVolume, cdVolume, fmVolume};
	for (int n = 0; n < STREAMS; ++n) {
		if (active[n]) {
			streamMix(&streams[n], mix, out, volumes[n]);
		}
		streams[n].count = 0;
	}
	for (size_t n = 0; n < out * 2; ++n) {
		float v = mix[n] * 32768.0f;
		sound[n] = (i16) (v > 32767 ? 32767 : v < -32768 ? -32768 : v);
	}
	audioBatch(sound, out);
}

// The picture, in RGB565, at most 1495 / 4 dots wide and twice 294 lines.

enum { OUTPUT_WIDTH = 376, OUTPUT_HEIGHT = 588 };
static u16 output[OUTPUT_WIDTH * OUTPUT_HEIGHT];
static u16* colors;      // every value a dot of the picture can have, as RGB565
static u32 colorCount;

static u16 rgb565(u32 rgb) {
	return (u16) ((rgb >> 8 & 0xf800) | (rgb >> 5 & 0x07e0) | (rgb >> 3 & 0x001f));
}

static void makeColors(void) {
	free(colors);
	colorCount = systemKind == SYSTEM_MD || systemKind == SYSTEM_MCD || systemKind == SYSTEM_32X ? 65536 : systemKind == SYSTEM_GG ? 4096 : 64;
	colors = malloc(colorCount * sizeof(u16));
	for (u32 n = 0; n < colorCount; ++n) {
		u32 rgb;
		if (colorCount == 65536) {
			rgb = mdColor(n);
		} else if (systemKind == SYSTEM_GG) {
			rgb = (n & 15) * 17 << 16 | (n >> 4 & 15) * 17 << 8 | (n >> 8 & 15) * 17;
		} else if (systemKind == SYSTEM_SG || systemKind == SYSTEM_SC) {
			rgb = sgColor(n);
		} else {
			rgb = (n & 3) * 85 << 16 | (n >> 2 & 3) * 85 << 8 | (n >> 4 & 3) * 85;
		}
		colors[n] = rgb565(rgb);
	}
}

struct Shown {
	unsigned width, height;
	double aspect;  // of the picture as the console's pixels shape it
};

// The part of the canvas ares shows: the active area, or all of it with the borders.
static struct Shown drawPicture(void) {
	struct Shown shown = {0, 0, 4.0 / 3.0};
	if (systemKind == SYSTEM_MD || systemKind == SYSTEM_MCD || systemKind == SYSTEM_32X) {
		bool interlace = md.vdp.latch.interlace;
		bool pal = md.region == MD_PAL;
		u32 x = 105, width = 1280, y, height;
		if (bordersShown) {
			x = 40, width = 1495 - 80, y = 0, height = pal ? 294 : 243;
		} else {
			height = md.vdp.latch.overscan ? 240 : 224;
			y = pal ? 30 + 8 * !md.vdp.latch.overscan : 11;
		}
		u32 scale = interlace ? 2 : 1;
		u32 rows = height * scale, first = y * scale, step = 1;
		if (interlace && singleField) {
			rows = height, step = 2, first += md.vdp.state.field ^ 1;
		}
		shown.width = width / 4, shown.height = rows;
		for (u32 r = 0; r < rows && r < OUTPUT_HEIGHT; ++r) {
			const u32* from = md.shown + (size_t) (first + r * step) * MD_SCREEN_WIDTH + x;
			u16* to = output + (size_t) r * OUTPUT_WIDTH;
			for (u32 c = 0; c < shown.width; ++c) {
				to[c] = colors[from[c * 4] & 0xffff];
			}
		}
		// 320 dots of H40 make a 4:3 picture 224 lines high; the borders keep that pixel shape
		shown.aspect = (double) shown.width / (double) height * (4.0 / 3.0) / (320.0 / 224.0);
		return shown;
	}
	const u32* picture;
	u32 canvasWidth = 284, x, y, width, height;
	if (systemKind == SYSTEM_SG || systemKind == SYSTEM_SC) {
		picture = sg.picture;
		x = 13, y = 27, width = 256, height = 192;
		if (bordersShown) {
			x = 0, y = 0, width = 284, height = 243;
		}
	} else {
		picture = ms.picture;
		u32 screenHeight = (u32) msScreenHeight();
		if (systemKind == SYSTEM_GG) {
			x = 61, y = 51, width = 160, height = 144;
			if (ms.gameGearMs) {
				x = 21, y = 27, width = 248, height = 200;
			}
		} else if (bordersShown) {
			x = 0, y = 0, width = 284, height = screenHeight;
		} else {
			x = 13, y = 27, width = 284 - 28, height = screenHeight - 51;
			if (ms.region == MS_PAL) {
				y += 21, height -= 13;
			}
		}
	}
	u32 mask = colorCount - 1;
	for (u32 r = 0; r < height; ++r) {
		const u32* from = picture + (size_t) (y + r) * canvasWidth + x;
		u16* to = output + (size_t) r * OUTPUT_WIDTH;
		for (u32 c = 0; c < width; ++c) {
			to[c] = colors[from[c] & mask];
		}
	}
	shown.width = width, shown.height = height;
	shown.aspect = systemKind == SYSTEM_GG && !ms.gameGearMs ? 10.0 / 9.0 : (double) width / (double) height * (4.0 / 3.0) / (256.0 / 192.0);
	return shown;
}

// Controllers.

enum {
	DEVICE_MD3 = RETRO_DEVICE_SUBCLASS(RETRO_DEVICE_JOYPAD, 0),
	DEVICE_MD6 = RETRO_DEVICE_SUBCLASS(RETRO_DEVICE_JOYPAD, 1),
	DEVICE_MS_PAD = RETRO_DEVICE_SUBCLASS(RETRO_DEVICE_JOYPAD, 2),
};

static unsigned portDevice[2] = {RETRO_DEVICE_JOYPAD, RETRO_DEVICE_JOYPAD};

static bool held(unsigned port, unsigned id) {
	return inputState(port, RETRO_DEVICE_JOYPAD, 0, id) != 0;
}

static void readPads(void) {
	inputPoll();
	for (unsigned port = 0; port < 2; ++port) {
		if (systemKind == SYSTEM_MD || systemKind == SYSTEM_MCD || systemKind == SYSTEM_32X) {
			u32 pad = 0;
			pad |= held(port, RETRO_DEVICE_ID_JOYPAD_UP) ? MD_UP : 0;
			pad |= held(port, RETRO_DEVICE_ID_JOYPAD_DOWN) ? MD_DOWN : 0;
			pad |= held(port, RETRO_DEVICE_ID_JOYPAD_LEFT) ? MD_LEFT : 0;
			pad |= held(port, RETRO_DEVICE_ID_JOYPAD_RIGHT) ? MD_RIGHT : 0;
			pad |= held(port, RETRO_DEVICE_ID_JOYPAD_Y) ? MD_A : 0;
			pad |= held(port, RETRO_DEVICE_ID_JOYPAD_B) ? MD_B : 0;
			pad |= held(port, RETRO_DEVICE_ID_JOYPAD_A) ? MD_C : 0;
			pad |= held(port, RETRO_DEVICE_ID_JOYPAD_L) ? MD_X : 0;
			pad |= held(port, RETRO_DEVICE_ID_JOYPAD_X) ? MD_Y : 0;
			pad |= held(port, RETRO_DEVICE_ID_JOYPAD_R) ? MD_Z : 0;
			pad |= held(port, RETRO_DEVICE_ID_JOYPAD_SELECT) ? MD_MODE : 0;
			pad |= held(port, RETRO_DEVICE_ID_JOYPAD_START) ? MD_START : 0;
			md.pads[port] = pad;
		} else if (systemKind == SYSTEM_SG || systemKind == SYSTEM_SC) {
			u8 pad = 0;
			pad |= held(port, RETRO_DEVICE_ID_JOYPAD_UP) ? SG_UP : 0;
			pad |= held(port, RETRO_DEVICE_ID_JOYPAD_DOWN) ? SG_DOWN : 0;
			pad |= held(port, RETRO_DEVICE_ID_JOYPAD_LEFT) ? SG_LEFT : 0;
			pad |= held(port, RETRO_DEVICE_ID_JOYPAD_RIGHT) ? SG_RIGHT : 0;
			pad |= held(port, RETRO_DEVICE_ID_JOYPAD_B) ? SG_1 : 0;
			pad |= held(port, RETRO_DEVICE_ID_JOYPAD_A) ? SG_2 : 0;
			sg.pads[port] = pad;
		} else {
			u32 pad = 0;
			pad |= held(port, RETRO_DEVICE_ID_JOYPAD_UP) ? MS_UP : 0;
			pad |= held(port, RETRO_DEVICE_ID_JOYPAD_DOWN) ? MS_DOWN : 0;
			pad |= held(port, RETRO_DEVICE_ID_JOYPAD_LEFT) ? MS_LEFT : 0;
			pad |= held(port, RETRO_DEVICE_ID_JOYPAD_RIGHT) ? MS_RIGHT : 0;
			pad |= held(port, RETRO_DEVICE_ID_JOYPAD_B) ? MS_1 : 0;
			pad |= held(port, RETRO_DEVICE_ID_JOYPAD_A) ? MS_2 : 0;
			if (systemKind == SYSTEM_GG && port == 0) {
				pad |= held(port, RETRO_DEVICE_ID_JOYPAD_START) ? MS_START : 0;
			}
			ms.pad[port] = pad;
		}
	}
	if (systemKind == SYSTEM_MS) {
		ms.console = (u8) ((held(0, RETRO_DEVICE_ID_JOYPAD_START) ? MS_PAUSE : 0) | (held(0, RETRO_DEVICE_ID_JOYPAD_SELECT) ? MS_RESET : 0));
	}
}

static const struct retro_input_descriptor mdDescriptors[] = {
#define PAD(port)                                                                       \
	{ port, RETRO_DEVICE_JOYPAD, 0, RETRO_DEVICE_ID_JOYPAD_UP, "Up" },                  \
	{ port, RETRO_DEVICE_JOYPAD, 0, RETRO_DEVICE_ID_JOYPAD_DOWN, "Down" },              \
	{ port, RETRO_DEVICE_JOYPAD, 0, RETRO_DEVICE_ID_JOYPAD_LEFT, "Left" },              \
	{ port, RETRO_DEVICE_JOYPAD, 0, RETRO_DEVICE_ID_JOYPAD_RIGHT, "Right" },            \
	{ port, RETRO_DEVICE_JOYPAD, 0, RETRO_DEVICE_ID_JOYPAD_Y, "A" },                    \
	{ port, RETRO_DEVICE_JOYPAD, 0, RETRO_DEVICE_ID_JOYPAD_B, "B" },                    \
	{ port, RETRO_DEVICE_JOYPAD, 0, RETRO_DEVICE_ID_JOYPAD_A, "C" },                    \
	{ port, RETRO_DEVICE_JOYPAD, 0, RETRO_DEVICE_ID_JOYPAD_L, "X" },                    \
	{ port, RETRO_DEVICE_JOYPAD, 0, RETRO_DEVICE_ID_JOYPAD_X, "Y" },                    \
	{ port, RETRO_DEVICE_JOYPAD, 0, RETRO_DEVICE_ID_JOYPAD_R, "Z" },                    \
	{ port, RETRO_DEVICE_JOYPAD, 0, RETRO_DEVICE_ID_JOYPAD_SELECT, "Mode" },            \
	{ port, RETRO_DEVICE_JOYPAD, 0, RETRO_DEVICE_ID_JOYPAD_START, "Start" }
	PAD(0), PAD(1),
#undef PAD
	{ 0, 0, 0, 0, NULL },
};

static const struct retro_input_descriptor msDescriptors[] = {
#define PAD(port)                                                                       \
	{ port, RETRO_DEVICE_JOYPAD, 0, RETRO_DEVICE_ID_JOYPAD_UP, "Up" },                  \
	{ port, RETRO_DEVICE_JOYPAD, 0, RETRO_DEVICE_ID_JOYPAD_DOWN, "Down" },              \
	{ port, RETRO_DEVICE_JOYPAD, 0, RETRO_DEVICE_ID_JOYPAD_LEFT, "Left" },              \
	{ port, RETRO_DEVICE_JOYPAD, 0, RETRO_DEVICE_ID_JOYPAD_RIGHT, "Right" },            \
	{ port, RETRO_DEVICE_JOYPAD, 0, RETRO_DEVICE_ID_JOYPAD_B, "1" },                    \
	{ port, RETRO_DEVICE_JOYPAD, 0, RETRO_DEVICE_ID_JOYPAD_A, "2" }
	PAD(0), PAD(1),
#undef PAD
	{ 0, RETRO_DEVICE_JOYPAD, 0, RETRO_DEVICE_ID_JOYPAD_START, "Pause (Start on a Game Gear)" },
	{ 0, RETRO_DEVICE_JOYPAD, 0, RETRO_DEVICE_ID_JOYPAD_SELECT, "Reset" },
	{ 0, 0, 0, 0, NULL },
};

// The frontend's side.

unsigned retro_api_version(void) {
	return RETRO_API_VERSION;
}

void retro_set_environment(retro_environment_t cb) {
	environment = cb;
	struct retro_log_callback log;
	if (cb(RETRO_ENVIRONMENT_GET_LOG_INTERFACE, &log)) {
		logPrintf = log.log;
	}
	optionsGive(cb, &options);
	bool noGame = false;
	cb(RETRO_ENVIRONMENT_SET_SUPPORT_NO_GAME, &noGame);
	static const struct retro_controller_description mdDevices[] = {
		{ "3-Button Pad", DEVICE_MD3 },
		{ "6-Button Pad", DEVICE_MD6 },
	};
	static const struct retro_controller_info ports[] = {
		{ mdDevices, 2 },
		{ mdDevices, 2 },
		{ NULL, 0 },
	};
	cb(RETRO_ENVIRONMENT_SET_CONTROLLER_INFO, (void*) ports);
}

void retro_set_video_refresh(retro_video_refresh_t cb) {
	videoRefresh = cb;
}

void retro_set_audio_sample(retro_audio_sample_t cb) {
	(void) cb;
}

void retro_set_audio_sample_batch(retro_audio_sample_batch_t cb) {
	audioBatch = cb;
}

void retro_set_input_poll(retro_input_poll_t cb) {
	inputPoll = cb;
}

void retro_set_input_state(retro_input_state_t cb) {
	inputState = cb;
}

void retro_init(void) {
}

void retro_deinit(void) {
	for (int n = 0; n < STREAMS; ++n) {
		free(streams[n].samples);
		streams[n] = (struct Stream) {0};
	}
	free(colors);
	colors = NULL;
}

void retro_get_system_info(struct retro_system_info* info) {
	memset(info, 0, sizeof(*info));
	info->library_name = "armGEN";
	info->library_version = "1.0";
	info->valid_extensions = "md|gen|bin|smd|32x|cue|chd|iso|m3u|sms|gg|sg|sc";
	info->need_fullpath = true;
	info->block_extract = false;
}

void retro_get_system_av_info(struct retro_system_av_info* info) {
	memset(info, 0, sizeof(*info));
	bool megaDrive = systemKind == SYSTEM_MD || systemKind == SYSTEM_MCD || systemKind == SYSTEM_32X;
	info->geometry.base_width = megaDrive ? 320 : systemKind == SYSTEM_GG ? 160 : 256;
	info->geometry.base_height = megaDrive ? 224 : systemKind == SYSTEM_GG ? 144 : 192;
	info->geometry.max_width = OUTPUT_WIDTH;
	info->geometry.max_height = OUTPUT_HEIGHT;
	info->geometry.aspect_ratio = systemKind == SYSTEM_GG ? 10.0f / 9.0f : 4.0f / 3.0f;
	info->timing.fps = framesPerSecond;
	info->timing.sample_rate = RATE;
}

static void giveGeometry(const struct Shown* shown) {
	static unsigned lastWidth, lastHeight;
	static double lastAspect;
	double ratio = aspect == 1 ? 4.0 / 3.0 : aspect == 2 ? (double) shown->width / shown->height : shown->aspect;
	if (shown->width == lastWidth && shown->height == lastHeight && ratio == lastAspect) {
		return;
	}
	lastWidth = shown->width, lastHeight = shown->height, lastAspect = ratio;
	struct retro_game_geometry geometry = {shown->width, shown->height, OUTPUT_WIDTH, OUTPUT_HEIGHT, (float) ratio};
	environment(RETRO_ENVIRONMENT_SET_GEOMETRY, &geometry);
}

void retro_set_controller_port_device(unsigned port, unsigned device) {
	if (port < 2) {
		portDevice[port] = device;
	}
}

static u8* game;
static size_t gameSize;

// A Master System BIOS by region, from the system folder.
static u8* msBios(int region, size_t* size) {
	static const char* const names[] = {"bios_J.sms", "bios_U.sms", "bios_E.sms"};
	u8* bios = systemFile(names[region], size);
	return bios ? bios : systemFile("bios.sms", size);
}

static bool loadMd(void) {
	int region = -1;
	if (optionIs(environment, "armgen_region", "NTSC-U")) {
		region = MD_NTSC_U;
	} else if (optionIs(environment, "armgen_region", "NTSC-J")) {
		region = MD_NTSC_J;
	} else if (optionIs(environment, "armgen_region", "PAL")) {
		region = MD_PAL;
	}
	bool six = !optionIs(environment, "armgen_six_button", "Off");
	mdSetPads(six ? MD_PAD_FIGHTING : MD_PAD_CONTROL, six ? MD_PAD_FIGHTING : MD_PAD_CONTROL);
	size_t size = 0;
	u8* tmss = optionIs(environment, "armgen_bios", "On") ? systemFile("bios_MD.bin", &size) : NULL;
	mdSetTmss(tmss && size >= 2048);
	mdSetTmssRom(tmss && size >= 2048 ? tmss : NULL);
	free(tmss);
	u8* svp = systemFile("svp.bin", &size);
	mdSetSvpRom(svp && size >= 2048 ? svp : NULL);
	free(svp);
	md.psgSample = psgMono;
	md.opn2Sample = fmStereo;
	md.megasdSample = mdplusStereo;
	const char* name = strrchr(gamePath, '/') ? strrchr(gamePath, '/') + 1 : gamePath;

	if (hasExtension(gamePath, "cue") || hasExtension(gamePath, "chd") || hasExtension(gamePath, "iso") || hasExtension(gamePath, "m3u")) {
		systemKind = SYSTEM_MCD;
		disc = discOpen(gamePath);
		if (!disc) {
			loadError("Can't read the disc.");
			return false;
		}
		static u8 none[2];
		mdLoadCd(none, 0, disc, region);
		region = md.region;
		static const char* const names[] = {"bios_CD_J.bin", "bios_CD_U.bin", "bios_CD_E.bin"};
		u8* bios = systemFile(names[region], &size);
		if (!bios) {
			loadError("The Mega CD needs %s in the system folder.", names[region]);
			return false;
		}
		disc = discOpen(gamePath);  // the core has the first one now, and closes it on loading again
		mcd.pcmSample = pcmStereo;
		mcd.cddSample = cddaStereo;
		bool ok = disc && mdLoadCd(bios, size, disc, region);
		free(bios);
		return ok;
	}
	if (hasExtension(gamePath, "32x")) {
		systemKind = SYSTEM_32X;
		size_t vectorsSize = 0, masterSize = 0, slaveSize = 0;
		u8* vectors = systemFile("32X_G_BIOS.BIN", &vectorsSize);
		u8* master = systemFile("32X_M_BIOS.BIN", &masterSize);
		u8* slave = systemFile("32X_S_BIOS.BIN", &slaveSize);
		bool ok = vectors && master && slave && vectorsSize >= 256 && masterSize >= 2048 && slaveSize >= 1024;
		if (!ok) {
			loadError("The 32X needs 32X_G_BIOS.BIN, 32X_M_BIOS.BIN and 32X_S_BIOS.BIN in the system folder.");
		} else {
			m32x.pwmSample = pwmStereo;
			ok = mdLoad32x(game, gameSize, name, vectors, master, slave, region);
		}
		free(vectors), free(master), free(slave);
		return ok;
	}
	systemKind = SYSTEM_MD;
	// A cartridge with its CD beside it: an MD+ game's tracks (a cue sheet with REM LOOP or REM NOLOOP
	// in it, as the MegaSD reads them), or a Mega CD game in mode 1 (MSU-MD), which needs the CD BIOS.
	// The core closes the disc when it is done with it, or when the game doesn't load.
	char path[4096];
	bool cue = sibling(gamePath, "cue", path, sizeof(path));
	if (cue || sibling(gamePath, "chd", path, sizeof(path))) {
		bool megasd = false;
		size_t cueSize = 0;
		char* text = cue ? (char*) readFile(path, &cueSize) : NULL;
		for (size_t n = 0; text && n + 8 <= cueSize; ++n) {
			if (!strncasecmp(text + n, "REM LOOP", 8) || (n + 10 <= cueSize && !strncasecmp(text + n, "REM NOLOOP", 10))) {
				megasd = true;
			}
		}
		free(text);
		if (megasd) {
			disc = discOpen(path);
			if (disc && mdLoadCartMdPlus(game, gameSize, name, disc, region)) {
				return true;
			}
		} else {
			static const char* const names[] = {"bios_CD_J.bin", "bios_CD_U.bin", "bios_CD_E.bin"};
			mdLoad(game, gameSize, name, region);
			u8* bios = systemFile(names[md.region], &size);
			disc = bios ? discOpen(path) : NULL;
			if (disc) {
				systemKind = SYSTEM_MCD;
				mcd.pcmSample = pcmStereo;
				mcd.cddSample = cddaStereo;
				bool ok = mdLoadCartCd(game, gameSize, name, bios, size, disc, md.region);
				free(bios);
				return ok;
			}
			free(bios);
		}
		disc = NULL;
	}
	return mdLoad(game, gameSize, name, region);
}

static bool loadMs(void) {
	bool gg = hasExtension(gamePath, "gg");
	systemKind = gg ? SYSTEM_GG : SYSTEM_MS;
	struct MsGame identity;
	msIdentify(game, gameSize, gg, hasExtension(gamePath, "sms"), &identity);
	int region = msRegion(identity.regions);
	if (optionIs(environment, "armgen_region", "NTSC-U")) {
		region = MS_NTSC_U;
	} else if (optionIs(environment, "armgen_region", "NTSC-J")) {
		region = MS_NTSC_J;
	} else if (optionIs(environment, "armgen_region", "PAL")) {
		region = MS_PAL;
	}
	int model = gg ? MS_GAME_GEAR : MS_MASTER_SYSTEM_I;
	if (!gg && optionIs(environment, "armgen_ms_model", "Master System II")) {
		model = MS_MASTER_SYSTEM_II;
	} else if (!gg && optionIs(environment, "armgen_ms_model", "Mark III")) {
		model = MS_MARK_III;
	}
	size_t size = 0;
	u8* bios = NULL;
	if (optionIs(environment, "armgen_bios", "On")) {
		bios = gg ? systemFile("bios.gg", &size) : msBios(region, &size);
	}
	msSetBios(bios, size);
	free(bios);
	msSetDevices(MS_DEVICE_GAMEPAD, MS_DEVICE_GAMEPAD);
	ms.psgSample = psgStereo;
	ms.opllSample = opllMono;
	return msLoad(model, region, game, gameSize, &identity, NULL, 0);
}

static bool loadSg(void) {
	systemKind = hasExtension(gamePath, "sc") ? SYSTEM_SC : SYSTEM_SG;
	sgSetModel(systemKind == SYSTEM_SC ? SG_SC3000 : SG_SG1000);
	sg.psgSample = psgMono;
	return sgLoad(game, gameSize, optionIs(environment, "armgen_region", "PAL") ? SG_PAL : SG_NTSC);
}

bool retro_load_game(const struct retro_game_info* info) {
	if (!info || !info->path) {
		return false;
	}
	readOptions();
	snprintf(gamePath, sizeof(gamePath), "%s", info->path);
	enum retro_pixel_format format = RETRO_PIXEL_FORMAT_RGB565;
	if (!environment(RETRO_ENVIRONMENT_SET_PIXEL_FORMAT, &format)) {
		return false;
	}
	bool cd = hasExtension(gamePath, "cue") || hasExtension(gamePath, "chd") || hasExtension(gamePath, "iso") || hasExtension(gamePath, "m3u");
	if (!cd) {
		game = readFile(gamePath, &gameSize);
		if (!game) {
			loadError("Can't read the game.");
			return false;
		}
		char patchName[256];
		void* data = game;
		if (patchGame(gamePath, &data, &gameSize, patchName, sizeof(patchName)) < 0) {
			loadError("The patch %s doesn't fit this game.", patchName);
		}
		game = data;
	}
	bool ok;
	if (hasExtension(gamePath, "sms") || hasExtension(gamePath, "gg")) {
		ok = loadMs();
	} else if (hasExtension(gamePath, "sg") || hasExtension(gamePath, "sc")) {
		ok = loadSg();
	} else {
		ok = loadMd();
	}
	if (!ok) {
		if (!disc && systemKind != SYSTEM_MCD) {
			loadError("Can't load the game.");
		}
		return false;
	}
	bool megaDrive = systemKind == SYSTEM_MD || systemKind == SYSTEM_MCD || systemKind == SYSTEM_32X;
	if (megaDrive) {
		framesPerSecond = md.region == MD_PAL ? 53203424.0 / (3420.0 * 313.0) : 53693175.0 / (3420.0 * 262.0);
	} else if (systemKind == SYSTEM_SG || systemKind == SYSTEM_SC) {
		framesPerSecond = sg.region == SG_PAL ? 3546895.0 / (228.0 * 313.0) : 3579545.0 / (228.0 * 262.0);
	} else {
		framesPerSecond = ms.region == MS_PAL ? 3546895.0 / (228.0 * 313.0) : 3579545.0 / (228.0 * 262.0);
	}
	makeColors();
	environment(RETRO_ENVIRONMENT_SET_INPUT_DESCRIPTORS, (void*) (megaDrive ? mdDescriptors : msDescriptors));
	loaded = true;
	return true;
}

bool retro_load_game_special(unsigned type, const struct retro_game_info* info, size_t count) {
	(void) type, (void) info, (void) count;
	return false;
}

void retro_unload_game(void) {
	if (systemKind == SYSTEM_MS || systemKind == SYSTEM_GG) {
		msUnload();
	} else if (systemKind == SYSTEM_SG || systemKind == SYSTEM_SC) {
		sgUnload();
	} else if (systemKind) {
		mdUnload();
	}
	disc = NULL;  // closed by the core
	free(game);
	game = NULL;
	loaded = false;
	systemKind = SYSTEM_NONE;
}

unsigned retro_get_region(void) {
	bool pal = systemKind == SYSTEM_MS || systemKind == SYSTEM_GG ? ms.region == MS_PAL : systemKind == SYSTEM_SG || systemKind == SYSTEM_SC ? sg.region == SG_PAL : md.region == MD_PAL;
	return pal ? RETRO_REGION_PAL : RETRO_REGION_NTSC;
}

void retro_run(void) {
	bool updated = false;
	if (environment(RETRO_ENVIRONMENT_GET_VARIABLE_UPDATE, &updated) && updated) {
		readOptions();
	}
	readPads();
	if (systemKind == SYSTEM_MS || systemKind == SYSTEM_GG) {
		msRunFrame();
	} else if (systemKind == SYSTEM_SG || systemKind == SYSTEM_SC) {
		sgRunFrame();
	} else {
		mdRunFrame();
	}
	struct Shown shown = drawPicture();
	giveGeometry(&shown);
	videoRefresh(output, shown.width, shown.height, OUTPUT_WIDTH * sizeof(u16));
	soundFrame();
}

void retro_reset(void) {
	if (systemKind == SYSTEM_MS || systemKind == SYSTEM_GG) {
		msPower();
	} else if (systemKind == SYSTEM_SG || systemKind == SYSTEM_SC) {
		sgPower();
	} else {
		mdPower(true);
	}
}

// Save states: the system's own, after a header giving its length, then what the sound mixing carries
// from one frame to the next; padded to the size the frontend was told (a state can be a little longer
// for the rows of a picture drawn on since the frame began).

enum { STATE_SLACK = 32 * 1495 * 4, MIXER = sizeof(double) + STREAMS * 2 * sizeof(float) };

static void mixerSave(u8* at) {
	memcpy(at, &rateShare, sizeof(rateShare));
	at += sizeof(rateShare);
	for (int n = 0; n < STREAMS; ++n) {
		memcpy(at, &streams[n].lastLeft, sizeof(float));
		memcpy(at + sizeof(float), &streams[n].lastRight, sizeof(float));
		at += 2 * sizeof(float);
	}
}

static void mixerLoad(const u8* at) {
	memcpy(&rateShare, at, sizeof(rateShare));
	at += sizeof(rateShare);
	for (int n = 0; n < STREAMS; ++n) {
		memcpy(&streams[n].lastLeft, at, sizeof(float));
		memcpy(&streams[n].lastRight, at + sizeof(float), sizeof(float));
		streams[n].count = 0;
		at += 2 * sizeof(float);
	}
}

static size_t stateSize(void) {
	return systemKind == SYSTEM_MS || systemKind == SYSTEM_GG ? msStateSize() : systemKind == SYSTEM_SG || systemKind == SYSTEM_SC ? sgStateSize() : mdStateSize();
}

size_t retro_serialize_size(void) {
	return loaded ? stateSize() + 8 + MIXER + STATE_SLACK : 0;
}

bool retro_serialize(void* data, size_t size) {
	size_t need = stateSize();
	if (!loaded || need + 8 + MIXER > size) {
		return false;
	}
	u8* at = data;
	u64 length = need;
	memcpy(at, &length, 8);
	mixerSave(at + 8 + need);
	if (systemKind == SYSTEM_MS || systemKind == SYSTEM_GG) {
		msStateSave(at + 8);
	} else if (systemKind == SYSTEM_SG || systemKind == SYSTEM_SC) {
		sgStateSave(at + 8);
	} else {
		mdStateSave(at + 8);
	}
	memset(at + 8 + need + MIXER, 0, size - 8 - need - MIXER);
	return true;
}

bool retro_unserialize(const void* data, size_t size) {
	u64 length;
	if (!loaded || size < 8) {
		return false;
	}
	memcpy(&length, data, 8);
	if (length + MIXER > size - 8) {
		return false;
	}
	const u8* state = (const u8*) data + 8;
	mixerLoad(state + length);
	if (systemKind == SYSTEM_MS || systemKind == SYSTEM_GG) {
		return msStateLoad(state, (size_t) length);
	}
	if (systemKind == SYSTEM_SG || systemKind == SYSTEM_SC) {
		return sgStateLoad(state, (size_t) length);
	}
	return mdStateLoad(state, (size_t) length);
}

void retro_cheat_reset(void) {
}

void retro_cheat_set(unsigned index, bool enabled, const char* code) {
	(void) index, (void) enabled, (void) code;
}

void* retro_get_memory_data(unsigned id) {
	size_t size = 0;
	if (id == RETRO_MEMORY_SAVE_RAM) {
		if (systemKind == SYSTEM_MS || systemKind == SYSTEM_GG) {
			return msSaveMemory(&size);
		}
		if (systemKind == SYSTEM_MCD) {
			return mdBackupRam(&size);
		}
		if (systemKind == SYSTEM_MD || systemKind == SYSTEM_32X) {
			return mdSaveMemory(&size);
		}
	}
	if (id == RETRO_MEMORY_SYSTEM_RAM) {
		if (systemKind == SYSTEM_MS || systemKind == SYSTEM_GG) {
			return ms.ram;
		}
		if (systemKind == SYSTEM_SG || systemKind == SYSTEM_SC) {
			return sg.ram;
		}
		if (systemKind) {
			return md.cpu.ram;
		}
	}
	return NULL;
}

size_t retro_get_memory_size(unsigned id) {
	size_t size = 0;
	if (id == RETRO_MEMORY_SAVE_RAM) {
		if (systemKind == SYSTEM_MS || systemKind == SYSTEM_GG) {
			msSaveMemory(&size);
		} else if (systemKind == SYSTEM_MCD) {
			mdBackupRam(&size);
		} else if (systemKind == SYSTEM_MD || systemKind == SYSTEM_32X) {
			mdSaveMemory(&size);
		}
		return size;
	}
	if (id == RETRO_MEMORY_SYSTEM_RAM) {
		if (systemKind == SYSTEM_MS || systemKind == SYSTEM_GG) {
			return sizeof(ms.ram);
		}
		if (systemKind == SYSTEM_SG || systemKind == SYSTEM_SC) {
			return sg.model == SG_SC3000 ? 2048 : 1024;
		}
		if (systemKind) {
			return sizeof(md.cpu.ram);
		}
	}
	return 0;
}
