"""System tests for the UART + timer driver. IDs match docs/test-plan.md."""
import re
import time
import zlib

import pytest

from qemu_dut import TARGETS

LINE_MAX_CHARS = 63   # buffer is 64 bytes including the terminator


def test_tc01_boot_banner(dut, target):
    """Firmware boots and announces itself on the UART."""
    assert dut.banner == f"READY {TARGETS[target]['platform']}"


def test_tc02_ping(dut):
    assert dut.command("PING") == "PONG"


def test_tc03_identity(dut, target):
    assert re.fullmatch(r"VERSION \d+\.\d+\.\d+", dut.command("VERSION"))
    assert dut.command("PLATFORM") == f"PLATFORM {TARGETS[target]['platform']}"


def test_tc04_echo_round_trip(dut):
    assert dut.command("ECHO hello world") == "hello world"
    assert dut.command("ECHO  two  spaces ") == " two  spaces "
    assert dut.command("ECHO") == ""


def test_tc05_longest_accepted_line(dut):
    line = "ECHO " + "A" * (LINE_MAX_CHARS - 5)
    assert len(line) == LINE_MAX_CHARS
    assert dut.command(line) == "A" * (LINE_MAX_CHARS - 5)


@pytest.mark.parametrize("a,b,expected", [(2, 3, "5"), (-7, 3, "-4"), (2147483647, -1, "2147483646"),
                                          (-2147483648, 0, "-2147483648")])
def test_tc06_add_valid(dut, a, b, expected):
    assert dut.command(f"ADD {a} {b}") == expected


@pytest.mark.parametrize("line,expected", [("ADD 1", "ERR ARG"), ("ADD x 2", "ERR ARG"),
                                           ("ADD 1 2 3", "ERR ARG"), ("ADD 2147483647 1", "ERR RANGE"),
                                           ("ADD 99999999999 1", "ERR ARG")])
def test_tc07_add_invalid(dut, line, expected):
    assert dut.command(line) == expected


@pytest.mark.parametrize("text", ["", "a", "123456789", "The quick brown fox jumps over the lazy dog"])
def test_tc08_crc32_matches_python(dut, text):
    expected = f"{zlib.crc32(text.encode()):08X}"
    assert dut.command(f"CRC32 {text}") == expected


def test_tc09_unknown_command(dut):
    assert dut.command("FROBNICATE") == "ERR UNKNOWN"
    assert dut.command("ping") == "ERR UNKNOWN"          # commands are case-sensitive
    assert dut.command("PING") == "PONG"                 # still alive


@pytest.mark.parametrize("length", [LINE_MAX_CHARS + 1, LINE_MAX_CHARS + 2, 300])
def test_tc10_line_too_long_rejected(dut, length):
    line = "ECHO " + "B" * (length - 5)
    assert len(line) == length
    assert dut.command(line) == "ERR TOOLONG"
    assert dut.command("PING") == "PONG"                 # interpreter recovered


def test_tc11_backspace_editing(dut):
    dut.send_raw(b"PINX\x08G\n")        # BS
    assert dut.read_line() == "PONG"
    dut.send_raw(b"PINX\x7fG\n")        # DEL
    assert dut.read_line() == "PONG"


def test_tc12_time_is_monotonic(dut):
    t1 = int(dut.command("TIME").split()[1])
    time.sleep(0.05)
    t2 = int(dut.command("TIME").split()[1])
    assert 0 < t1 < t2
    assert t2 - t1 < 5_000_000      # well under 5 s: timer not racing


def test_tc13_delay_accuracy(dut):
    wall = time.monotonic()
    reply = dut.command("DELAY 100", timeout=5.0)
    wall = time.monotonic() - wall
    m = re.fullmatch(r"DELAYED (\d+)", reply)
    assert m, reply
    elapsed_us = int(m.group(1))
    assert 100_000 <= elapsed_us <= 250_000    # never early; generous upper bound for CI jitter
    assert wall >= 0.09                        # the guest timer really ran at real-time speed


def test_tc14_stats_counters(dut):
    dut.command("PING")
    dut.command("FOO")                                   # error
    assert dut.command("STATS").startswith("STATS commands=3 errors=1 ")
    assert dut.command("ECHO " + "C" * 59) == "ERR TOOLONG"   # 64-char line: error
    assert dut.command("STATS").startswith("STATS commands=5 errors=2 ")


def test_tc15_back_to_back_burst(dut):
    dut.send_raw(b"PING\n" * 20)         # 100 bytes arrive at once
    assert [dut.read_line() for _ in range(20)] == ["PONG"] * 20
    reply = dut.command("STATS")
    assert reply.startswith("STATS commands=21 errors=0 rx_bytes=106")
