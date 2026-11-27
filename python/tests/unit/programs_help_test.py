# Smoke test: every program in python/bin starts up and prints its usage.
#
# Each program is run as "python <source tree>/python/bin/<prog> --help" with
# the source tree's python/ first in PYTHONPATH, so the programs and the
# geocal package under test are the ones in this source tree. Programs
# (msp_check starts fine without MSP, it only fails when it is given a file.)
import importlib.util
import os
import subprocess
import sys
from pathlib import Path

import pytest

python_dir = Path(__file__).resolve().parents[2]
bin_dir = python_dir / "bin"

# Programs that are VICAR tasks (parameters come from a TAE .pdf file, so they
# have no --help and can't be started without vicarb) and developer helper
# scripts. We can only check that these compile.
not_runnable = {
    "gtproj2": "VICAR task, parameters come from the .pdf file",
    "pan_sharpen": "VICAR task, parameters come from the .pdf file",
    "rpcorrsmfwd": "VICAR task, parameters come from the .pdf file",
    "sample_vicar_python": "VICAR task, parameters come from the .pdf file",
}

# Programs where the usage text is printed with no arguments, rather than
# --help
no_help_option: dict[str, str] = {}

# Known broken programs
broken: dict[str, str] = {}

# Programs that import an optional package (not a geocal dependency) at the
# top, so they can't start without it
needs_module = {
    "boost_nitf_glas_gfm": "pynitf",
    "boost_nitf_rsm": "pynitf",
    "mars_nest": "osgeo",
    "msp_check": "pynitf",
    "nitfinfo": "pynitf",
}


def all_programs():
    return sorted(
        p.name
        for p in bin_dir.iterdir()
        if p.is_file() and p.suffix != ".pdf" and p.name != "bin.am"
    )


def run_program(name, *args):
    env = dict(os.environ)
    env["PYTHONPATH"] = os.pathsep.join(
        [str(python_dir)] + ([env["PYTHONPATH"]] if env.get("PYTHONPATH") else [])
    )
    return subprocess.run(
        [sys.executable, str(bin_dir / name), *args],
        check=False,
        env=env,
        stdin=subprocess.DEVNULL,
        capture_output=True,
        text=True,
        timeout=120,
    )


def test_program_list():
    # The bin directory has programs. This also guards against the tables
    # above naming programs that don't exist.
    progs = set(all_programs())
    assert len(progs) > 40
    for d in (not_runnable, no_help_option, broken, needs_module):
        assert set(d) <= progs


@pytest.mark.parametrize("name", all_programs())
def test_help(name):
    if name in not_runnable:
        compile((bin_dir / name).read_text(), name, "exec")
        return
    if name in broken:
        pytest.skip("known broken, see test_help_" + name)
    if name in needs_module and importlib.util.find_spec(needs_module[name]) is None:
        pytest.skip(f"{name} needs {needs_module[name]}, which isn't installed")
    args = [] if name in no_help_option else ["--help"]
    r = run_program(name, *args)
    assert "Traceback" not in r.stderr, r.stderr
    assert r.returncode == 0, r.stderr
    assert "usage" in r.stdout.lower()
