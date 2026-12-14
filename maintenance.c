/* SPDX-License-Identifier: GPL-2.0-or-later */
#include "recovery/recovery.h"
#include <recovery/dram.h>
#include <recovery/panel.h>

void maintenance_display(void)
{
    const size_t framebuffer_bytes = RECOVERY_WIDTH * RECOVERY_HEIGHT * sizeof(u16);
    const size_t required_dram = RECOVERY_FRAMEBUFFER_ADDR - D1S_DRAM_BASE + framebuffer_bytes;
    ulong dram_bytes = epass_enable_periph_pll() ? recovery_dram_init() : 0;
    if (dram_bytes >= required_dram)
        (void)recovery_display(dram_bytes, NULL);
}
