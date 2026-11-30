# Fix plan 2 (claude_notes/bug_hunt_fix_plan_2.md), step P6: stale state. One
# test per finding (or part), written to the decided behavior; each is a
# strict xfail until its fix removes the mark (in the commit that fixes it).
# The finder's programs are in script/bug_hunt/findings and
# script/bug_hunt/candidates.
import os
import pickle
import time

import numpy as np
import pytest
from fixtures.require_check import require_vicar

import geocal
from geocal import (
    ImageCoordinate,
    IpiImageGroundConnection,
    KeplerOrbit,
    MemoryRasterImage,
    OrbitOffsetCorrection,
    SimpleDem,
    Time,
    distance,
    read_shelve,
)

T0 = "2015-02-03T10:00:00Z"


def golden_obj(unit_test_data, name):
    """A golden object. Written in the test's directory: use isolated_dir."""
    src = (unit_test_data / name).read_text()
    src = src.replace("@GEOCAL_TEST_DATA@/", str(unit_test_data) + "/")
    with open("a.xml", "w") as fh:
        fh.write(src)
    return read_shelve("a.xml")


def push_broom_igc(image=None):
    t = Time.parse_time(T0)
    cam = geocal.QuaternionCamera(
        geocal.Quaternion_double(1, 0, 0, 0),
        1,
        100,
        2e-3,
        2e-3,
        700.0,
        geocal.FrameCoordinate(0, 50),
    )
    tt = geocal.ConstantSpacingTimeTable(t, t + 1.0, 0.01)
    ipi = geocal.Ipi(KeplerOrbit(), cam, 0, tt.min_time, tt.max_time, tt)
    if image is None:
        image = MemoryRasterImage(100, 100)
        image.write(0, 0, np.ones((100, 100), dtype=np.int32))
    return IpiImageGroundConnection(ipi, SimpleDem(), image), t


def qcam(focal):
    return geocal.QuaternionCamera(
        geocal.Quaternion_double(1, 0, 0, 0),
        1,
        100,
        2e-3,
        2e-3,
        focal,
        geocal.FrameCoordinate(0, 50),
    )


# --- 31: a DEM set on an averaged or magnified connection survives a pickle ---


def test_f031_averaged_igc_dem_pickle(isolated_dir, unit_test_data):
    igc = golden_obj(unit_test_data, "golden/cxx/AveragedImageGroundConnection.xml")
    igc.dem = SimpleDem(500.0)
    c = pickle.loads(pickle.dumps(igc))
    assert c.dem.h == 500.0
    ic = ImageCoordinate(2, 2)
    assert c.ground_coordinate(ic).height_reference_surface == pytest.approx(
        igc.ground_coordinate(ic).height_reference_surface
    )


def test_f031_magnify_bilinear_igc_dem_pickle():
    base, _ = push_broom_igc()
    igc = geocal.MagnifyBilinearImageGroundConnection(base, 2)
    igc.dem = SimpleDem(500.0)
    c = pickle.loads(pickle.dumps(igc))
    assert c.dem.h == 500.0


# --- 64, 65, 66, 142: caches and observers ---


def test_f064_orbit_list_cache_observes():
    t = Time.parse_time(T0)
    oc = OrbitOffsetCorrection(KeplerOrbit(t - 100, t + 100))
    oc.insert_position_time_point(t)
    c = geocal.OrbitListCache(oc, geocal.ConstantSpacingTimeTable(t, t + 10.0, 1.0))
    a = np.array(c.position_cf(t + 2.5).position)
    p = np.array(oc.parameter)
    p[:3] = [1000.0, 2000.0, 3000.0]
    oc.parameter = p
    b = np.array(c.position_cf(t + 2.5).position)
    d = np.array(oc.position_cf(t + 2.5).position)
    assert np.linalg.norm(d - a) > 1000.0
    assert np.linalg.norm(b - d) < 1.0


def test_f065_kepler_orbit_setter_notifies():
    t = Time.parse_time(T0)
    k = KeplerOrbit()
    igc = geocal.OrbitDataImageGroundConnection(
        k, t, geocal.SimpleCamera(), SimpleDem(), None
    )
    ic = ImageCoordinate(0, 100)
    g1 = igc.ground_coordinate(ic)
    k.inclination = 60.0
    g2 = igc.ground_coordinate(ic)
    g3 = geocal.OrbitDataImageGroundConnection(
        k, t, geocal.SimpleCamera(), SimpleDem(), None
    ).ground_coordinate(ic)
    assert distance(g1, g3) > 1e5
    assert distance(g2, g3) < 1.0


def test_f066_nested_orbit_correction_observes():
    t = Time.parse_time(T0)
    o1 = OrbitOffsetCorrection(KeplerOrbit())
    o1.insert_position_time_point(t)
    o2 = OrbitOffsetCorrection(o1)
    o2.insert_position_time_point(t)
    igc = geocal.OrbitDataImageGroundConnection(
        o2, t, geocal.SimpleCamera(), SimpleDem(), None
    )
    ic = ImageCoordinate(0, 100)
    g1 = igc.ground_coordinate(ic)
    p = np.array(o1.parameter)
    p[:3] = [1000.0, 2000.0, 3000.0]
    o1.parameter = p
    g2 = igc.ground_coordinate(ic)
    g3 = geocal.OrbitDataImageGroundConnection(
        o2, t, geocal.SimpleCamera(), SimpleDem(), None
    ).ground_coordinate(ic)
    assert distance(g1, g3) > 1000.0
    assert distance(g2, g3) < 1.0


def test_f066_orbit_time_shift_observes():
    t = Time.parse_time(T0)
    inner = OrbitOffsetCorrection(KeplerOrbit())
    inner.insert_position_time_point(t)
    o = geocal.OrbitTimeShift(inner, 0.0)
    igc = geocal.OrbitDataImageGroundConnection(
        o, t, geocal.SimpleCamera(), SimpleDem(), None
    )
    ic = ImageCoordinate(0, 100)
    g1 = igc.ground_coordinate(ic)
    p = np.array(inner.parameter)
    p[:3] = [1000.0, 2000.0, 3000.0]
    inner.parameter = p
    g2 = igc.ground_coordinate(ic)
    g3 = geocal.OrbitDataImageGroundConnection(
        o, t, geocal.SimpleCamera(), SimpleDem(), None
    ).ground_coordinate(ic)
    assert distance(g1, g3) > 1000.0
    assert distance(g2, g3) < 1.0


def test_f142_ipi_camera_replaced():
    t = Time.parse_time(T0)
    tt = geocal.ConstantSpacingTimeTable(t, t + 1.0, 0.01)
    ipi = geocal.Ipi(KeplerOrbit(), qcam(700.0), 0, tt.min_time, tt.max_time, tt)
    igc = IpiImageGroundConnection(ipi, SimpleDem(), None)
    igc.cf_look_vector_arr(10, 0, 1, 1)  # fills the cache

    def ang(a, b):
        a = np.array(a) / np.linalg.norm(a)
        b = np.array(b) / np.linalg.norm(b)
        return np.degrees(np.arccos(min(1.0, float(np.dot(a, b))))) * 3600

    def gap():
        a = igc.cf_look_vector_arr(10, 0, 1, 1)[0, 0, 0, 0, 0, 1, :]
        lv = igc.cf_look_vector_lv(ImageCoordinate(10, 0)).look_vector
        return ang(a, lv)

    assert gap() < 0.01
    cam2 = qcam(350.0)
    igc.ipi.camera = cam2
    assert gap() < 0.01
    cam2.focal_length = 175.0
    assert gap() < 0.01


# --- 98: an observer added on every save ---


def test_f098_save_doesnt_add_observers():
    t = Time.parse_time(T0)
    orb = OrbitOffsetCorrection(KeplerOrbit(t, t + 1000.0))
    orb.insert_position_time_point(t + 10)
    igc = geocal.OrbitDataImageGroundConnection(
        orb, t + 10, qcam(2.85e3), SimpleDem(), MemoryRasterImage(1, 100), "T"
    )

    def update_time():
        p = np.array(orb.parameter)
        best = 1e9
        for _ in range(3):
            t0 = time.perf_counter()
            for i in range(10):
                p[0] = 5.0 + i * 1e-3
                orb.parameter = p
            best = min(best, (time.perf_counter() - t0) / 10)
        return best

    e0 = update_time()
    for _ in range(300):
        pickle.dumps(igc)
    e1 = update_time()
    # Not a function of the number of saves (300 saves: about 60 times slower)
    assert e1 < 10 * e0 + 1e-4


# --- 124: CalcRaster pixel reads ---


def f124_igc():
    t = Time.parse_time(T0)
    cam = geocal.QuaternionCamera(
        geocal.quat_rot("x", np.radians(15.0)),
        1,
        256,
        2e-3,
        2e-3,
        2.85e3,
        geocal.FrameCoordinate(0, 128),
    )
    tt = geocal.ConstantSpacingTimeTable(t, t + 7.5e-5 * 256, 7.5e-5)
    ipi = geocal.Ipi(KeplerOrbit(), cam, 0, tt.min_time, tt.max_time, tt)
    nl, ns = tt.max_line + 1, 256
    img = MemoryRasterImage(nl, ns)
    img.write(
        0, 0, (np.arange(nl)[:, None] * 7 + np.arange(ns)[None, :] * 3).astype(np.int32)
    )
    return IpiImageGroundConnection(ipi, SimpleDem(100.0), img)


@pytest.mark.parametrize(
    "args", [(1, 1, False), (), (10, 2, True)], ids=["as_is", "default", "grid_avg"]
)
def test_f124_calc_raster_pixel_read_after_dem_change(args):
    igc = f124_igc()
    mi = igc.cover(geocal.cib01_mapinfo(1.0))
    mp = geocal.IgcMapProjected(mi, igc, *args)
    ln, sm = mi.number_y_pixel // 2, mi.number_x_pixel // 2
    before = mp.read(ln, sm)
    igc.dem = SimpleDem(300.0)
    fresh = geocal.IgcMapProjected(mi, igc, *args).read(ln, sm)
    assert fresh != before
    assert mp.read(ln, sm) == fresh
    assert mp.read(ln, sm) == int(mp.read_double(ln, sm, 1, 1)[0, 0])


def test_f124_through_wrapper_and_orbit():
    # A change of the camera of the connection a wrapper wraps, and of the
    # Ipi's orbit, reach the map projected image
    igc = f124_igc()
    off = geocal.OffsetImageGroundConnection(igc, 0, 0)
    mi = igc.cover(geocal.cib01_mapinfo(1.0))
    ln, sm = 75, 89
    for change in ("camera", "orbit"):
        mp = geocal.IgcMapProjected(mi, off, 1, 1, False)
        before = mp.read(ln, sm)
        if change == "camera":
            igc.ipi.camera = geocal.QuaternionCamera(
                geocal.quat_rot("x", np.radians(15.001)),
                1,
                256,
                2e-3,
                2e-3,
                2.85e3,
                geocal.FrameCoordinate(0, 128),
            )
        else:
            orb = igc.ipi.orbit
            orb.argument_of_perigee = orb.argument_of_perigee + 1e-4
        fresh = geocal.IgcMapProjected(mi, off, 1, 1, False).read(ln, sm)
        assert fresh != before
        assert mp.read(ln, sm) == fresh


def test_f124_set_oracle():
    # The object set later, its pickled copy set the same way, and a fresh
    # object agree (fix plan 2, C9)
    igc = f124_igc()
    mi = igc.cover(geocal.cib01_mapinfo(1.0))
    ln, sm = 75, 89
    mp = geocal.IgcMapProjected(mi, igc)
    mp.read(ln, sm)
    mp2 = pickle.loads(pickle.dumps(mp))
    mp2.read(ln, sm)
    igc.dem = SimpleDem(300.0)
    mp2.igc_original.dem = SimpleDem(300.0)
    fresh = geocal.IgcMapProjected(mi, igc).read(ln, sm)
    assert mp.read(ln, sm) == fresh
    assert mp2.read(ln, sm) == fresh


def test_f124_clear_cache():
    # The image under a RasterAveraged isn't observed: a write is seen
    # after clear_cache (the documented rule)
    img = MemoryRasterImage(20, 20)
    img.write(0, 0, np.full((20, 20), 10, dtype=np.int32))
    ra = geocal.RasterAveraged(img, 2, 2)
    assert ra.read(3, 4) == 10
    img.write(0, 0, np.full((20, 20), 50, dtype=np.int32))
    assert ra.read(3, 4) == 10
    ra.clear_cache()
    assert ra.read(3, 4) == 50


class _F124Calc(geocal.CalcRaster):
    def __init__(self):
        geocal.CalcRaster.__init__(self, 10, 10)
        self.value = 1.0

    def calc(self, lstart, sstart):
        self.data[:, :] = self.value


def test_f124_python_calc_raster_clear_cache():
    c = _F124Calc()
    assert c.read(2, 3) == 1
    c.value = 5.0
    assert c.read(2, 3) == 1
    c.clear_cache()
    assert c.read(2, 3) == 5


def test_f124_notify_change():
    # A change the connection can't see (its Rpc changed in place) is seen
    # after notify_change
    img = MemoryRasterImage(10, 10)
    img.write(
        0, 0, (np.arange(10)[:, None] * 10 + np.arange(10)[None, :]).astype(np.int32)
    )
    igc = geocal.RpcImageGroundConnection(simple_rpc(), SimpleDem(), img)
    mi = geocal.MapInfo(geocal.GeodeticConverter(), 10.0, 20.0, 10.01, 19.99, 10, 10)
    mp = geocal.IgcMapProjected(mi, igc, 1, 1, False)
    before = mp.read(5, 5)
    igc.rpc.sample_offset = igc.rpc.sample_offset + 2
    fresh = geocal.IgcMapProjected(mi, igc, 1, 1, False).read(5, 5)
    assert fresh != before
    assert mp.read(5, 5) == before
    igc.notify_change()
    assert mp.read(5, 5) == fresh


# --- 126: GdalMultiBand.set_map_info and set_rpc reach the bands ---


def simple_rpc():
    rpc = geocal.Rpc()
    rpc.rpc_type = geocal.Rpc.RPC_B
    rpc.line_offset, rpc.line_scale = 5, 5
    rpc.sample_offset, rpc.sample_scale = 5, 5
    rpc.latitude_offset, rpc.latitude_scale = 19.995, 0.005
    rpc.longitude_offset, rpc.longitude_scale = 10.005, 0.005
    rpc.height_offset, rpc.height_scale = 0, 100
    den = [1.0] + [0.0] * 19
    rpc.line_numerator = [0.0, 0.0, -1.0] + [0.0] * 17
    rpc.sample_numerator = [0.0, 1.0] + [0.0] * 18
    rpc.line_denominator = den
    rpc.sample_denominator = den
    return rpc


def test_f126_gdal_multi_band_set_map_info_rpc(isolated_dir):
    mi = geocal.MapInfo(geocal.GeodeticConverter(), 10.0, 20.0, 10.01, 19.99, 10, 10)
    m = geocal.GdalMultiBand(
        "f126.tif", "GTiff", 10, 10, 3, geocal.GdalRasterImage.Byte
    )
    m.set_map_info(mi)
    m.set_rpc(simple_rpc())
    for b in range(3):
        r = m.raster_image(b)
        assert r.has_map_info
        assert r.has_rpc


# --- 128: CartLabMultifile change_to_geodetic360 and back ---


def write_tile(d, name, lat, lon, value):
    mi = geocal.MapInfo(
        geocal.GeodeticConverter(), lon, lat + 1, lon + 1, lat, 3600, 3600
    )
    mi = mi.subset(0, 0, 4, 3601)
    f = geocal.VicarRasterImage(os.path.join(d, name + "_L2.hlf"), mi, "HALF")
    f.write(0, 0, np.full((3601, 4), value, dtype=np.int32))
    f.close()


@require_vicar
def test_f128_multifile_covered_after_360_and_back(isolated_dir):
    d = os.getcwd()
    write_tile(d, "n0e179", 0, 179, 1179)
    write_tile(d, "n0w180", 0, -180, 2180)
    m = geocal.SrtmDemData(d, True)
    m.change_to_geodetic360()
    # Sample 1 is longitude 100.0004 now: no file
    with pytest.raises(RuntimeError):
        m.read(1800, 1)
    ic = m.coordinate(geocal.Geodetic360(0.5, 180.0004))
    assert m.read(1800, round(ic.sample)) == 2180
    m.change_to_geodetic()
    assert m.read(1800, 1) == 2180


@require_vicar
def test_f128_multifile_old_lookup_after_360_and_back(isolated_dir):
    d = os.getcwd()
    write_tile(d, "n0e179", 0, 179, 1179)
    write_tile(d, "n0w180", 0, -180, 2180)
    m = geocal.SrtmDemData(d, True)
    assert m.read(1800, 1) == 2180
    m.change_to_geodetic360()
    ic = m.coordinate(geocal.Geodetic360(0.5, 180.0004))
    assert m.read(1800, round(ic.sample)) == 2180
    ic = m.coordinate(geocal.Geodetic360(0.5, 179.0004))
    assert m.read(1800, round(ic.sample)) == 1179
    m.change_to_geodetic()
    # Longitude -100.9996 is covered by no file
    with pytest.raises(RuntimeError):
        m.read(1800, 79 * 3600 + 1)


# --- 131: IbisFile.set_column_type ---


@require_vicar
def test_f131_ibis_set_column_type(isolated_dir):
    with geocal.IbisFile("b.ibis", 3, ["HALF", "FULL"]) as f:
        for i in range(3):
            f[i, 0] = 100 + i
            f[i, 1] = 200 + i
    f = geocal.IbisFile("b.ibis")
    f.set_column_type(0, geocal.IbisFile.VICAR_DOUBLE)
    assert f.column_data_type(0) == geocal.IbisFile.VICAR_DOUBLE
    assert f[1, 0] == 101.0


@require_vicar
def test_f131_ibis_set_column_type_flush(isolated_dir):
    with geocal.IbisFile("c.ibis", 3, ["HALF", "FULL"]) as f:
        for i in range(3):
            f[i, 0] = 100 + i
            f[i, 1] = 200 + i
    f = geocal.IbisFile("c.ibis", geocal.IbisFile.UPDATE)
    f.set_column_type(0, geocal.IbisFile.VICAR_DOUBLE)
    c = f.column_double(0)
    c[0] = 7.0
    f.flush()
    c[1] = 8.0
    f.close()
    g = geocal.IbisFile("c.ibis")
    assert [g[i, 0] for i in range(3)] == [7, 8, 102]


# --- 181: VicarFile's cached map ---


@require_vicar
def test_f181_vicar_file_label_set_resets_map(isolated_dir):
    mi = geocal.MapInfo(geocal.GeodeticConverter(), 10.0, 11.0, 10.1, 10.9, 10, 10)
    vf = geocal.VicarFile("set.img", 10, 10, "BYTE")
    vf.map_info = mi
    vf.close()
    vf = geocal.VicarFile("set.img", geocal.VicarFile.UPDATE)
    before = vf.map_info.resolution_x
    vf.label_set("MODELPIXELSCALETAG", "(0.02,0.02,0.0)", "GEOTIFF")
    same = vf.map_info.resolution_x
    vf.close()
    fresh = geocal.VicarFile("set.img").map_info.resolution_x
    assert fresh != pytest.approx(before)
    assert same == pytest.approx(fresh)


@require_vicar
def test_f181_vicar_file_label_delete_resets_map(isolated_dir):
    mi = geocal.MapInfo(geocal.GeodeticConverter(), 10.0, 11.0, 10.1, 10.9, 10, 10)
    vf = geocal.VicarFile("del.img", 10, 10, "BYTE")
    vf.map_info = mi
    vf.close()
    vf = geocal.VicarFile("del.img")
    geo = [k for k in vf.label_list() if k.startswith("GEOTIFF")]
    vf.close()
    vf = geocal.VicarFile("del.img", geocal.VicarFile.UPDATE)
    vf.map_info  # noqa: B018  (reads the map, which the file then caches)
    for k in geo:
        vf.label_delete(k.split(" ", 1)[1], "GEOTIFF")
    # A fresh open of the edited file has no map: map_info raises, so does
    # the object that was open while the labels went
    stale_raises = True
    try:
        vf.map_info  # noqa: B018
        stale_raises = False
    except RuntimeError:
        pass
    vf.close()
    with pytest.raises(RuntimeError):
        geocal.VicarFile("del.img").map_info  # noqa: B018
    assert stale_raises


# --- 176: Averaged and MagnifyBilinear forward has_time and pixel_time ---


def test_f176_averaged_igc_time():
    igc, _ = push_broom_igc()
    avg = geocal.AveragedImageGroundConnection(igc, 2, 2)
    assert avg.has_time
    ic = ImageCoordinate(10, 5)
    # The time of the raw image line the pixel comes from
    raw = igc.image_coordinate(avg.ground_coordinate(ic))
    assert avg.pixel_time(ic) - igc.pixel_time(raw) == pytest.approx(0.0, abs=1e-4)


def test_f176_magnify_bilinear_igc_time():
    igc, _ = push_broom_igc()
    mag = geocal.MagnifyBilinearImageGroundConnection(igc, 2)
    assert mag.has_time
    ic = ImageCoordinate(10, 5)
    raw = igc.image_coordinate(mag.ground_coordinate(ic))
    assert mag.pixel_time(ic) - igc.pixel_time(raw) == pytest.approx(0.0, abs=1e-4)
