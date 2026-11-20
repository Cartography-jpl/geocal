"""Archive writes report a failed write (ported from cxx-python-skeleton, its
third review fix plan T2). /dev/full accepts open and fails every write with
"No space left on device". The archive is written through a symlink to it, so
the name can end in ".gz". Each case runs in its own process with a timeout:
a gzip write error used to hang at 100% CPU, and a small archive (written only
when the file is closed) used to "succeed"."""

import errno
import os
import subprocess
import sys
import textwrap
from pathlib import Path

import pytest
from fixtures.require_check import require_serialize

pytestmark = [
    require_serialize,
    pytest.mark.skipif(not Path("/dev/full").exists(), reason="needs /dev/full"),
]

_script = textwrap.dedent(
    """
    import sys
    from geocal_cxx import (GenericObjectMap, ImageCoordinate,
                             serialize_write, serialize_write_binary)
    fname, size, fmt = sys.argv[1], sys.argv[2], sys.argv[3]
    if size == "small":
        obj = ImageCoordinate(1, 2)
    else:
        obj = GenericObjectMap()
        for i in range(20000):
            obj[f"a{i}"] = ImageCoordinate(i, i)
    write = serialize_write if fmt == "xml" else serialize_write_binary
    try:
        write(fname, obj)
    except RuntimeError as e:
        print("RuntimeError:", e)
        sys.exit(3)
    sys.exit(0)
    """
)


def _run(fname: Path, size: str, fmt: str) -> subprocess.CompletedProcess:
    try:
        return subprocess.run(
            [sys.executable, "-c", _script, str(fname), size, fmt],
            # The tests check the exit status themselves.
            check=False,
            capture_output=True,
            text=True,
            timeout=60,
        )
    except subprocess.TimeoutExpired:
        pytest.fail("the write hung")


@pytest.mark.parametrize("size", ["small", "large"])
@pytest.mark.parametrize("fmt", ["xml", "bin"])
@pytest.mark.parametrize("ext", ["", ".gz"])
def test_serialize_write_full_disk(tmp_path, size, fmt, ext):
    fname = tmp_path / f"full.{fmt}{ext}"
    fname.symlink_to("/dev/full")
    r = _run(fname, size, fmt)
    assert r.returncode == 3, r.stdout + r.stderr
    assert "Trouble writing file" in r.stdout
    assert str(fname) in r.stdout
    # The system's text, in the locale's language (not always English).
    assert os.strerror(errno.ENOSPC) in r.stdout


@pytest.mark.parametrize("fmt", ["xml", "bin"])
def test_serialize_write_unopenable_file(tmp_path, fmt):
    fname = tmp_path / "no_such_dir" / f"t.{fmt}"
    r = _run(fname, "small", fmt)
    assert r.returncode == 3, r.stdout + r.stderr
    assert "Trouble opening file" in r.stdout
    assert str(fname) in r.stdout
    assert os.strerror(errno.ENOENT) in r.stdout
    assert not fname.parent.exists()
