#pragma once
#include <stdint.h>

/* One entry in the Interrupt Descriptor Table */
typedef struct __attribute__((packed)) {
    uint16_t base_lo;   /* low 16 bits of handler address */
    uint16_t selector;  /* kernel code segment selector */
    uint8_t  always0;
    uint8_t  flags;     /* gate type, DPL, present bit */
    uint16_t base_hi;   /* high 16 bits of handler address */
} idt_entry_t;

/* Pointer loaded with LIDT instruction */
typedef struct __attribute__((packed)) {
    uint16_t limit;
    uint32_t base;
} idt_ptr_t;

void idt_init(void);
void idt_set_gate(uint8_t num, uint32_t base, uint16_t sel, uint8_t flags);
