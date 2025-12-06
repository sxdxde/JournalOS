# JOS - Journal OS Makefile

# Detect OS
UNAME_S := $(shell uname -s)

# Tools
AS = i686-elf-as
CC = i686-elf-gcc
LD = i686-elf-ld

# Use standard grub-mkrescue on Linux, i686-elf-grub-mkrescue on macOS
ifeq ($(UNAME_S),Linux)
	GRUB_MKRESCUE = grub-mkrescue
else
	GRUB_MKRESCUE = i686-elf-grub-mkrescue
endif

# Directories
BUILD_DIR = build
SRC_DIR = src
ISO_DIR = iso

# Compiler flags
CFLAGS = -ffreestanding -O2 -Wall -Wextra -Wno-unused-parameter -I$(SRC_DIR)/include -fno-pie -m32
LDFLAGS = -T linker.ld -nostdlib -m elf_i386

# Source files
KERNEL_SOURCES = $(SRC_DIR)/kernel/kernel.c \
                 $(SRC_DIR)/kernel/kutils.c \
                 $(SRC_DIR)/kernel/vga.c \
                 $(SRC_DIR)/kernel/gdt.c \
                 $(SRC_DIR)/kernel/interrupts.c \
                 $(SRC_DIR)/kernel/keyboard.c \
                 $(SRC_DIR)/kernel/rtc.c \
                 $(SRC_DIR)/kernel/journal_utils.c \
                 $(SRC_DIR)/kernel/process.c \
                 $(SRC_DIR)/kernel/scheduler.c

FS_SOURCES = $(SRC_DIR)/fs/josfs.c \
             $(SRC_DIR)/fs/disk.c

UI_SOURCES = $(SRC_DIR)/ui/splash.c \
             $(SRC_DIR)/ui/menu.c \
             $(SRC_DIR)/ui/editor.c \
             $(SRC_DIR)/ui/reader.c

BOOT_ASM = $(SRC_DIR)/boot/multiboot_header.S

# Object files
KERNEL_OBJECTS = $(patsubst $(SRC_DIR)/%.c,$(BUILD_DIR)/%.o,$(KERNEL_SOURCES))
FS_OBJECTS = $(patsubst $(SRC_DIR)/%.c,$(BUILD_DIR)/%.o,$(FS_SOURCES))
UI_OBJECTS = $(patsubst $(SRC_DIR)/%.c,$(BUILD_DIR)/%.o,$(UI_SOURCES))
BOOT_OBJECT = $(BUILD_DIR)/boot/multiboot_header.o

ALL_OBJECTS = $(BOOT_OBJECT) $(KERNEL_OBJECTS) $(FS_OBJECTS) $(UI_OBJECTS)

# Targets
.PHONY: all clean run disk

all: jos.iso disk.img

# Only create disk.img if it doesn't exist (preserves data)
disk.img:
	@if [ ! -f disk.img ]; then \
		echo "Creating disk image..."; \
		dd if=/dev/zero of=disk.img bs=512 count=32768; \
	else \
		echo "Disk image already exists, preserving data..."; \
	fi

$(BUILD_DIR)/%.o: $(SRC_DIR)/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/boot/multiboot_header.o: $(BOOT_ASM)
	@mkdir -p $(dir $@)
	$(AS) $< -o $@

$(BUILD_DIR)/kernel.elf: $(ALL_OBJECTS)
	$(LD) $(LDFLAGS) -o $@ $(ALL_OBJECTS)

jos.iso: $(BUILD_DIR)/kernel.elf
	@mkdir -p $(ISO_DIR)/boot/grub
	cp $(BUILD_DIR)/kernel.elf $(ISO_DIR)/boot/kernel.elf
	$(GRUB_MKRESCUE) -o jos.iso $(ISO_DIR)

run: all
	qemu-system-x86_64 -cdrom jos.iso -drive file=disk.img,format=raw,cache=writethrough -m 128M -serial stdio

clean:
	rm -rf $(BUILD_DIR) jos.iso

clean-all: clean
	rm -rf disk.img
