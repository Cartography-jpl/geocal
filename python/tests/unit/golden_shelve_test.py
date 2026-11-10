"""Golden shelve files written by python (Phase 0 step 5 of
claude_documents/cpp_modernization_and_library_plan.md).

unit_test_data/golden/python/ has shelves written with the SWIG bindings:

* director_python_orbit.{xml,bin}: a python subclass of a C++ class
  (GoldenPythonOrbit, a SWIG director), and director_python_user.{xml,bin}:
  a C++ object (OrbitTimeShift) holding one. Phase 6 (nanobind) has to keep
  reading these.
* cxx_*.json: jsonpickle shelves of C++ objects. They store python pickles
  that name the geocal_swig.<module> modules, so they test that the module
  names keep working (the Phase 6 compatibility shim).
* cxx_*.db: the same objects in a sqlite shelve (deprecated, but files like
  this exist).

The C++ archives of every serializable class are in unit_test_data/golden/cxx
(lib/GeoCalCore/Implementation/golden_archive_test.cc).

Run with GEOCAL_GOLDEN_UPDATE=1 to rewrite the files (only for an intended
change, noted in RELEASE_NOTES_2.0.md).
"""

from __future__ import annotations

import os
import warnings
from collections.abc import Callable
from pathlib import Path
from typing import Any

import pytest
from fixtures.director_golden import GoldenPythonOrbit
from fixtures.require_check import require_serialize

from geocal import (
    KeplerOrbit,
    OrbitTimeShift,
    SimpleCamera,
    Time,
    distance,
    read_shelve,
    write_shelve,
)
from geocal.sqlite_shelf import have_jsonpickle

UPDATE = os.environ.get("GEOCAL_GOLDEN_UPDATE", "") not in ("", "0")

T_CHECK = Time.time_j2000(100.0) + 250.0


def check_orbit(a: Any, b: Any) -> None:
    assert type(a).__name__ == type(b).__name__
    assert str(a) == str(b)
    assert distance(a.position_cf(T_CHECK), b.position_cf(T_CHECK)) < 1e-6


def check_camera(a: Any, b: Any) -> None:
    assert str(a) == str(b)
    assert a.number_line(0) == b.number_line(0)
    assert a.number_sample(0) == b.number_sample(0)


# name -> (factory, check, formats)
OBJECTS: dict[str, tuple[Callable[[], Any], Callable[[Any, Any], None], list[str]]] = {
    "director_python_orbit": (
        lambda: GoldenPythonOrbit(2.0),
        check_orbit,
        ["xml", "bin"],
    ),
    "director_python_user": (
        lambda: OrbitTimeShift(GoldenPythonOrbit(2.0), 1.5),
        check_orbit,
        ["xml", "bin"],
    ),
    "cxx_kepler_orbit": (lambda: KeplerOrbit(), check_orbit, ["json", "db"]),
    "cxx_simple_camera": (lambda: SimpleCamera(), check_camera, ["json", "db"]),
}

CASES = [(name, ext) for name, (_, _, exts) in OBJECTS.items() for ext in exts]


def golden_name(golden: Path, name: str, ext: str) -> str:
    if ext == "db":
        return f"{golden / name}.db:obj"
    return str(golden / f"{name}.{ext}")


@pytest.fixture
def golden(unit_test_data: Path) -> Path:
    return unit_test_data / "golden" / "python"


def read_or_write(fname: str, factory: Callable[[], Any]) -> Any:
    with warnings.catch_warnings():
        # The sqlite shelve gives a FutureWarning (deprecated).
        warnings.simplefilter("ignore", FutureWarning)
        if UPDATE:
            if fname.endswith(":obj") and os.path.exists(fname[: -len(":obj")]):
                os.remove(fname[: -len(":obj")])
            write_shelve(fname, factory())
        return read_shelve(fname)


@require_serialize
@pytest.mark.parametrize("name,ext", CASES)
def test_golden_shelve_read(golden: Path, name: str, ext: str) -> None:
    if ext == "json" and not have_jsonpickle:
        pytest.skip("needs jsonpickle")
    factory, check, _ = OBJECTS[name]
    if UPDATE:
        golden.mkdir(parents=True, exist_ok=True)
    fname = golden_name(golden, name, ext)
    v = read_or_write(fname, factory)
    check(factory(), v)


@require_serialize
@pytest.mark.parametrize("name,ext", [c for c in CASES if c[1] in ("xml", "bin")])
def test_golden_shelve_rewrite(
    golden: Path, tmp_path: Path, name: str, ext: str
) -> None:
    # A golden object written again reads back the same
    factory, check, _ = OBJECTS[name]
    v = read_shelve(golden_name(golden, name, ext))
    fname = str(tmp_path / f"{name}.{ext}")
    write_shelve(fname, v)
    check(factory(), read_shelve(fname))


def test_golden_python_files_known(golden: Path) -> None:
    # Every file in the golden directory belongs to a case above
    if not golden.exists():
        pytest.skip("no golden directory")
    known = {f"{name}.{ext}" for name, ext in CASES}
    for f in golden.iterdir():
        assert f.name in known, f"Golden file {f.name} isn't used by a test"
