.section .text.entry,"ax"
.globl _start
.globl _start_rescue
.globl _start_dfu
.globl _start_web
.globl _start_bootinfo
    .option push
    .option norvc
_start:
    j fel_entry
_start_rescue:
    j rescue_entry
_start_dfu:
    j dfu_entry
    .ascii "EPBRG001"
_start_web:
    j web_entry
    .ascii "WEB1"
_start_bootinfo:
    j bootinfo_entry
    .ascii "RSC1"
bootinfo_entry:
    li a0, 3
    j bridge_entry
web_entry:
    li a0, 0x20
    j bridge_entry
rescue_entry:
    li a0, 1
    j bridge_entry
fel_entry:
    li a0, 0
    .option pop
bridge_entry:
    csrci mstatus, 8
    csrw mie, zero
    csrw 0x7c1, zero
    la t0, trap
    csrw mtvec, t0
    j common_entry
dfu_entry:
    /* srgnboot keeps the panel active and selects WebUSB through mailbox bit 5. */
    lui a0, 0x40100
    lbu a0, 9(a0)
    andi a0, a0, 0x20
    ori a0, a0, 1
    j bridge_entry
common_entry:
    fence.i
    .option push
    .option norelax
    la gp, __global_pointer$
    .option pop
    la sp, __stack_top
    la t0, __bss_start
    la t1, __bss_end
1:
    bgeu t0, t1, 2f
    sd zero, 0(t0)
    addi t0, t0, 8
    j 1b
2:
    call bridge_main
.balign 4
trap:
    j trap
