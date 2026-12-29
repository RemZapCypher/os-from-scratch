MAKEFLAGS += -r
CC      := gcc
CFLAGS  := -m32 -std=gnu11 -ffreestanding -fno-pie -fno-stack-protector \
           -mgeneral-regs-only -fno-asynchronous-unwind-tables -nostdlib \
           -Wall -Wextra -O1 -g -Iinclude
LDFLAGS := -m elf_i386 -T boot/linker.ld -z noexecstack
QEMU    := qemu-system-i386 -kernel build/kernel.elf -m 128M -no-reboot

DIRS  := boot cpu drivers kernel
CSRC  := $(foreach d,$(DIRS),$(wildcard $(d)/*.c))
ASRC  := $(foreach d,$(DIRS),$(wildcard $(d)/*.asm))
OBJS  := $(CSRC:%.c=build/%.o) $(ASRC:%.asm=build/%.asm.o)

build/kernel.elf: $(OBJS) boot/linker.ld
	ld $(LDFLAGS) -o $@ $(OBJS)

build/%.asm.o: %.asm
	@mkdir -p $(@D)
	nasm -f elf32 -g $< -o $@

build/%.o: %.c $(wildcard include/*.h)
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) -c $< -o $@

run: build/kernel.elf
	$(QEMU) -serial stdio

debug: build/kernel.elf
	$(QEMU) -serial stdio -s -S

clean:
	rm -rf build

.PHONY: run debug clean
