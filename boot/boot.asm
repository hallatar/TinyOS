; boot/boot.asm
; Multiboot header — tells GRUB this is a valid kernel, then jumps to kernel_main

MBOOT_MAGIC    equ 0x1BADB002
MBOOT_ALIGN    equ 1 << 0           ; align loaded modules on page boundaries
MBOOT_MEMINFO  equ 1 << 1           ; provide memory map
MBOOT_FLAGS    equ MBOOT_ALIGN | MBOOT_MEMINFO
MBOOT_CHECKSUM equ -(MBOOT_MAGIC + MBOOT_FLAGS)

section .multiboot
align 4
    dd MBOOT_MAGIC
    dd MBOOT_FLAGS
    dd MBOOT_CHECKSUM

; The kernel stack lives here — 16 KB reserved in BSS
section .bss
align 16
stack_bottom:
    resb 16384
stack_top:

section .text
global _start
extern kernel_main

_start:
    ; Set up the stack pointer
    mov esp, stack_top

    ; Call the C kernel — multiboot passes eax=magic, ebx=info struct
    push ebx
    push eax
    call kernel_main

    ; If kernel_main ever returns, hang here
.hang:
    cli
    hlt
    jmp .hang
