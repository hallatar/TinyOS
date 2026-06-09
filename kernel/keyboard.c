#include "keyboard.h"
#include "isr.h"
#include "port.h"
#include "vga.h"

/* US QWERTY scancode set 1 → ASCII (shifted versions follow) */
static const char scancode_map[128] = {
    0,   27, '1','2','3','4','5','6','7','8','9','0','-','=','\b',
    '\t','q','w','e','r','t','y','u','i','o','p','[',']','\n',
    0,  'a','s','d','f','g','h','j','k','l',';','\'','`',
    0,  '\\','z','x','c','v','b','n','m',',','.','/', 0,
    '*', 0, ' '
};

static const char scancode_shift[128] = {
    0,   27, '!','@','#','$','%','^','&','*','(',')','_','+','\b',
    '\t','Q','W','E','R','T','Y','U','I','O','P','{','}','\n',
    0,  'A','S','D','F','G','H','J','K','L',':','"','~',
    0,  '|','Z','X','C','V','B','N','M','<','>','?', 0,
    '*', 0, ' '
};

static volatile char last_key = 0;
static int shift_held = 0;

static void keyboard_callback(registers_t *regs) {
    (void)regs;
    uint8_t scancode = inb(0x60);

    if (scancode == 0x2A || scancode == 0x36) { shift_held = 1; return; }
    if (scancode == 0xAA || scancode == 0xB6) { shift_held = 0; return; }

    if (scancode & 0x80) return;  /* key-up event, ignore */

    char c = shift_held ? scancode_shift[scancode] : scancode_map[scancode];
    if (c) {
        last_key = c;
        vga_putchar(c);   /* echo to screen */
    }
}

void keyboard_init(void) {
    irq_install_handler(1, keyboard_callback);
}

char keyboard_getchar(void) {
    char c = last_key;
    last_key = 0;
    return c;
}
