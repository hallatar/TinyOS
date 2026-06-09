/* linker.ld — tells the linker how to lay out our kernel in memory
 *
 * GRUB loads the kernel at 1 MB (0x100000). The multiboot header must
 * appear in the first 8 KB of the image so GRUB can find it.
 */

ENTRY(_start)

SECTIONS {
    . = 0x100000;               /* load address: 1 MB */

    .text ALIGN(4K) : {
        *(.multiboot)           /* multiboot header must come first */
        *(.text)
    }

    .rodata ALIGN(4K) : {
        *(.rodata*)
    }

    .data ALIGN(4K) : {
        *(.data)
    }

    .bss ALIGN(4K) : {
        *(COMMON)
        *(.bss)
    }
}
