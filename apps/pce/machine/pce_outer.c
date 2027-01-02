/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Copyright (c) 2026 David Crespo Tascón */
/*
 * The PC Engine's outer screen (emu_outer.h). Its keys as the guide's CONTROLS.
 */
#include "emu_outer.h"
#include "../version.h"

static const char *const s_Exts[] = {".pce", 0};

static const emu_control_t s_Keyboard[] = {
	{"Arrows, W A S D", "the d-pad"}, {"X, V, M", "I"}, {"Z, C, N", "II"}, {"Tab, Space", "SELECT"}, {"Enter", "RUN"},
	{"Esc, F12", "this menu"}, {"Esc held 2 s", "the launcher"}, {"F11", "the OSD"}, {0, 0}};
static const emu_control_t s_Pads[] = {
	{"D-pad, left stick", "the d-pad"}, {"East, North", "I"}, {"South, West", "II"}, {"Select", "SELECT"},
	{"Start", "RUN"}, {"Home", "this menu"}, {"Select + Start held", "the launcher"}, {0, 0}};
static const emu_control_t s_Boot[] = {{"C, H, A", "composite, HDMI, auto"}, {0, 0}};
static const emu_controls_page_t s_Controls[] = {{"KEYBOARD", s_Keyboard}, {"PADS", s_Pads}, {"AT BOOT (TAP)", s_Boot}};

// MetalEngine: published on GitHub with a version
const emu_outer_t pce_outer = {
	"METALENGINE",
	{RMLOOK_DECO_VERTICAL, 3, {RMLOOK_RGB (0xF5, 0x82, 0x20), RMLOOK_RGB (0xF2, 0xF2, 0xF2), RMLOOK_RGB (0x8F, 0x8F, 0x8F)}},
	1, {{"GAMES", s_Exts, "PCE", "No games here."}},
	{"A NEC PC Engine emulator for the Raspberry Pi",
	 "Built on Circle (Rene Stange) and circle-stdlib (Stephan M\xFChlstrasser); retro-go's PCE-GO.",
	 "Put your games in the PCE/ folder. PC Engine is NEC's; not affiliated with NEC.", 0},
	3, s_Controls,
	"MetalEngine", METALENGINE_VERSION, "https://github.com/RetroMetalProject/metalengine", 0, 0, 0, "metalengine"};
