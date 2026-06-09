#include "timer.h"
#include "isr.h"
#include "port.h"

#define PIT_CHANNEL0  0x40
#define PIT_COMMAND   0x43
#define PIT_BASE_HZ   1193182

static volatile uint32_t ticks = 0;

static void timer_callback(registers_t *regs) {
    (void)regs;
    ticks++;
}

void timer_init(uint32_t hz) {
    irq_install_handler(0, timer_callback);

    uint32_t divisor = PIT_BASE_HZ / hz;
    /* Command: channel 0, lobyte/hibyte, square wave, binary */
    outb(PIT_COMMAND, 0x36);
    outb(PIT_CHANNEL0, divisor & 0xFF);
    outb(PIT_CHANNEL0, (divisor >> 8) & 0xFF);
}

uint32_t timer_ticks(void) {
    return ticks;
}

void timer_wait(uint32_t ms) {
    uint32_t end = ticks + ms;
    while (ticks < end)
        __asm__ volatile ("hlt");
}
