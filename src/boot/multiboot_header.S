.section .multiboot
.align 4
    .long 0x1BADB002              # Multiboot magic number
    .long 0x00000000              # Flags
    .long -(0x1BADB002 + 0x00000000)  # Checksum

.section .bss
.align 16
stack_bottom:
    .skip 65536  # 64 KiB stack
stack_top:

.section .text
.global _start
.type _start, @function

_start:
    # Set up the stack
    mov $stack_top, %esp
    
    # Reset EFLAGS
    pushl $0
    popf
    
    # Call the kernel main function
    call kmain
    
    # Hang if kernel returns
    cli
1:  hlt
    jmp 1b

.size _start, . - _start

