#ifndef KEYBOARD_H
#define KEYBOARD_H

#include <stdint.h>

#define KEY_BUFFER_SIZE 256

void keyboard_init(void);
void keyboard_handler(void);
char keyboard_getchar(void);
int keyboard_has_input(void);
void keyboard_clear_buffer(void);

// Special key codes
#define KEY_ESC 0x01
#define KEY_BACKSPACE 0x0E
#define KEY_ENTER 0x1C

#endif
