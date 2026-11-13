import inspect
import os
import time
import warnings
from pathlib import Path

import pytest
from fixtures.require_check import require_serialize

from geocal import (
    ImageCoordinate,
    SQLiteShelf,
    read_shelve,
    shelve_time_after,
    write_shelve,
)

# The sqlite shelve is deprecated (2026-11-09) and warns; these tests check
# that it still works. test_sqlite_deprecated checks the warning itself.
pytestmark = pytest.mark.filterwarnings(
    "ignore:The sqlite shelve .* is deprecated:FutureWarning"
)


def _line():
    """Line number of the caller."""
    return inspect.currentframe().f_back.f_lineno


@require_serialize
def test_sqlite_deprecated(isolated_dir):
    """Every way into the sqlite shelve gives a FutureWarning, which names
    the caller's line; the .xml and .bin forms give none."""
    # Each returns the line the call is on.
    calls = [
        lambda: (write_shelve("t.db:key", 1), _line())[1],
        lambda: (read_shelve("t.db:key"), _line())[1],
        lambda: (shelve_time_after("t.db:key", "t.db:key"), _line())[1],
        lambda: (SQLiteShelf("t.db").close(), _line())[1],
    ]
    for call in calls:
        with warnings.catch_warnings(record=True) as w:
            warnings.simplefilter("always")
            line = call()
        dep = [x for x in w if issubclass(x.category, FutureWarning)]
        # shelve_time_after opens the shelve once for each of its arguments.
        assert len(dep) in (1, 2)
        assert "sqlite shelve" in str(dep[0].message)
        # installcheck gives pytest a relative path, so compare resolved paths
        assert all(
            os.path.realpath(x.filename) == os.path.realpath(__file__)
            and x.lineno == line
            for x in dep
        )
    with warnings.catch_warnings():
        warnings.simplefilter("error")
        ic = ImageCoordinate(1, 2)
        write_shelve("t.xml", ic)
        write_shelve("t.bin", ic)
        assert read_shelve("t.xml").line == 1
        assert read_shelve("t.bin").sample == 2
        assert shelve_time_after("t.bin", "t.xml")


def test_sqlite_shelf(isolated_dir):
    try:
        os.remove("sqlite_shelf.db")
    except OSError:
        pass  # Ok if doesn't exist

    d = SQLiteShelf("sqlite_shelf.db")
    d["value1"] = 1
    time.sleep(0.1)
    d["value2"] = [1, 2, 3, "blah"]
    d["value3"] = 3
    d["value3"] = 4
    d["value4"] = 5
    del d["value4"]
    d.close()
    d = SQLiteShelf("sqlite_shelf.db", "r")
    assert d["value1"] == 1
    assert d["value2"] == [1, 2, 3, "blah"]
    assert d["value3"] == 4
    with pytest.raises(KeyError):
        d["value4"]
    with pytest.raises(RuntimeError):
        d["value4"] = 1
    # This should be close to 0.1 seconds. But don't depend on that for
    # a test, instead just say we are ordered
    # print d.update_time_unix("value2") - d.update_time_unix("value1")
    assert d.update_time_julian("value2") > d.update_time_julian("value1")
    assert shelve_time_after("sqlite_shelf.db:value2", "sqlite_shelf.db:value1")
    time.sleep(0.1)
    d.close()
    d = SQLiteShelf("sqlite_shelf.db", "r+")
    d.touch("value1")
    d.close()
    d = SQLiteShelf("sqlite_shelf.db", "r")
    assert d.update_time_julian("value1") > d.update_time_julian("value2")


def test_read_write_shelf(isolated_dir):
    try:
        os.remove("sqlite_shelf.db")
    except OSError:
        pass  # Ok if doesn't exist

    write_shelve("sqlite_shelf.db:value1", 1)
    write_shelve("sqlite_shelf.db:value1", 3)
    write_shelve("sqlite_shelf.db:value2", [1, 2, 3, "blah"])
    assert read_shelve("sqlite_shelf.db:value1") == 3
    assert read_shelve("sqlite_shelf.db:value2") == [1, 2, 3, "blah"]


@require_serialize
def test_read_write_xml(isolated_dir):
    try:
        os.remove("sqlite_shelf_test.xml")
    except OSError:
        pass  # Ok if doesn't exist

    ic = ImageCoordinate(10, 20)
    write_shelve("sqlite_shelf_test.xml", ic)
    ic2 = read_shelve("sqlite_shelf_test.xml")
    assert ic.line == pytest.approx(ic2.line)
    assert ic.sample == pytest.approx(ic2.sample)


@require_serialize
def test_read_write_bin(isolated_dir):
    ic = ImageCoordinate(10, 20)
    write_shelve("sqlite_shelf_test.bin", ic)
    ic2 = read_shelve("sqlite_shelf_test.bin")
    assert ic.line == pytest.approx(ic2.line)
    assert ic.sample == pytest.approx(ic2.sample)


@require_serialize
def test_extra_python_init_file(isolated_dir):
    # extra_python_init.py in the same directory as the file gets executed
    # before reading.
    os.mkdir("sub")
    with open("sub/extra_python_init.py", "w") as fh:
        fh.write("import builtins\nbuiltins._shelf_test_marker = 42\n")
    ic = ImageCoordinate(1, 2)
    write_shelve("sub/t.xml", ic)
    write_shelve("sub/t.bin", ic)
    import builtins

    for fn in ("sub/t.xml", "sub/t.bin"):
        if hasattr(builtins, "_shelf_test_marker"):
            del builtins._shelf_test_marker
        cwd = os.getcwd()
        assert read_shelve(fn).line == pytest.approx(1)
        assert builtins._shelf_test_marker == 42
        assert os.getcwd() == cwd
    del builtins._shelf_test_marker


def test_json_shelve(isolated_dir):
    pytest.importorskip("jsonpickle")
    write_shelve("t.json", {"a": [1, 2, 3]})
    assert read_shelve("t.json") == {"a": [1, 2, 3]}
    os.mkdir("sub")
    with open("sub/extra_python_init.py", "w") as fh:
        fh.write("pass\n")
    write_shelve("sub/t.json", [4, 5])
    assert read_shelve("sub/t.json") == [4, 5]


def test_json_shelve_non_string_keys(isolated_dir):
    """Non-string dict keys round trip (jsonpickle keys=True); without it
    they come back as strings."""
    pytest.importorskip("jsonpickle")
    val = {"a": [1, 2], 3: "int key", (1, 2): "tuple key"}
    write_shelve("t.json", val)
    assert read_shelve("t.json") == val
    # Still human readable json
    assert '"a": [' in Path("t.json").read_text()


def test_json_shelve_no_jsonpickle(isolated_dir, monkeypatch):
    import geocal.sqlite_shelf as ss

    monkeypatch.setattr(ss, "have_jsonpickle", False)
    with pytest.raises(RuntimeError, match="jsonpickle"):
        write_shelve("t.json", 1)
    with open("t.json", "w") as fh:
        fh.write("1")
    with pytest.raises(RuntimeError, match="jsonpickle"):
        read_shelve("t.json")


def test_shelf_extra_python_init_key(isolated_dir):
    import builtins

    os.mkdir("sub")
    write_shelve(
        "sub/s.db:_extra_python_init", "import builtins\nbuiltins._shelf_k = 7\n"
    )
    write_shelve("sub/s.db:v", [1, 2])
    assert read_shelve("sub/s.db:v") == [1, 2]
    assert builtins._shelf_k == 7
    del builtins._shelf_k


def test_shelf_python_objects_and_keys(isolated_dir):
    # Non-native types are pickled, native types stored as is.
    d = SQLiteShelf("s.db")
    d["a"] = {"x": (1, 2)}
    d["b"] = 2.5
    d["c"] = None
    d["d"] = b"abc"
    assert sorted(d.keys()) == ["a", "b", "c", "d"]
    assert d["a"] == {"x": (1, 2)}
    assert d["b"] == 2.5
    assert d["c"] is None
    assert isinstance(d.update_time("a"), str)
    with pytest.raises(KeyError):
        d.update_time("zz")
    with pytest.raises(KeyError):
        d.update_time_julian("zz")
    with pytest.raises(RuntimeError):
        len(d)
    with pytest.raises(RuntimeError):
        iter(d)
    d.close()
    d = SQLiteShelf("s.db", "r")
    with pytest.raises(RuntimeError):
        d.touch("a")
    with pytest.raises(RuntimeError):
        del d["a"]
    d.close()
    # Everything fails after close
    with pytest.raises(RuntimeError):
        d["a"]
    with pytest.raises(RuntimeError):
        d["a"] = 1
    with pytest.raises(RuntimeError):
        del d["a"]
    with pytest.raises(RuntimeError):
        d.keys()
    with pytest.raises(RuntimeError):
        d.update_time("a")
    with pytest.raises(RuntimeError):
        d.update_time_julian("a")
    with pytest.raises(RuntimeError):
        d.touch("a")


def test_shelve_time_after_files(isolated_dir):
    with open("f1", "w") as fh:
        fh.write("x")
    os.utime("f1", (1000, 1000))
    with open("f2", "w") as fh:
        fh.write("x")
    write_shelve("s.db:k", 1)
    # missing file or key => False
    assert not shelve_time_after("nonexistent", "f2")
    assert not shelve_time_after("s.db:nokey", "f2")
    assert shelve_time_after("f2", "f1")
    assert not shelve_time_after("f1", "f2")
    # shelf key is newer than 1970 files, file f2 is older than now
    assert shelve_time_after("s.db:k", "f1")
    assert not shelve_time_after("f1", "s.db:k")
