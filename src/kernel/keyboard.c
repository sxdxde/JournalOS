#include "../include/keyboard.h"
#include "../include/kernel.h"

static char key_buffer[KEY_BUFFER_SIZE];
static int buffer_read = 0;
static int buffer_write = 0;

// US QWERTY keyboard layout
static const char scancode_to_ascii[] = {
    0,   0x1B, '1',  '2',  '3',  '4', '5', '6',  '7', '8', '9', '0',
    '-', '=',  '\b', '\t', 'q',  'w', 'e', 'r',  't', 'y', 'u', 'i',
    'o', 'p',  '[',  ']',  '\n', 0,   'a', 's',  'd', 'f', 'g', 'h',
    'j', 'k',  'l',  ';',  '\'', '`', 0,   '\\', 'z', 'x', 'c', 'v',
    'b', 'n',  'm',  ',',  '.',  '/', 0,   '*',  0,   ' '};

static const char scancode_to_ascii_shift[] = {
    0,   0,   '!',  '@',  '#',  '$', '%', '^', '&', '*', '(', ')',
    '_', '+', '\b', '\t', 'Q',  'W', 'E', 'R', 'T', 'Y', 'U', 'I',
    'O', 'P', '{',  '}',  '\n', 0,   'A', 'S', 'D', 'F', 'G', 'H',
    'J', 'K', 'L',  ':',  '"',  '~', 0,   '|', 'Z', 'X', 'C', 'V',
    'B', 'N', 'M',  '<',  '>',  '?', 0,   '*', 0,   ' '};

static int shift_pressed = 0;

void keyboard_init(void) {
  buffer_read = 0;
  buffer_write = 0;
}

void keyboard_handler(void) {
  uint8_t scancode = inb(0x60);

  // Handle shift keys
  if (scancode == 0x2A || scancode == 0x36) {
    shift_pressed = 1;
  } else if (scancode == 0xAA || scancode == 0xB6) {
    shift_pressed = 0;
  } else if (!(scancode & 0x80)) {
    // Only handle key press (not release)
    char ascii = 0;
    if (scancode < sizeof(scancode_to_ascii)) {
      ascii = shift_pressed ? scancode_to_ascii_shift[scancode]
                            : scancode_to_ascii[scancode];
    }

    if (ascii != 0) {
      key_buffer[buffer_write] = ascii;
      buffer_write = (buffer_write + 1) % KEY_BUFFER_SIZE;
    }
  }

  outb(0x20, 0x20); // Send EOI to PIC
}

// Assembly wrapper for keyboard handler
__asm__(".global keyboard_handler_asm\n"
        "keyboard_handler_asm:\n"
        "    pusha\n"
        "    call keyboard_handler\n"
        "    popa\n"
        "    iret\n");

char keyboard_getchar(void) {
  while (buffer_read == buffer_write) {
    // Busy-wait instead of hlt to avoid triple fault
    __asm__ volatile("pause");
  }

  char c = key_buffer[buffer_read];
  buffer_read = (buffer_read + 1) % KEY_BUFFER_SIZE;
  return c;
}

int keyboard_has_input(void) { return buffer_read != buffer_write; }

void keyboard_clear_buffer(void) {
  // Disable interrupts to make this atomic
  __asm__ volatile("cli");
  buffer_read = 0;
  buffer_write = 0;
  __asm__ volatile("sti");
}
