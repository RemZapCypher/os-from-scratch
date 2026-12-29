#include "io.h"
#include "kernel.h"
#include <stdint.h>

#define PAGE 4096
#define LIMIT (16u * 1024 * 1024)
#define FRAMES (LIMIT/PAGE)

#define HEAP_SIZE (1u << 20)

extern char kernel_end[];

static uint8_t bitmap[FRAMES/8];
static uint32_t page_dir[1024] __attribute__((aligned(PAGE)));
static uint32_t tables[4][1024] __attribute__((aligned(PAGE)));

struct mb_info {
  uint32_t flags;
  uint32_t mem_lo, mem_hi;
  uint32_t boot_dev;
  uint32_t cmdline;
  uint32_t mods_count, mods_addr;
  uint32_t syms[4];
  uint32_t mmap_length;
  uint32_t mmap_addr;
};

struct mb_mmap {
  uint32_t size;
  uint64_t addr, len;
  uint32_t type;
} __attribute__((packed));

struct block {
  size_t size;
  int free;
  struct block *next;
};

static uint8_t heap[HEAP_SIZE] __attribute__((aligned(16)));
static struct block *first;


static void mark(uint32_t f, int used) {
  if (used) {
    bitmap[f/8] |= 1 << (f % 8);
  } else {
    bitmap[f/8] &= ~(1 << (f % 8));
  }
}

static int used(uint32_t f) {
  return bitmap[f/8] >> (f % 8) & 1;
}

void paging_init(void) {
  for (uint32_t i = 1; i < FRAMES; i++) {
    tables[i/1024][i%1024] = i * PAGE | 3;
  }
  for (int i = 0; i < 4; i++) {
    page_dir[i] = (uint32_t)tables[i] | 3;
  }

  __asm__ volatile("mov %0, %%cr3": : "r"(page_dir));
  uint32_t cr0;
  __asm__ volatile("mov %%cr0, %0": "=r"(cr0));
  __asm__ volatile("mov %0, %%cr0": : "r"(cr0 | 0x80000000u) : "memory");
}

void pmm_init(uint32_t mbi_addr) {

  struct mb_info *mbi = (void *)mbi_addr;

  for (uint32_t f = 0; f < FRAMES; f++) {
    mark(f,1);
  }

  for (uint32_t p = mbi->mmap_addr;
      p < mbi->mmap_addr + mbi->mmap_length;) {
    struct mb_mmap *m = (void *)p;
    if (m->type == 1) {
      for (uint64_t a = (m->addr + PAGE - 1) & ~(uint64_t)(PAGE - 1);
           a + PAGE <= m->addr + m->len && a < LIMIT; a += PAGE) {
          mark((uint32_t)a / PAGE, 0);
      }
    }
    p += m->size + 4; /* next entry */
  }

  for(uint32_t a = 0; a < (uint32_t)kernel_end; a += PAGE) {
    mark(a/PAGE,1);
  }

}

uint32_t pmm_alloc(void) {
  for (uint32_t f = 0; f < FRAMES; f++) {
    if (!used(f)) {
      mark(f,1);
      return f * PAGE;
    }
  }
  return 0;
}

void pmm_free(uint32_t a) {
  mark(a/PAGE, 0);
}

uint32_t pmm_free_count(void) {
  uint32_t n = 0;
  for (uint32_t f = 0; f < FRAMES; f++) {
    n += !used(f);
  }
  return n;
}

void *kmalloc(size_t n) {
  uint32_t f = irq_save();
  void *out = 0;
  if (!first) {
    first = (void *)heap;
    *first = (struct block){HEAP_SIZE - sizeof *first, 1, 0};
  }
  n = (n + 15) & ~15u;
  for (struct block *b = first; b && n; b = b->next) {
    if (!b->free|| b->size < n) {
      continue;
    }
    if (b->size >= n + sizeof *b + 16) {
      struct block *rest = (void *)((uint8_t *)(b+1)+n);
      *rest = (struct block){b->size - n - sizeof *b, 1, b->next};
      b->size = n;
      b->next = rest;
    }
    b->free = 0;
    out = b + 1;
    break;
  }
  irq_restore(f);
  return out;
}

void kfree(void *p) {
  if (!p) {
    return;
  }
  uint32_t f = irq_save();
  ((struct block *)p-1)->free = 1;
  for (struct block *b = first; b && b->next;) {
    if (b->free && b->next->free) {
      b->size += sizeof *b + b->next->size;
      b->next = b->next->next;
    } else {
      b = b->next;
    }
  }
  irq_restore(f);
}
