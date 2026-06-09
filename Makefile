# TinyOS Makefile
# Requires: i686-elf cross-compiler, nasm, grub-mkrescue, qemu-system-i386
# See README.md for setup instructions.

CC      = i686-elf-gcc
AS      = nasm
LD      = i686-elf-gcc
OBJCOPY = i686-elf-objcopy

CFLAGS  = -m32 -std=gnu99 -ffreestanding -O2 -Wall -Wextra \
          -fno-stack-protector -fno-pie -Ikernel
ASFLAGS = -f elf32
LDFLAGS = -m32 -ffreestanding -nostdlib -T linker.ld -lgcc

SRCS_C  = kernel/kernel.c  \
          kernel/vga.c     \
          kernel/idt.c     \
          kernel/isr.c     \
          kernel/keyboard.c \
          kernel/timer.c   \
          kernel/string.c

SRCS_ASM = boot/boot.asm \
           kernel/isr.asm

OBJS = $(SRCS_C:.c=.o) $(SRCS_ASM:.asm=.o)

KERNEL  = tinyos.bin
ISO     = tinyos.iso

.PHONY: all iso run clean

all: $(KERNEL)

$(KERNEL): $(OBJS)
	$(LD) $(LDFLAGS) -o $@ $^

# Compile C sources
%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

# Assemble ASM sources
%.o: %.asm
	$(AS) $(ASFLAGS) $< -o $@

# Build a bootable ISO image (requires grub-mkrescue + xorriso)
iso: $(KERNEL)
	mkdir -p iso/boot/grub
	cp $(KERNEL) iso/boot/
	echo 'menuentry "TinyOS" { multiboot /boot/$(KERNEL) }' > iso/boot/grub/grub.cfg
	grub-mkrescue -o $(ISO) iso

# Run directly in QEMU (kernel binary, no ISO needed)
run: $(KERNEL)
	qemu-system-i386 -kernel $(KERNEL)

# Run the ISO in QEMU
run-iso: $(ISO)
	qemu-system-i386 -cdrom $(ISO)

# Run with serial output visible in terminal
debug: $(KERNEL)
	qemu-system-i386 -kernel $(KERNEL) -serial stdio -d int,cpu_reset

clean:
	rm -f $(OBJS) $(KERNEL) $(ISO)
	rm -rf iso
