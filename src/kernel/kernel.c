#include "../include/kernel.h"
#include "../include/gdt.h"
#include "../include/josfs.h"
#include "../include/keyboard.h"
#include "../include/process.h"
#include "../include/rtc.h"
#include "../include/scheduler.h"
#include "../include/ui.h"
#include "../include/vga.h"

void kmain(void) {
  // Initialize hardware
  vga_init();

  vga_set_color(VGA_LIGHT_GREEN, VGA_BLACK);
  vga_print("[OK] VGA initialized\n");

  gdt_init();
  vga_print("[OK] GDT initialized\n");

  idt_init();
  vga_print("[OK] IDT initialized\n");

  keyboard_init();
  vga_print("[OK] Keyboard initialized\n");

  rtc_init();
  vga_print("[OK] RTC initialized\n");

  // Initialize process management and scheduler
  process_init();
  vga_print("[OK] Process management initialized\n");

  scheduler_init();
  vga_print("[OK] Round-robin scheduler initialized\n");

  irq_install();
  vga_print("[OK] IRQ installed (Timer @ 100Hz)\n");

  // Initialize Filesystem
  josfs_init();
  vga_print("[OK] JOSFS initialized\n");

  // Show splash screen
  ui_splash();

  vga_print("[OK] Starting menu...\n");

  // Run main menu
  ui_menu();

  // Should never reach here
  halt();
}
