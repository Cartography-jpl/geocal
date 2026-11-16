import os
import sys
from pathlib import Path

import pytest

# Add source to path. For some reason pytest can miss this even if we
# have this installed editable with a --prefix pip install (probably
# some weird PYTHONPATH interaction not worth tracking down when we can
# just work around it).
sys.path.append(str(Path(os.path.dirname(__file__)).parent))

# Short hand for marking as unconditional skipping. Good for tests we
# don't normally run, but might want to comment out for a specific debugging
# reason.
skip = pytest.mark.skip

# Marker for long tests. Only run with --run-long
long_test = pytest.mark.long_test

# Marker for tests that need a human (interactive plt.show() windows etc.), or
# are otherwise only for manual debugging. Only run with --run-manual
manual = pytest.mark.manual


# Don't normally run this. It is common for the matlab license server to
# be down for brief periods, and this can cause unit tests to fail. We
# only need to run this when we are explicitly looking at matlab.
# Also mark tests that take a long time to run, we don't normally run
# these.
def pytest_addoption(parser):
    parser.addoption("--run-matlab", action="store_true", help="run matlab tests")
    parser.addoption("--run-long", action="store_true", help="run long tests")
    parser.addoption(
        "--run-manual",
        action="store_true",
        help="run manual tests (interactive display etc.)",
    )
    parser.addoption(
        "--recreate-isis-test-data",
        action="store_true",
        help="have the tests that use the isis_cube fixture recreate their ISIS "
        "cubes from the PDS data (slow, needs ISIS and the /raid data) instead "
        "of using the saved cubes",
    )


def pytest_collection_modifyitems(config, items):
    if not config.getoption("--run-matlab"):
        skip_matlab = pytest.mark.skip(reason="need --run-matlab option to run")
        for item in items:
            if "matlab" in item.keywords:
                item.add_marker(skip_matlab)
    if not config.getoption("--run-long"):
        skip_long_test = pytest.mark.skip(reason="need --run-long option to run")
        for item in items:
            if "long_test" in item.keywords:
                item.add_marker(skip_long_test)
    if not config.getoption("--run-manual"):
        skip_manual = pytest.mark.skip(reason="need --run-manual option to run")
        for item in items:
            if "manual" in item.keywords:
                item.add_marker(skip_manual)


# ------------------------------------------
# Includes fixtures, made available to all tests.
# ------------------------------------------

pytest_plugins = [
    "fixtures.dir_fixture",
    "fixtures.igc_fixture",
    "fixtures.misc_fixture",
    "fixtures.rsm_fixture",
    "fixtures.vicar_fixture",
]
