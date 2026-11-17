import builtins
import gzip
import os
from pathlib import Path

import pytest
from fixtures.require_check import require_serialize

from geocal import ImageCoordinate, read_shelve, shelve_time_after, write_shelve


@require_serialize
@pytest.mark.parametrize(
    "fname", ["t.xml", "t.bin", "t.xml.gz", "t.bin.gz", "sub/t.xml", "sub/t.bin.gz"]
)
def test_read_write(isolated_dir, fname):
    os.makedirs("sub", exist_ok=True)
    ic = ImageCoordinate(10, 20)
    write_shelve(fname, ic)
    ic2 = read_shelve(fname)
    assert ic.line == pytest.approx(ic2.line)
    assert ic.sample == pytest.approx(ic2.sample)
    if fname.endswith(".gz"):
        with gzip.open(fname) as fh:
            fh.read(1)


def test_sqlite_name_is_an_error(isolated_dir):
    """The sqlite shelve ("file.db:key") was removed in 2.0; the error says
    how to convert an old file."""
    for f in (
        lambda: write_shelve("t.db:key", 1),
        lambda: read_shelve("t.db:key"),
        lambda: shelve_time_after("t.db:key", "t.xml"),
    ):
        with pytest.raises(ValueError, match="removed in geocal 2.0"):
            f()


def test_unknown_extension(isolated_dir):
    with pytest.raises(ValueError, match="should end with"):
        write_shelve("t.txt", 1)
    with pytest.raises(ValueError, match="should end with"):
        read_shelve("t.db")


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
    import geocal.cxx_shelve as cs

    monkeypatch.setattr(cs, "have_jsonpickle", False)
    with pytest.raises(RuntimeError, match="jsonpickle"):
        write_shelve("t.json", 1)
    with open("t.json", "w") as fh:
        fh.write("1")
    with pytest.raises(RuntimeError, match="jsonpickle"):
        read_shelve("t.json")


def test_shelve_time_after(isolated_dir):
    with open("f1", "w") as fh:
        fh.write("x")
    os.utime("f1", (1000, 1000))
    with open("f2", "w") as fh:
        fh.write("x")
    # missing first file => False
    assert not shelve_time_after("nonexistent", "f2")
    assert shelve_time_after("f2", "f1")
    assert not shelve_time_after("f1", "f2")
    assert shelve_time_after("f1", "f1")
