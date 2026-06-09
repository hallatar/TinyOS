# TinyOS

A minimal x86 operating system written from scratch in C and x86 Assembly.  
Built to learn how a real OS actually works — from boot to keyboard input.

---

## What it does

When you boot TinyOS:

1. GRUB finds the multiboot header in the kernel binary
2. The CPU enters 32-bit protected mode (GRUB does this for us)
3. Assembly sets up a stack and calls `kernel_main()`
4. The kernel initialises VGA, interrupts, timer, and keyboard
5. You see a coloured banner and can type — the keyboard echoes every character

---

## Project structure

```
TinyOS/
├── boot/
│   └── boot.asm        # Multiboot header + stack setup, entry point _start
├── kernel/
│   ├── kernel.c        # kernel_main() — initialises everything, idle loop
│   ├── vga.c / .h      # VGA text-mode driver (80×25, colours, scrolling, printf)
│   ├── idt.c / .h      # Interrupt Descriptor Table setup, PIC remapping
│   ├── isr.asm         # ISR/IRQ stubs in assembly (push regs, call C handler)
│   ├── isr.c / .h      # C interrupt dispatcher, exception handler, IRQ dispatcher
│   ├── keyboard.c / .h # PS/2 keyboard driver using IRQ 1
│   ├── timer.c / .h    # PIT timer driver using IRQ 0 (1000 Hz)
│   ├── string.c / .h   # memset, memcpy, strlen, strcmp, strcpy (no libc)
│   └── port.h          # inb/outb inline wrappers (x86 port I/O)
├── linker.ld           # Memory layout — kernel loaded at 1 MB
├── Makefile            # Build, ISO creation, QEMU launch targets
└── README.md           # This file
```

---

## How x86 booting works

### 1. BIOS → Bootloader

When a PC powers on:

- The CPU starts in **real mode** (16-bit, 1 MB address space)
- The **BIOS** runs POST, then looks for a bootable device
- It loads the first 512 bytes (the **MBR**) from disk into address `0x7C00` and jumps there

We skip writing our own MBR because **GRUB** handles this for us.  
GRUB reads the partition table, finds our kernel file, and loads it.

### 2. The Multiboot standard

GRUB uses the **Multiboot specification** to find and load kernels.  
Our kernel must include a **multiboot header** — a magic number + flags in the first 8 KB.

```nasm
; boot/boot.asm
MBOOT_MAGIC    equ 0x1BADB002
MBOOT_FLAGS    equ 0x3           ; align + memory map
MBOOT_CHECKSUM equ -(MAGIC + FLAGS)

section .multiboot
    dd MBOOT_MAGIC
    dd MBOOT_FLAGS
    dd MBOOT_CHECKSUM
```

GRUB verifies `magic + flags + checksum == 0`. If it passes, GRUB:
- Loads our kernel into memory
- Switches the CPU to **32-bit protected mode**
- Sets `eax = 0x2BADB002` (confirmation magic)
- Sets `ebx` = pointer to a multiboot info struct (memory map, etc.)
- Jumps to our `_start` label

### 3. Setting up the stack

Before calling any C code we need a stack.  
C calling conventions require `esp` (stack pointer) to point to valid writable memory.

```nasm
section .bss
stack_bottom: resb 16384   ; 16 KB reserved
stack_top:

_start:
    mov esp, stack_top      ; stack grows downward
    call kernel_main
```

---

## Protected mode and memory

GRUB already puts us in **32-bit protected mode**, which means:

- We have a flat 4 GB address space
- Segmented memory is configured with a **GDT** (Global Descriptor Table) by GRUB
- We use segment selector `0x08` (code) and `0x10` (data) throughout

The kernel is linked to load at **1 MB (0x100000)** — below that is BIOS/real-mode territory.

```
linker.ld:
    . = 0x100000;       ← load address
    .text  { *(.multiboot) *(.text) }
    .rodata { ... }
    .data   { ... }
    .bss    { ... }
```

---

## VGA text mode (vga.c)

The simplest way to print to the screen is through the **VGA text buffer**.

- Physical address: `0xB8000`
- 80 columns × 25 rows = 2000 cells
- Each cell is **2 bytes**: `[attribute byte][character byte]`
- Attribute byte = `foreground_color | (background_color << 4)`

```c
#define VGA_BUFFER ((uint16_t *)0xB8000)

uint16_t entry = (uint8_t)character | ((uint8_t)color << 8);
VGA_BUFFER[row * 80 + col] = entry;
```

The hardware cursor is moved by writing to **I/O ports 0x3D4/0x3D5**.  
We write the row+col position in two 8-bit halves.

Features implemented:
- `\n` newline, `\r` carriage return, `\b` backspace
- Auto-scroll when reaching row 25
- 16 foreground + 16 background colours
- Minimal `vga_printf` supporting `%s %c %d %u %x`

---

## Interrupts (idt.c, isr.asm, isr.c)

Interrupts let the CPU respond to events (keyboard presses, timer ticks, faults).

### Interrupt Descriptor Table (IDT)

The IDT is an array of 256 **gate descriptors**.  
Each entry points to a handler function and specifies privilege level.

```c
typedef struct {
    uint16_t base_lo;   // low 16 bits of handler address
    uint16_t selector;  // kernel code segment (0x08)
    uint8_t  always0;
    uint8_t  flags;     // 0x8E = present, ring 0, 32-bit interrupt gate
    uint16_t base_hi;   // high 16 bits of handler address
} idt_entry_t;
```

We load the IDT with the `LIDT` instruction, passing a pointer+limit struct.

### ISR stubs (isr.asm)

When an interrupt fires, the CPU pushes registers automatically then jumps to our handler.  
But we need a consistent stack layout in C, so each ISR stub:

1. Pushes a dummy error code (for exceptions that don't push one)
2. Pushes the interrupt number
3. Jumps to `isr_common_stub`

`isr_common_stub` then does `pusha` (saves all GP registers), switches to the kernel data segment, and calls our C `isr_handler()`.

```nasm
%macro ISR_NOERR 1
isr%1:
    push byte 0       ; dummy error code
    push byte %1      ; interrupt number
    jmp isr_common_stub
%endmacro
```

### Exception vs IRQ

- **Exceptions (0–31)**: CPU-generated (division by zero, page fault, etc.)
- **IRQs (0–15)**: Hardware-generated via the **PIC** (Programmable Interrupt Controller)

By default, IRQs 0–15 are mapped to interrupt vectors 8–15 and 112–119 in the IDT — these **collide** with CPU exceptions.  
We remap the PIC so IRQs map to vectors **32–47** instead:

```c
outb(0x20, 0x11);   // start init: master PIC
outb(0xA0, 0x11);   // start init: slave PIC
outb(0x21, 0x20);   // master IRQs → vectors 0x20–0x27
outb(0xA1, 0x28);   // slave  IRQs → vectors 0x28–0x2F
```

After handling a hardware IRQ we must send an **End of Interrupt (EOI)** signal:

```c
outb(0x20, 0x20);           // EOI to master PIC
if (irq >= 8) outb(0xA0, 0x20); // EOI to slave PIC too
```

---

## Timer (timer.c)

The **PIT (Programmable Interval Timer, Intel 8253/8254)** fires IRQ 0 at a programmable rate.

```c
// Set to 1000 Hz (tick every 1 ms)
uint32_t divisor = 1193182 / 1000;
outb(0x43, 0x36);           // command: channel 0, square wave
outb(0x40, divisor & 0xFF); // low byte
outb(0x40, divisor >> 8);   // high byte
```

Our IRQ 0 handler simply increments a `ticks` counter.  
`timer_wait(ms)` busy-waits by comparing `ticks` to a target value.

---

## Keyboard (keyboard.c)

The PS/2 keyboard controller fires **IRQ 1** when a key is pressed or released.  
Reading port `0x60` gives the **scancode** — a hardware-specific byte for each key.

```
Key pressed  → scancode < 0x80
Key released → scancode | 0x80 (high bit set)
```

We translate scancodes to ASCII using a lookup table (US QWERTY layout).  
Shift is tracked as a flag — when it's held we use the shifted lookup table.

```c
static void keyboard_callback(registers_t *regs) {
    uint8_t scancode = inb(0x60);
    if (scancode & 0x80) return;  // key-up, ignore
    char c = shift_held ? scancode_shift[scancode] : scancode_map[scancode];
    if (c) vga_putchar(c);        // echo to screen
}
```

---

## Port I/O (port.h)

x86 has a separate **I/O address space** (64 KB) accessed with `IN`/`OUT` instructions.  
We wrap these as inline functions to avoid function call overhead:

```c
static inline uint8_t inb(uint16_t port) {
    uint8_t val;
    __asm__ volatile ("inb %1, %0" : "=a"(val) : "Nd"(port));
    return val;
}
```

---

## Build & run

### Requirements

| Tool | Purpose |
|------|---------|
| `i686-elf-gcc` | Cross-compiler targeting 32-bit x86 (no host OS libs) |
| `nasm` | Assembler for the `.asm` files |
| `qemu-system-i386` | Emulator to run the kernel |
| `grub-mkrescue` + `xorriso` | Only needed for ISO creation |

### Installing the cross-compiler

**Linux (Ubuntu/Debian):**
```bash
sudo apt install build-essential nasm qemu-system-x86 xorriso grub-pc-bin
# Then build i686-elf-gcc from source (OSDev wiki has a script)
# Or use: sudo apt install gcc-multilib (limited but quicker)
```

**macOS:**
```bash
brew install nasm qemu xorriso
# Cross-compiler: brew install i686-elf-gcc (if available) or build from source
```

**Windows (WSL2 recommended):**
```bash
# Run Ubuntu inside WSL2, then follow the Linux steps above
```

### Build commands

```bash
make          # compile to tinyos.bin
make iso      # build tinyos.iso (bootable CD image)
make run      # boot tinyos.bin directly in QEMU
make run-iso  # boot tinyos.iso in QEMU
make debug    # run with interrupt + CPU reset logging
make clean    # remove all build artifacts
```

### Running in QEMU

```
make run
```

QEMU opens a window showing the VGA screen.  
You should see the TinyOS banner, then you can type — every key echoes.

---

## What happens step by step at boot

```
Power on
  └─ BIOS POST
       └─ GRUB loads tinyos.bin into RAM at 0x100000
            └─ GRUB switches CPU to 32-bit protected mode
                 └─ _start (boot.asm)
                      ├─ sets esp = stack_top
                      └─ calls kernel_main()
                           ├─ vga_init()       → clears VGA buffer, sets colours
                           ├─ idt_init()       → fills IDT, remaps PIC, loads IDTR
                           ├─ timer_init(1000) → programs PIT for 1000 Hz
                           ├─ keyboard_init()  → installs IRQ 1 handler
                           ├─ sti             → enables hardware interrupts
                           └─ hlt loop (idle — IRQs wake us up)
```

---

## Extending TinyOS

Here are the natural next steps, ordered from easy to advanced:

| Feature | What to add |
|---------|------------|
| **Shell** | Read a line of input, parse commands, call functions |
| **Memory allocator** | Simple bump allocator or free-list over physical pages |
| **Paging** | Set up page directory/tables, enable CR0.PG, virtual memory |
| **File system** | Read a flat FAT12 ramdisk or write a trivial in-memory FS |
| **User mode** | Set up a TSS, switch to ring 3, system calls via `int 0x80` |
| **Multitasking** | Save/restore `registers_t` in a process table on timer IRQ |
| **ELF loader** | Parse an ELF binary and jump to its entry point |

Each of these builds directly on what's already here — the interrupt and VGA infrastructure stays the same.

---

## Running on real hardware

### Laptop

1. Build the ISO: `make iso`
2. Write it to a USB stick:  
   - Linux: `sudo dd if=tinyos.iso of=/dev/sdX bs=4M`
   - Windows: use **Rufus** (select "DD Image" mode)
3. Boot from USB (press F12/Del/Esc during POST to pick boot device)

### Raspberry Pi

The Raspberry Pi uses an ARM CPU, not x86.  
This kernel won't run on it directly — you'd need to:

- Replace `boot.asm` with ARM assembly (use `b` instead of `jmp`, `AARCH64` or `ARM32` target)
- Replace VGA driver with a UART (serial) driver — Pi has no VGA port
- Use the Pi's mailbox to get the framebuffer address if you want graphics
- Use a U-Boot or bare-metal entry point instead of GRUB

A minimal ARM/Pi port is a great next project once you understand this x86 version.

---

## License

MIT — use this however you like, attribution appreciated but not required.
