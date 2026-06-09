#pragma once
#include <stdint.h>

/* Read a byte from an x86 I/O port */
static inline uint8_t inb(uint16_t port) {
    uint8_t val;
    __asm__ volatile ("inb %1, %0" : "=a"(val) : "Nd"(port));
    return val;
}

/* Write a byte to an x86 I/O port */
static inline void outb(uint16_t port, uint8_t val) {
    __asm__ volatile ("outb %0, %1" : : "a"(val), "Nd"(port));
}

/* Small delay — used after port writes to give hardware time to respond */
static inline void io_wait(void) {
    outb(0x80, 0);
}
