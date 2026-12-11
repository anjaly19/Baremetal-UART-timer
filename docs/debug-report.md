# Debug report: 64-character command line corrupts the command counter

| | |
|---|---|
| Ticket | BM-9 |
| Found by | pytest: `test_tc10_line_too_long_rejected[64]` and `test_tc14_stats_counters`, failing on ARM and RISC-V in CI |
| Component | `common/cmd.c`, `readline()` |
| Severity | Medium: memory corruption triggered by 64 bytes sent over the UART |
| Status | Fixed |

## 1. Symptom

Sending a command line of exactly 64 characters should be rejected with `ERR TOOLONG`. Instead the firmware executed it, and the reply ended with a stray non-printable byte:

```
test_driver.py:68: AssertionError
  - ERR TOOLONG
  + BBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBB\x01
2 failed, 25 passed
```

`test_tc14_stats_counters` failed for the same reason. All 25 other tests passed, on both targets.

## 2. Narrowing it down

1. **Same failure on both targets.** ARM (PL011 UART, SP804 timer) and RISC-V (NS16550A, CLINT) failed identically, so the fault is in the portable code in `common/`, not in a platform layer.
2. **Only one length fails.** Lines of 63 characters were accepted (TC-05), and lines of 65 and 300 characters were correctly rejected (TC-10). Only exactly 64 failed. 64 is `CMD_LINE_MAX`, so the line buffer was the suspect.
3. **The stray byte is a clue.** `ECHO` prints its argument up to the first NUL. If the 64 characters filled the buffer and no NUL followed, the print ran on into the next object in memory. The extra byte was `0x01`, which looked like the lowest byte of a counter that had just been incremented from zero.
4. **Hypothesis:** the string terminator is written one byte past the end of `ctx.line`, into the field that follows it, `ctx.commands`.

## 3. Confirming with gdb

`scripts/repro_bug.py` starts QEMU paused with a gdb server, attaches `gdb-multiarch` and sends `PING`, `FOO`, `STATS` and then the 64-character line. It sets a watchpoint on `ctx.commands` that only stops when the value becomes 0, which the normal `ctx.commands++` never does.

```
(gdb) print &ctx.line[64]
$3 = 0x10a5c <ctx+64> ""
(gdb) print &ctx.commands
$4 = (uint32_t *) 0x10a5c <ctx+64>
(gdb) watch ctx.commands if ctx.commands == 0
Hardware watchpoint 1: ctx.commands

Old value = 3
New value = 0
readline () at common/cmd.c:80

#0  readline () at common/cmd.c:80
#1  0x0001046c in cmd_loop () at common/cmd.c:232

Instructions just executed (the last one is the store):
   0x10064 <readline+48>:  mov   r2, #0
   0x10068 <readline+52>:  strb  r2, [r3, r4]
=> 0x1006c <readline+56>:  mov   r0, r4
```

What this shows:

- `ctx.line[64]` and `ctx.commands` are the **same address**. `line` is 64 bytes, so index 64 is one past the end, and it is the first byte of `commands`.
- The counter went from 3 to 0 inside `readline()`, not in `cmd_loop()`.
- gdb reports line 80 because a watchpoint stops *after* the store completes. The store itself is line 79, `ctx.line[len] = '\0'`, compiled to `strb r2, [r3, r4]`.

The same session on RISC-V stops at the same source line, at the instruction `sb zero,0(a5)`.

## 4. Root cause

`readline()` accepted a character whenever `len < CMD_LINE_MAX`, so it stored up to 64 characters in a 64-byte buffer. It then wrote the terminating NUL at `ctx.line[len]`. With `len == 64` that write lands one byte past the buffer, on the least significant byte of `ctx.commands` (both targets are little-endian).

Consequences:

1. The counter's low byte is cleared (3 became 0), so `STATS` under-reports. `cmd_loop()` then increments it to 1.
2. The 64 characters have no NUL after them inside the buffer. The next bytes in memory are the counter, `0x01 0x00 ...`, so `ECHO` printed the line plus a `0x01`, then stopped at the counter's second byte.
3. The line should have been rejected, but was treated as valid.

Lines of 65 or more characters set `too_long` before the terminator is written, which is why only exactly 64 characters failed.

## 5. Fix

Reserve one byte for the terminator:

```diff
-        if (len < CMD_LINE_MAX) {
+        if (len < CMD_LINE_MAX - 1) {
             ctx.line[len++] = c;
```

The longest accepted line is now 63 characters, as documented in `cmd.h` and the test plan.

## 6. Verification

- `test_tc10_line_too_long_rejected[64]` and `test_tc14_stats_counters` now pass on both targets, with the other 25 tests, so all 27 pass.
- Running `scripts/repro_bug.py` after the fix reports that the watchpoint never fires.
- These two tests are the regression tests for this bug and stay in the suite.

## 7. Lessons

- The mistake was mixing up "buffer size" and "maximum characters". Boundary-value tests at 63, 64 and 65 characters caught it immediately; a test at only a single "too long" length would have missed it.
- Putting the buffer and the counters in one struct made the overflow silent: no crash, only a wrong counter. A watchpoint on the corrupted variable found the writer faster than reading the code.
- Possible hardening: place the buffer last in the struct, or add a guard value after it that is checked after each line.
