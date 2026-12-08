/* SPDX-License-Identifier: GPL-2.0-or-later */
#pragma once

#include <recovery/platform.h>

#define RECOVERY_BRIDGE_ADDR 0x41000000UL
#define RECOVERY_FRAMEBUFFER_ADDR 0x42000000UL

bool recovery_display(void);
void recovery_main(void);
void recovery_failed(void) __attribute__((noreturn));
