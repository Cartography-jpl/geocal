# Fix plan 2 (claude_notes/bug_hunt_fix_plan_2.md), step P15: candidates K15
# (TiePointCollectPicmtch with surface images on different maps, and image
# indexes other than 0 and 1) and K17 (LroPdsToIsis: an offline spiceinit,
# and symlinks with relative targets). picmtch5 and ISIS aren't run: the
# match result and the ISIS programs are stand-ins, so what is tested is
# geocal's own bookkeeping.
import importlib
import os
import subprocess
import types

import pytest

from geocal import (
    GeodeticConverter,
    IgcArray,
    MapInfo,
    MapInfoImageGroundConnection,
    MemoryRasterImage,
    SimpleDem,
    TiePointCollectPicmtch,
    distance,
)

picmtch_mod = importlib.import_module("geocal.tie_point_collect_picmtch")
isis_support = importlib.import_module("geocal.isis_support")

DEM = SimpleDem(0)
# Two maps over the same area, with different origins and resolutions
MI_A = MapInfo(GeodeticConverter(), -118.0, 34.1, -117.9, 34.0, 1000, 1000)
MI_B = MapInfo(GeodeticConverter(), -118.02, 34.12, -117.88, 33.98, 700, 700)


@pytest.fixture
def picmtch_stand_ins(monkeypatch):
    """The surface image files are named "A" (map MI_A) and "B" (MI_B), and
    the match returns one pair: the same ground point in both."""
    imgs = {"A": MemoryRasterImage(MI_A), "B": MemoryRasterImage(MI_B)}
    monkeypatch.setattr(picmtch_mod, "VicarLiteRasterImage", lambda f: imgs[str(f)])
    gp = MI_A.ground_coordinate(400.25, 300.75, DEM)
    sic1 = imgs["A"].coordinate(gp)
    sic2 = imgs["B"].coordinate(gp)

    def tpcol(img1_fname, img2_fname, **kw):
        if str(img1_fname) == "B":
            return types.SimpleNamespace(res=[(sic2, sic1)])
        return types.SimpleNamespace(res=[(sic1, sic2)])

    monkeypatch.setattr(picmtch_mod, "_tpcol", tpcol)

    def no_proj(self, index, mi, grid_spacing):
        raise AssertionError(f"surface image {index} was given, not to be made")

    monkeypatch.setattr(TiePointCollectPicmtch, "_proj_img", no_proj)
    return gp


def igccol(n):
    """n images; image i is on MI_A for i < 2, else MI_B."""
    return IgcArray(
        [
            MapInfoImageGroundConnection(
                MemoryRasterImage(MI_A if i < 2 else MI_B), DEM, f"img{i}"
            )
            for i in range(n)
        ]
    )


@pytest.mark.parametrize(
    "ind1,ind2,fnames",
    [(0, 1, ["A", "B"]), (1, 2, [None, "A", "B"]), (2, 1, [None, "A", "B"])],
)
def test_k15_surface_images_on_different_maps(
    isolated_dir, picmtch_stand_ins, ind1, ind2, fnames
):
    """The second image's match coordinate is in its own surface image (it
    was converted with the first one's map), and the given surface images
    are taken by image index, not position 0 and 1."""
    gp = picmtch_stand_ins
    col = igccol(len(fnames))
    tp = TiePointCollectPicmtch(col, fnames, image_index1=ind1, image_index2=ind2)
    tpcol = tp.tie_point_grid(1, 1)
    assert len(tpcol) == 1
    for ind in (ind1, ind2):
        ic_expect = col.image_ground_connection(ind).image_coordinate(gp)
        ic = tpcol[0].image_coordinate(ind)
        assert ic.line == pytest.approx(ic_expect.line, abs=1e-6)
        assert ic.sample == pytest.approx(ic_expect.sample, abs=1e-6)
    assert distance(tpcol[0].ground_location, gp) < 1e-3


def test_k15_surface_image_list_too_short(isolated_dir, picmtch_stand_ins):
    with pytest.raises(ValueError, match="indexed by image index"):
        TiePointCollectPicmtch(igccol(3), ["A"], image_index1=0, image_index2=2)


def test_k15_reference_image_without_map_info(isolated_dir, picmtch_stand_ins):
    """No surface image and no map_info, matching to a reference image: a
    clear error (it was an UnboundLocalError)."""
    with pytest.raises(RuntimeError, match="map_info"):
        TiePointCollectPicmtch(igccol(1), [None], ref_image_fname="B")


@pytest.fixture
def isis_env(isolated_dir, monkeypatch):
    monkeypatch.setenv("ISISROOT", os.getcwd())
    monkeypatch.setenv("ISISDATA", os.getcwd() + "/isisdata")


def test_k17_spiceinit_web_failure_says_so(isis_env, monkeypatch):
    def run(cmd, *a, **k):
        raise subprocess.CalledProcessError(1, cmd)

    monkeypatch.setattr(isis_support.subprocess, "run", run)
    with pytest.raises(RuntimeError, match="web service") as e:
        isis_support._run_spiceinit("x.cub")
    assert isinstance(e.value.__cause__, subprocess.CalledProcessError)
    # Without the web, the error is spiceinit's own
    with pytest.raises(subprocess.CalledProcessError):
        isis_support._run_spiceinit("x.cub", web=False)


def test_k17_wac_link_in_other_directory(isis_env, monkeypatch):
    """The link to the even visible cube resolves when the ISIS file isn't
    in the current directory."""
    calls = []

    def run(cmd, *a, **k):
        calls.append(cmd)
        return subprocess.CompletedProcess(cmd, 0)

    monkeypatch.setattr(isis_support.subprocess, "run", run)
    os.makedirs("out")
    with open("out/x.vis.even.cub", "w") as fh:
        fh.write("cube")
    isis_support.LroPdsToIsis().pds_wac_to_isis(None, "x.img", "out/x.cub")
    assert os.path.islink("out/x.cub")
    with open("out/x.cub") as fh:
        assert fh.read() == "cube"
    assert any("spiceinit" in c[0] for c in calls)


def test_k17_dummy_link_in_other_directory(isis_env, monkeypatch):
    """An ISIS file given as the "PDS" file is linked with a target that
    resolves from the link's directory."""
    monkeypatch.setattr(isis_support, "gdal_driver_name", lambda f: "ISIS3")
    os.makedirs("out")
    with open("in.cub", "w") as fh:
        fh.write("cube")
    res = isis_support.DummyPdsToIsis().pds_to_isis(None, "in.cub", "out/in.cub")
    assert res[0]
    with open("out/in.cub") as fh:
        assert fh.read() == "cube"
