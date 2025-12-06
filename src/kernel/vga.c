#include "../include/vga.h"
#include "../include/kernel.h"

static uint16_t *vga_buffer = (uint16_t *)0xB8000;
static uint8_t cursor_x = 0;
static uint8_t cursor_y = 0;
static uint8_t color = 0x0F; // White on black

static inline uint16_t vga_entry(char c, uint8_t color) {
  return (uint16_t)c | (uint16_t)color << 8;
}

void vga_init(void) {
  vga_set_color(VGA_WHITE, VGA_BLACK);
  vga_clear_screen();
}

void vga_clear_screen(void) {
  for (int y = 0; y < VGA_HEIGHT; y++) {
    for (int x = 0; x < VGA_WIDTH; x++) {
      const int index = y * VGA_WIDTH + x;
      vga_buffer[index] = vga_entry(' ', color);
    }
  }
  cursor_x = 0;
  cursor_y = 0;
}

void vga_set_color(uint8_t fg, uint8_t bg) { color = (bg << 4) | (fg & 0x0F); }

void vga_putchar(char c) {
  if (c == '\n') {
    vga_newline();
    return;
  }

  if (c == '\r') {
    cursor_x = 0;
    return;
  }

  if (c == '\t') {
    // Align to next 8-character tab stop
    cursor_x = (cursor_x + 8) & ~7;
    if (cursor_x >= VGA_WIDTH) {
      vga_newline();
    }
    return;
  }

  const int index = cursor_y * VGA_WIDTH + cursor_x;
  vga_buffer[index] = vga_entry(c, color);

  cursor_x++;
  if (cursor_x >= VGA_WIDTH) {
    vga_newline();
  }
}

void vga_print(const char *str) {
  for (size_t i = 0; str[i] != '\0'; i++) {
    vga_putchar(str[i]);
  }
}

void vga_print_at(uint8_t x, uint8_t y, const char *str) {
  cursor_x = x;
  cursor_y = y;
  vga_print(str);
}

void vga_scroll(void) {
  // Move all lines up
  for (int y = 1; y < VGA_HEIGHT; y++) {
    for (int x = 0; x < VGA_WIDTH; x++) {
      vga_buffer[(y - 1) * VGA_WIDTH + x] = vga_buffer[y * VGA_WIDTH + x];
    }
  }

  // Clear last line
  for (int x = 0; x < VGA_WIDTH; x++) {
    vga_buffer[(VGA_HEIGHT - 1) * VGA_WIDTH + x] = vga_entry(' ', color);
  }
}

void vga_newline(void) {
  cursor_x = 0;
  cursor_y++;
  if (cursor_y >= VGA_HEIGHT) {
    vga_scroll();
    cursor_y = VGA_HEIGHT - 1;
  }
}

uint8_t vga_get_cursor_x(void) { return cursor_x; }

uint8_t vga_get_cursor_y(void) { return cursor_y; }

void vga_set_cursor(uint8_t x, uint8_t y) {
  // Bounds checking to prevent invalid cursor positions
  if (x >= VGA_WIDTH)
    x = VGA_WIDTH - 1;
  if (y >= VGA_HEIGHT)
    y = VGA_HEIGHT - 1;

  cursor_x = x;
  cursor_y = y;
}
