#include "../include/kernel.h"
#include "../include/scheduler.h"

#define IDT_ENTRIES 256

// PIT (Programmable Interval Timer) ports and constants
#define PIT_CHANNEL0 0x40
#define PIT_COMMAND 0x43
#define PIT_FREQUENCY 1193182 // Base frequency in Hz
#define TIMER_HZ 100          // Target timer frequency (100 Hz = 10ms tick)

struct idt_entry {
  uint16_t base_low;
  uint16_t selector;
  uint8_t always0;
  uint8_t flags;
  uint16_t base_high;
} __attribute__((packed));

struct idt_ptr {
  uint16_t limit;
  uint32_t base;
} __attribute__((packed));

static struct idt_entry idt[IDT_ENTRIES];
static struct idt_ptr idtp;

extern void keyboard_handler_asm(void);
extern void default_exception_handler_asm(void);
extern void timer_handler_asm(void);

// Timer interrupt handler (IRQ0) - calls scheduler
void timer_handler(void) {
  // Call scheduler tick for round-robin scheduling
  scheduler_tick();

  // Send EOI to PIC (must be done AFTER scheduler_tick)
  outb(0x20, 0x20);
}

// Assembly wrapper for timer handler
__asm__(".global timer_handler_asm\n"
        "timer_handler_asm:\n"
        "    pusha\n"
        "    call timer_handler\n"
        "    popa\n"
        "    iret\n");

// Assembly wrapper for default exception handler
__asm__(".global default_exception_handler_asm\n"
        "default_exception_handler_asm:\n"
        "    cli\n"      // Disable interrupts
        "1:  hlt\n"      // Halt the CPU
        "    jmp 1b\n"); // Loop forever

static void idt_set_gate(uint8_t num, uint32_t base, uint16_t selector,
                         uint8_t flags) {
  idt[num].base_low = base & 0xFFFF;
  idt[num].base_high = (base >> 16) & 0xFFFF;
  idt[num].selector = selector;
  idt[num].always0 = 0;
  idt[num].flags = flags;
}

void idt_init(void) {
  idtp.limit = (sizeof(struct idt_entry) * IDT_ENTRIES) - 1;
  idtp.base = (uint32_t)&idt;

  kmemset(&idt, 0, sizeof(struct idt_entry) * IDT_ENTRIES);

  // Install default exception handlers for CPU exceptions (0-31)
  for (int i = 0; i < 32; i++) {
    idt_set_gate(i, (uint32_t)default_exception_handler_asm, 0x08, 0x8E);
  }

  __asm__ volatile("lidt %0" : : "m"(idtp));
}

// Initialize the Programmable Interval Timer (PIT)
static void pit_init(void) {
  // Calculate divisor for desired frequency
  uint16_t divisor = PIT_FREQUENCY / TIMER_HZ;

  // Set PIT to mode 3 (square wave generator), channel 0
  // Command byte: 0x36 = 00 11 011 0
  //   00 = Channel 0
  //   11 = Access mode: lobyte/hibyte
  //   011 = Mode 3 (square wave)
  //   0 = Binary mode
  outb(PIT_COMMAND, 0x36);

  // Send divisor (low byte first, then high byte)
  outb(PIT_CHANNEL0, (uint8_t)(divisor & 0xFF));
  outb(PIT_CHANNEL0, (uint8_t)((divisor >> 8) & 0xFF));
}

void irq_install(void) {
  // Remap PIC: Master to 0x20-0x27, Slave to 0x28-0x2F
  outb(0x20, 0x11); // ICW1: Initialize master
  outb(0xA0, 0x11); // ICW1: Initialize slave
  outb(0x21, 0x20); // ICW2: Master vector offset
  outb(0xA1, 0x28); // ICW2: Slave vector offset
  outb(0x21, 0x04); // ICW3: Slave on IRQ2
  outb(0xA1, 0x02); // ICW3: Cascade identity
  outb(0x21, 0x01); // ICW4: 8086 mode
  outb(0xA1, 0x01); // ICW4: 8086 mode

  // Enable IRQ0 (timer) and IRQ1 (keyboard)
  // Mask = 0xFC means bits 0 and 1 are clear (IRQ0 and IRQ1 enabled)
  outb(0x21, 0xFC); // Enable timer (IRQ0) and keyboard (IRQ1)
  outb(0xA1, 0xFF); // Mask all IRQs on slave PIC

  // Initialize PIT for 100Hz timer
  pit_init();

  // Install timer IRQ (IRQ0 = interrupt 32)
  idt_set_gate(32, (uint32_t)timer_handler_asm, 0x08, 0x8E);

  // Install keyboard IRQ (IRQ1 = interrupt 33)
  idt_set_gate(33, (uint32_t)keyboard_handler_asm, 0x08, 0x8E);

  // Enable interrupts
  __asm__ volatile("sti");
}
