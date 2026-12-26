/* SPDX-License-Identifier: GPL-2.0-or-later */
#include "recovery/recovery.h"
#include <recovery/dram.h>
#include <recovery/panel.h>

void maintenance_display(bool bootinfo)
{
    /* srgnboot expanded this entry into DDR. Retraining RAM here would
     * destroy the running bridge before it could signal readiness. */
    if (bootinfo) {
        /* The rescue code now runs in DDR. Keep fetches cached while DE2
         * still needs to see the frame through uncached stores. */
        __asm__ volatile("csrsi 0x7c1, 1; fence.i" ::: "memory");
        if (!recovery_display(64UL << 20, (const char *)0x20080UL)) {
            mmio_fence();
            __asm__ volatile("csrw 0x7c1, zero; fence.i; jr %0" :: "r"(0x20UL) : "memory");
            __builtin_unreachable();
        }
        return;
    }
    const size_t framebuffer_bytes = RECOVERY_WIDTH * RECOVERY_HEIGHT * sizeof(u16);
    const size_t required_dram = RECOVERY_FRAMEBUFFER_ADDR - D1S_DRAM_BASE + framebuffer_bytes;
    ulong dram_bytes = epass_enable_periph_pll() ? recovery_dram_init() : 0;
    if (dram_bytes >= required_dram)
        (void)recovery_display(dram_bytes, NULL);
}
