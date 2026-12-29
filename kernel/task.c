#include "io.h"
#include "kernel.h"

#define MAX_TASKS 8
#define STACK 4096

enum state {UNUSED, READY, DEAD};

static struct task {
  uint32_t sp;
  void *stack;
  enum state state;
  const char *name;
} tasks[MAX_TASKS];

static int current, started;

extern void switch_context(uint32_t *old_sp, uint32_t new_sp);
extern void task_trampoline(void);

void sched_init(void) {
  tasks[0] = (struct task){0,0,READY,"idle"};
  started = 1;
}

int task_create(void (*fn)(void), const char *name) {
  for (int i = 1; i < MAX_TASKS; i++) {
    if (tasks[i].state == READY) {
      continue;
    }
    if(!tasks[i].stack) {
      tasks[i].stack = kmalloc(STACK);
    }
    if(!tasks[i].stack) {
      return -1;
    }
    uint32_t *sp = (uint32_t *)((uint8_t *)tasks[i].stack + STACK);
    *--sp = (uint32_t)task_trampoline;
    *--sp = 0;
    *--sp = (uint32_t)fn;
    *--sp = 0;
    *--sp = 0;
    tasks[i].sp = (uint32_t)sp;
    tasks[i].name = name;
    tasks[i].state = READY;
    return i;
  }
  return -1;
}

void schedule(void) {
  if(!started) return;
  uint32_t f = irq_save();
  int prev = current;
  int next = current;
  
  do {
    next = (next + 1) % MAX_TASKS;
  } while (tasks[next].state != READY);
  if (next != prev) {
    current = next;
    switch_context(&tasks[prev].sp, tasks[next].sp);
  }
  irq_restore(f);
}

void task_exit(void) {
  irq_save();
  tasks[current].state = DEAD;
  schedule();
  for(;;) {}
}

void ps(void) {
  for (int i = 0; i < MAX_TASKS; i++) {
    if (tasks[i].state == READY) kprintf("%u %s\n", i, tasks[i].name);
  }
}
