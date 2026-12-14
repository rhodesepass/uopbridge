CROSS_COMPILE ?= $(abspath ../buildroot-next/output/host/bin/riscv64-linux-)
CC = $(CROSS_COMPILE)gcc
OBJCOPY = $(CROSS_COMPILE)objcopy
SIZE = $(CROSS_COMPILE)size
PYTHON ?= python3
BOOT_COMMON ?= $(abspath ../srgnboot/boot-common)
CPPFLAGS += -I$(BOOT_COMMON)
CH32_HEADERS = $(BOOT_COMMON)/ch32_platform.h $(BOOT_COMMON)/swio.h $(BOOT_COMMON)/ch32_flash.h
SRAM = $(BOOT_COMMON)/recovery
CFLAGS = -march=rv64imac_zicsr_zifencei -mabi=lp64 -mcmodel=medany -Os \
         -g -ffreestanding -fno-builtin -fno-stack-protector -fno-pic \
         -fno-unwind-tables -fno-asynchronous-unwind-tables \
         -ffunction-sections -fdata-sections -Wall -Wextra -Werror
LDFLAGS = -nostdlib -static -no-pie -Wl,-T,link.ld,--gc-sections,--build-id=none
# The same image runs from FEL SRAM or from rescue DDR.
BRIDGE_CFLAGS = $(CFLAGS) -mno-relax
BRIDGE_OUT ?= .
BRIDGE_DIR := $(abspath $(BRIDGE_OUT))
BRIDGE_PREFIX := $(if $(filter .,$(BRIDGE_OUT)),,$(BRIDGE_DIR)/)
BRIDGE_IMAGE := $(BRIDGE_PREFIX)bridge-srgncity

all: $(BRIDGE_IMAGE).bin
OBJECTS = $(addprefix $(BRIDGE_PREFIX),start.o main.o usb.o debug.o swio.o ch32_flash.o \
	maintenance.o display.o dram.o runtime.o gear.o icon.o)
$(BRIDGE_IMAGE).elf: $(OBJECTS) link.ld Makefile
	$(CC) $(BRIDGE_CFLAGS) $(LDFLAGS) -Wl,-Map,$(BRIDGE_IMAGE).map -o $@ $(OBJECTS)
	$(SIZE) $@
$(BRIDGE_IMAGE).bin: $(BRIDGE_IMAGE).elf
	$(OBJCOPY) -O binary $< $@

RECOVERY_OUT ?= build-recovery
RECOVERY_DIR := $(abspath $(RECOVERY_OUT))
RECOVERY_SRCS = recovery/start.S $(SRAM)/runtime.c recovery/main.c $(SRAM)/dram.c $(SRAM)/display.c recovery/gear.c recovery/icon.S recovery/assets.S
GEAR_HEADERS = recovery/recovery.h recovery/text.h $(SRAM)/platform.h $(SRAM)/panel.h $(BOOT_COMMON)/epass_chip.h $(BOOT_COMMON)/epass_font5x7.h
RECOVERY_LDFLAGS = -nostdlib -static -no-pie -Wl,--gc-sections,--build-id=none

recovery: $(RECOVERY_DIR)/d1s-recovery-spl.bin
$(sort $(BRIDGE_DIR) $(RECOVERY_DIR)):
	mkdir -p $@
$(RECOVERY_DIR)/epass-recovery-icon.bin: recovery/make_image.py | $(RECOVERY_DIR)
	$(PYTHON) $< $@
$(RECOVERY_DIR)/d1s-recovery.elf: $(RECOVERY_SRCS) $(GEAR_HEADERS) $(SRAM)/dram.h $(SRAM)/link.ld Makefile \
		$(RECOVERY_DIR)/epass-recovery-icon.bin $(BRIDGE_IMAGE).bin
	$(CC) $(CPPFLAGS) $(filter-out -Wall -Wextra -Werror,$(CFLAGS)) $(RECOVERY_LDFLAGS) -Wa,-I,$(RECOVERY_DIR) \
		-DBRIDGE_BIN='"$(abspath $(BRIDGE_IMAGE).bin)"' \
		-Wl,-T,$(SRAM)/link.ld,-Map,$(RECOVERY_DIR)/d1s-recovery.map -o $@ $(RECOVERY_SRCS)
$(RECOVERY_DIR)/d1s-recovery.raw: $(RECOVERY_DIR)/d1s-recovery.elf
	$(OBJCOPY) -O binary $< $@
$(RECOVERY_DIR)/d1s-recovery-spl.bin: $(RECOVERY_DIR)/d1s-recovery.raw $(SRAM)/egon.py
	$(PYTHON) $(SRAM)/egon.py $< $@

$(BRIDGE_PREFIX)swio.o: CPPFLAGS += -DCH32_SWIO_USB_BRIDGE
$(BRIDGE_PREFIX)swio.o $(BRIDGE_PREFIX)ch32_flash.o: $(BRIDGE_PREFIX)%.o: $(BOOT_COMMON)/%.c $(CH32_HEADERS) Makefile | $(BRIDGE_DIR)
	$(CC) $(CPPFLAGS) $(BRIDGE_CFLAGS) -c $< -o $@
$(BRIDGE_PREFIX)display.o $(BRIDGE_PREFIX)dram.o $(BRIDGE_PREFIX)runtime.o: $(BRIDGE_PREFIX)%.o: $(SRAM)/%.c $(SRAM)/platform.h $(SRAM)/dram.h $(SRAM)/panel.h Makefile | $(BRIDGE_DIR)
	$(CC) $(CPPFLAGS) $(filter-out -Wall -Wextra -Werror,$(BRIDGE_CFLAGS)) -DUOPBRIDGE_DDR_TIMEOUT -c $< -o $@
$(BRIDGE_PREFIX)maintenance.o: recovery/recovery.h $(SRAM)/platform.h $(SRAM)/dram.h $(SRAM)/panel.h
$(BRIDGE_PREFIX)gear.o: recovery/gear.c $(GEAR_HEADERS) Makefile | $(BRIDGE_DIR)
	$(CC) $(CPPFLAGS) $(BRIDGE_CFLAGS) -DUOPBRIDGE_FEL_SCREEN -c $< -o $@
$(BRIDGE_PREFIX)icon.o: recovery/icon.S $(RECOVERY_DIR)/epass-recovery-icon.bin Makefile | $(BRIDGE_DIR)
	$(CC) $(BRIDGE_CFLAGS) -Wa,-I,$(RECOVERY_DIR) -c $< -o $@
$(BRIDGE_PREFIX)%.o: %.c platform.h usb.h debug.h $(CH32_HEADERS) Makefile | $(BRIDGE_DIR)
	$(CC) $(CPPFLAGS) $(BRIDGE_CFLAGS) -c $< -o $@
$(BRIDGE_PREFIX)start.o: start.S Makefile | $(BRIDGE_DIR)
	$(CC) $(BRIDGE_CFLAGS) -c $< -o $@
clean:
	$(RM) $(OBJECTS) $(addprefix $(BRIDGE_IMAGE),.elf .bin .map) test-platform test-usb test-debug test-swio test-gear
	$(RM) $(addprefix $(RECOVERY_DIR)/,epass-recovery-icon.bin bridge-relocation.elf bridge-relocation.bin \
		d1s-recovery.elf d1s-recovery.map d1s-recovery.raw d1s-recovery-spl.bin)
test: test-platform test-usb test-debug test-swio test-gear
test-relocation: $(BRIDGE_IMAGE).bin | $(RECOVERY_DIR)
	$(CC) $(BRIDGE_CFLAGS) -Wl,--defsym=bridge_address=0x41000000 $(LDFLAGS) -o $(RECOVERY_DIR)/bridge-relocation.elf $(OBJECTS)
	$(OBJCOPY) -O binary $(RECOVERY_DIR)/bridge-relocation.elf $(RECOVERY_DIR)/bridge-relocation.bin
	cmp $(BRIDGE_IMAGE).bin $(RECOVERY_DIR)/bridge-relocation.bin
test-gear: test_gear.c recovery/gear.c $(GEAR_HEADERS)
	$(HOSTCC) $(CPPFLAGS) -DRECOVERY_GEAR_TEST -std=c11 -O2 -Wall -Wextra -Werror test_gear.c recovery/gear.c -o test-gear
	./test-gear
test-debug: test_debug.c debug.c debug.h usb.h $(CH32_HEADERS)
	$(HOSTCC) $(CPPFLAGS) -std=c11 -O2 -Wall -Wextra -Werror test_debug.c debug.c -o test-debug
	./test-debug
test-swio: test_swio.c $(BOOT_COMMON)/swio.c $(CH32_HEADERS)
	$(HOSTCC) $(CPPFLAGS) -DCH32_SWIO_USB_BRIDGE -std=c11 -O2 -Wall -Wextra -Werror test_swio.c -o test-swio
	./test-swio
test-usb: test_usb.c usb.c usb.h platform.h debug.h $(CH32_HEADERS)
	$(HOSTCC) $(CPPFLAGS) -std=c11 -O2 -Wall -Wextra -Werror test_usb.c -o test-usb
	./test-usb
test-platform: test_platform.c main.c platform.h usb.h debug.h $(CH32_HEADERS)
	$(HOSTCC) $(CPPFLAGS) -std=c11 -O2 -Wall -Wextra -Werror test_platform.c -o test-platform
	./test-platform
HOSTCC ?= cc
.PHONY: all clean recovery test test-relocation test-platform test-usb test-debug test-swio test-gear
