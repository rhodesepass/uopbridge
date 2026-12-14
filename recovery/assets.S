/* SPDX-License-Identifier: GPL-2.0-or-later */
.section .rodata.recovery, "a"
.balign 8
.global recovery_bridge, recovery_bridge_end
recovery_bridge:
    .incbin BRIDGE_BIN
recovery_bridge_end:
