"""Relative file names in shelves (ArchivePath, Phase 8 step 8.7): resolved
against the shelve's directory without changing the current directory, and
saved relative to the directory of the shelve being written, for C++
objects, python subclasses of C++ classes (their pickled python part) and
.json files (pickles)."""

import os
import shutil

import pytest
from fixtures.require_check import require_serialize

from geocal import (
    ArchivePath,
    GdalImageGroundConnection,
    GdalRasterImage,
    KeplerOrbit,
    Orbit,
    SimpleDem,
    Time,
    archive_base_directory,
    archive_write_directory,
    read_shelve,
    write_shelve,
)


def test_archive_path(tmp_path, monkeypatch):
    monkeypatch.chdir(tmp_path)
    p = ArchivePath("run1/img.tif")
    assert p.written == "run1/img.tif"
    assert p.resolved == str(tmp_path / "run1/img.tif")
    # Not writing a file: the absolute path.
    assert p.save_name() == str(tmp_path / "run1/img.tif")
    assert ArchivePath.not_path("INP Instance: 2").save_name() == "INP Instance: 2"
    assert archive_base_directory() == ""
    assert archive_write_directory() == ""


class ImageOrbit(Orbit):
    """A python subclass of a C++ class holding an image: in a .xml or .bin
    file its python part is a pickle, written inside the file's write."""

    def __init__(self, fname):
        tm = Time.time_j2000(100.0)
        super().__init__(tm, tm + 10)
        self.korb = KeplerOrbit()
        self.img = GdalRasterImage(fname)

    def orbit_data(self, T):
        return self.korb.orbit_data(T)


@require_serialize
@pytest.mark.parametrize("ext", ["xml", "bin", "json"])
def test_shelve_moved(stereo_unit_test_data, tmp_path, monkeypatch, ext):
    """A C++ object (GdalRasterImage) and a python subclass holding one,
    written beside the image, then into another directory, then both
    directories moved together and read from another current directory.
    For .json, also GdalImageGroundConnection (a python subclass whose
    pickle names the file; in a .xml or .bin file only its C++ part is
    kept)."""
    monkeypatch.chdir(tmp_path)
    os.mkdir("run1")
    os.mkdir("run2")
    shutil.copy(stereo_unit_test_data / "10MAY21-1.tif", "run1/img.tif")
    objs = {"img": GdalRasterImage("run1/img.tif"), "orb": ImageOrbit("run1/img.tif")}
    if ext == "json":
        objs["igc"] = GdalImageGroundConnection("run1/img.tif", SimpleDem())
    expect = objs["img"].read(5, 6)

    def image(name, o):
        return o if name == "img" else o.image if name == "igc" else o.img

    for name, o in objs.items():
        write_shelve(f"run1/{name}.{ext}", o)
        o1 = read_shelve(f"run1/{name}.{ext}")
        assert image(name, o1).file_names[0] == "img.tif"
        if name == "igc":
            assert o1.fname == "img.tif"
        write_shelve(f"run2/{name}.{ext}", o1)
    os.mkdir("moved")
    shutil.move("run1", "moved/run1")
    shutil.move("run2", "moved/run2")
    monkeypatch.chdir("moved/run1")
    for name in objs:
        o2 = read_shelve(f"../run2/{name}.{ext}")
        assert os.getcwd() == str(tmp_path / "moved/run1")
        img2 = image(name, o2)
        if name == "igc":
            assert o2.fname == "../run1/img.tif"
        else:
            assert img2.file_names[0] == "../run1/img.tif"
        assert os.path.samefile(
            img2.resolved_file_names[0], tmp_path / "moved/run1/img.tif"
        )
        assert img2.read(5, 6) == expect
