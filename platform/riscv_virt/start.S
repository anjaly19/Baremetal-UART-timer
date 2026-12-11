/* RISC-V startup: park extra harts, set up stack, zero .bss, call main(). */
    .section .text.start, "ax"
    .global _start
_start:
    csrw    mie, zero               # no interrupts
    csrr    t0, mhartid
    bnez    t0, park                # only hart 0 runs

    la      sp, _stack_top

    la      t0, __bss_start         # zero .bss
    la      t1, __bss_end
1:  bgeu    t0, t1, 2f
    sw      zero, 0(t0)
    addi    t0, t0, 4
    j       1b

2:  call    main
park:
    wfi
    j       park
