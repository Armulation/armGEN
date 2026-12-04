/* Copyright (c) 2026 Magnominus
 *
 * SPDX-License-Identifier: GPL-2.0-or-later */
#include "common.h"

void (*soundWrite)(int chip, u8 address, u8 data);

u8 arq_genMode;
