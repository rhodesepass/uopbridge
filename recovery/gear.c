/* SPDX-License-Identifier: GPL-2.0-or-later */
#include <epass_chip.h>
#include "recovery.h"
#include "text.h"

extern const u8 recovery_icon[];

#define SID_CHIP_ID 0x03006200UL
#define ICON_WIDTH 64u
#define ICON_HEIGHT 80u
#define ICON_SCALE 7u
#define ICON_TOP 300u
#define MARGIN 24u
#define LINE_HEIGHT 24u

#define COLOR_BG    0x0000u
#define COLOR_TITLE 0xff2du
#define COLOR_BODY  0xef7du
#define COLOR_GEAR  0xffc0u

static size_t str_len(const char *s)
{
    size_t n = 0;
    while (s[n]) ++n;
    return n;
}

static bool str_eq(const char *a, const char *b)
{
    while (*a && *b && *a == *b) { ++a; ++b; }
    return *a == 0 && *b == 0;
}

static void draw_right(u16 *fb, unsigned y, unsigned scale, u16 color, const char *s)
{
    unsigned w = (unsigned)str_len(s) * CHAR_WIDTH * scale;
    unsigned x = w + MARGIN < RECOVERY_WIDTH ? RECOVERY_WIDTH - MARGIN - w : MARGIN;
    draw_text(fb, x, y, scale, color, s);
}

static unsigned draw_decimal(u16 *fb, unsigned x, unsigned y, unsigned scale, u16 color, unsigned v)
{
    char buf[12];
    char *p = buf + sizeof(buf) - 1;
    *p = 0;
    do {
        *--p = (char)('0' + (v % 10u));
        v /= 10u;
    } while (v);
    return draw_text(fb, x, y, scale, color, p);
}

static void parse_bootinfo_value(const char *info, size_t size, const char *key,
                                 char *out, size_t out_cap, const char *fallback)
{
    size_t klen = str_len(key);
    size_t pos = 0;
    while (pos < size && info[pos]) {
        size_t line = pos;
        while (pos < size && info[pos] && info[pos] != '\n' && info[pos] != '\r')
            ++pos;
        size_t len = pos - line;
        while (pos < size && (info[pos] == '\n' || info[pos] == '\r'))
            ++pos;
        if (len > klen && info[line + klen] == '=') {
            bool match = true;
            for (size_t i = 0; i < klen; ++i)
                if (info[line + i] != key[i]) { match = false; break; }
            if (match) {
                size_t vlen = len - klen - 1;
                if (vlen >= out_cap) vlen = out_cap - 1;
                if (vlen) {
                    memcpy(out, info + line + klen + 1, vlen);
                    out[vlen] = 0;
                    return;
                }
            }
        }
    }
    size_t flen = str_len(fallback);
    if (flen >= out_cap) flen = out_cap - 1;
    memcpy(out, fallback, flen);
    out[flen] = 0;
}

static void draw_icon(u16 *fb)
{
    u32 left = (RECOVERY_WIDTH - ICON_WIDTH * ICON_SCALE) / 2;
    u32 top = ICON_TOP;
    for (u32 y = 0; y < ICON_HEIGHT * ICON_SCALE; ++y) {
        const u8 *mask = recovery_icon + (y / ICON_SCALE) * (ICON_WIDTH / 8);
        u16 *row = fb + (top + y) * RECOVERY_WIDTH + left;
        for (u32 x = 0; x < ICON_WIDTH * ICON_SCALE; ++x) {
            u32 pixel = x / ICON_SCALE;
            if (mask[pixel / 8] & (0x80u >> (pixel % 8)))
                row[x] = COLOR_GEAR;
        }
    }
}

static void draw_reason(u16 *fb, unsigned y, const char *reason, const char *attempts)
{
    unsigned x = draw_text(fb, MARGIN, y, 2, COLOR_TITLE, "Reason: ");
    if (str_eq(reason, "power_key")) {
        draw_text(fb, x, y, 2, COLOR_BODY, "Manual 5s power-key hold [power_key]");
    } else if (str_eq(reason, "ota_pending")) {
        draw_text(fb, x, y, 2, COLOR_BODY, "Interrupted OTA update [ota_pending]");
    } else if (str_eq(reason, "boot_failed")) {
        x = draw_text(fb, x, y, 2, COLOR_BODY, "Failed APP READY (");
        x = draw_text(fb, x, y, 2, COLOR_BODY, attempts);
        draw_text(fb, x, y, 2, COLOR_BODY, "x) [boot_failed]");
    } else if (str_eq(reason, "command")) {
        draw_text(fb, x, y, 2, COLOR_BODY, "Host/client rescue request [command]");
    } else {
        x = draw_text(fb, x, y, 2, COLOR_BODY, "Recovery requested [");
        x = draw_text(fb, x, y, 2, COLOR_BODY, reason);
        draw_text(fb, x, y, 2, COLOR_BODY, "]");
    }
}

void recovery_render_screen(u16 *fb, ulong dram_bytes, const u32 sid[4],
                            const char *bootinfo, size_t bootinfo_size)
{
#ifdef UOPBRIDGE_FEL_SCREEN
    /* Keep the BMC renderer and its strings out of the SRAM bridge. */
    bootinfo = NULL;
    bootinfo_size = 0;
#endif
    char model[49] = "ArkEPassNext";
    memset(fb, 0, RECOVERY_WIDTH * RECOVERY_HEIGHT * sizeof(*fb));
    if (bootinfo)
        parse_bootinfo_value(bootinfo, bootinfo_size, "model", model, sizeof(model), "ArkEPassNext");

    /* Top header matching srgnboot's BIOS typography */
    unsigned x = draw_text(fb, MARGIN, 39, 5, COLOR_TITLE, "ePASS");
    draw_text(fb, x - 3 * CHAR_WIDTH, 24, 2, COLOR_TITLE, "next");
    draw_text(fb, x + CHAR_WIDTH * 2, 59, str_len(model) > 30 ? 1 : 2, COLOR_TITLE, model);

    draw_right(fb, 24, 3, COLOR_BODY, "RHODES");
    draw_right(fb, 49, 2, COLOR_BODY, "megatrends");
    draw_right(fb, 78, 2, COLOR_BODY, "uopbridge rescue");
    draw_right(fb, 100, 2, COLOR_BODY, "R.I.Eng.Dept 1097");

    char serial[33];
    for (unsigned word = 0; word < 4; ++word)
        for (unsigned nibble = 0; nibble < 8; ++nibble)
            serial[word * 8 + nibble] = "0123456789ABCDEF"[(sid[word] >> (28 - 4 * nibble)) & 15u];
    serial[32] = 0;
    unsigned chip_id = sid[0] & 0xffffu;
    char id_text[] = " (0x0000)";
    memcpy(id_text + 4, serial + 4, 4);

    x = draw_text(fb, MARGIN, 100, 2, COLOR_BODY, "chip: ");
    x = draw_text(fb, x, 100, 2, COLOR_BODY, epass_chip_name(chip_id));
    x = draw_text(fb, x, 100, 2, COLOR_BODY, id_text);
    x = draw_text(fb, x, 100, 2, COLOR_BODY, "  ddr: DDR2 ");
    x = draw_decimal(fb, x, 100, 2, COLOR_BODY, (unsigned)(dram_bytes >> 20));
    draw_text(fb, x, 100, 2, COLOR_BODY, " MiB");

    x = draw_text(fb, MARGIN, 126, 2, COLOR_BODY, "SoC efuse: ");
    draw_text(fb, x, 126, 2, COLOR_BODY, serial);

    if (bootinfo) {
        char bmc_ver[32], bmc_mac[24], ble_id[20], ble_name[24], ble_alias[4];
        parse_bootinfo_value(bootinfo, bootinfo_size, "bmc_version", bmc_ver, sizeof(bmc_ver), "unknown");
        parse_bootinfo_value(bootinfo, bootinfo_size, "bmc_ble_mac", bmc_mac, sizeof(bmc_mac), "-");
        parse_bootinfo_value(bootinfo, bootinfo_size, "ble_id", ble_id, sizeof(ble_id), "-");
        parse_bootinfo_value(bootinfo, bootinfo_size, "ble_default_name", ble_name, sizeof(ble_name), "EPASS-BMC");
        parse_bootinfo_value(bootinfo, bootinfo_size, "ble_has_alias", ble_alias, sizeof(ble_alias), "0");

        x = draw_text(fb, MARGIN, 158, 2, COLOR_BODY, "bmc: ");
        x = draw_text(fb, x, 158, 2, COLOR_BODY, bmc_ver);
        x = draw_text(fb, x, 158, 2, COLOR_BODY, "  mac: ");
        draw_text(fb, x, 158, 2, COLOR_BODY, bmc_mac);

        x = draw_text(fb, MARGIN, 184, 2, COLOR_BODY, "ble: ");
        x = draw_text(fb, x, 184, 2, COLOR_BODY, ble_name);
        x = draw_text(fb, x, 184, 2, COLOR_BODY, "  id=");
        x = draw_text(fb, x, 184, 2, COLOR_BODY, ble_id);
        if (str_eq(ble_alias, "1"))
            draw_text(fb, x, 184, 2, COLOR_TITLE, " (alias)");
    }

    draw_text(fb, MARGIN, 210, 2, COLOR_BODY, "usb: 1a86:8010  serial=D1S-C3-0001");

    /* Center gear icon */
    draw_icon(fb);

    /* Bottom recovery reason & operator guidance */
    draw_text(fb, MARGIN, 910, 3, COLOR_TITLE, "RECOVERY MODE ACTIVE");
    if (bootinfo) {
        char reason[24], attempts[8];
        parse_bootinfo_value(bootinfo, bootinfo_size, "rescue_reason", reason, sizeof(reason), "manual");
        parse_bootinfo_value(bootinfo, bootinfo_size, "boot_attempts", attempts, sizeof(attempts), "0");
        draw_reason(fb, 956, reason, attempts);
        draw_text(fb, MARGIN, 1004, 2, COLOR_TITLE, "Connect to a computer or phone to recover:");
        draw_text(fb, MARGIN, 1062, 2, COLOR_BODY, "  BLE : Use Mobile App or run 'epntool pair'");
        draw_text(fb, MARGIN, 1134, 2, COLOR_BODY, "  Short-press : Confirm BLE rescue pairing");
    } else {
        x = draw_text(fb, MARGIN, 956, 2, COLOR_TITLE, "Reason: ");
        draw_text(fb, x, 956, 2, COLOR_BODY, "USB FEL injection");
        draw_text(fb, MARGIN, 1004, 2, COLOR_TITLE, "Keep the USB cable connected.");
    }
    draw_text(fb, MARGIN, 1034, 2, COLOR_BODY, "  USB : Plug into PC and run 'epntool flash'");
    draw_text(fb, MARGIN, 1106, 2, COLOR_TITLE, "Power key:");
    draw_text(fb, MARGIN, 1162, 2, COLOR_BODY, "  Hold 2s     : Power off device");
}

#ifndef RECOVERY_GEAR_TEST
bool recovery_display(ulong dram_bytes, const char *bootinfo)
{
    u32 sid[4];
    for (unsigned i = 0; i < 4; ++i)
        sid[i] = readl(SID_CHIP_ID + i * sizeof(sid[0]));
    recovery_render_screen((void *)RECOVERY_FRAMEBUFFER_ADDR, dram_bytes, sid,
                           bootinfo, bootinfo ? RECOVERY_BOOTINFO_SIZE : 0);
    mmio_fence();
    return epass_panel_start(RECOVERY_FRAMEBUFFER_ADDR);
}
#endif
