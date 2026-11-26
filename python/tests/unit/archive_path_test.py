"""Relative file names in shelves (ArchivePath, Phase 8 step 8.7): resolved
against the shelve's directory without changing the current directory, and
saved relative to the directory of the shelve being written, for C++
objects, python subclasses of C++ classes (their pickled python part) and
.json files (pickles)."""

import copy
import os
import pickle
import shutil

import jsonpickle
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
    mmap_file,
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


@pytest.mark.parametrize(
    "p, written",
    [
        # A path: a top level pickle saves the absolute name.
        (lambda: ArchivePath("run1/img.tif", True), "{d}/run1/img.tif"),
        (lambda: ArchivePath("run1/img.tif"), "{d}/run1/img.tif"),
        # A quoted GDAL file name.
        (lambda: ArchivePath('HDF5:"f.h5"://x'), 'HDF5:"{d}/f.h5"://x'),
        # Not paths, kept as they are.
        (lambda: ArchivePath("NETCDF:f.nc:v"), "NETCDF:f.nc:v"),
        (lambda: ArchivePath(""), ""),
        (lambda: ArchivePath("$x/y", True), "$x/y"),
        (lambda: ArchivePath.not_path("abc"), "abc"),
    ],
)
def test_archive_path_pickle(tmp_path, monkeypatch, p, written):
    """Each kind of ArchivePath through pickle, jsonpickle and copy."""
    monkeypatch.chdir(tmp_path)
    os.mkdir("run1")
    (tmp_path / "run1/img.tif").touch()
    (tmp_path / "f.h5").touch()
    p = p()
    expect = written.format(d=tmp_path)
    for p2 in (
        pickle.loads(pickle.dumps(p)),
        jsonpickle.decode(jsonpickle.encode(p, keys=True), keys=True),
        copy.copy(p),
        copy.deepcopy(p),
    ):
        assert isinstance(p2, ArchivePath)
        assert p2.written == expect
        assert p2.resolved == p.resolved
        assert p2.save_name() == p.save_name()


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
    kept) and a memmap of a VICAR file (python only)."""
    monkeypatch.chdir(tmp_path)
    os.mkdir("run1")
    os.mkdir("run2")
    shutil.copy(stereo_unit_test_data / "10MAY21-1.tif", "run1/img.tif")
    shutil.copy(stereo_unit_test_data / "10MAY21-1.img", "run1/mm.img")
    objs = {"img": GdalRasterImage("run1/img.tif"), "orb": ImageOrbit("run1/img.tif")}
    if ext == "json":
        objs["igc"] = GdalImageGroundConnection("run1/img.tif", SimpleDem())
        objs["mm"] = mmap_file("run1/mm.img")
    expect = objs["img"].read(5, 6)
    expect_mm = objs["mm"][5, 6] if ext == "json" else None

    def image(name, o):
        return o if name == "img" else o.image if name == "igc" else o.img

    for name, o in objs.items():
        write_shelve(f"run1/{name}.{ext}", o)
        o1 = read_shelve(f"run1/{name}.{ext}")
        if name == "mm":
            assert o1._memmap_wrap__fname.written == "mm.img"
            write_shelve(f"run2/{name}.{ext}", o1)
            continue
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
        if name == "mm":
            # Saved relative again on the second write.
            assert o2._memmap_wrap__fname.written == "../run1/mm.img"
            assert os.path.samefile(o2.filename, tmp_path / "moved/run1/mm.img")
            assert o2[5, 6] == expect_mm
            continue
        img2 = image(name, o2)
        if name == "igc":
            assert o2.fname == "../run1/img.tif"
        else:
            assert img2.file_names[0] == "../run1/img.tif"
        assert os.path.samefile(
            img2.resolved_file_names[0], tmp_path / "moved/run1/img.tif"
        )
        assert img2.read(5, 6) == expect
