#!/bin/bash

# JOS Installation Helper Script
# This script helps install the required dependencies for building and running JOS

echo "==================================="
echo "JOS - Journal OS Setup Helper"
echo "==================================="
echo ""

# Check if Homebrew is installed
if ! command -v brew &> /dev/null; then
    echo "ERROR: Homebrew is not installed."
    echo "Please install Homebrew first: https://brew.sh"
    exit 1
fi

echo "[1/5] Checking for i686-elf-gcc..."
if command -v i686-elf-gcc &> /dev/null; then
    echo "✓ i686-elf-gcc is already installed"
else
    echo "Installing i686-elf-gcc toolchain..."
    echo "Note: This may take a while as it needs to be built from source"
    brew install i686-elf-gcc
fi

echo ""
echo "[2/5] Checking for i686-elf-binutils..."
if command -v i686-elf-ld &> /dev/null; then
    echo "✓ i686-elf-binutils is already installed"
else
    echo "Installing i686-elf-binutils..."
    brew install i686-elf-binutils
fi

echo ""
echo "[3/5] Checking for GRUB..."
if command -v grub-mkrescue &> /dev/null; then
    echo "✓ GRUB is already installed"
else
    echo "Installing GRUB..."
    brew install grub
    
    # Check for grub-mkrescue again
    if ! command -v grub-mkrescue &> /dev/null; then
        echo "Warning: grub-mkrescue not found in PATH after installation"
        echo "You may need to link it manually or use the full path"
        GRUB_PATH=$(brew --prefix grub)/bin/grub-mkrescue
        if [ -f "$GRUB_PATH" ]; then
            echo "Found at: $GRUB_PATH"
            echo "Consider adding $(brew --prefix grub)/bin to your PATH"
        fi
    fi
fi

echo ""
echo "[4/5] Checking for xorriso..."
if command -v xorriso &> /dev/null; then
    echo "✓ xorriso is already installed"
else
    echo "Installing xorriso..."
    brew install xorriso
fi

echo ""
echo "[5/5] Checking for QEMU..."
if command -v qemu-system-x86_64 &> /dev/null; then
    echo "✓ QEMU is already installed"
else
    echo "Installing QEMU..."
    brew install qemu
fi

echo ""
echo "==================================="
echo "Setup Complete!"
echo "==================================="
echo ""
echo "You can now build JOS with:"
echo "  make"
echo ""
echo "And run it with:"
echo "  make run"
echo ""
