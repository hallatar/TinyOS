#include "vga.h"
#include "port.h"
#include <stdarg.h>

/* VGA text mode: 80 columns x 25 rows, buffer starts at physical 0xB8000 */
#define VGA_WIDTH  80
#define VGA_HEIGHT 25
#define VGA_BUFFER ((uint16_t *)0xB8000)

static size_t   col, row;
static uint8_t  color;

static uint8_t make_color(vga_color_t fg, vga_color_t bg) {
    return fg | (bg << 4);
}

static uint16_t make_entry(char c, uint8_t attr) {
    return (uint16_t)c | ((uint16_t)attr << 8);
}

/* Move the hardware cursor to match our software position */
static void update_cursor(void) {
    uint16_t pos = row * VGA_WIDTH + col;
    outb(0x3D4, 14);
    outb(0x3D5, pos >> 8);
    outb(0x3D4, 15);
    outb(0x3D5, pos & 0xFF);
}

/* Scroll everything up one line when we hit the bottom */
static void scroll(void) {
    for (size_t y = 1; y < VGA_HEIGHT; y++)
        for (size_t x = 0; x < VGA_WIDTH; x++)
            VGA_BUFFER[(y - 1) * VGA_WIDTH + x] = VGA_BUFFER[y * VGA_WIDTH + x];

    for (size_t x = 0; x < VGA_WIDTH; x++)
        VGA_BUFFER[(VGA_HEIGHT - 1) * VGA_WIDTH + x] = make_entry(' ', color);

    row = VGA_HEIGHT - 1;
}

void vga_init(void) {
    color = make_color(VGA_COLOR_LIGHT_GREY, VGA_COLOR_BLACK);
    vga_clear();
}

void vga_set_color(vga_color_t fg, vga_color_t bg) {
    color = make_color(fg, bg);
}

void vga_clear(void) {
    for (size_t y = 0; y < VGA_HEIGHT; y++)
        for (size_t x = 0; x < VGA_WIDTH; x++)
            VGA_BUFFER[y * VGA_WIDTH + x] = make_entry(' ', color);
    col = row = 0;
    update_cursor();
}

void vga_putchar(char c) {
    if (c == '\n') {
        col = 0;
        if (++row >= VGA_HEIGHT) scroll();
    } else if (c == '\r') {
        col = 0;
    } else if (c == '\b') {
        if (col > 0) {
            col--;
            VGA_BUFFER[row * VGA_WIDTH + col] = make_entry(' ', color);
        }
    } else {
        VGA_BUFFER[row * VGA_WIDTH + col] = make_entry(c, color);
        if (++col >= VGA_WIDTH) {
            col = 0;
            if (++row >= VGA_HEIGHT) scroll();
        }
    }
    update_cursor();
}

void vga_puts(const char *str) {
    for (; *str; str++)
        vga_putchar(*str);
}

/* Minimal printf: supports %s %c %d %u %x */
void vga_printf(const char *fmt, ...) {
    va_list args;
    va_start(args, fmt);

    for (; *fmt; fmt++) {
        if (*fmt != '%') { vga_putchar(*fmt); continue; }
        fmt++;
        switch (*fmt) {
            case 's': {
                const char *s = va_arg(args, const char *);
                vga_puts(s ? s : "(null)");
                break;
            }
            case 'c':
                vga_putchar((char)va_arg(args, int));
                break;
            case 'd': {
                int v = va_arg(args, int);
                if (v < 0) { vga_putchar('-'); v = -v; }
                /* fall through to unsigned */
                char buf[12]; int i = 0;
                if (v == 0) { vga_putchar('0'); break; }
                while (v) { buf[i++] = '0' + v % 10; v /= 10; }
                while (i--) vga_putchar(buf[i]);
                break;
            }
            case 'u': {
                unsigned v = va_arg(args, unsigned);
                char buf[12]; int i = 0;
                if (v == 0) { vga_putchar('0'); break; }
                while (v) { buf[i++] = '0' + v % 10; v /= 10; }
                while (i--) vga_putchar(buf[i]);
                break;
            }
            case 'x': {
                unsigned v = va_arg(args, unsigned);
                const char *hex = "0123456789abcdef";
                char buf[8]; int i = 0;
                if (v == 0) { vga_puts("0"); break; }
                while (v) { buf[i++] = hex[v & 0xF]; v >>= 4; }
                while (i--) vga_putchar(buf[i]);
                break;
            }
            case '%':
                vga_putchar('%');
                break;
        }
    }
    va_end(args);
}
