/* SPDX-License-Identifier: GPL-2.0-or-later */
#include "recovery.h"
#include <recovery/panel.h>

extern const u8 recovery_icon[];
#define ICON_WIDTH 64
#define ICON_HEIGHT 80
#define ICON_SCALE 9

static void draw_icon(void)
{
    u16 *fb = (void *)RECOVERY_FRAMEBUFFER_ADDR;
    u32 left = (RECOVERY_WIDTH - ICON_WIDTH * ICON_SCALE) / 2;
    u32 top = (RECOVERY_HEIGHT - ICON_HEIGHT * ICON_SCALE) / 2;

    memset(fb, 0, RECOVERY_WIDTH * RECOVERY_HEIGHT * sizeof(*fb));
    for (u32 y = 0; y < ICON_HEIGHT * ICON_SCALE; ++y) {
        const u8 *mask = recovery_icon + (y / ICON_SCALE) * (ICON_WIDTH / 8);
        u16 *row = fb + (top + y) * RECOVERY_WIDTH + left;

        for (u32 x = 0; x < ICON_WIDTH * ICON_SCALE; ++x) {
            u32 pixel = x / ICON_SCALE;
            if (mask[pixel / 8] & (0x80 >> (pixel % 8)))
                row[x] = 0xffc0;
        }
    }
    mmio_fence();
}

bool recovery_display(void)
{
    draw_icon();
    return epass_panel_start(RECOVERY_FRAMEBUFFER_ADDR);
}
