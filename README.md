# JOS - Journal OS

A minimal operating system designed for distraction-free journaling. JOS boots on QEMU and provides a simple text-based interface for creating and reading journal entries organized by mood.

## Features

- **Bootable OS** using GRUB Multiboot
- **VGA Text Mode** (80×25 character display)
- **Keyboard Input** with full scancode translation
- **Real-Time Clock** for automatic timestamps
- **JOSFS** - Custom file system with persistent storage
- **Mood-Based Organization** - Journals organized in mood directories:
  - Happy
  - Sad
  - Angry
  - Grateful
  - Thoughtful
- **Journal Editor** - Multiline text editor with automatic timestamping
- **Journal Reader** - Browse and read past entries

## Project Structure

```
JOS/
├── Makefile              # Build system
├── README.md             # This file
├── linker.ld             # Linker script
├── disk.img              # Persistent storage (auto-created)
├── jos.iso               # Bootable ISO (auto-created)
├── iso/
│   └── boot/
│       └── grub/
│           └── grub.cfg  # GRUB configuration
├── src/
│   ├── boot/
│   │   └── multiboot_header.S  # Boot entry point
│   ├── kernel/
│   │   ├── kernel.c      # Main kernel
│   │   ├── interrupts.c  # IDT and IRQ handling
│   │   ├── keyboard.c    # Keyboard driver
│   │   ├── rtc.c         # Real-time clock
│   │   ├── vga.c         # VGA text mode driver
│   │   └── kutils.c      # Kernel utilities
│   ├── fs/
│   │   ├── josfs.c       # File system implementation
│   │   ├── josfs.h       # File system header
│   │   └── disk.c        # ATA disk driver
│   ├── ui/
│   │   ├── splash.c      # Splash screen
│   │   ├── menu.c        # Main menu
│   │   ├── editor.c      # Journal editor
│   │   └── reader.c      # Journal reader
│   └── include/
│       ├── kernel.h      # Kernel utilities header
│       ├── vga.h         # VGA header
│       ├── keyboard.h    # Keyboard header
│       ├── rtc.h         # RTC header
│       ├── josfs.h       # File system header
│       └── ui.h          # UI modules header
└── build/                # Build artifacts (auto-created)
```

## Prerequisites

To build and run JOS, you need:

1. **i686-elf cross-compiler toolchain**
   - `i686-elf-gcc`
   - `i686-elf-as`
   - `i686-elf-ld`

2. **GRUB tools**
   - `grub-mkrescue`
   - `xorriso` (dependency for grub-mkrescue)

3. **QEMU**
   - `qemu-system-x86_64`

### Supported Platforms

JOS can be built and run on:
- **macOS** (Intel and Apple Silicon)
- **Linux Ubuntu** (x64)

### Installation Instructions

**For macOS users:**
See [INSTALL.md](INSTALL.md) for detailed macOS installation instructions.

Quick start:
```bash
./setup.sh          # Automated setup via Homebrew
# OR manually:
brew install i686-elf-gcc i686-elf-binutils grub xorriso qemu
```

**For Ubuntu users:**
See [INSTALL_UBUNTU.md](INSTALL_UBUNTU.md) for detailed Ubuntu installation instructions.

Quick start:
```bash
./setup_ubuntu.sh   # Automated setup via apt
# OR manually:
sudo apt install -y build-essential gcc-multilib g++-multilib grub-pc-bin grub-common xorriso qemu-system-x86
```

Note: The Makefile automatically detects your operating system and uses the appropriate toolchain.

## Building JOS

```bash
# Build everything (kernel, ISO, disk image)
make

# Build and run in QEMU
make run

# Clean build artifacts
make clean
```

## Running JOS

### In QEMU (Recommended)

```bash
make run
```

This will:
1. Build the kernel and create the bootable ISO
2. Create a 16MB disk image for persistent storage
3. Launch QEMU with the ISO and disk attached

### Manual QEMU Launch

```bash
qemu-system-x86_64 -cdrom jos.iso -drive file=disk.img,format=raw,index=0,media=disk -m 128M
```

## Using JOS

### Main Menu

When JOS boots, you'll see the main menu with these options:

- **[N]** - Create a new journal entry
- **[R]** - Read existing journal entries
- **[M]** - Change your current mood
- **[Q]** - Shutdown the OS

### Creating a Journal Entry

1. Press **N** from the main menu
2. Type your journal entry
3. When finished, fill the screen (reach line 23) to auto-save
4. Entry is saved with automatic timestamp in format: `[YYYY-MM-DD HH:MM:SS]`
5. File is stored in `/journals/<mood>/<timestamp>.txt`

### Reading Journal Entries

1. Press **R** from the main menu
2. View list of entries for your current mood
3. Enter the number of the entry you want to read
4. Press any key to return to the menu

### Changing Mood

1. Press **M** from the main menu
2. Select a mood:
   - [1] Happy
   - [2] Sad
   - [3] Angry
   - [4] Grateful
   - [5] Thoughtful
3. Your new mood is now active

## Technical Details

### Bootloader

JOS uses the **GRUB Multiboot** specification for booting. The bootloader:
- Loads the kernel at 1MB in memory
- Sets up a 16KB stack
- Calls the `kmain()` function

### Kernel

The kernel is written in C and provides:
- **VGA Text Mode**: 80×25 character display with colors
- **Interrupt Handling**: IDT setup and PIC remapping
- **Keyboard Driver**: IRQ1 handler with scancode translation
- **RTC Driver**: Reads CMOS for date/time

### File System (JOSFS)

JOSFS is a simple block-based file system:

**Disk Layout:**
```
[Superblock][Index Table (8 blocks)][Data Blocks...]
```

**Superblock Structure:**
- Magic number: `0x4A4F5346` ("JOSF")
- Total blocks count
- Index blocks count
- Data start block

**Index Entry:**
- Name: 48 bytes
- Start block: 4 bytes
- Size: 4 bytes
- Type: 1 byte (file/directory)
- Used flag: 1 byte

**Features:**
- Directory hierarchy
- File read/write operations
- Persistent storage across reboots
- Simple block allocation

### Keyboard Layout

JOS supports US QWERTY keyboard layout with:
- All letters (uppercase with Shift)
- Numbers and symbols
- Special keys: Enter, Backspace, Tab, Space

## Limitations

- Fixed 16MB disk size
- No pagination in journal reader (first 20 lines only)
- No file deletion
- Simple block allocator (no deallocation)
- No multi-user support
- Single-core only

## File Format

Journal entries are stored in this format:

```
[YYYY-MM-DD HH:MM:SS]
<Your journal text here>
<<END>>
```

## Troubleshooting

### Build Issues

**Error: `i686-elf-gcc: command not found`**
- Install the i686-elf cross-compiler toolchain

**Error: `grub-mkrescue: command not found`**
- Install GRUB and xorriso

### Runtime Issues

**QEMU doesn't start**
- Ensure QEMU is installed: `brew install qemu`
- Check that `jos.iso` was created successfully

**Keyboard input not working**
- Make sure QEMU window has focus
- Try clicking inside the QEMU window

**Disk not persisting data**
- Ensure `disk.img` exists
- Check file permissions
- Verify QEMU disk parameter is correct

## Development

### Modifying the Code

All source code is in the `src/` directory:
- Kernel components: `src/kernel/`
- File system: `src/fs/`
- User interface: `src/ui/`
- Headers: `src/include/`

After making changes:
```bash
make clean
make run
```

### Debugging

Enable QEMU debugging:
```bash
qemu-system-x86_64 -cdrom jos.iso -drive file=disk.img,format=raw,index=0,media=disk -m 128M -d int,cpu_reset
```

## License

This is an educational project. Feel free to use and modify as needed.

## Credits

Built following OS development principles from:
- [OSDev Wiki](https://wiki.osdev.org/)
- [xv6 Operating System](https://pdos.csail.mit.edu/6.828/2012/xv6.html)
- GRUB Multiboot Specification

---

**JOS - Journal OS** - A minimal operating system for distraction-free journaling.
