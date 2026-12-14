/* SPDX-License-Identifier: GPL-2.0-or-later */
.section .text.entry, "ax"
.global _start
_start:
    .option push
    .option norvc
    j recovery_entry
    .option pop

    /* BootROM enters at eGON + 0x60; keep BI01 at eGON + 0x78 like srgnboot. */
    .org 0x18
    .ascii "BI01"
    .word 768
    .global srgn_bootinfo
srgn_bootinfo:
    .zero 768

recovery_entry:
    csrci mstatus, 8
    csrw mie, zero
    csrw 0x7c1, zero
    fence.i
    .option push
    .option norelax
    la gp, __global_pointer$
    .option pop
    la sp, __stack_top
    la t0, recovery_trap
    csrw mtvec, t0
    la t0, __bss_start
    la t1, __bss_end
1:
    bgeu t0, t1, 2f
    sd zero, 0(t0)
    addi t0, t0, 8
    j 1b
2:
    call recovery_main

.balign 4
recovery_trap:
    csrw 0x7c1, zero
    fence.i
    li t0, 0x20
    jr t0
