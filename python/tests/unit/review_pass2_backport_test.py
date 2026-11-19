# Fixes backported from geocal 2.0's review pass 2 (batch 4).
import os
import subprocess
import sys

import pytest

import geocal


def test_change_to_geodetic_without_map_info():
    # Crashed (null MapInfo); now an exception. In a subprocess, so a crash
    # is a test failure.
    code = (
        "import geocal\n"
        "for f in ('change_to_geodetic', 'change_to_geodetic360'):\n"
        "    try:\n"
        "        getattr(geocal.MemoryRasterImage(2, 2), f)()\n"
        "    except RuntimeError:\n"
        "        pass\n"
        "    else:\n"
        "        raise SystemExit(f + ' did not raise')\n"
    )
    r = subprocess.run(
        [sys.executable, "-c", code], capture_output=True, text=True, check=False
    )
    assert r.returncode == 0, r.stderr[-2000:]


class NoPickle:
    def __reduce__(self):
        raise RuntimeError("can't be pickled")


def test_failed_json_write_keeps_old_file(isolated_dir):
    pytest.importorskip("jsonpickle")
    geocal.write_shelve("x.json", [1, 2, 3])
    n = os.path.getsize("x.json")
    with pytest.raises(RuntimeError):
        geocal.write_shelve("x.json", NoPickle())
    assert os.path.getsize("x.json") == n
    assert geocal.read_shelve("x.json") == [1, 2, 3]
    os.chmod("x.json", 0o640)
    geocal.write_shelve("x.json", [4])
    assert os.stat("x.json").st_mode & 0o777 == 0o640
    assert sorted(os.listdir(".")) == ["x.json"]
