// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 David Crespo Tascón
//
// pce: the PC Engine through retro-go's PCE-GO, on components/emu_platform.
// The machine is machine/pce.c.
#include <circle/startup.h>

#include "emu_platform.h"

extern "C" const emu_machine_t PCE_MACHINE;

int main (void)
{
	if (emu_platform_run (&PCE_MACHINE) == 1)
	{
		reboot ();
		return EXIT_REBOOT;
	}
	halt ();
	return EXIT_HALT;
}
