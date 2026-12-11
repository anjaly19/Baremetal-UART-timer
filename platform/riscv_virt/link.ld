ENTRY(_start)

SECTIONS
{
    . = 0x80000000;                 /* start of RAM on QEMU virt */

    .text   : { KEEP(*(.text.start)) *(.text*) }
    .rodata : { *(.rodata*) *(.srodata*) }
    .data   : { *(.data*) *(.sdata*) }
    .bss    : {
        . = ALIGN(4);
        __bss_start = .;
        *(.bss*) *(.sbss*) *(COMMON)
        . = ALIGN(4);
        __bss_end = .;
    }

    . = ALIGN(16);
    . += 0x4000;                    /* 16 KiB stack */
    _stack_top = .;
}
