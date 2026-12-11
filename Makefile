# Usage: make [TARGET=arm|riscv] [all|run|debug|test|size|clean]
TARGET ?= arm
BUILD  := build/$(TARGET)
ELF    := $(BUILD)/firmware.elf

ifeq ($(TARGET),arm)
  CROSS      := arm-none-eabi-
  PLATDIR    := platform/arm_versatilepb
  ARCH_FLAGS := -mcpu=arm926ej-s -marm
  QEMU       := qemu-system-arm
  QEMU_MACH  := -M versatilepb -cpu arm926
else ifeq ($(TARGET),riscv)
  CROSS      := riscv64-unknown-elf-
  PLATDIR    := platform/riscv_virt
  ARCH_FLAGS := -march=rv32imac_zicsr -mabi=ilp32 -mcmodel=medany -mno-relax
  QEMU       := qemu-system-riscv32
  QEMU_MACH  := -M virt -bios none
else
  $(error TARGET must be 'arm' or 'riscv')
endif

CC      := $(CROSS)gcc
SIZE    := $(CROSS)size
CFLAGS  := $(ARCH_FLAGS) -std=c11 -Og -g3 -Wall -Wextra -Werror \
           -ffreestanding -fno-common -ffunction-sections -fdata-sections \
           -Icommon/include -I$(PLATDIR) -MMD -MP
LDFLAGS := $(ARCH_FLAGS) -nostdlib -nostartfiles -T $(PLATDIR)/link.ld \
           -Wl,--gc-sections -Wl,--no-warn-rwx-segments -Wl,-Map=$(BUILD)/firmware.map

SRC_C := $(wildcard common/*.c) $(wildcard $(PLATDIR)/*.c)
SRC_S := $(wildcard $(PLATDIR)/*.S)
OBJS  := $(patsubst %.c,$(BUILD)/%.o,$(SRC_C)) $(patsubst %.S,$(BUILD)/%.o,$(SRC_S))

.PHONY: all run debug test size clean
all: $(ELF)

$(ELF): $(OBJS)
	$(CC) $(LDFLAGS) $(OBJS) -o $@

$(BUILD)/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD)/%.o: %.S
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

size: $(ELF)
	$(SIZE) $(ELF)

# Interactive: type commands in the terminal. Quit with Ctrl-A then X.
run: $(ELF)
	$(QEMU) $(QEMU_MACH) -kernel $(ELF) -nographic -serial mon:stdio

# Paused with a gdb server on :1234. In another terminal:
#   gdb-multiarch $(ELF) -ex 'target remote :1234'
debug: $(ELF)
	$(QEMU) $(QEMU_MACH) -kernel $(ELF) -nographic -serial mon:stdio -S -gdb tcp::1234

test: $(ELF)
	python3 -m pytest tests --target $(TARGET) -v

clean:
	rm -rf build

-include $(OBJS:.o=.d)
