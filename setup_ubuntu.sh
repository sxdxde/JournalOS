#!/bin/bash

# JournalOS Ubuntu Installation Helper Script
# This script helps install the required dependencies for building and running JournalOS on Ubuntu

echo "===================================="
echo "JournalOS - Ubuntu Setup Helper"
echo "===================================="
echo ""

# Check if running on Ubuntu/Debian
if ! command -v apt &> /dev/null; then
    echo "ERROR: This script is designed for Ubuntu/Debian systems with apt package manager."
    echo "Your system does not appear to have apt installed."
    exit 1
fi

# Check if running with sudo privileges
if [ "$EUID" -eq 0 ]; then
    echo "WARNING: Running as root. This script will use 'sudo' for privileged commands."
    SUDO=""
else
    SUDO="sudo"
fi

echo "[1/5] Updating package list..."
$SUDO apt update

echo ""
echo "[2/5] Installing cross-compiler toolchain (i686-elf-gcc)..."
if command -v i686-elf-gcc &> /dev/null; then
    echo "✓ i686-elf-gcc is already installed"
else
    echo "Installing binutils and gcc for i686-elf target..."
    $SUDO apt install -y build-essential bison flex libgmp3-dev libmpc-dev libmpfr-dev texinfo
    
    # Check if i686-elf-gcc package is available (some Ubuntu versions have it)
    if apt-cache show gcc-i686-elf &> /dev/null 2>&1; then
        $SUDO apt install -y gcc-i686-elf binutils-i686-elf
    else
        echo "Note: Pre-built i686-elf-gcc not available in repositories."
        echo "Installing standard cross-compilation tools..."
        $SUDO apt install -y gcc-multilib g++-multilib
        
        # Create symbolic links if needed
        if ! command -v i686-elf-gcc &> /dev/null; then
            echo ""
            echo "WARNING: i686-elf-gcc not found. The build may still work with gcc -m32."
            echo "If you encounter issues, you may need to build i686-elf-gcc from source."
            echo "See: https://wiki.osdev.org/GCC_Cross-Compiler"
        fi
    fi
fi

echo ""
echo "[3/5] Installing GRUB and related tools..."
if command -v grub-mkrescue &> /dev/null; then
    echo "✓ grub-mkrescue is already installed"
else
    echo "Installing GRUB tools..."
    $SUDO apt install -y grub-pc-bin grub-common
fi

echo ""
echo "[4/5] Installing xorriso..."
if command -v xorriso &> /dev/null; then
    echo "✓ xorriso is already installed"
else
    echo "Installing xorriso..."
    $SUDO apt install -y xorriso
fi

echo ""
echo "[5/5] Installing QEMU..."
if command -v qemu-system-x86_64 &> /dev/null; then
    echo "✓ QEMU is already installed"
else
    echo "Installing QEMU..."
    $SUDO apt install -y qemu-system-x86
fi

echo ""
echo "===================================="
echo "Verifying installation..."
echo "===================================="
echo ""

# Verification
ALL_OK=true

echo -n "Checking for assembler (as): "
if command -v as &> /dev/null; then
    echo "✓"
else
    echo "✗ NOT FOUND"
    ALL_OK=false
fi

echo -n "Checking for C compiler (gcc): "
if command -v gcc &> /dev/null; then
    echo "✓"
else
    echo "✗ NOT FOUND"
    ALL_OK=false
fi

echo -n "Checking for linker (ld): "
if command -v ld &> /dev/null; then
    echo "✓"
else
    echo "✗ NOT FOUND"
    ALL_OK=false
fi

echo -n "Checking for grub-mkrescue: "
if command -v grub-mkrescue &> /dev/null; then
    echo "✓"
else
    echo "✗ NOT FOUND"
    ALL_OK=false
fi

echo -n "Checking for xorriso: "
if command -v xorriso &> /dev/null; then
    echo "✓"
else
    echo "✗ NOT FOUND"
    ALL_OK=false
fi

echo -n "Checking for QEMU: "
if command -v qemu-system-x86_64 &> /dev/null; then
    echo "✓"
else
    echo "✗ NOT FOUND"
    ALL_OK=false
fi

echo ""
if [ "$ALL_OK" = true ]; then
    echo "===================================="
    echo "Setup Complete!"
    echo "===================================="
    echo ""
    echo "All required tools are installed."
    echo ""
    echo "You can now build JournalOS with:"
    echo "  make clean"
    echo "  make"
    echo ""
    echo "And run it with:"
    echo "  make run"
    echo ""
else
    echo "===================================="
    echo "Setup Incomplete"
    echo "===================================="
    echo ""
    echo "Some tools are missing. Please review the errors above."
    echo "You may need to install additional packages or build from source."
    echo ""
fi
