#include "../include/kernel.h"

void *kmemset(void *dest, int val, size_t len) {
  if (len == 0)
    return dest;

  // Use fast rep stosb instruction for bulk operations
  __asm__ volatile("rep stosb"
                   : "+D"(dest), "+c"(len)
                   : "a"((unsigned char)val)
                   : "memory");
  return dest;
}

void *kmemcpy(void *dest, const void *src, size_t len) {
  if (len == 0)
    return dest;

  // Use fast rep movsb instruction for bulk copy
  __asm__ volatile("rep movsb" : "+D"(dest), "+S"(src), "+c"(len) : : "memory");
  return dest;
}

size_t kstrlen(const char *str) {
  size_t len = 0;
  while (str[len])
    len++;
  return len;
}

int kstrcmp(const char *s1, const char *s2) {
  while (*s1 && (*s1 == *s2)) {
    s1++;
    s2++;
  }
  return *(const unsigned char *)s1 - *(const unsigned char *)s2;
}

void kstrcpy(char *dest, const char *src) {
  while ((*dest++ = *src++))
    ;
}

void kstrcat(char *dest, const char *src) {
  while (*dest)
    dest++;
  while ((*dest++ = *src++))
    ;
}

int kstrncmp(const char *s1, const char *s2, size_t n) {
  while (n && *s1 && (*s1 == *s2)) {
    s1++;
    s2++;
    n--;
  }
  if (n == 0)
    return 0;
  return *(const unsigned char *)s1 - *(const unsigned char *)s2;
}

void kstrncpy(char *dest, const char *src, size_t n) {
  if (n == 0)
    return;

  size_t i;
  for (i = 0; i < n - 1 && src[i] != '\0'; i++) {
    dest[i] = src[i];
  }
  dest[i] = '\0'; // Always null-terminate within n bytes
}

void halt(void) {
  // Try to shutdown QEMU using ACPI
  outb(0x604, 0x00); // QEMU ACPI shutdown (write to port triggers shutdown)
  outb(0x604, 0x20); // Follow up byte

  // Try QEMU debug exit (isa-debug-exit)
  // We configured this on port 0xf4 with size 0x04 in the Makefile
  // Writing to this port causes QEMU to exit with code (value << 1) | 1
  outb(0xf4, 0x00);

  // If that didn't work (on real hardware), fall back to infinite halt
  __asm__ volatile("cli"); // Disable interrupts
  while (1) {
    __asm__ volatile("hlt"); // Halt in an infinite loop
  }
}
