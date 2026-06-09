#include "isr.h"
#include "vga.h"
#include "port.h"

static isr_t isr_handlers[32];
static isr_t irq_handlers[16];

static const char *exception_msgs[] = {
    "Division by Zero",        "Debug",                    "Non-Maskable Interrupt",
    "Breakpoint",              "Overflow",                 "Bound Range Exceeded",
    "Invalid Opcode",          "Device Not Available",     "Double Fault",
    "Coprocessor Segment",     "Invalid TSS",              "Segment Not Present",
    "Stack-Segment Fault",     "General Protection Fault", "Page Fault",
    "Reserved",                "x87 FPU Error",            "Alignment Check",
    "Machine Check",           "SIMD FP Exception",        "Virtualization Exception",
    "Reserved","Reserved","Reserved","Reserved","Reserved","Reserved",
    "Reserved","Reserved","Reserved","Reserved","Reserved",
};

void isr_install_handler(uint8_t n, isr_t handler) {
    isr_handlers[n] = handler;
}

void irq_install_handler(uint8_t irq, isr_t handler) {
    irq_handlers[irq] = handler;
}

/* Called from isr_common_stub in isr.asm */
void isr_handler(registers_t *regs) {
    if (isr_handlers[regs->int_no]) {
        isr_handlers[regs->int_no](regs);
        return;
    }
    vga_set_color(VGA_COLOR_WHITE, VGA_COLOR_RED);
    vga_printf("\n[EXCEPTION %u] %s (err=0x%x)\n",
               regs->int_no, exception_msgs[regs->int_no], regs->err_code);
    vga_printf("  eip=0x%x  cs=0x%x  eflags=0x%x\n",
               regs->eip, regs->cs, regs->eflags);
    __asm__ volatile ("cli; hlt");
}

/* Called from irq_common_stub in isr.asm */
void irq_handler(registers_t *regs) {
    /* Acknowledge to the PIC(s) */
    if (regs->int_no >= 40)
        outb(0xA0, 0x20);   /* EOI to slave PIC */
    outb(0x20, 0x20);       /* EOI to master PIC */

    uint8_t irq = regs->int_no - 32;
    if (irq_handlers[irq])
        irq_handlers[irq](regs);
}
