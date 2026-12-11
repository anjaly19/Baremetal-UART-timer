# Jira tickets

Project key `BM` (free Jira Cloud plan). `jira/tickets.csv` imports all of them at once (Jira settings > System > External system import > CSV). Create the epic first so it becomes BM-1, then link the stories and the bug to it with the Parent field.

Commits reference tickets in the message, for example `BM-6: Port driver to RISC-V`.

| Key | Type | Summary | Delivered in |
|---|---|---|---|
| BM-1 | Epic | Bare-metal UART and timer driver on ARM and RISC-V (QEMU) | all commits |
| BM-2 | Story | ARM startup code and linker script | ARM driver commit |
| BM-3 | Story | UART driver with platform abstraction | ARM driver commit |
| BM-4 | Story | Timer driver and delay API | ARM driver commit |
| BM-5 | Story | Command interpreter over UART | ARM driver commit |
| BM-6 | Story | Port driver to RISC-V by adding a platform layer only | RISC-V port commit |
| BM-7 | Story | Python test harness and test plan (15 cases) | Test harness commit |
| BM-8 | Story | GitHub Actions pipeline for both targets | CI commit |
| BM-9 | Bug | Bug: 64-character command line corrupts command counter | Fix commit |

## Ticket details

### BM-1: Bare-metal UART and timer driver on ARM and RISC-V (QEMU)

*Epic, priority High*

Deliver a portable C driver for a UART and a timer, with a thin platform layer, running on ARM (versatilepb) and RISC-V (virt) in QEMU, tested by an automated Python harness in CI.

Done when: both targets pass the full test suite in GitHub Actions and the debug report is written.

### BM-2: ARM startup code and linker script

*Story, priority High*

Write the ARM assembly startup (enter SVC mode, set stack, zero .bss, call main) and a linker script for QEMU versatilepb.

Acceptance criteria:
- Firmware builds with arm-none-eabi-gcc and no warnings
- Firmware boots in QEMU and reaches main()

### BM-3: UART driver with platform abstraction

*Story, priority High*

Implement a polled UART driver in common/ that only talks to hardware through platform.h; implement the PL011 platform layer.

Acceptance criteria:
- READY banner is printed at boot
- Bytes can be sent and received at full speed without loss

### BM-4: Timer driver and delay API

*Story, priority Medium*

Implement timer_ticks, timer_elapsed_us, timer_uptime_us and timer_delay_us/ms on top of a free-running counter. Must be correct across counter wrap-around.

Acceptance criteria:
- DELAY 100 reports 100 ms within tolerance
- No 64-bit division (no libgcc dependency)

### BM-5: Command interpreter over UART

*Story, priority Medium*

Line-based command interpreter: PING, VERSION, PLATFORM, ECHO, ADD, CRC32, TIME, DELAY, STATS. Backspace editing, 63-character line limit, ERR replies.

Acceptance criteria: behaviour matches the protocol in docs/test-plan.md

### BM-6: Port driver to RISC-V by adding a platform layer only

*Story, priority High*

Add platform/riscv_virt (NS16550A UART, CLINT mtime, startup, linker script) and a RISC-V target in the Makefile. No changes to common/.

Acceptance criteria:
- git diff for this ticket touches nothing under common/
- READY RISCV32-VIRT appears on boot

### BM-7: Python test harness and test plan (15 cases)

*Story, priority High*

Harness that starts QEMU, connects to the emulated serial port, sends commands and checks replies. Write the test plan in docs/test-plan.md with 15 test cases.

Acceptance criteria:
- make test TARGET=arm|riscv runs all cases
- Serial traffic of every test is logged

### BM-8: GitHub Actions pipeline for both targets

*Story, priority Medium*

Workflow with a build matrix (arm, riscv): install toolchains and QEMU, build, run the test suite, upload logs and firmware as artifacts.

Acceptance criteria: pipeline runs on every push and pull request and fails when any test fails

### BM-9: Bug: 64-character command line corrupts command counter

*Bug, priority High*

Symptom: a command line of exactly 64 characters is executed instead of returning ERR TOOLONG; reply ends with a stray 0x01 byte; STATS under-reports the command count. Fails on ARM and RISC-V.

Found by: test_tc10_line_too_long_rejected[64], test_tc14_stats_counters (CI red).

Root cause: off-by-one in readline(); NUL terminator written at ctx.line[64], the first byte of ctx.commands.

Fix: accept at most CMD_LINE_MAX - 1 characters.

See docs/debug-report.md.

