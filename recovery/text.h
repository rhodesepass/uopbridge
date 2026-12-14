/* SPDX-License-Identifier: GPL-2.0-or-later */
#pragma once

#include <epass_font5x7.h>
#include <recovery/platform.h>
#include <recovery/panel.h>

#define CHAR_WIDTH 6u

static inline unsigned draw_text(u16 *fb, unsigned x, unsigned y, unsigned scale,
                                 u16 color, const char *s)
{
    for (; *s; ++s) {
        if (*s >= '!' && *s <= '~') {
            const uint8_t *cols = epass_font5x7[*s - '!'];
            for (unsigned col = 0; col < 5; ++col) {
                uint8_t bits = cols[col];
                for (unsigned row = 0; row < 7; ++row) {
                    if (!(bits & (1u << row))) continue;
                    unsigned py0 = y + row * scale;
                    unsigned px0 = x + col * scale;
                    for (unsigned dy = 0; dy < scale && py0 + dy < RECOVERY_HEIGHT; ++dy) {
                        u16 *dst = fb + (py0 + dy) * RECOVERY_WIDTH;
                        for (unsigned dx = 0; dx < scale && px0 + dx < RECOVERY_WIDTH; ++dx)
                            dst[px0 + dx] = color;
                    }
                }
            }
        }
        x += CHAR_WIDTH * scale;
        if (x >= RECOVERY_WIDTH) break;
    }
    return x;
}
