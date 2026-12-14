/* SPDX-License-Identifier: GPL-2.0-or-later */
#pragma once

#include <recovery/platform.h>

#define RECOVERY_BRIDGE_ADDR 0x41000000UL
#define RECOVERY_BRIDGE_ENTRY (RECOVERY_BRIDGE_ADDR + 4)
#define RECOVERY_FRAMEBUFFER_ADDR 0x42000000UL
#define RECOVERY_BOOTINFO_SIZE 768u

bool recovery_display(ulong dram_bytes, const char *bootinfo);
void recovery_render_screen(u16 *fb, ulong dram_bytes, const u32 sid[4],
                            const char *bootinfo, size_t bootinfo_size);
void recovery_main(void);
void recovery_failed(void) __attribute__((noreturn));
