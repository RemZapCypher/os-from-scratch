#include "kernel.h"

struct idt_entry {
  uint16_t off_lo;
  uint16_t sel;
  uint8_t zero;
  uint8_t flags;
  uint16_t off_hi;
} __attribute__((packed));

void pic_init(void) {
  outb(0x20, 0x11);
  outb(0xA0, 0x11);

  outb(0x21, 0x20);
  outb(0xA1, 0x28);

  outb(0x21, 0x04);
  outb(0xA1, 0x02);

  outb(0x21, 0x01);
  outb(0xA1, 0x01);

  outb(0x21, 0xFC);
  outb(0xA1, 0xFF);
}

volatile uint32_t ticks;

static struct idt_entry idt[256];
extern uint32_t isr_table[48];

void idt_init(void) {
  for (int i = 0; i < 48; i++) {
    idt[i] = (struct idt_entry){
        .off_lo = isr_table[i] & 0xFFFF,
        .sel = 0x08,
        .flags = 0x8E,
        .off_hi = isr_table[i] >> 16,
    };
  }

  struct {
    uint16_t limit;
    uint32_t base;
  } __attribute__((packed)) p = {sizeof idt - 1, (uint32_t)idt};

  __asm__ volatile("lidt %0" : : "m"(p));
}

void isr_handler(struct regs *r) {
  if (r->int_no < 32) {
    uint32_t cr2;
    __asm__ volatile("mov %%cr2, %0" : "=r"(cr2));
    kprintf("\nPANIC: exception %u err=%x eip=%x cr2=%x\n", r->int_no, r->err, r->eip,
            cr2);
    for (;;) {
      __asm__ volatile("cli; hlt");
    }
  }
  if (r->int_no >= 40) {
    outb(0xA0, 0x20);
  }
  outb(0x20, 0x20);
  if (r->int_no == 32) {
    ticks++;
    schedule();
  } else if (r->int_no == 33) {
    kbd_irq();
  }
}

void pit_init(uint32_t hz) {
  uint32_t d = 1193182 / hz;
  outb(0x43, 0x36);
  outb(0x40, d & 0xFF);
  outb(0x40, d >> 8);
}
