"""Device-under-test wrapper: starts QEMU and talks to the emulated UART.

QEMU exposes the guest's serial port as a TCP socket (-serial tcp:...,server,wait).
With wait=on QEMU holds the guest until we connect, so the boot banner can never be
missed. Everything sent and received is logged for CI artifacts.
"""
import socket
import subprocess
import tempfile
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]

TARGETS = {
    "arm": {
        "qemu": "qemu-system-arm",
        "machine": ["-M", "versatilepb", "-cpu", "arm926"],
        "elf": ROOT / "build" / "arm" / "firmware.elf",
        "platform": "ARM-VERSATILEPB",
    },
    "riscv": {
        "qemu": "qemu-system-riscv32",
        "machine": ["-M", "virt", "-bios", "none"],
        "elf": ROOT / "build" / "riscv" / "firmware.elf",
        "platform": "RISCV32-VIRT",
    },
}


def free_port():
    with socket.socket() as s:
        s.bind(("127.0.0.1", 0))
        return s.getsockname()[1]


class Dut:
    def __init__(self, target, extra_qemu_args=()):
        if target not in TARGETS:
            raise ValueError(f"unknown target {target!r}")
        self.target = target
        self.cfg = TARGETS[target]
        self.extra = list(extra_qemu_args)
        self.log = []
        self.buf = b""
        self.sock = None
        self.proc = None
        self.banner = None
        self._stderr = tempfile.TemporaryFile()
        self._t0 = time.monotonic()

    # ---- lifecycle ----
    def start(self, connect_timeout=5.0):
        elf = self.cfg["elf"]
        if not elf.exists():
            raise FileNotFoundError(f"{elf} not found - run 'make TARGET={self.target}' first")
        port = free_port()
        cmd = [self.cfg["qemu"], *self.cfg["machine"], "-kernel", str(elf),
               "-display", "none", "-monitor", "none",
               "-serial", f"tcp:127.0.0.1:{port},server=on,wait=on", *self.extra]
        self._note("QEMU", " ".join(cmd))
        self.proc = subprocess.Popen(cmd, stdout=subprocess.DEVNULL, stderr=self._stderr)

        deadline = time.monotonic() + connect_timeout
        while True:
            if self.proc.poll() is not None:
                raise RuntimeError(f"QEMU exited early:\n{self._qemu_stderr()}")
            try:
                self.sock = socket.create_connection(("127.0.0.1", port), timeout=1.0)
                break
            except OSError:
                if time.monotonic() > deadline:
                    raise TimeoutError("could not connect to QEMU serial port")
                time.sleep(0.05)
        self.banner = self.read_line(timeout=5.0)
        return self

    def stop(self):
        if self.sock:
            self.sock.close()
        if self.proc and self.proc.poll() is None:
            self.proc.terminate()
            try:
                self.proc.wait(timeout=3)
            except subprocess.TimeoutExpired:
                self.proc.kill()

    def __enter__(self):
        return self.start()

    def __exit__(self, *exc):
        self.stop()

    # ---- serial I/O ----
    def send_raw(self, data: bytes):
        self._note("TX", repr(data))
        self.sock.sendall(data)

    def send_line(self, line: str):
        self.send_raw(line.encode("ascii") + b"\n")

    def read_line(self, timeout=2.0):
        """Return the next line from the device without its line ending."""
        deadline = time.monotonic() + timeout
        while b"\n" not in self.buf:
            remaining = deadline - time.monotonic()
            if remaining <= 0:
                raise TimeoutError(f"no complete line within {timeout}s; "
                                   f"partial data: {self.buf!r}\n{self._qemu_stderr()}")
            self.sock.settimeout(remaining)
            try:
                chunk = self.sock.recv(4096)
            except socket.timeout:
                continue
            if not chunk:
                raise ConnectionError("QEMU closed the serial connection")
            self.buf += chunk
        raw, self.buf = self.buf.split(b"\n", 1)
        line = raw.rstrip(b"\r").decode("ascii", errors="replace")
        self._note("RX", repr(line))
        return line

    def command(self, line: str, timeout=2.0):
        """Send one command line and return the single-line reply."""
        self.send_line(line)
        return self.read_line(timeout)

    # ---- logging ----
    def _note(self, kind, text):
        self.log.append(f"[{time.monotonic() - self._t0:8.3f}] {kind:4} {text}")

    def _qemu_stderr(self):
        try:
            self._stderr.seek(0)
            return self._stderr.read().decode(errors="replace")
        except ValueError:
            return ""

    def write_log(self, path: Path):
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text("\n".join(self.log) + "\n")
