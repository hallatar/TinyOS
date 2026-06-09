#pragma once
#include <stdint.h>

/* Snapshot of all registers at the moment of an interrupt */
typedef struct {
    uint32_t ds;
    uint32_t edi, esi, ebp, esp, ebx, edx, ecx, eax;  /* pusha order */
    uint32_t int_no, err_code;
    uint32_t eip, cs, eflags, useresp, ss;             /* pushed by CPU */
} registers_t;

typedef void (*isr_t)(registers_t *);

void isr_install_handler(uint8_t n, isr_t handler);
void irq_install_handler(uint8_t irq, isr_t handler);

/* Called from isr.asm */
void isr_handler(registers_t *regs);
void irq_handler(registers_t *regs);
