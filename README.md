# Bare-metal UART and timer driver: ARM and RISC-V on QEMU

![CI](https://github.com/YOUR-USERNAME/baremetal-uart-timer-qemu/actions/workflows/ci.yml/badge.svg)

A small bare-metal driver in C for a UART and a timer, with startup code in assembly. It runs with no operating system and no libc on an emulated **ARM** board and an emulated **RISC-V** board. The RISC-V port was done by adding a platform layer only; the portable driver code was not touched. A Python harness drives the firmware over the emulated serial port, and GitHub Actions runs the full suite on both targets for every push.

| | ARM | RISC-V |
|---|---|---|
| QEMU machine | `versatilepb` (ARM926EJ-S) | `virt` (RV32IMAC) |
| UART | PL011 | NS16550A |
| Timer | SP804 (1 MHz) | CLINT `mtime` (10 MHz) |
| Toolchain | `arm-none-eabi-gcc` | `riscv64-unknown-elf-gcc` (rv32 flags) |
| Code size | about 2.6 KB | about 2.4 KB |

Everything runs in emulation; no physical boards were used.

## Architecture

```mermaid
flowchart TB
    T[Python test harness<br/>pytest] -->|serial over TCP| Q[QEMU]
    Q --> F[Firmware]
    subgraph F[Firmware]
        direction TB
        A[cmd.c: command interpreter] --> B[uart.c / timer.c: portable drivers]
        B --> C[platform.h: 8-function contract]
        C --> D1[platform/arm_versatilepb]
        C --> D2[platform/riscv_virt]
    end
```

```
.
├── common/                     # portable C: no hardware knowledge
│   ├── include/platform.h      # the contract a platform must implement
│   ├── uart.c  timer.c         # drivers
│   ├── cmd.c   fmt.c  main.c   # command interpreter, formatting, entry point
├── platform/
│   ├── arm_versatilepb/        # platform.c, start.S (ARM assembly), link.ld
│   └── riscv_virt/             # platform.c, start.S, link.ld
├── tests/                      # Python harness and 27 tests (15 test cases)
├── scripts/                    # gdb repro of the planted bug
├── docs/                       # test plan, debug report, porting guide, Jira tickets
└── .github/workflows/ci.yml
```

## Quick start

```bash
# Ubuntu / Debian
sudo apt install qemu-system-arm qemu-system-misc gcc-arm-none-eabi gcc-riscv64-unknown-elf make gdb-multiarch
pip install -r requirements.txt

make TARGET=arm       && make TARGET=arm test
make TARGET=riscv     && make TARGET=riscv test

make TARGET=arm run   # interactive: type PING and press Enter (exit with Ctrl-A, then X)
```

## Command protocol

One command per line (`\n`), replies end in `\r\n`.

| Command | Reply |
|---|---|
| `PING` | `PONG` |
| `VERSION` | `VERSION 1.0.0` |
| `PLATFORM` | `PLATFORM ARM-VERSATILEPB` or `PLATFORM RISCV32-VIRT` |
| `ECHO <text>` | the text |
| `ADD <a> <b>` | signed 32-bit sum, or `ERR ARG` / `ERR RANGE` |
| `CRC32 <text>` | CRC-32 as 8 hex digits |
| `TIME` | `TIME <microseconds since boot>` |
| `DELAY <ms>` | busy-waits, then `DELAYED <measured microseconds>` (1 to 5000 ms) |
| `STATS` | `STATS commands=N errors=N rx_bytes=N` |
| anything else | `ERR UNKNOWN`; lines over 63 characters give `ERR TOOLONG` |

## Porting to a new platform

The portable code only calls eight functions declared in `common/include/platform.h`. The RISC-V port added `platform/riscv_virt/` (UART and timer registers, startup assembly, linker script) and a `Makefile` branch, and changed nothing in `common/`. The differences between the two ports are in [docs/porting-guide.md](docs/porting-guide.md).

## Testing

The harness starts QEMU with the guest's serial port exposed as a TCP socket, waits for the boot banner, sends commands and checks each reply. It runs the same 15 test cases (27 pytest items) on both targets: boot banner, data integrity, argument parsing and errors, CRC against Python's `zlib`, boundary lengths, line editing, timer counting and accuracy, state counters and a burst of back-to-back input. See [docs/test-plan.md](docs/test-plan.md).

CI (`.github/workflows/ci.yml`) builds and tests both targets in parallel on every push and pull request, and uploads the firmware, link map and serial logs as artifacts.

## Debugging example

A deliberate off-by-one in the command line reader made the suite fail on both targets: a 64-character line was executed instead of rejected, and the command counter was silently reset. It was found by boundary tests, narrowed down by length, and located with a gdb watchpoint attached to QEMU's gdb server. Full write-up with the gdb session: [docs/debug-report.md](docs/debug-report.md). To repeat the session on the original buggy code, check out the commit before the fix and run `python3 scripts/repro_bug.py arm`.

To debug interactively: `make TARGET=arm debug`, then in another terminal `gdb-multiarch build/arm/firmware.elf -ex 'target remote :1234'`.

## Project tracking

Work was tracked in Jira (project `BM`): one epic, six stories, one bug. The ticket text is in [docs/jira-tickets.md](docs/jira-tickets.md) and commit messages reference the ticket keys.

## Limitations

- Emulation only: QEMU does not model real UART timing, FIFO overruns or baud-rate errors.
- The UART is polled; there are no interrupts. An interrupt-driven receive buffer is the natural next step.
- Timing tests allow for jitter because QEMU timers follow the host clock.
