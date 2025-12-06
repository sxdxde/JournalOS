#include "../include/gdt.h"

// GDT entries
static struct gdt_entry gdt[3];
static struct gdt_ptr gp;

// External assembly function to load GDT
extern void gdt_flush(uint32_t gdt_ptr);

// Assembly for loading GDT
__asm__(".global gdt_flush\n"
        "gdt_flush:\n"
        "    mov 4(%esp), %eax\n"
        "    lgdt (%eax)\n"
        "    mov $0x10, %ax\n"
        "    mov %ax, %ds\n"
        "    mov %ax, %es\n"
        "    mov %ax, %fs\n"
        "    mov %ax, %gs\n"
        "    mov %ax, %ss\n"
        "    ljmp $0x08, $flush_done\n"
        "flush_done:\n"
        "    ret\n");

// Set a GDT gate
static void gdt_set_gate(int num, uint32_t base, uint32_t limit, uint8_t access,
                         uint8_t granularity) {
  gdt[num].base_low = base & 0xFFFF;
  gdt[num].base_middle = (base >> 16) & 0xFF;
  gdt[num].base_high = (base >> 24) & 0xFF;

  gdt[num].limit_low = limit & 0xFFFF;
  gdt[num].granularity = ((limit >> 16) & 0x0F) | (granularity & 0xF0);

  gdt[num].access = access;
}

void gdt_init(void) {
  // Set up GDT pointer
  gp.limit = (sizeof(struct gdt_entry) * 3) - 1;
  gp.base = (uint32_t)&gdt;

  // NULL descriptor
  gdt_set_gate(0, 0, 0, 0, 0);

  // Code segment: base=0, limit=4GB, Ring 0, Execute/Read
  gdt_set_gate(1, 0, 0xFFFFFFFF, 0x9A, 0xCF);

  // Data segment: base=0, limit=4GB, Ring 0, Read/Write
  gdt_set_gate(2, 0, 0xFFFFFFFF, 0x92, 0xCF);

  // Load the GDT
  gdt_flush((uint32_t)&gp);
}
