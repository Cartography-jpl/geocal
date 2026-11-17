# Reading and writing one object per file: C++ serialization (.xml or .bin,
# optionally gzipped) or jsonpickle (.json).
#
# GeoCal 1.x also had a sqlite shelve (SQLiteShelf, "file.db:key" names, and
# the shelve_dir program). That was removed in 2.0; convert old files with
# geocal 1.28, e.g. write_shelve("x.xml", read_shelve("file.db:key")).

from __future__ import annotations

import os
import os.path
from pathlib import Path
from typing import Any

import geocal_cxx

# Allow jsonpickle to be used, if available.
try:
    import jsonpickle  # type: ignore

    have_jsonpickle = True
    jsonpickle.set_encoder_options(
        "json", sort_keys=True, indent=4, separators=(",", ": ")
    )
except ImportError:
    have_jsonpickle = False


def _shelve_type(f: str) -> str:
    """Return "xml", "bin" or "json" for a shelve file name, or raise a
    ValueError. .xml and .bin can have .gz added."""
    for ext in ("xml", "bin"):
        if f.endswith((f".{ext}", f".{ext}.gz")):
            return ext
    if f.endswith(".json"):
        return "json"
    if ":" in f:
        raise ValueError(
            f'"{f}" names a sqlite shelve ("file.db:key"), which was removed in '
            'geocal 2.0. Convert it with geocal 1.28, e.g. write_shelve("x.xml", '
            f'read_shelve("{f}")), and use the .xml, .bin or .json file.'
        )
    raise ValueError(
        f'Shelve file "{f}" should end with .xml, .bin (either with .gz added) or .json'
    )


def _require_jsonpickle() -> None:
    if not have_jsonpickle:
        raise RuntimeError(
            "Use of .json file requires jsonpickle package to be installed"
        )


def read_shelve(fn: str | os.PathLike[str]) -> Any:
    """Read the object in a shelve file. The file name should be of the form
    file_name.xml or file_name.bin (C++ serialization, in text or binary
    form; either can have .gz added), or file_name.json (jsonpickle).

    The C++ serialization files can also be read and written by C++
    programs, and the .xml and .json files are human readable.

    It can be useful to execute python code before reading a file, e.g.,
    to import python modules that define classes in the file. If the file
    "extra_python_init.py" is found in the same directory as the file, we
    execute it first.

    Because we often use relative names for files, we first chdir to
    the same directory as the file (if different than the current one).
    We change back to the current directory when done.
    """
    f = str(Path(fn))
    stype = _shelve_type(f)
    dirn, fb = os.path.split(f)
    curdir = os.getcwd()
    try:
        if dirn:
            os.chdir(dirn)
        if os.path.exists("extra_python_init.py"):
            exec(Path("extra_python_init.py").read_text())  # noqa: S102
        if stype == "xml":
            return geocal_cxx.serialize_read_generic(fb)
        if stype == "bin":
            return geocal_cxx.serialize_read_binary_generic(fb)
        _require_jsonpickle()
        return jsonpickle.decode(Path(fb).read_text(), keys=True)
    finally:
        os.chdir(curdir)


def shelve_time_after(f1n: str | os.PathLike[str], f2n: str | os.PathLike[str]) -> bool:
    """Return True if the file f1 was modified at or after the file f2.
    It is ok if f1 doesn't exist, in that case always return False."""
    f1 = str(Path(f1n))
    f2 = str(Path(f2n))
    for f in (f1, f2):
        if ":" in f and not os.path.exists(f):
            _shelve_type(f)
    if not os.path.exists(f1):
        return False
    return os.path.getmtime(f1) >= os.path.getmtime(f2)


def write_shelve(fn: str | os.PathLike[str], val: Any) -> None:
    """Write val to a shelve file, replacing the file if it exists. The file
    name should be of the form file_name.xml or file_name.bin (C++
    serialization, in text or binary form; either can have .gz added), or
    file_name.json (jsonpickle). See read_shelve.
    """
    f = str(Path(fn))
    stype = _shelve_type(f)
    if stype == "xml":
        geocal_cxx.serialize_write(f, val)
    elif stype == "bin":
        geocal_cxx.serialize_write_binary(f, val)
    else:
        _require_jsonpickle()
        with open(f, "w") as fh:
            fh.write(jsonpickle.encode(val, keys=True))
