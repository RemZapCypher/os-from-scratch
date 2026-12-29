#include <stdint.h>
#include "io.h"

extern volatile uint32_t ticks;

void console_init(void);
void kputc(char);
void kprintf(const char *fmt, ...);
void gdt_init(void);

void pic_init(void);
void pit_init(uint32_t hz);
void idt_init(void);

void kbd_irq(void);
char kbd_getc(void);

void paging_init(void);
void pmm_free(uint32_t a);
uint32_t pmm_free_count(void);
uint32_t pmm_alloc(void);
void pmm_init(uint32_t mbi_addr);

void *kmalloc(size_t n);
void kfree(void *p);

void sched_init(void);
int task_create(void (*fn)(void), const char *name);
void schedule(void);
void task_exit(void);
void ps(void);

struct regs {
  uint32_t ds;
  uint32_t edi, esi, ebp, esp, ebx, edx, ecx, eax;
  uint32_t int_no, err;
  uint32_t eip, cs, eflags;
};

