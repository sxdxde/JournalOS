#include "../include/kernel.h"
#include "../include/keyboard.h"
#include "../include/ui.h"
#include "../include/vga.h"

// Simple delay function for typewriter effect
static void typewriter_delay(void) {
  for (volatile int i = 0; i < 80000; i++)
    ;
}

// Print string with typewriter effect
static void typewriter_print(const char *str) {
  while (*str) {
    vga_putchar(*str);
    typewriter_delay();
    str++;
  }
}

void ui_splash(void) {
  vga_clear_screen();
  vga_set_color(VGA_LIGHT_CYAN, VGA_BLACK);

  const char *logo[] = {
      "",
      "      _                             _  ____  ____  ",
      "     | | ___  _   _ _ __ _ __   __ _| |/ __ \\/ ___| ",
      "  _  | |/ _ \\| | | | '__| '_ \\ / _` | | |  | \\___ \\ ",
      " | |_| | (_) | |_| | |  | | | | (_| | | |__| |___) |",
      "  \\___/ \\___/ \\__,_|_|  |_| |_|\\__,_|_|\\____/|____/ ",
      "",
      "           Distraction-free Journaling Environment",
      "",
      "                    v1.0.0",
      0};

  int start_y = 8;
  for (int i = 0; logo[i] != 0; i++) {
    int x = (VGA_WIDTH - kstrlen(logo[i])) / 2;
    vga_set_cursor(x, start_y + i);
    typewriter_print(logo[i]);
  }

  vga_set_cursor((VGA_WIDTH - 14) / 2, 20);
  vga_set_color(VGA_LIGHT_GREEN, VGA_BLACK);
  typewriter_print("[ Login In ]");

  vga_set_cursor((VGA_WIDTH - 26) / 2, 22);
  vga_set_color(VGA_LIGHT_GREY, VGA_BLACK);
  typewriter_print("Press ENTER to continue...");

  // Wait for Enter key
  keyboard_clear_buffer();
  while (1) {
    char c = keyboard_getchar();
    if (c == '\n') {
      break;
    }
  }
}
