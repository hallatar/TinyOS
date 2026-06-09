#include "vga.h"
#include "idt.h"
#include "isr.h"
#include "keyboard.h"
#include "timer.h"

/* Entry point called from boot.asm after the multiboot header is verified */
void kernel_main(uint32_t mb_magic, void *mb_info) {
    (void)mb_info;

    vga_init();

    /* Banner */
    vga_set_color(VGA_COLOR_LIGHT_CYAN, VGA_COLOR_BLACK);
    vga_puts("  _____ _             ___  ____  \n");
    vga_puts(" |_   _(_)_ __  _   |/ _ \\/ ___| \n");
    vga_puts("   | | | | '_ \\| | | | | | \\___  \\\n");
    vga_puts("   | | | | | | | |_| | |_| |___) |\n");
    vga_puts("   |_| |_|_| |_|\\__, |\\___/|____/ \n");
    vga_puts("                 |___/              \n");

    vga_set_color(VGA_COLOR_LIGHT_GREY, VGA_COLOR_BLACK);
    vga_puts("\n  A tiny x86 OS built from scratch\n");
    vga_puts("  ─────────────────────────────────\n\n");

    /* Validate multiboot magic */
    if (mb_magic != 0x2BADB002) {
        vga_set_color(VGA_COLOR_LIGHT_RED, VGA_COLOR_BLACK);
        vga_puts("[WARN] Not loaded by a Multiboot-compliant bootloader!\n");
        vga_set_color(VGA_COLOR_LIGHT_GREY, VGA_COLOR_BLACK);
    }

    /* Subsystem init */
    vga_set_color(VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK);
    vga_puts("[OK] ");
    vga_set_color(VGA_COLOR_LIGHT_GREY, VGA_COLOR_BLACK);
    vga_puts("IDT initialised\n");
    idt_init();

    vga_set_color(VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK);
    vga_puts("[OK] ");
    vga_set_color(VGA_COLOR_LIGHT_GREY, VGA_COLOR_BLACK);
    vga_puts("PIT timer at 1000 Hz\n");
    timer_init(1000);

    vga_set_color(VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK);
    vga_puts("[OK] ");
    vga_set_color(VGA_COLOR_LIGHT_GREY, VGA_COLOR_BLACK);
    vga_puts("Keyboard driver ready\n");
    keyboard_init();

    __asm__ volatile ("sti");   /* enable interrupts */

    vga_set_color(VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK);
    vga_puts("[OK] ");
    vga_set_color(VGA_COLOR_LIGHT_GREY, VGA_COLOR_BLACK);
    vga_puts("Interrupts enabled\n\n");

    vga_set_color(VGA_COLOR_LIGHT_CYAN, VGA_COLOR_BLACK);
    vga_puts("TinyOS ready. Type below:\n");
    vga_puts("─────────────────────────\n");
    vga_set_color(VGA_COLOR_WHITE, VGA_COLOR_BLACK);

    /* Simple read-echo loop — keyboard driver already echoes each character;
       this just keeps the kernel alive */
    while (1)
        __asm__ volatile ("hlt");
}
