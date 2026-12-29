#include "kernel.h"


static volatile char buff[64];
static volatile uint32_t head, tail;

static const char map[128] = {
    /* number row */
    0, 27, '1', '2', '3', '4', '5', '6', '7', '8', '9', '0', '-', '=', '\b',

    /* Tab,
     * Q row,
     * Enter 
     */
    '\t', 'q', 'w', 'e', 'r', 't', 'y', 'u', 'i', 'o', 'p', '[', ']', '\n',

    /* Ctrl,
     * A row 
     */
    0, 'a', 's', 'd', 'f', 'g', 'h', 'j', 'k', 'l', ';', '\'', '`',

    /* left Shift,
     * Z row,
     * right Shift 
     */
    0, '\\', 'z', 'x', 'c', 'v', 'b', 'n', 'm', ',', '.', '/', 0,

    /* keypad *, 
     * Alt,
     * Space
     */
    '*', 0, ' '
};

void kbd_irq(void) {
  uint8_t sc = inb(0x60);
  if (sc & 0x80 || !map[sc]) {
    return;
  }
  if (head - tail < 64) {
    buff[head++ % 64] = map[sc];
  }
}

char kbd_getc(void) {
  while (head == tail) {
    __asm__ volatile("hlt");
  }
  return buff[tail++ % 64];
}
