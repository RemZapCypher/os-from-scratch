#include <stdint.h>
#include "kernel.h"

static volatile uint32_t count_a, count_b;

static void worker_a(void) {
  for (;;) count_a++;
}

static void worker_b(void) {
  for (;;) count_b++;
}

static int streq(const char *a, const char *b) {
  while (*a && *a == *b) a++; b++;
  return *a == *b;
}

static void shell(void) {
  char line[64];
  uint32_t n = 0;
  kprintf("> ");
  for (;;) {
    char c = kbd_getc();
    if (c == '\b') {
      if (n) {
        n--;
        kputc(c);
      }
      continue;
    }

    if (c != '\n') {
      if (n < 63) {
        line[n++] = c;
        kputc(c);
      }
      continue;
    }
    kputc('\n');
    line[n] = 0;
    n = 0;
    if (streq(line, "help")) {
      kprintf("help mem ps ticks fault\n");
    }
    else if (streq(line, "mem")) {
      kprintf("free frames %u\n", pmm_free_count());
    }
    else if (streq(line, "ps")) {
      ps();
      kprintf("a=%u b=%u\n", count_a, count_b);
    }
    else if (streq(line, "ticks")) {
      kprintf("%u\n", ticks);
    }
    else if (streq(line, "fault")) {
      *(volatile int *)0 = 1;
    }
    else if (*line) {
      kprintf("unknown: %s\n", line);
    }
    kprintf("> ");

  }
}

void kmain(uint32_t magic, uint32_t mbi) {
  console_init();

  if (magic != 0x2BADB002) {
    kprintf("bad magic \n");
    return;
  }
  // (void)mbi;
  gdt_init();
  idt_init();
  pic_init();
  pit_init(100);
  pmm_init(mbi);
  paging_init();

  void *a = kmalloc(100);
  void *b = kmalloc(200);
  kfree(a);
  void *c = kmalloc(50);
  kprintf("hello-from-os, heap reuse %s, free frames u\n", a == c && b? "ok": "BAD", pmm_free_count());

  kfree(b);
  kfree(c);
  sched_init();
  task_create(shell, "shell");
  task_create(worker_a, "a");
  task_create(worker_b, "b");
  __asm__ volatile("sti");
  // uint32_t next = 100;


  // void *a = kmalloc(100);
  // void *b = kmalloc(200);
  // kfree(a);
  // void *c = kmalloc(50);
  // kprintf("heap reuse %s\n", a == c && b? "ok" : "BAD");

  // kprintf("paging on, writing to address 0 \n");
  // *(volatile int *)0 = 1;

  // kprintf("free frames: %u\n", pmm_free_count());
  // uint32_t a = pmm_alloc();
  // kprintf("got %x, free now %u\n", a, pmm_free_count());
  // pmm_free(a);
  // kprintf("freed, free now %u\n");


  // __asm__ volatile("sti");
  // while (ticks < 100) {

  //   __asm__ volatile("hlt");
  // }

  // kprintf("1 second passed, type: \n");
  
  for(;;) {
    // if (ticks >= next) {
    //   kprintf("a=%u, b=%u\n", count_a, count_b);
    //   next += 100;
    // }

    __asm__ volatile("hlt");

    // kputc(kbd_getc());
  }


  // kprintf("testing for exceptions\n");
  // __asm__ volatile("int $0");
}
