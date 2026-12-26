// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 David Crespo Tascón
// The part of retro-go's rg_system.h that PCE-GO uses when built with RETRO_GO (pce-go.h): its log macro
// and a CRC-32 for its table of games (as the NES's and the Master System's). RaspMetal: copied from
// the ESP32 version firmware/pce/main/rg_system.h at 65c9815; the change marked.
#pragma once
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#define RG_LOG_PRINTF 0
// RaspMetal: PCE-GO's messages dropped. stdout is the UART at 115,200 baud, written by polling (87 us a
// character): the "CD Emulation not implemented" lines some games cause in play (a CD or backup RAM probe)
// cost about 4 ms each inside a frame, up to 31 ms (Devil's Crush). The glue logs its own load line.
#define rg_system_log(level, context, ...) do {} while (0)

// zlib's CRC-32 (PCE-GO's romFlags); pce_machine.c, through emu_platform's emu_crc32
uint32_t rg_crc32(uint32_t crc, const uint8_t *buf, size_t len);
