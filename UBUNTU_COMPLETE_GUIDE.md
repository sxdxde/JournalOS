# JournalOS - Ubuntu Setup Guide

Quick guide to get JournalOS running on Ubuntu with Intel chips.

---

## Installation (3 Steps)

### Step 1: Get the Setup Script Ready

```bash
cd /path/to/JournalOS
chmod +x setup_ubuntu.sh
```

### Step 2: Run the Setup Script

```bash
./setup_ubuntu.sh
```

Wait for it to complete. You should see:
```
Setup Complete!
All required tools are installed.
```

### Step 3: Build and Run

```bash
make clean
make
make run
```

QEMU will launch with JournalOS.

---

## Manual Installation (If Script Fails)

Run these commands one by one:

```bash
sudo apt update
sudo apt install -y build-essential
sudo apt install -y gcc-multilib g++-multilib
sudo apt install -y grub-pc-bin grub-common xorriso
sudo apt install -y qemu-system-x86
```

Then build and run:
```bash
make clean
make
make run
```

---

## Using JournalOS

Once QEMU opens:

1. Press any key at splash screen
2. Main menu options:
   - `1` = Create journal entry
   - `2` = Read entries
   - `3` = Shutdown
3. In editor:
   - Type your entry
   - Press `F1` to save
   - Press `ESC` to cancel
4. To exit QEMU: Press `Ctrl+Alt+Q`

---

## Build Commands

```bash
make          # Build the OS
make run      # Build and run
make clean    # Clean build files (keeps your journal data)
```

---

## Common Issues

**"i686-elf-gcc: command not found"**
```bash
sudo apt install -y gcc-multilib g++-multilib
```

**"grub-mkrescue: command not found"**
```bash
sudo apt install -y grub-pc-bin grub-common xorriso
```

**"qemu-system-x86_64: command not found"**
```bash
sudo apt install -y qemu-system-x86
```

**Keyboard not working in QEMU**
- Click inside the QEMU window

**Build fails**
```bash
make clean-all
make
```

---

## That's It!

For detailed information, see:
- `README.md` - Project details
- `INSTALL_UBUNTU.md` - Detailed install guide
- `OS_CONCEPTS_IMPLEMENTATION.md` - Technical details
