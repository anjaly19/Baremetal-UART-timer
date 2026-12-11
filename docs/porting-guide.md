# Porting guide: adding a new platform

The portable code in `common/` only talks to hardware through the functions in `common/include/platform.h`. To support a new board, add a folder `platform/<name>/` containing:

| File | Purpose |
|---|---|
| `platform.c` | Implements the 8 functions in `platform.h` using the board's UART and timer registers |
| `platform_config.h` | Defines `PLAT_TICKS_PER_US`, the number of timer ticks per microsecond |
| `start.S` | Entry point: set the stack pointer, zero `.bss`, call `main()` |
| `link.ld` | Memory layout, `__bss_start`, `__bss_end`, `_stack_top` |

Then add a `TARGET` branch to the `Makefile` (cross-compiler prefix, architecture flags, QEMU command) and an entry in `tests/qemu_dut.py`. The portable drivers and all 27 tests stay untouched.

## What changed between the ARM and RISC-V ports

| | `arm_versatilepb` | `riscv_virt` |
|---|---|---|
| UART | PL011, 32-bit registers at `0x101F1000`, status in `UARTFR` | NS16550A, byte registers at `0x10000000`, status in `LSR` |
| Timer | SP804 down-counter, 1 MHz; `plat_timer_ticks()` inverts it | CLINT `mtime` up-counter, 10 MHz; low 32 bits read directly |
| `PLAT_TICKS_PER_US` | 1 | 10 |
| RAM base | `0x10000` (kernel loaded low) | `0x80000000` |
| Startup | `msr cpsr_c` to enter SVC mode, `ldr sp`, zero loop | park non-zero harts, `la sp`, zero loop |
| Compiler flags | `-mcpu=arm926ej-s -marm` | `-march=rv32imac_zicsr -mabi=ilp32 -mno-relax` |

Both platforms are 32-bit little-endian, so the portable code uses fixed-width types (`uint32_t`) everywhere and never assumes the width of `int` beyond 32 bits or the byte order of a multi-byte read from hardware.

## Checklist for a new port

1. Implement `platform.c` and make `READY <name>` appear on the console.
2. Run `make TARGET=<new> test`. TC-12 and TC-13 will fail if `PLAT_TICKS_PER_US` is wrong.
3. Add the target to the CI matrix.
