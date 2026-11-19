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


# Batch 5: from the re-review of geocal 2.0's review pass 2 (decision 5).
# Each ran in a subprocess, since before the fix it read outside an array
# (returning numbers) or crashed.


def each_raises(code: str, *calls: str) -> None:
    for c in calls:
        code += (
            f"try:\n    {c}\nexcept RuntimeError:\n    pass\n"
            f"else:\n    raise SystemExit({c!r} + ' did not raise')\n"
        )
    r = subprocess.run(
        [sys.executable, "-c", code], capture_output=True, text=True, check=False
    )
    assert r.returncode == 0, r.stdout[-2000:] + r.stderr[-2000:]


def test_time_list_negative_index():
    each_raises(
        "import geocal\n"
        "v = geocal.Vector_Time()\n"
        "for i in range(3):\n"
        "    v.push_back(geocal.Time.time_j2000(i))\n"
        "t = geocal.MeasuredTimeTable(v)\n",
        "t.time_list(-1)",
        "t.time_list(t.size_time_list)",
    )


def test_rpc_image_coordinate_shapes(unit_test_data):
    each_raises(
        "import pickle, numpy as np, geocal\n"
        f"rpc = pickle.load(open({str(unit_test_data / 'rpc_example.pkl')!r}, 'rb'))\n",
        "rpc.image_coordinate(np.ones(3), np.ones(2000), np.ones(3))",
        "rpc.image_coordinate(np.ones((2, 3)), np.ones((2, 3)), np.ones((3, 3)))",
    )


def test_map_info_shapes():
    each_raises(
        "import numpy as np, geocal\n"
        "m = geocal.MapInfo(geocal.GeodeticConverter(), 0, 10, 10, 0, 10, 10)\n",
        "m.index_to_coordinate(np.ones(3), np.ones(3000))",
    )


def test_mapping_matrix_counts_and_diagnostic():
    # The Igc has no parameters: the diagnostic used to be swallowed by the
    # catch(...) of Ignore_igc_error_in_fit, then an empty vector was read
    each_raises(
        "import geocal\n"
        "rsm = geocal.Rsm(geocal.RsmRationalPolynomial(3, 3, 3, 3, 3, 3, 3, 3),"
        " geocal.GeodeticConverter())\n"
        "igc = geocal.RsmImageGroundConnection(rsm, geocal.SimpleDem(), None)\n",
        "rsm.mapping_matrix(igc, 0, 100, 3, 3, 3, True)",
        "rsm.mapping_matrix(igc, 0, 100, 0, 3, 3, False)",
    )
