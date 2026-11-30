# Fix plan 2 (claude_notes/bug_hunt_fix_plan_2.md), step P9: python and
# programs (findings 54, 55, 67, 70, 97, 148, 153, 69, 178; 166 and 167 are in
# P5's file). Each test is a strict xfail until its fix removes the mark; the
# assertion is the right answer.
import gc
import multiprocessing
import os
import pickle
import re
import subprocess
import sys
from types import SimpleNamespace

import numpy as np
import pytest
from fixtures.require_check import require_serialize, require_vicar

import geocal


def run_py(code: str) -> subprocess.CompletedProcess:
    pre = "import numpy as np\nfrom geocal import *\n"
    return subprocess.run(
        [sys.executable, "-c", pre + code],
        check=False,
        capture_output=True,
        text=True,
        timeout=300,
    )


# --- 54: the GLAS/GFM ids are python attributes on a bound object ---


@require_serialize
def test_f54_platform_id_survives(isolated_dir, unit_test_data):
    src = unit_test_data / "golden" / "cxx" / "OrbitDataImageGroundConnection.xml"
    with open("a.xml", "w") as fh:
        fh.write(
            src.read_text().replace("@GEOCAL_TEST_DATA@/", str(unit_test_data) + "/")
        )
    igc = geocal.read_shelve("a.xml")
    igc.platform_id = "MRO"
    assert pickle.loads(pickle.dumps(igc)).platform_id == "MRO"
    geocal.write_shelve("b.xml", igc)
    assert geocal.read_shelve("b.xml").platform_id == "MRO"
    col = geocal.IgcArray([igc])
    del igc
    gc.collect()
    assert col.image_ground_connection(0).platform_id == "MRO"


@require_serialize
def test_f54_glas_gfm_create_needs_ids(isolated_dir, unit_test_data):
    """An igc without the ids gives a clear error, not a GLAS/GFM with
    blank ids (before, an AttributeError)."""
    pynitf = pytest.importorskip("pynitf")
    from geocal.glas_gfm import GlasGfm

    src = unit_test_data / "golden" / "cxx" / "OrbitDataImageGroundConnection.xml"
    with open("a.xml", "w") as fh:
        fh.write(
            src.read_text().replace("@GEOCAL_TEST_DATA@/", str(unit_test_data) + "/")
        )
    igc = geocal.read_shelve("a.xml")
    assert igc.platform_id == ""
    with pytest.raises(ValueError, match="platform_id"):
        GlasGfm.create(pynitf.NitfImageSegment(), igc)


# --- 55: shelve_image --multi-band with a GDAL file ---


@require_serialize
def test_f55_shelve_image_multi_band_gdal(isolated_dir):
    f = geocal.GdalRasterImage(
        "mul.tif", "GTiff", 10, 12, 2, geocal.GdalRasterImage.Byte
    )
    f.write(0, 0, np.full((10, 12), 7, dtype=np.int32))
    f.close()
    r = subprocess.run(
        ["shelve_image", "--multi-band", "mul.tif", "mb.xml"],
        check=False,
        capture_output=True,
        text=True,
    )
    assert r.returncode == 0, r.stderr[-500:]
    mb = geocal.read_shelve("mb.xml")
    assert mb.number_band == 2
    # A multiband image has no number_line: its bands do
    assert mb.raster_image(0).number_line == 10
    assert mb.raster_image(1).number_sample == 12
    assert mb.raster_image(0).read(0, 0, 1, 1)[0, 0] == 7


# --- 67: options accepted and ignored (the part that runs) ---


@require_serialize
def test_f67_tp_collect_add_tp_new_json(isolated_dir, stereo_unit_test_data):
    subprocess.check_call(
        [
            "shelve_dem",
            str(stereo_unit_test_data / "nevada_elv_aoi.img"),
            "dem_initial.xml",
        ]
    )
    subprocess.check_call(
        [
            "shelve_igccol",
            "igc.xml",
            "dem_initial.xml",
            str(stereo_unit_test_data / "10MAY21-1.img"),
            "Image 1",
            str(stereo_unit_test_data / "10MAY21-2.img"),
            "Image 2",
        ]
    )
    # The output doesn't exist yet: --add-tp is documented as fine then
    r = subprocess.run(
        [
            "tp_collect",
            "--add-tp",
            "--number-x",
            "5",
            "--number-y",
            "5",
            "igc.xml",
            "tpcol.json",
        ],
        check=False,
        capture_output=True,
        text=True,
    )
    assert r.returncode == 0, r.stderr[-500:]
    assert len(geocal.read_shelve("tpcol.json")) > 0


@require_serialize
def test_p9_json_list_like(isolated_dir):
    """Seen with 67: a bound class with __getitem__ and append (jsonpickle
    takes it for a list and doesn't use its __reduce__) was written to .json
    as an empty object."""
    tpcol = geocal.TiePointCollection()
    for k in range(3):
        tp = geocal.TiePoint(2)
        tp.id = k + 1
        tp.image_coordinate(1, geocal.ImageCoordinate(10 + k, 20), 0.1, 0.1)
        tpcol.append(tp)
    geocal.write_shelve("tpcol.json", tpcol)
    r = geocal.read_shelve("tpcol.json")
    assert len(r) == 3
    assert r[2].id == 3
    assert r[2].image_coordinate(1).line == 12
    t = geocal.Vector_Time([geocal.Time.time_j2000(5.0)])
    geocal.write_shelve("t.json", t)
    assert geocal.read_shelve("t.json")[0].j2000 == 5.0


# --- 70: GaussianStretch scales the maximum to 32768 in a 16 bit integer ---


@require_vicar
def test_f70_gaussian_stretch_maximum(isolated_dir):
    from geocal.gaussian_stretch import GaussianStretch

    gs = GaussianStretch(np.array([[1.0, 500.0, 1000.0]]))
    gs.pre_run()
    got = geocal.VicarRasterImage("in.img").read_all()
    assert got[0, 2] == 32767
    assert got[0, 2] > got[0, 1] > got[0, 0] > 0


# --- 97: mars_fix_projection skips the southern hemisphere ---

MARS_WKT = (
    'PROJCS["Equirectangular MARS",GEOGCS["GCS_MARS",DATUM["D_MARS",'
    'SPHEROID["MARS",3396190,0]],PRIMEM["Reference_Meridian",0],'
    'UNIT["degree",0.0174532925199433]],PROJECTION["Equirectangular"],'
    'PARAMETER["standard_parallel_1",0],PARAMETER["central_meridian",180],'
    'PARAMETER["false_easting",0],PARAMETER["false_northing",0],'
    'PARAMETER["latitude_of_origin",LAT],UNIT["metre",1]]'
)


def mars_params(wkt):
    # GDAL leaves a parameter that is 0 out of the WKT
    res = {"latitude_of_origin": 0.0, "standard_parallel_1": 0.0}
    for k, v in re.findall(
        r'PARAMETER\["(latitude_of_origin|standard_parallel_1)",([^\]]+)\]', wkt
    ):
        res[k] = float(v)
    return res


def test_f97_mars_fix_projection_south(isolated_dir):
    from osgeo import gdal, osr

    res = {}
    for lat in (40, -40):
        fin, fout = f"in_{lat}.tif", f"out_{lat}.vrt"
        ds = gdal.GetDriverByName("GTiff").Create(fin, 4, 4, 1, gdal.GDT_Byte)
        srs = osr.SpatialReference()
        srs.ImportFromWkt(MARS_WKT.replace("LAT", str(lat)))
        ds.SetSpatialRef(srs)
        ds.SetGeoTransform((0.0, 1.0, 0.0, 0.0, 0.0, -1.0))
        ds.GetRasterBand(1).WriteArray(np.zeros((4, 4), dtype=np.uint8))
        ds = None
        geocal.mars_fix_projection(fin, fout, 1, hirise_correction=True)
        res[lat] = mars_params(gdal.Open(fout).GetProjectionRef())
    # The swap of the two parameters is the same in both hemispheres
    assert res[40]["latitude_of_origin"] == 0.0
    assert res[40]["standard_parallel_1"] == 40.0
    assert res[-40]["latitude_of_origin"] == 0.0
    assert res[-40]["standard_parallel_1"] == -40.0


# --- 148: a band range whose first number has two digits ---


@require_vicar
def test_f148_band_range_two_digits(isolated_dir):
    for b in (10, 11, 12):
        f = geocal.VicarRasterImage(f"img{b}.vic", "BYTE", 5, 6)
        f.write(0, 0, np.full((5, 6), b, dtype=np.int32))
        f.close()
    igc = geocal.VicarImageGroundConnection(
        os.path.abspath("img10:12.vic"), geocal.SimpleDem(), geocal.Rpc()
    )
    assert igc.number_band == 3
    # read(Lstart, Sstart, Nline, Nsamp) gives band, line, sample
    assert igc.image_multi_band.read(0, 0, 1, 1)[1, 0, 0] == 11


# --- 153: vicar_update_glas(f, f) deletes the file ---


def test_f153_vicar_update_glas_in_place(isolated_dir):
    from geocal.mars_igc import vicar_update_glas

    fn = os.path.abspath("glas.img")
    with open(fn, "wb") as f:
        f.write(b"stand in for a VICAR file with a GLAS label\n")
    try:
        vicar_update_glas(fn, fn, None)
    except Exception:  # noqa: BLE001, S110 (an error is fine, losing the file isn't)
        pass
    assert os.path.exists(fn)


# --- 69: an IbisFile column indexed out of range from python ---


def test_f69_ibis_column_index_error(isolated_dir):
    r = run_py(
        'f = IbisFile("t.ibis", 3, ["FULL"])\n'
        "c = f.column(0)\n"
        "for k in range(3):\n"
        "    c[k] = 10 + k\n"
        "res = []\n"
        "for i in (3, 1000000, -4):\n"
        "    try:\n"
        "        c[i]\n"
        "    except IndexError:\n"
        "        res.append('IndexError')\n"
        "    except Exception as e:\n"
        "        res.append(type(e).__name__)\n"
        "    else:\n"
        "        res.append('returned')\n"
        "print(res)\n"
        "print(c[-1], list(c))\n"
    )
    assert r.returncode == 0, f"exit {r.returncode}\n{r.stderr[-1500:]}"
    assert "['IndexError', 'IndexError', 'IndexError']" in r.stdout, r.stdout
    # Python's own rule: -1 is the last, and a for loop ends by IndexError
    assert "12 [10, 11, 12]" in r.stdout, r.stdout


# --- 178: DemGenerate.height_all with a pool asks for other points ---


class FakeSurfaceMatch:
    pass


class FakeDemMatch:
    number_point = number_match = number_success = 0
    all_distance_stat = good_distance_stat = ""
    diagnostic = [0] * 13

    def surface_point(self, *a):
        if len(a) == 7:
            ls, ss, le, se, lst, sst, _ = a
            return np.array(
                [[i, j] for i in range(ls, le, lst) for j in range(ss, se, sst)],
                dtype=float,
            ).reshape(-1, 2)
        mi, _ = a
        pts = []
        for i in range(mi.number_x_pixel):
            for j in range(mi.number_y_pixel):
                x, y = mi.index_to_coordinate(i, j)
                pts.append([round(x, 6), round(y, 6)])
        return np.array(pts).reshape(-1, 2)


@pytest.fixture
def dem_gen(monkeypatch):
    import geocal.dem_generate as dg

    monkeypatch.setattr(multiprocessing, "cpu_count", lambda: 4)
    monkeypatch.setattr(dg, "SurfaceImageToImageMatch", FakeSurfaceMatch)
    g = object.__new__(dg.DemGenerate)
    g.all_image = False
    g.itoim = FakeSurfaceMatch()
    g.aoi = geocal.MapInfo(geocal.GeodeticConverter(), 10.0, 11.0, 10.1, 10.9, 10, 10)
    g.dem_match = FakeDemMatch()
    g.stride = 1
    return g, dg


def test_f178_height_all_pool_surface(dem_gen):
    g, _ = dem_gen
    pool = SimpleNamespace(map=lambda f, a: list(map(f, a)))
    s = {tuple(p) for p in g.height_all(buffer_size=5)}
    p = {tuple(p) for p in g.height_all(pool, buffer_size=5)}
    assert p == s


def test_f178_height_all_pool_image(dem_gen):
    g, dg = dem_gen
    pool = SimpleNamespace(map=lambda f, a: list(map(f, a)))
    dg.SurfaceImageToImageMatch = type("Other", (), {})
    g.itoim = object()
    g.stride = 3
    g.range_image1 = lambda: [100, 0, 130, 10]
    s = {tuple(p) for p in g.height_all(buffer_size=0)}
    p = {tuple(p) for p in g.height_all(pool, buffer_size=0)}
    assert len(s) > 0
    assert p == s
