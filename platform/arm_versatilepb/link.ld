ENTRY(_start)

SECTIONS
{
    . = 0x10000;

    .text   : { KEEP(*(.text.start)) *(.text*) }
    .rodata : { *(.rodata*) }
    .data   : { *(.data*) }
    .bss    : {
        . = ALIGN(4);
        __bss_start = .;
        *(.bss*) *(COMMON)
        . = ALIGN(4);
        __bss_end = .;
    }

    . = ALIGN(8);
    . += 0x4000;                    /* 16 KiB stack */
    _stack_top = .;
}
