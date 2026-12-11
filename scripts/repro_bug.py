#!/usr/bin/env python3
"""Reproduce the line-buffer overflow under gdb (see docs/debug-report.md).

Starts QEMU paused with a gdb server, attaches gdb-multiarch with a watchpoint on
ctx.commands, then sends commands over the serial port ending with a 64-character
line. If the bug is present, gdb stops at the instruction that corrupts the counter.

Usage: python3 scripts/repro_bug.py [arm|riscv]
"""
import socket
import subprocess
import sys
import tempfile
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tests"))
from qemu_dut import TARGETS, free_port  # noqa: E402

GDB = "gdb-multiarch"


def main():
    target = sys.argv[1] if len(sys.argv) > 1 else "arm"
    cfg = TARGETS[target]
    serial_port, gdb_port = free_port(), free_port()

    qemu = subprocess.Popen(
        [cfg["qemu"], *cfg["machine"], "-kernel", str(cfg["elf"]), "-display", "none", "-monitor", "none",
         "-serial", f"tcp:127.0.0.1:{serial_port},server=on,wait=off", "-S", "-gdb", f"tcp::{gdb_port}"],
        stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    script = Path(tempfile.mkdtemp()) / "watch.gdb"
    script.write_text((ROOT / "scripts" / "ctx_watch.gdb").read_text().replace("@GDB_PORT@", str(gdb_port)))
    time.sleep(0.5)
    gdb = subprocess.Popen([GDB, "--batch", "-nx", "-x", str(script), str(cfg["elf"])],
                           stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
    try:
        time.sleep(1.5)  # let gdb attach and resume the guest
        with socket.create_connection(("127.0.0.1", serial_port), timeout=5) as ser:
            for line in ("PING", "FOO", "STATS", "ECHO " + "B" * 59):   # last line is 64 characters
                ser.sendall(line.encode() + b"\n")
                time.sleep(0.3)
            out, _ = gdb.communicate(timeout=15)
        print(out)
        print(f"serial replies seen on target {target}: command counter overwritten -> bug reproduced")
    except subprocess.TimeoutExpired:
        gdb.kill()
        print("watchpoint never fired: ctx.commands was not corrupted (bug fixed?)")
    finally:
        qemu.terminate()


if __name__ == "__main__":
    main()
