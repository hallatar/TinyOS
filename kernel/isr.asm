; kernel/isr.asm
; Interrupt Service Routine stubs — one per CPU exception (0-31) and
; hardware IRQ (0-15, mapped to vectors 32-47).
;
; Each stub:
;   1. Pushes a dummy error code (for exceptions that don't push one)
;   2. Pushes the interrupt number
;   3. Jumps to the common handler

global isr_common_stub
global irq_common_stub
extern isr_handler
extern irq_handler

; ---------- macro helpers ----------
%macro ISR_NOERR 1
global isr%1
isr%1:
    cli
    push byte 0        ; dummy error code
    push byte %1
    jmp isr_common_stub
%endmacro

%macro ISR_ERR 1
global isr%1
isr%1:
    cli
    push byte %1       ; CPU already pushed real error code
    jmp isr_common_stub
%endmacro

%macro IRQ 2
global irq%1
irq%1:
    cli
    push byte 0
    push byte %2
    jmp irq_common_stub
%endmacro

; ---------- CPU exceptions ----------
ISR_NOERR  0   ; Divide by zero
ISR_NOERR  1   ; Debug
ISR_NOERR  2   ; Non-maskable interrupt
ISR_NOERR  3   ; Breakpoint
ISR_NOERR  4   ; Overflow
ISR_NOERR  5   ; Bound range exceeded
ISR_NOERR  6   ; Invalid opcode
ISR_NOERR  7   ; Device not available
ISR_ERR    8   ; Double fault        (has error code)
ISR_NOERR  9   ; Coprocessor segment overrun
ISR_ERR   10   ; Invalid TSS         (has error code)
ISR_ERR   11   ; Segment not present (has error code)
ISR_ERR   12   ; Stack-segment fault (has error code)
ISR_ERR   13   ; General protection  (has error code)
ISR_ERR   14   ; Page fault          (has error code)
ISR_NOERR 15
ISR_NOERR 16   ; x87 FPU error
ISR_ERR   17   ; Alignment check     (has error code)
ISR_NOERR 18   ; Machine check
ISR_NOERR 19   ; SIMD FP exception
ISR_NOERR 20
ISR_NOERR 21
ISR_NOERR 22
ISR_NOERR 23
ISR_NOERR 24
ISR_NOERR 25
ISR_NOERR 26
ISR_NOERR 27
ISR_NOERR 28
ISR_NOERR 29
ISR_NOERR 30
ISR_NOERR 31

; ---------- Hardware IRQs ----------
IRQ  0, 32
IRQ  1, 33
IRQ  2, 34
IRQ  3, 35
IRQ  4, 36
IRQ  5, 37
IRQ  6, 38
IRQ  7, 39
IRQ  8, 40
IRQ  9, 41
IRQ 10, 42
IRQ 11, 43
IRQ 12, 44
IRQ 13, 45
IRQ 14, 46
IRQ 15, 47

; ---------- Common ISR stub ----------
; Stack on entry: [error_code] [int_num] [eip] [cs] [eflags]
isr_common_stub:
    pusha                   ; save general-purpose registers
    mov ax, ds
    push eax                ; save data segment
    mov ax, 0x10            ; load kernel data segment
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    call isr_handler        ; C handler receives pointer to registers on stack
    pop eax                 ; restore data segment
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    popa
    add esp, 8              ; discard int_num and error_code
    sti
    iret

; ---------- Common IRQ stub ----------
irq_common_stub:
    pusha
    mov ax, ds
    push eax
    mov ax, 0x10
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    call irq_handler
    pop eax
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    popa
    add esp, 8
    sti
    iret
