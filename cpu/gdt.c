#include "kernel.h"

struct gdt_entry {
  uint16_t limit_lo;
  uint16_t base_lo;
  uint8_t base_mid;
  uint8_t access;
  uint8_t gran;
  uint8_t base_hi;
} __attribute((packed));

struct gdt_ptr {
  uint16_t limit;
  uint32_t base;
} __attribute((packed));

static struct gdt_entry gdt[3];

static void set(int i, uint8_t access, uint8_t gran) {
  gdt[i] = (struct gdt_entry){
      .limit_lo = 0xFFFF,
      .access = access,
      .gran = gran,
  };
}

extern void gdt_flush(struct gdt_ptr *p);

void gdt_init(void) {
  static struct gdt_ptr p;
  set(1, 0x9A, 0xCF);
  set(2, 0x92, 0xCF);
  p.limit = sizeof gdt - 1;
  p.base = (uint32_t)gdt;
  gdt_flush(&p);
}
