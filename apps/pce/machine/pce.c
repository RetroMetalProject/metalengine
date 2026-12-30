// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 David Crespo Tascón
// RaspMetal: copied from the ESP32 version firmware/pce/main/pce_machine.c at 65c9815;
// changes marked "RaspMetal": PCE-GO unchanged (no bands ahead of a beam, no PSRAM decode), the
// colours also as RGB for HDMI and rebuilt after the frame (the Pi draws the finished frame), no frames
// skipped, stereo, the platform's own frame timing.
/*
 * The PC Engine for components/emu_platform: retro-go's PCE-GO behind an emu_machine_t, a frame
 * at a time (pce_run(), not its RunPCE() loop).
 *
 * The picture: PCE-GO draws into the platform's framebuffer, rows XBUF_WIDTH (368) bytes apart with 16
 * bytes of scratch before each. RaspMetal: PCE-GO unchanged (third_party/pce-go, retro-go 4ced120) draws
 * the frame's lines when its registers change and at its end; the platform draws the finished frame into
 * HDMI's back buffer after frame() returns. A game with fewer than 240 lines is centred, the rows around it
 * in the backdrop colour. The platform shows each game at its width (screen_width): 256 in most games, up
 * to 352.
 *
 * The colours (as the ESP32-P4 version's): PCE-GO's pixel is a palette entry's 9-bit colour GGGRRRBBB
 * without blue's low bit. Each byte shows the exact colour the VCE holds for the entries that use it,
 * else its GGGRRRBB reading (blue's low bit 0); RaspMetal: the bytes whose colour changed are rebuilt
 * after each frame, before the platform draws it. Two colours that differ only in that bit share a byte,
 * and the later entry wins.
 *
 * The pads: the multitap's five joypads, the platform's 1-5, the keyboard on the first without a pad
 * (keyboard_free). The PC Engine's I is the right button (EMU_PAD_A), II the left
 * (EMU_PAD_B), RUN Start; RaspMetal: BUTTONS NORMAL by default, so II is the pad's south and
 * west, I its east and north (the PC Engine pad's II left, I right, as the ESP32-P4 version).
 *
 * The picture (RaspMetal): pixel_shape, the console's shape: ASPECT
 * RATIO's TV (the default) on HDMI and composite's NATIVE.
 *
 * The sound (RaspMetal): the PSG in stereo (its channels' balance) at 22,050 Hz, the rate its sampled
 * (DDA) channels are made for (each sample written 3 times), stretched by the platform to the frame.
 */
#include <stdio.h>
#include <string.h>
#include "esp_log.h"
#include "pce-go.h"
#include "pce.h"
#include "psg.h"
#include "emu_platform.h"
#include "emu_outer.h"
extern const emu_outer_t pce_outer;     // pce_outer.c

static const char *TAG = "pce";

#define SAMPLES_FRAME 368               // SOUND_HZ / 59.94: a frame's sound, stretched to the field

static const char *const EXTS[] = { ".pce", NULL };
// Our screens' black, dark grey, grey, light grey, white, red, green, blue as GGGRRRBB bytes
static const uint8_t GUI[8] = { 0x00, 0x49, 0x92, 0xDB, 0xFF, 0x1C, 0xE0, 0x03 };

static bool s_init, s_loaded, s_colors;
static uint16_t s_w9[256];              // the 9-bit colour each byte shows
static uint8_t s_pads[5];               // the multitap's joypads, JOY_*
static int16_t s_snd[2 * SAMPLES_FRAME];   // RaspMetal: stereo, left and right
static int s_top, s_h;                  // where the picture's rows are in the framebuffer
static uint32_t s_changes;              // RaspMetal: palette bytes rebuilt since the last stat

uint32_t rg_crc32(uint32_t crc, const uint8_t *buf, size_t len)    // the shim's (rg_system.h)
{
    return emu_crc32(crc, buf, len);
}

/* ---------------------------------------------------------------- colours */

static void colors_init(void)
{
    for (int b = 0; b < 256; b++) {
        s_w9[b] = (uint16_t)(b << 1);
    }
    s_colors = true;
}

static const char *palette_label(int palette)
{
    (void)palette;
    return "PCE";
}

static cvbsfb_yuv_t color(uint8_t v, int palette)
{
    (void)palette;
    if (!s_colors) {
        colors_init();                  // the picture starts before any game
    }
    const uint16_t w = s_w9[v];
    const float g = ((w >> 6) & 7) / 7.0f, r = ((w >> 3) & 7) / 7.0f, b = (w & 7) / 7.0f;
    const float y = 0.299f * r + 0.587f * g + 0.114f * b;
    return (cvbsfb_yuv_t){y, 0.493f * (b - y), 0.877f * (r - y)};
}

// RaspMetal: the same as 0xRRGGBB, for HDMI: each 3-bit level of 7 as 8 bits (0, 36, 73 ... 255)
static uint32_t color_rgb(uint8_t v, int palette)
{
    (void)palette;
    if (!s_colors) {
        colors_init();
    }
    const uint16_t w = s_w9[v];
    const uint32_t g = ((w >> 6) & 7) * 255 / 7, r = ((w >> 3) & 7) * 255 / 7, b = (w & 7) * 255 / 7;
    return r << 16 | g << 8 | b;
}

// The VCE's colours for the bytes that reach pixels: entry 0 (the backdrop, which every background
// palette's index 0 shows) and index 1-15 of the 16 background and 16 sprite palettes
static void update_palette(void)
{
    uint16_t w9[256];
    for (int b = 0; b < 256; b++) {
        w9[b] = (uint16_t)(b << 1);
    }
    for (int n = 0; n < 512; n++) {
        if (n && !(n & 15)) {
            continue;
        }
        const uint16_t w = PCE.VCE.regs[n].W & 0x1FF;
        w9[w >> 1] = w;
    }
    uint8_t bytes[256];
    int k = 0;
    for (int b = 0; b < 256; b++) {
        if (w9[b] != s_w9[b]) {
            s_w9[b] = w9[b];
            bytes[k++] = (uint8_t)b;
        }
    }
    if (k) {
        video_update_colors(bytes, k);
        s_changes += (uint32_t)k;
    }
}

/* ---------------------------------------------------------------- PCE-GO's host */

uint8_t *osd_gfx_framebuffer(int width, int height)
{
    (void)width;
    s_h = height > 0 && height < EMU_SCREEN_H ? height : EMU_SCREEN_H;    // 0 before a game sets it
    s_top = (EMU_SCREEN_H - s_h) / 2;
    return emu_framebuffer() + s_top * XBUF_WIDTH;      // RaspMetal: emu_framebuffer() is pixel 0
}

void osd_input_read(uint8_t joypads[8])
{
    memset(joypads, 0, 8);
    memcpy(joypads, s_pads, sizeof(s_pads));
}

void osd_vsync(void)
{
}

/* ---------------------------------------------------------------- the machine */

static esp_err_t load(const char *name, uint8_t *rom, size_t size)
{
    if (!s_init) {
        if (InitPCE(SOUND_HZ, true) != 0) {     // RaspMetal: stereo
            return ESP_ERR_NO_MEM;
        }
        s_init = true;
    }
    PCE.ROM = NULL;                     // the platform's: LoadCard() would free the last one
    if (LoadCard(rom, size) != 0) {
        return ESP_ERR_INVALID_SIZE;
    }
    s_loaded = true;
    ESP_LOGI(TAG, "%s: %u banks, CRC %08lx%s", name, (unsigned)PCE.ROM_SIZE, (unsigned long)PCE.ROM_CRC,
             PCE.ExRAM ? ", card RAM" : "");
    return ESP_OK;
}

static void unload(void)
{
    // PCE-GO's RAMs given back; load() allocates them again
    PCE.ROM = NULL;                     // the platform's, which it frees
    ShutdownPCE();
    s_init = false;
    s_loaded = false;
}

static bool pal(void)
{
    return false;                       // the PC Engine is a 60 Hz machine (263 lines, 59.83 Hz)
}

static int screen_width(void)
{
    return s_loaded ? (int)PCE.VDC.screen_width : 0;   // 256 in most games, up to 352
}

// RaspMetal: a pixel's shape on a TV, by the dot clock its width needs (PCE-GO keeps no dot
// clock: the ESP32-P4 version's rule): up to 288 pixels 5.37 MHz, 8:7; wider 7.16 MHz, 6:7 (10.74 MHz's 512, 4:7, is
// past PCE-GO's 352)
static void pixel_shape(int width, int *num, int *den)
{
    *num = width <= 288 ? 8 : 6;
    *den = 7;
}

static int mapper(void)
{
    return s_loaded && PCE.ROM_SIZE >= 192 ? 1 : 0;    // 1: the SF2 mapper's bank switching (2.5 MB)
}

static uint8_t pad_bits(uint8_t b)
{
    return (uint8_t)((b & EMU_PAD_A ? JOY_A : 0) | (b & EMU_PAD_B ? JOY_B : 0) |
                     (b & EMU_PAD_SELECT ? JOY_SELECT : 0) | (b & EMU_PAD_START ? JOY_RUN : 0) |
                     (b & EMU_PAD_UP ? JOY_UP : 0) | (b & EMU_PAD_RIGHT ? JOY_RIGHT : 0) |
                     (b & EMU_PAD_DOWN ? JOY_DOWN : 0) | (b & EMU_PAD_LEFT ? JOY_LEFT : 0));
}

// The rows above and below a picture of fewer than 240 lines in the backdrop colour (our screens leave
// theirs there)
static void fill_border(void)
{
    uint8_t *fb = emu_framebuffer();    // RaspMetal: pixel 0
    const uint8_t c = PCE.Palette[0];
    for (int y = 0; y < EMU_SCREEN_H; y++) {
        if (y < s_top || y >= s_top + s_h) {
            memset(fb + y * XBUF_WIDTH, c, XBUF_WIDTH - 16);   // RaspMetal: as wide as the widest game, 352
        }
    }
}

static void frame(const uint8_t pads[EMU_PADS])
{
    for (int i = 0; i < EMU_PADS; i++) {
        s_pads[i] = pad_bits(pads[i]);  // the multitap's five
    }
    osd_input_read(PCE.Joypad.regs);
    pce_run();
    update_palette();                   // RaspMetal: after the frame, before the platform draws it
    if (s_h < EMU_SCREEN_H) {
        fill_border();
    }
    psg_update(s_snd, SAMPLES_FRAME, 0xFF);
}

// RaspMetal: `emu`'s machine figures (the frame's time is the platform's): the picture's width and lines,
// the palette bytes rebuilt since the last, the card's banks, the joypads' last bits
static void stat(char *out, size_t len)
{
    snprintf(out, len, "pce_width %d pce_lines %d pce_colors %lu pce_banks %u pce_crc %08lx pce_pads "
             "0x%02x,0x%02x,0x%02x,0x%02x,0x%02x", s_loaded ? (int)PCE.VDC.screen_width : 0, s_h,
             (unsigned long)s_changes, s_loaded ? (unsigned)PCE.ROM_SIZE : 0,
             s_loaded ? (unsigned long)PCE.ROM_CRC : 0UL, s_pads[0], s_pads[1], s_pads[2], s_pads[3], s_pads[4]);
    s_changes = 0;
}

static const int16_t *samples(int *n)
{
    // RaspMetal: not used (samples_stereo); the left channel, should a platform ask
    static int16_t mono[SAMPLES_FRAME];
    for (int i = 0; i < SAMPLES_FRAME; i++) {
        mono[i] = s_snd[2 * i];
    }
    *n = SAMPLES_FRAME;
    return mono;
}

// RaspMetal: the frame's sound in stereo, left and right interleaved, at SOUND_HZ
static const int16_t *samples_stereo(int *n)
{
    *n = SAMPLES_FRAME;
    return s_snd;
}

static void reset(void)
{
    ResetPCE(false);
}

static uint8_t *battery(size_t *len)
{
    *len = 0;                           // HuCards save by passwords; PCE-GO has no backup RAM
    return NULL;
}

static int state_save(const char *path)
{
    return SaveState(path);
}

static int state_load(const char *path)
{
    return LoadState(path);
}

const emu_machine_t PCE_MACHINE = {
    .id = "pce",
    .title = "PC ENGINE",
    .dir = "PCE",
    .exts = EXTS,
    .ui = &emu_outer_ui,                // RaspMetal: every machine's own screens
    .outer = &pce_outer,
    .pitch = XBUF_WIDTH,
    .overdraw = 16,
    .guard = 4 * XBUF_WIDTH,            // rows 240 and 241, the row past the last drawn (cleared), scratch
    .gui = GUI,
    .palettes = 1,
    .default_palette = 0,
    .palette_label = palette_label,
    .color = color,
    .color_rgb = color_rgb,             // RaspMetal
    .load = load,
    .unload = unload,
    .pal = pal,
    .mapper = mapper,
    .frame = frame,
    .samples = samples,
    .samples_stereo = samples_stereo,   // RaspMetal
    .reset = reset,
    .battery = battery,
    .state_save = state_save,
    .state_load = state_load,
    .stat = stat,
    .screen_width = screen_width,
    .keyboard_free = true,              // the platform's
    .default_width = 3,                 // (composite only, the ESP32 version's)
    .pixel_shape = pixel_shape,         // RaspMetal: ASPECT RATIO's TV
    .buttons_normal = true,             // RaspMetal: II south and west, I east and north
};
