import os
from pathlib import Path

import pytest

from qemu_dut import ROOT, TARGETS, Dut


def pytest_addoption(parser):
    parser.addoption("--target", default=os.environ.get("TARGET", "arm"),
                     choices=sorted(TARGETS), help="which platform build to test")


@pytest.fixture(scope="session")
def target(request):
    return request.config.getoption("--target")


@pytest.fixture
def dut(target, request):
    """A freshly booted QEMU instance for every test, so counters start from zero."""
    device = Dut(target)
    try:
        device.start()
        yield device
    finally:
        device.stop()
        device.write_log(ROOT / "build" / "test-logs" / target / f"{request.node.name}.log")
