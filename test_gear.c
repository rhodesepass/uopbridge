/* SPDX-License-Identifier: GPL-2.0-or-later */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "recovery/recovery.h"
#include <recovery/panel.h>

const u8 recovery_icon[640] = {
    [0 ... 639] = 0xff,
};

static size_t count_color(const u16 *fb, unsigned y0, unsigned y1, u16 color)
{
    size_t n = 0;
    for (unsigned y = y0; y < y1; ++y)
        for (unsigned x = 0; x < RECOVERY_WIDTH; ++x)
            if (fb[y * RECOVERY_WIDTH + x] == color)
                ++n;
    return n;
}

int main(void)
{
    u16 *fb = calloc((size_t)RECOVERY_WIDTH * RECOVERY_HEIGHT, sizeof(*fb));
    assert(fb != NULL);
    const u32 sid[4] = {0x12345e00u, 0x89abcdefu, 0x01234567u, 0xfedcba98u};
    const char *reasons[] = {"power_key", "ota_pending", "boot_failed", "command", "custom_tag"};

    for (unsigned i = 0; i < sizeof(reasons) / sizeof(reasons[0]); ++i) {
        char info[RECOVERY_BOOTINFO_SIZE];
        memset(info, 0, sizeof(info));
        snprintf(info, sizeof(info),
                 "platform=srgncity\nmodel=ArkEPassNext R0.6\n"
                 "bmc_version=v1.2.3\n"
                 "bmc_ble_mac=00:11:22:33:44:55\n"
                 "ble_id=001122334455\n"
                 "ble_default_name=EPASS-4455\n"
                 "ble_has_alias=1\n"
                 "rescue_reason=%s\n"
                 "boot_attempts=3\n",
                 reasons[i]);
        recovery_render_screen(fb, 64UL * 1024 * 1024, sid, info, sizeof(info));
        assert(count_color(fb, 0, 260, 0xff2du) > 100);
        assert(count_color(fb, 0, 260, 0xef7du) > 1000);
        assert(count_color(fb, 290, 880, 0xffc0u) > 10000);
        assert(count_color(fb, 900, 1200, 0xff2du) > 500);
        assert(count_color(fb, 900, 1200, 0xef7du) > 1000);
    }

    /* Non-NUL-terminated garbage buffer must not crash or read out of bounds. */
    char full[RECOVERY_BOOTINFO_SIZE];
    memset(full, 'A', sizeof(full));
    recovery_render_screen(fb, 64UL * 1024 * 1024, sid, full, sizeof(full));
    assert(count_color(fb, 900, 1200, 0xff2du) > 500);

    recovery_render_screen(fb, 64UL * 1024 * 1024, sid, NULL, 0);
    assert(count_color(fb, 158, 198, 0xef7du) == 0);
    assert(count_color(fb, 290, 880, 0xffc0u) > 10000);
    assert(count_color(fb, 956, 970, 0xef7du) > 0);
    assert(count_color(fb, 1134, 1148, 0xef7du) == 0);
    assert(count_color(fb, 1162, 1176, 0xef7du) > 0);

    free(fb);
    puts("test_gear: PASS");
    return 0;
}
