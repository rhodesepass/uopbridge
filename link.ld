OUTPUT_ARCH(riscv)
ENTRY(_start)
MEMORY { SRAM (rwx) : ORIGIN = DEFINED(bridge_address) ? bridge_address : 0x20000, LENGTH = 32K }
PHDRS { code PT_LOAD FLAGS(5); data PT_LOAD FLAGS(6); }
SECTIONS {
    .text : {
        KEEP(*(.text.entry))
        *(EXCLUDE_FILE (*dram.o *display.o *gear.o) .text)
        *(EXCLUDE_FILE (*dram.o *display.o *gear.o) .text.*)
        . = ALIGN(8);
        bridge_rx_buffer = .;
        *dram.o(.text .text.*)
        *display.o(.text .text.*)
        *gear.o(.text .text.*)
        __init_end = .;
    } > SRAM :code
    .rodata : { *(.rodata .rodata.*) *(.srodata .srodata.*) } > SRAM :code
    .data : { *(.data .data.*) *(.sdata .sdata.*) } > SRAM :data
    __global_pointer$ = ADDR(.data) + 0x800;
    .bss (NOLOAD) : {
        . = ALIGN(8); __bss_start = .;
        *(.bss .bss.*) *(.sbss .sbss.*) *(COMMON)
        . = ALIGN(8); __bss_end = .;
    } > SRAM :data
    __stack_top = ORIGIN(SRAM) + LENGTH(SRAM);
    ASSERT(__init_end - bridge_rx_buffer >= 8192, "UART ring exceeds retired init code")
    ASSERT(_start_rescue == _start + 4, "Recovery bridge entry must be at image offset 4")
    ASSERT(_start_dfu == _start + 8, "DFU bridge entry must be at image offset 8")
    ASSERT(_start_web == _start + 20, "WebUSB FEL entry must be at image offset 20")
    ASSERT(_start_bootinfo == _start + 28, "BootInfo rescue entry must be at image offset 28")
    ASSERT(__bss_end <= __stack_top - 4096, "SRAM overflow: need 4 KiB stack")
    /DISCARD/ : { *(.eh_frame*) *(.comment) }
}
