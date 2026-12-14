/* SPDX-License-Identifier: GPL-2.0-or-later */
#include "recovery.h"

extern const u8 recovery_bridge[], recovery_bridge_end[];
extern const char srgn_bootinfo[RECOVERY_BOOTINFO_SIZE];

void recovery_failed(void)
{
    mmio_fence();
    __asm__ volatile("fence.i; jr %0" :: "r"(0x20UL) : "memory");
    __builtin_unreachable();
}

void recovery_main(void)
{
    ulong dram_bytes = epass_enable_periph_pll() ? recovery_dram_init() : 0;
    if (dram_bytes < 36UL * 1024 * 1024 || !recovery_display(dram_bytes, srgn_bootinfo))
        recovery_failed();

    size_t size = recovery_bridge_end - recovery_bridge;
    memcpy((void *)RECOVERY_BRIDGE_ADDR, recovery_bridge, size);
    mmio_fence();
    __asm__ volatile("fence.i" ::: "memory");
    ((void (*)(void))RECOVERY_BRIDGE_ENTRY)();
    recovery_failed();
}
