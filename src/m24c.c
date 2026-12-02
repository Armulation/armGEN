/* Copyright (c) 2004-2025 ares team, Near et al
 * Copyright (c) 2026 Magnominus
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 * Ported from ares (ISC); see LICENSES/ISC-ares.txt. */
#include "m24c.h"

#include <string.h>

enum { Standby, Device, Bank, Address, Read, Write };
enum { Memory = 10, IDPage = 11 };
enum { Acknowledge = 0 };

static inline bool hi(const struct M24cLine* line) {
	return line->latch && line->value;
}

static inline bool fall(const struct M24cLine* line) {
	return line->latch && !line->value;
}

static inline bool rise(const struct M24cLine* line) {
	return !line->latch && line->value;
}

u32 m24cSize(const struct M24c* m) {
	static const u32 sizes[] = {0, 128, 128, 256, 512, 1024, 2048, 4096, 8192, 8192, 16384, 32768, 65536};
	return sizes[m->type];
}

void m24cLoad(struct M24c* m, int type) {
	m->type = (u8) type;
	memset(m->memory, 0xff, sizeof(m->memory));
	memset(m->idpage, 0xff, sizeof(m->idpage));
	m->locked = 0;
	m->pending = 0;
	memset(m->page, 0, sizeof(m->page));
}

void m24cPower(struct M24c* m) {
	m->mode = Standby;
	m->clock = (struct M24cLine) {1, 1};
	m->data = (struct M24cLine) {1, 1};
	m->counter = 0;
	m->device = Memory << 4;
	m->bank = 0;
	m->address = 0;
	m->input = 0;
	m->output = 0;
	m->response = Acknowledge;
	m->writable = 1;
	m->pending = 0;
	memset(m->page, 0, sizeof(m->page));
}

bool m24cRead(const struct M24c* m) {
	if (m->mode == Standby) {
		return m->data.value;
	}
	return m->response;
}

static bool chipSelect(const struct M24c* m) {
	switch (m->device >> 4) {
	case Memory:
		return Acknowledge;
	case IDPage:
		return m->type <= M24C_M24C16 ? !Acknowledge : Acknowledge;
	default:
		return !Acknowledge;
	}
}

static u32 offset(const struct M24c* m) {
	if (m->type == M24C_X24C01) {
		return m->address >> 1;
	}
	if (m->type <= M24C_M24C16) {
		return (u32) (m->device >> 1) << 8 | m->address;
	}
	return (u32) (m->device >> 1) << 16 | (u32) m->bank << 8 | m->address;
}

static bool load(struct M24c* m) {
	switch (m->device >> 4) {
	case Memory:
		m->output = m->memory[offset(m) & (m24cSize(m) - 1)];
		return Acknowledge;
	case IDPage:
		if (m->type <= M24C_M24C16) {
			return !Acknowledge;
		}
		m->output = m->idpage[m->address & (sizeof(m->idpage) - 1)];
		return Acknowledge;
	default:
		return !Acknowledge;
	}
}

static bool store(struct M24c* m) {
	switch (m->device >> 4) {
	case Memory:
		if (!m->writable) {
			return !Acknowledge;
		}
		if (m->type == M24C_X24C01) {
			u32 index = offset(m) & 3;
			m->page[index] = m->input;
			m->pending |= (u8) (1 << index);
			return Acknowledge;
		}
		m->memory[offset(m) & (m24cSize(m) - 1)] = m->input;
		return Acknowledge;
	case IDPage:
		if (!m->writable) {
			return !Acknowledge;
		}
		if (m->type <= M24C_M24C16) {
			return !Acknowledge;
		}
		// (ares tests bit 10 of the 8-bit address here for the lock, which is never set.)
		if (m->locked) {
			return !Acknowledge;
		}
		m->idpage[m->address & (sizeof(m->idpage) - 1)] = m->input;
		return Acknowledge;
	default:
		return !Acknowledge;
	}
}

void m24cWrite(struct M24c* m) {
	u8 phase = m->mode;

	if (hi(&m->clock)) {
		if (fall(&m->data)) {
			m->pending = 0;
			m->counter = 0;
			m->mode = m->type == M24C_X24C01 ? Address : Device;
		} else if (rise(&m->data)) {
			if (m->type == M24C_X24C01) {
				// The page buffered is programmed at the stop, at once.
				for (u32 index = 0; index < 4; ++index) {
					if (BIT(m->pending, index)) {
						m->memory[(offset(m) & 0x7c) | index] = m->page[index];
					}
				}
				m->pending = 0;
			}
			m->counter = 0;
			m->mode = Standby;
		}
	}

	if (fall(&m->clock)) {
		if (m->counter++ > 8) {
			m->counter = 1;
		}
	}

	if (rise(&m->clock)) {
		switch (phase) {
		case Device:
			if (m->counter <= 8) {
				m->device = (u8) (m->device << 1 | m->data.value);
			} else if (chipSelect(m) != Acknowledge) {
				m->mode = Standby;
			} else if (m->device & 1) {
				m->mode = Read;
				m->response = load(m);
			} else {
				m->mode = m->type <= M24C_M24C16 ? Address : Bank;
				m->response = Acknowledge;
			}
			break;
		case Bank:
			if (m->counter <= 8) {
				m->bank = (u8) (m->bank << 1 | m->data.value);
			} else {
				m->mode = Address;
				m->response = Acknowledge;
			}
			break;
		case Address:
			if (m->counter <= 8) {
				m->address = (u8) (m->address << 1 | m->data.value);
			} else if (m->type == M24C_X24C01 && m->address & 1) {
				m->mode = Read;
				m->response = load(m);
			} else {
				m->mode = Write;
				m->response = Acknowledge;
			}
			break;
		case Read:
			if (m->counter <= 8) {
				m->response = (u8) (m->output >> (8 - m->counter) & 1);
			} else if (m->data.value == Acknowledge) {
				m->address = (u8) (m->address + (m->type == M24C_X24C01 ? 2 : 1));
				if (!m->address) {
					m->bank++;
				}
				m->response = load(m);
			} else {
				m->mode = Standby;
			}
			break;
		case Write:
			if (m->counter <= 8) {
				m->input = (u8) (m->input << 1 | m->data.value);
			} else {
				m->response = store(m);
				if (m->type == M24C_X24C01) {
					// On within the four-byte page, keeping the read/write bit.
					m->address = (u8) ((m->address & ~6) | ((m->address + 2) & 6));
				} else if (!++m->address) {
					m->bank++;
				}
			}
			break;
		}
	}
}
