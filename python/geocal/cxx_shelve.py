# Reading and writing one object per file: C++ serialization (.xml or .bin,
# optionally gzipped) or jsonpickle (.json).
#
# GeoCal 1.x also had a sqlite shelve (SQLiteShelf, "file.db:key" names, and
# the shelve_dir program). That was removed in 2.0; convert old files with
# geocal 1.28, e.g. write_shelve("x.xml", read_shelve("file.db:key")).

from __future__ import annotations

import itertools
import os
import os.path
import stat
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

if have_jsonpickle:

    class _ReduceHandler(jsonpickle.handlers.BaseHandler):  # type: ignore[misc]
        """jsonpickle doesn't use __reduce__ for an object that has
        __getitem__ and append (it takes it for a list), and such a bound
        class has no python state, so it was written as an empty object
        (a TiePointCollection written to .json by tp_collect read back with
        no tie points). This writes and reads it through its __reduce__,
        as pickle does."""

        def flatten(self, obj: Any, data: dict[str, Any]) -> dict[str, Any]:
            f, args = obj.__reduce__()[:2]
            data["py/reduce_args"] = [
                self.context.flatten(f, reset=False),
                self.context.flatten(args, reset=False),
            ]
            return data

        def restore(self, data: dict[str, Any]) -> Any:
            f, args = (
                self.context.restore(v, reset=False) for v in data["py/reduce_args"]
            )
            return f(*args)

    for _c in vars(geocal_cxx).values():
        if (
            isinstance(_c, type)
            and jsonpickle.util.is_list_like(_c)
            and _c.__reduce__ is not object.__reduce__
        ):
            jsonpickle.handlers.register(_c, _ReduceHandler)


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

    Only read files you trust: reading one can run code from it (that
    extra_python_init.py, and the pickled python part of a python
    subclass of a C++ class in a .xml or .bin file, as with any pickle;
    a .json file can name any python class).

    Relative file names in the file are relative to its directory (see
    ArchivePath), without changing the current directory, which would
    affect every thread. extra_python_init.py runs in the current
    directory.
    """
    f = str(Path(fn))
    stype = _shelve_type(f)
    # Resolved as the C++ reads do: against the directory of an archive
    # being read (a nested read), otherwise the current directory.
    fdir = Path(geocal_cxx.ArchivePath(f, True).resolved).parent
    init = fdir / "extra_python_init.py"
    if init.exists():
        exec(init.read_text())  # noqa: S102
    # The C++ reads resolve the archive's own relative names against its
    # directory.
    if stype == "xml":
        return geocal_cxx.serialize_read_generic(f)
    if stype == "bin":
        return geocal_cxx.serialize_read_binary_generic(f)
    _require_jsonpickle()
    with geocal_cxx.archive_base_directory_scope(fdir):
        return jsonpickle.decode((fdir / Path(f).name).read_text(), keys=True)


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
        # Encode first, then write a temporary file and rename it, so a
        # failure leaves an existing file as it was (as the C++ writes do,
        # serialize_function.cc).
        # Relative file names in the pickles are written relative to the
        # file's directory, as in a .xml or .bin file.
        with geocal_cxx.archive_write_directory_scope(
            os.path.dirname(os.path.abspath(f))
        ):
            txt = jsonpickle.encode(val, keys=True)
        _write_replacing(f, txt)


_tmp_count = itertools.count()


def _write_replacing(fname: str, txt: str) -> None:
    """Write txt to fname through a temporary file in the same directory,
    renamed over fname when the write is done. The same rules as the C++
    archive writes: a symbolic link's target is replaced, a file that isn't
    a regular file (e.g., /dev/stdout) is written directly, a new file gets
    the usual permissions and a replaced file keeps its own."""
    dest = os.path.realpath(fname)
    if os.path.exists(dest) and not os.path.isfile(dest):
        with open(fname, "w") as fh:
            fh.write(txt)
        return
    tmp = f"{dest}.tmp{os.getpid()}_{next(_tmp_count)}"
    try:
        with open(tmp, "x") as fh:
            fh.write(txt)
        if os.path.exists(dest):
            os.chmod(tmp, stat.S_IMODE(os.stat(dest).st_mode))
        os.replace(tmp, dest)
    except BaseException:
        if os.path.exists(tmp):
            os.remove(tmp)
        raise
