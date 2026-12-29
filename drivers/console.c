#include <stdint.h>
#include <stdarg.h>
#include "io.h"

#define COM1 0x3F8

static volatile uint16_t *const vga = (uint16_t *)0xB8000;
static int row, col;

void console_init(void) {
  outb(COM1 + 1, 0x00);

  outb(COM1 + 3, 0x80);
  outb(COM1 + 0, 0x03);
  outb(COM1 + 1, 0x00);

  outb(COM1 + 3, 0x03);
  outb(COM1 + 2, 0xC7);
  outb(COM1 + 4, 0x0B);

  for (int i = 0; i < 80 * 25; i++) {
    vga[i] = 0x0720;
  }
}

void kputc(char c) {
  while (!(inb(COM1 + 5) & 0x20)) {
  }

  outb(COM1, c);

  if (c == '\n') {
    col = 0;
    row++;

  } else if (c == '\b') {
    if (col > 0) {
      col--;
      vga[row * 80 + col] = 0x0720;
    }

  } else {
    vga[row * 80 + col] = 0x0700 | (uint8_t)c;
    col++;

    if (col == 80) {
      col = 0;
      row++;
    }
  }

  if (row == 25) {
    for (int i = 0; i < 80 * 24; i++) {
      vga[i] = vga[i + 80];
    }

    for (int i = 80 * 24; i < 80 * 25; i++) {
      vga[i] = 0x0720;
    }
    row = 24;
  }
}

static void put_num(uint32_t v, uint32_t base) {
  char b[32];
  int i = 0;

  do {
    b[i++] = "0123456789abcdef"[v % base];
    v /= base;
  } while (v);

  while (i) {
    kputc(b[--i]);
  }
}

void kprintf(const char *fmt, ...) {
  va_list ap;
  va_start(ap, fmt);
  uint32_t f = irq_save();

  for (; *fmt; fmt++) {
    if (*fmt != '%') {
      kputc(*fmt);
      continue;
    }

    fmt++;

    switch (*fmt) {
    case 's':
      for (const char *s = va_arg(ap, const char *); *s; s++) {
        kputc(*s);
      }
      break;
    case 'c':
      kputc((char)va_arg(ap, int));
      break;
    case 'u':
      put_num(va_arg(ap, uint32_t), 10);
      break;
    case 'x':
      put_num(va_arg(ap, uint32_t), 16);
      break;
    default:
      kputc(*fmt);
    }
  }
  irq_restore(f);
  va_end(ap);
}
