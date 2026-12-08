CROSS_COMPILE ?= $(abspath ../buildroot-next/output/host/bin/riscv64-linux-)
CC = $(CROSS_COMPILE)gcc
OBJCOPY = $(CROSS_COMPILE)objcopy
SIZE = $(CROSS_COMPILE)size
PYTHON ?= python3
BOOT_COMMON ?= $(abspath ../srgnboot/boot-common)
CPPFLAGS += -I$(BOOT_COMMON)
CH32_SRCS = $(BOOT_COMMON)/swio.c $(BOOT_COMMON)/ch32_flash.c
CH32_HEADERS = $(BOOT_COMMON)/ch32_platform.h $(BOOT_COMMON)/swio.h $(BOOT_COMMON)/ch32_flash.h
SRAM = $(BOOT_COMMON)/recovery
CFLAGS = -march=rv64imac_zicsr_zifencei -mabi=lp64 -mcmodel=medany -Os \
         -g -ffreestanding -fno-builtin -fno-stack-protector -fno-pic \
         -fno-unwind-tables -fno-asynchronous-unwind-tables \
         -ffunction-sections -fdata-sections -Wall -Wextra -Werror
LDFLAGS = -nostdlib -static -no-pie -Wl,-T,link.ld,--gc-sections,--build-id=none,-Map,bridge-n0.5.map

all: bridge-n0.5.bin
OBJECTS = start.o main.o usb.o debug.o swio.o ch32_flash.o
bridge-n0.5.elf: $(OBJECTS) link.ld
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $(OBJECTS)
	$(SIZE) $@
bridge-n0.5.bin: bridge-n0.5.elf
	$(OBJCOPY) -O binary $< $@

RECOVERY_OUT ?= build-recovery
RECOVERY_DIR := $(abspath $(RECOVERY_OUT))
RECOVERY_SRCS = recovery/start.S $(SRAM)/runtime.c recovery/main.c $(SRAM)/dram.c $(SRAM)/display.c recovery/gear.c recovery/assets.S
RECOVERY_BRIDGE_SRCS = start.S main.c usb.c debug.c $(CH32_SRCS)
RECOVERY_LDFLAGS = -nostdlib -static -no-pie -Wl,--gc-sections,--build-id=none

recovery: $(RECOVERY_DIR)/d1s-recovery-spl.bin
$(RECOVERY_DIR):
	mkdir -p $@
$(RECOVERY_DIR)/epass-recovery-icon.bin: recovery/make_image.py | $(RECOVERY_DIR)
	$(PYTHON) $< $@
$(RECOVERY_DIR)/epass-recovery-bridge.elf: $(RECOVERY_BRIDGE_SRCS) platform.h usb.h debug.h $(CH32_HEADERS) link.ld Makefile | $(RECOVERY_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) -DEPASS_RESCUE_DISPLAY $(RECOVERY_LDFLAGS) \
		-Wl,-T,link.ld,--defsym=bridge_address=0x41000000 -o $@ $(RECOVERY_BRIDGE_SRCS)
$(RECOVERY_DIR)/epass-recovery-bridge.bin: $(RECOVERY_DIR)/epass-recovery-bridge.elf
	$(OBJCOPY) -O binary $< $@
$(RECOVERY_DIR)/d1s-recovery.elf: $(RECOVERY_SRCS) recovery/recovery.h $(SRAM)/platform.h $(SRAM)/dram.h $(SRAM)/panel.h $(SRAM)/link.ld Makefile \
		$(RECOVERY_DIR)/epass-recovery-icon.bin $(RECOVERY_DIR)/epass-recovery-bridge.bin
	$(CC) $(CPPFLAGS) $(filter-out -Wall -Wextra -Werror,$(CFLAGS)) $(RECOVERY_LDFLAGS) -Wa,-I,$(RECOVERY_DIR) \
		-Wl,-T,$(SRAM)/link.ld,-Map,$(RECOVERY_DIR)/d1s-recovery.map -o $@ $(RECOVERY_SRCS)
$(RECOVERY_DIR)/d1s-recovery.raw: $(RECOVERY_DIR)/d1s-recovery.elf
	$(OBJCOPY) -O binary $< $@
$(RECOVERY_DIR)/d1s-recovery-spl.bin: $(RECOVERY_DIR)/d1s-recovery.raw $(SRAM)/egon.py
	$(PYTHON) $(SRAM)/egon.py $< $@

swio.o ch32_flash.o: %.o: $(BOOT_COMMON)/%.c $(CH32_HEADERS)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@
%.o: %.c platform.h usb.h debug.h $(CH32_HEADERS)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@
start.o: start.S
	$(CC) $(CFLAGS) -c $< -o $@
clean:
	$(RM) $(OBJECTS) bridge-n0.5.elf bridge-n0.5.bin bridge-n0.5.map test-platform test-usb test-debug test-swio
	$(RM) $(addprefix $(RECOVERY_DIR)/,epass-recovery-icon.bin epass-recovery-bridge.elf epass-recovery-bridge.bin \
		d1s-recovery.elf d1s-recovery.map d1s-recovery.raw d1s-recovery-spl.bin)
test: test-platform test-usb test-debug test-swio
test-debug: test_debug.c debug.c debug.h usb.h $(CH32_HEADERS)
	$(HOSTCC) $(CPPFLAGS) -std=c11 -O2 -Wall -Wextra -Werror test_debug.c debug.c -o test-debug
	./test-debug
test-swio: test_swio.c $(BOOT_COMMON)/swio.c $(CH32_HEADERS)
	$(HOSTCC) $(CPPFLAGS) -std=c11 -O2 -Wall -Wextra -Werror test_swio.c -o test-swio
	./test-swio
test-usb: test_usb.c usb.c usb.h platform.h debug.h $(CH32_HEADERS)
	$(HOSTCC) $(CPPFLAGS) -std=c11 -O2 -Wall -Wextra -Werror test_usb.c -o test-usb
	./test-usb
test-platform: test_platform.c main.c platform.h usb.h debug.h $(CH32_HEADERS)
	$(HOSTCC) $(CPPFLAGS) -std=c11 -O2 -Wall -Wextra -Werror test_platform.c -o test-platform
	./test-platform
HOSTCC ?= cc
.PHONY: all clean recovery test test-platform test-usb test-debug test-swio
