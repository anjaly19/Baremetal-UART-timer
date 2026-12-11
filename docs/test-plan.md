# Test plan

## Scope

System-level tests of the firmware running in QEMU. A Python harness (`tests/qemu_dut.py`) starts QEMU, connects to the emulated UART over a TCP socket, sends command lines and checks the replies. The same 15 test cases run unchanged against both targets; only `--target arm|riscv` changes.

| | ARM | RISC-V |
|---|---|---|
| QEMU machine | `versatilepb`, ARM926EJ-S | `virt`, RV32 |
| UART | PL011 | NS16550A |
| Timer | SP804, 1 MHz | CLINT mtime, 10 MHz |

## How to run

```bash
make TARGET=arm && make TARGET=arm test
make TARGET=riscv && make TARGET=riscv test
```

Every test starts a fresh QEMU instance, so counters start at zero. The serial traffic of each test is saved to `build/test-logs/<target>/<test>.log`.

## Pass criteria

All test cases pass on both targets. Any failure fails the CI job. A test may not be skipped to make a build green.

## Protocol under test

Commands are sent as one line ending in `\n`; replies end in `\r\n`. Commands are upper-case and case-sensitive. Empty lines are ignored. Backspace (`0x08`) and DEL (`0x7F`) edit the current line. The longest accepted line is 63 characters.

## Test cases

| ID | Area | Steps | Expected result | Automated as |
|---|---|---|---|---|
| TC-01 | Boot / UART TX | Boot the firmware, read the first line | `READY <platform name>` | `test_tc01_boot_banner` |
| TC-02 | UART RX + TX | Send `PING` | `PONG` | `test_tc02_ping` |
| TC-03 | Identity | Send `VERSION`, `PLATFORM` | `VERSION x.y.z`; `PLATFORM <platform name>` | `test_tc03_identity` |
| TC-04 | Data integrity | `ECHO hello world`, `ECHO  two  spaces `, `ECHO` | Text returned exactly, including spaces; empty reply for no argument | `test_tc04_echo_round_trip` |
| TC-05 | Boundary: max length | Send a line of exactly 63 characters | Accepted and processed normally | `test_tc05_longest_accepted_line` |
| TC-06 | Argument parsing | `ADD` with positive, negative and limit values | Correct signed sum | `test_tc06_add_valid` (4 cases) |
| TC-07 | Error handling | `ADD` with missing, non-numeric, extra, overflowing arguments | `ERR ARG` or `ERR RANGE` | `test_tc07_add_invalid` (5 cases) |
| TC-08 | Computation | `CRC32 <text>` for 4 inputs including empty | Matches Python `zlib.crc32` | `test_tc08_crc32_matches_python` (4 cases) |
| TC-09 | Unknown input | `FROBNICATE`, lower-case `ping`, then `PING` | `ERR UNKNOWN` twice, then `PONG` | `test_tc09_unknown_command` |
| TC-10 | Boundary: too long | Send lines of 64, 65 and 300 characters, then `PING` | `ERR TOOLONG` each time, then `PONG` (interpreter recovers) | `test_tc10_line_too_long_rejected` (3 cases) |
| TC-11 | Line editing | `PINX<BS>G`, `PINX<DEL>G` | `PONG` both times | `test_tc11_backspace_editing` |
| TC-12 | Timer: counting | Send `TIME` twice, 50 ms apart | Both positive, second larger, difference below 5 s | `test_tc12_time_is_monotonic` |
| TC-13 | Timer: accuracy | Send `DELAY 100` | Guest-measured delay between 100 000 and 250 000 µs; host wall-clock at least 90 ms | `test_tc13_delay_accuracy` |
| TC-14 | State tracking | `PING`, `FOO`, `STATS`, a 64-character line, `STATS` | `commands=3 errors=1`, then `commands=5 errors=2` | `test_tc14_stats_counters` |
| TC-15 | UART stress | Send 20 `PING` lines in a single write | 20 `PONG` replies; `STATS` shows 21 commands and 106 bytes received | `test_tc15_back_to_back_burst` |

The 15 test cases expand to 27 pytest test items through parametrisation.

## Why these cases

- TC-05 and TC-10 are boundary-value tests around the 64-byte line buffer (63 accepted, 64, 65 and 300 rejected). TC-10 and TC-14 caught the bug described in `docs/debug-report.md`.
- TC-12 and TC-13 check the timer driver on two different tick rates (1 MHz and 10 MHz), so a wrong `PLAT_TICKS_PER_US` would fail on one platform.
- TC-08 compares against an independent implementation, so the firmware and test cannot share a mistake.
- TC-15 checks that a polled UART driver does not drop bytes when input arrives faster than commands are processed.

## Limitations

- QEMU does not model real UART timing, FIFO overruns or baud-rate errors. The baud-rate registers are programmed but have no effect in emulation.
- QEMU's timers follow the host clock, so TC-13 uses a generous upper bound to tolerate a busy CI runner.
- Interrupts are not used. A polled design is simpler to port; an interrupt-driven RX buffer would be a natural next step.
