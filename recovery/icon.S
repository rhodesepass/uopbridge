/* SPDX-License-Identifier: GPL-2.0-or-later */
.section .rodata.recovery_icon, "a"
.balign 8
.global recovery_icon
recovery_icon:
    .incbin "epass-recovery-icon.bin"
