/* ARM startup: runs first, prepares a C environment, then calls main(). */
    .section .text.start, "ax"
    .arm
    .global _start
_start:
    msr     cpsr_c, #0xD3           @ SVC mode, IRQ and FIQ masked
    ldr     sp, =_stack_top

    ldr     r0, =__bss_start        @ zero .bss
    ldr     r1, =__bss_end
    mov     r2, #0
1:  cmp     r0, r1
    strlo   r2, [r0], #4
    blo     1b

    bl      main
2:  b       2b                      @ main() should never return
