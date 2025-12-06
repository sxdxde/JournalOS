#ifndef KERNEL_H
#define KERNEL_H

#include <stddef.h>
#include <stdint.h>

// Kernel utilities
void *kmemset(void *dest, int val, size_t len);
void *kmemcpy(void *dest, const void *src, size_t len);
size_t kstrlen(const char *str);
int kstrcmp(const char *s1, const char *s2);
void kstrcpy(char *dest, const char *src);
void kstrcat(char *dest, const char *src);
int kstrncmp(const char *s1, const char *s2, size_t n);
void kstrncpy(char *dest, const char *src, size_t n);

// Port I/O
static inline void outb(uint16_t port, uint8_t value) {
  __asm__ volatile("outb %0, %1" : : "a"(value), "Nd"(port));
}

static inline uint8_t inb(uint16_t port) {
  uint8_t ret;
  __asm__ volatile("inb %1, %0" : "=a"(ret) : "Nd"(port));
  return ret;
}

static inline uint16_t inw(uint16_t port) {
  uint16_t ret;
  __asm__ volatile("inw %1, %0" : "=a"(ret) : "Nd"(port));
  return ret;
}

static inline void outw(uint16_t port, uint16_t value) {
  __asm__ volatile("outw %0, %1" : : "a"(value), "Nd"(port));
}

static inline void io_wait(void) { outb(0x80, 0); }

// Serial debugging (COM1)
static inline void serial_putchar(char c) {
  while ((inb(0x3FD) & 0x20) == 0)
    ;
  outb(0x3F8, c);
}

static inline void serial_print(const char *str) {
  while (*str) {
    serial_putchar(*str++);
  }
}

// Interrupt handling
void idt_init(void);
void irq_install(void);

// System control
void halt(void);

#endif
