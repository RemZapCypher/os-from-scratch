#pragma once
#include <stdint.h>
#include <stddef.h>

static inline void outb(uint16_t port, uint8_t v) {
  __asm__ volatile("outb %0, %1" : : "a"(v), "Nd"(port));
}

static inline uint8_t inb(uint16_t port) {
  uint8_t v;
  __asm__ volatile("inb %1, %0" : "=a"(v) : "Nd"(port));
  return v;
}

static inline uint32_t irq_save(void) {
  uint32_t f;
  __asm__ volatile("pushf; pop %0; cli" : "=r"(f) : : "memory");
  return f;
}

static inline void irq_restore(uint32_t f) {
  __asm__ volatile("push %0; popf" : : "r"(f) : "memory", "cc");
}
