# Fix plan 2 (claude_notes/bug_hunt_fix_plan_2.md), step P16 batch B: the
# python, ISIS, MSPI and pickle rows of
# claude_notes/bug_hunt_p16_seen_not_fixed.md (S25, S26, S42, S49, S50, S51)
# and F5's two questions. The ISIS handlers are run with Earth stand-ins for
# their SPICE parts, as in bug_hunt_p15_test.py; rifle checks them on real
# cubes.
import importlib
import pickle
import subprocess
import types

import numpy as np
import pytest
from fixtures.require_check import require_pynitf, require_serialize, require_vicar

import geocal
from geocal import (
    FrameCoordinate,
    ImageCoordinate,
    KeplerOrbit,
    MemoryRasterImage,
    Quaternion_double,
    QuaternionCamera,
    SimpleDem,
    SubCamera,
    Time,
    distance,
)

isis_to_igc_mod = importlib.import_module("geocal.isis_to_igc")
isis_support = importlib.import_module("geocal.isis_support")
spice_camera_mod = importlib.import_module("geocal.spice_camera")

# --- S25, S26: the GLAS/GFM values of a connection are kept ---


def set_glas_values(igc, cov=None):
    igc.platform_id = "MRO"
    igc.payload_id = "MRO"
    igc.sensor_id = "CTX"
    igc.dynamic_range = 2047
    if cov is not None:
        igc.glas_gfm_covariance = cov


def check_glas_values(igc, cov=None):
    assert igc.platform_id == "MRO"
    assert igc.payload_id == "MRO"
    assert igc.sensor_id == "CTX"
    assert igc.dynamic_range == 2047
    if cov is not None:
        assert str(igc.glas_gfm_covariance) == str(cov)


def simple_covariance():
    cov = geocal.GlasGfmCovariance()
    cov.cov_version_date = "20211019"
    cov.core_set.append(
        geocal.GlasGfmCoreSet(
            geocal.GlasGfmCoreSet.ORBITAL_FRAME, geocal.GlasGfmCoreSet.SENSOR_FRAME
        )
    )
    cov.core_set[0].sensor_error_parameter_group.append(
        geocal.GlasGfmGroup(
            corr_ref_t=Time.parse_time("2021-10-19T12:00:00Z"),
            adjustable_parameter=[1, 2, 3],
            errcov_c1=np.diag([1.0, 2, 3]),
        )
    )
    return cov


def test_s25_map_info_igc_pickle():
    """S25: MapInfoImageGroundConnection pickles its constructor arguments,
    which lost the ids."""
    mi = geocal.MapInfo(geocal.GeodeticConverter(), 10, 20, 10.1, 19.9, 10, 10)
    igc = geocal.MapInfoImageGroundConnection(MemoryRasterImage(mi), SimpleDem())
    set_glas_values(igc)
    igc2 = pickle.loads(pickle.dumps(igc))
    check_glas_values(igc2)
    assert igc2.number_line == 10


@pytest.fixture
def gtiff_with_rpc(isolated_dir, rpc):
    mi = geocal.MapInfo(geocal.GeodeticConverter(), 44.9, 35.9, 45.0, 35.8, 50, 50)
    f = geocal.GdalRasterImage("rpc.tif", "GTiff", mi, 1, geocal.GdalRasterImage.Byte)
    f.rpc = rpc
    f.close()
    return "rpc.tif"


def test_s25_gdal_igc_pickle(gtiff_with_rpc):
    igc = geocal.GdalImageGroundConnection(gtiff_with_rpc, SimpleDem())
    set_glas_values(igc)
    igc2 = pickle.loads(pickle.dumps(igc))
    assert isinstance(igc2, geocal.GdalImageGroundConnection)
    check_glas_values(igc2)


@require_vicar
def test_s25_vicar_igc_pickle(stereo_unit_test_data):
    igc = geocal.VicarImageGroundConnection(
        str(stereo_unit_test_data / "10MAY21-1.img"), SimpleDem()
    )
    set_glas_values(igc)
    igc2 = pickle.loads(pickle.dumps(igc))
    assert isinstance(igc2, geocal.VicarImageGroundConnection)
    check_glas_values(igc2)


def ipi_igc():
    t = Time.parse_time("2003-01-01T11:11:00Z")
    cam = QuaternionCamera(
        Quaternion_double(1, 0, 0, 0),
        1,
        100,
        1e-2,
        1e-2,
        1000.0,
        FrameCoordinate(0.5, 50),
    )
    tt = geocal.ConstantSpacingTimeTable(t, t + 1e-3 * 99, 1e-3)
    ipi = geocal.Ipi(
        KeplerOrbit(t - 10, t + 10, t), cam, 0, tt.min_time, tt.max_time, tt
    )
    return geocal.IpiImageGroundConnection(
        ipi, SimpleDem(), MemoryRasterImage(100, 100)
    )


def test_s26_dynamic_range_none():
    igc = ipi_igc()
    assert igc.dynamic_range is None
    assert igc.glas_gfm_covariance is None
    igc.dynamic_range = 255
    assert igc.dynamic_range == 255
    igc.dynamic_range = None
    assert igc.dynamic_range is None


@require_pynitf
@require_serialize
def test_s26_glas_values_saved(isolated_dir):
    """S26: dynamic_range and glas_gfm_covariance were python attributes of
    the connection, lost by a pickle or a shelve. Now kept in C++, as the
    ids are."""
    igc = ipi_igc()
    cov = simple_covariance()
    set_glas_values(igc, cov)
    check_glas_values(igc, cov)
    check_glas_values(pickle.loads(pickle.dumps(igc)), cov)
    geocal.write_shelve("igc.xml", igc)
    check_glas_values(geocal.read_shelve("igc.xml"), cov)
    igc.glas_gfm_covariance = None
    assert igc.glas_gfm_covariance is None
    assert igc.glas_gfm_covariance_des == ""
    with pytest.raises(TypeError):
        igc.glas_gfm_covariance = "not a covariance"


# --- S42: tp_collect --add-tp and an output it can't read ---


@require_serialize
def test_s42_tp_collect_add_tp_unreadable(isolated_dir, stereo_unit_test_data):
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
    with open("tpcol.xml", "w") as fh:
        fh.write("this isn't a tie point collection\n")
    r = subprocess.run(
        [
            "tp_collect",
            "--add-tp",
            "--number-x",
            "3",
            "--number-y",
            "3",
            "igc.xml",
            "tpcol.xml",
        ],
        check=False,
        capture_output=True,
        text=True,
    )
    # It was caught, and the file replaced by the new tie points alone
    assert r.returncode != 0
    with open("tpcol.xml") as fh:
        assert fh.read() == "this isn't a tie point collection\n"


# --- F5's questions ---


def test_f5_rpc_read_only_raises(gtiff_with_rpc, rpc):
    """Setting rpc on a GdalRasterImage opened read only raises (GDAL kept it
    only in a PAM side file, or dropped it)."""
    f = geocal.GdalRasterImage(gtiff_with_rpc)
    with pytest.raises(RuntimeError, match="read only"):
        f.rpc = rpc
    f2 = geocal.GdalRasterImage(gtiff_with_rpc, 1, 4, True)
    f2.rpc = rpc


@require_vicar
@require_serialize
def test_f5_ibis_file_flushes_before_pickle(isolated_dir):
    """An IbisFile open for write is flushed before it is pickled, so the copy
    reads what was written (it opened the file for WRITE again)."""
    f = geocal.IbisFile("t.ibis", 3, ["FULL", "DOUB"])
    for i in range(3):
        f[i, 0] = i + 1
        f[i, 1] = 0.5 * i
    f2 = pickle.loads(pickle.dumps(f))
    assert f2.access == geocal.IbisFile.UPDATE
    assert [f2[i, 0] for i in range(3)] == [1, 2, 3]
    assert [f2[i, 1] for i in range(3)] == [0.0, 0.5, 1.0]


# --- ISIS stand-ins ---

T0 = Time.parse_time("2003-01-01T11:11:00Z")
TSPACE = 1e-3


class FakeKernelList:
    def __init__(self) -> None:
        self.kernel_list: list[str] = []

    def load_kernel(self) -> None:
        pass


@pytest.fixture
def isis_stand_ins(monkeypatch):
    monkeypatch.setattr(
        isis_to_igc_mod,
        "SpicePlanetOrbit",
        lambda *a, **k: KeplerOrbit(T0 - 100, T0 + 100, T0),
    )
    monkeypatch.setattr(isis_to_igc_mod, "PlanetSimpleDem", lambda *a: SimpleDem())
    monkeypatch.setattr(
        isis_to_igc_mod,
        "Time",
        types.SimpleNamespace(
            time_sclk=lambda *a: T0,
            parse_time=lambda *a: T0,
            time_et=Time.time_et,
        ),
    )


def compare_subset(full, sub, l0, s0):
    dt = dg = 0.0
    for i, j in ((0, 0), (sub.number_line // 2, 10), (sub.number_line - 1, 50)):
        ics = ImageCoordinate(i, j)
        icf = ImageCoordinate(l0 + i, s0 + j)
        dt = max(dt, abs(sub.pixel_time(ics) - full.pixel_time(icf)))
        dg = max(
            dg,
            distance(
                sub.ground_coordinate_approx_height(ics, 0),
                full.ground_coordinate_approx_height(icf, 0),
            ),
        )
    return dt, dg


# --- S50: LRO WAC subsets in sample ---

WAC_NLINE = 14 * 40
WAC_NSAMP = 704


@pytest.fixture
def wac_stand_ins(isis_stand_ins, monkeypatch):
    monkeypatch.setattr(
        isis_to_igc_mod,
        "GdalRasterImage",
        lambda *a: MemoryRasterImage(WAC_NLINE, WAC_NSAMP),
    )
    # A framelet camera of 14 lines, as lro_wac_camera
    monkeypatch.setattr(
        isis_to_igc_mod,
        "lro_wac_camera",
        lambda *a: QuaternionCamera(
            Quaternion_double(1, 0, 0, 0),
            14,
            WAC_NSAMP,
            1.5e-2,
            1.5e-2,
            1000.0,
            FrameCoordinate(7, WAC_NSAMP / 2),
        ),
    )


def wac_igc(subset=None):
    lbl = {
        "IsisCube": {
            "Instrument": {
                "InstrumentId": "WAC-VIS",
                "SpacecraftClockStartCount": "0",
                "SpacecraftClockStopCount": "0",
                "InterframeDelay": {"value": 14 * TSPACE * 1e3, "unit": "ms"},
                "ExposureDuration": {"value": 1.0, "unit": "ms"},
                "InstrumentModeId": "COLOR",
            }
        }
    }
    img = types.SimpleNamespace(file_names=["wac.vis.even.cub"])
    found, igc = isis_to_igc_mod.LroWacIsisToIgc().isis_to_igc(
        img, lbl, FakeKernelList(), subset=subset, rad_scale=None
    )
    assert found
    return igc


def test_s50_lro_wac_sample_subset(wac_stand_ins):
    """S50: the subset's samples were ignored (the image and camera were
    all the samples)."""
    full = wac_igc()
    l0, s0 = 14 * 10, 200
    sub = wac_igc([l0, s0, 14 * 5, 100])
    assert sub.number_line == 70
    assert sub.number_sample == 100
    assert isinstance(sub.ipi.camera, SubCamera)
    assert sub.ipi.camera.number_line(0) == 14
    dt, dg = compare_subset(full, sub, l0, s0)
    assert dt < 1e-9
    assert dg < 1e-3
    # Past the image's samples
    with pytest.raises(RuntimeError):
        wac_igc([0, WAC_NSAMP - 50, 14, 100])


# --- S51: binned HiRISE ---

HIRISE_IK = {
    "INS-74699_FOCAL_LENGTH": 11994.9988,
    "INS-74699_PIXEL_PITCH": 0.012,
    "PIXEL_SAMPLES": 2048.0,
    "INS-74699_OD_K": [-0.0048509, 2.41312e-07, -1.62369e-13],
    "TRANSX": [-96.3935981, -0.000057, 0.012],
    "TRANSY": [107.9956, -0.012, -0.000057],
    "CCD_CENTER": [1024.5, 0.5],
}


def _ik(name):
    if name in HIRISE_IK:
        return HIRISE_IK[name]
    return HIRISE_IK[name.split("_", 1)[1]]


@pytest.fixture
def hirise_ik(monkeypatch):
    monkeypatch.setattr(
        spice_camera_mod,
        "SpiceHelper",
        types.SimpleNamespace(
            kernel_data_double=_ik,
            kernel_data_array_double=lambda n: np.array(_ik(n)),
        ),
    )


def test_s51_hirise_camera_binned(hirise_ik):
    cam = geocal.hirise_camera(5, 2, 64)
    assert cam.number_sample(0) == 1024
    assert cam.bin_mode == 2
    cam1 = geocal.hirise_camera(5)
    assert cam1.number_sample(0) == 2048
    # The same look at the same CCD pixel: binned sample s covers unbinned
    # samples 2s and 2s + 1 (TDI moves the line, the same for both here)
    lv2 = cam.sc_look_vector(FrameCoordinate(0, 100), 0).direction
    lv1a = cam1.sc_look_vector(FrameCoordinate(0, 200), 0).direction
    lv1b = cam1.sc_look_vector(FrameCoordinate(0, 201), 0).direction
    assert np.dot(lv2, lv1a) > np.dot(lv1a, lv1b) * 0 + 0.999999
    with pytest.raises(ValueError):
        geocal.hirise_camera(5, 3)


def test_s51_hirise_handler_binned(isis_stand_ins, hirise_ik):
    """S51: the handler made the unbinned TDI 128 camera, so a binned image
    raised (its samples didn't match), and another TDI was off in line."""
    lbl = {
        "IsisCube": {
            "Instrument": {
                "InstrumentId": "HIRISE",
                "SpacecraftClockStartCount": "0",
                "DeltaLineTimerCount": -1184,
                "Tdi": 64,
                "Summing": 2,
                "LineExposureDuration": {
                    "value": 2 * TSPACE * 1e6,
                    "unit": "MICROSECONDS",
                },
                "CpmmNumber": 0,
            }
        }
    }
    found, igc = isis_to_igc_mod.HiriseIsisToIgc(rad_scale=None).isis_to_igc(
        MemoryRasterImage(100, 1024), lbl, FakeKernelList()
    )
    assert found
    cam = igc.ipi.camera
    assert cam.bin_mode == 2
    assert cam.number_sample(0) == 1024
    assert cam.ccd_off[1] == pytest.approx(0.5 + 64 / 2)


# --- S49: HRSC ---


def write_fake_hrsc_cube(fname, rows):
    """A file with an ISIS style attached label and a LineScanTimes table
    (EphemerisTime, ExposureTime, LineStart), enough for read_isis_table."""
    rec = np.array(rows, dtype=[("et", "<f8"), ("ex", "<f8"), ("ls", "<i4")]).tobytes()
    lbl_tmpl = (
        "Object = IsisCube\n"
        "  Group = Instrument\n"
        "    InstrumentId = HRSC\n"
        "  End_Group\n"
        "End_Object\n\n"
        "Object = Table\n"
        "  Name      = LineScanTimes\n"
        "  StartByte = {start:>10}\n"
        "  Bytes     = {nbytes}\n"
        "  Records   = {nrec}\n"
        "  ByteOrder = Lsb\n\n"
        "  Group = Field\n    Name = EphemerisTime\n    Type = Double\n"
        "    Size = 1\n  End_Group\n\n"
        "  Group = Field\n    Name = ExposureTime\n    Type = Double\n"
        "    Size = 1\n  End_Group\n\n"
        "  Group = Field\n    Name = LineStart\n    Type = Integer\n"
        "    Size = 1\n  End_Group\n"
        "End_Object\n"
        "End\n"
    )
    lbl = lbl_tmpl.format(start=1000000, nbytes=len(rec), nrec=len(rows))
    start = len(lbl.encode()) + 1
    lbl = lbl_tmpl.format(start=start, nbytes=len(rec), nrec=len(rows))
    with open(fname, "wb") as fh:
        fh.write(lbl.encode())
        fh.write(rec)


def test_s49_read_isis_table(isolated_dir):
    rows = [(1000.0, 2e-3, 1), (1000.5, 4e-3, 251)]
    write_fake_hrsc_cube("h.cub", rows)
    t = geocal.read_isis_table("h.cub", "LineScanTimes")
    assert list(t["LineStart"]) == [1, 251]
    assert list(t["EphemerisTime"]) == [1000.0, 1000.5]
    assert list(t["ExposureTime"]) == [2e-3, 4e-3]
    with pytest.raises(KeyError):
        geocal.read_isis_table("h.cub", "NoSuchTable")


def test_s49_hrsc_line_times():
    """As ISIS's VariableLineScanCameraDetectorMap: the row's time is the
    start of its first line."""
    t = isis_to_igc_mod.hrsc_line_times(
        np.array([1000.0, 1000.5]), np.array([2e-3, 4e-3]), np.array([1, 251]), 0, 300
    )
    assert len(t) == 300
    assert t[0].et == pytest.approx(1000.0 + 0.5 * 2e-3)
    assert t[249].et == pytest.approx(1000.0 + 249.5 * 2e-3)
    assert t[250].et == pytest.approx(1000.5 + 0.5 * 4e-3)
    t2 = isis_to_igc_mod.hrsc_line_times(
        np.array([1000.0, 1000.5]), np.array([2e-3, 4e-3]), np.array([1, 251]), 240, 20
    )
    assert [x.et for x in t2] == pytest.approx([x.et for x in t[240:260]])


def test_s49_hrsc_handler(isis_stand_ins, monkeypatch, isolated_dir):
    """S49: HRSC was a copy of the CTX handler (MRO's clock and the CTX
    camera) and wasn't registered. Now the times come from the
    LineScanTimes table and the camera is hrsc_camera; only the nadir
    channel without summing."""
    et0 = T0.et
    write_fake_hrsc_cube("h.cub", [(et0, TSPACE, 1), (et0 + 0.25, 2 * TSPACE, 251)])
    nsamp = 400
    monkeypatch.setattr(
        isis_to_igc_mod,
        "hrsc_camera",
        lambda: QuaternionCamera(
            Quaternion_double(1, 0, 0, 0),
            1,
            nsamp,
            1.5e-2,
            1.5e-2,
            1000.0,
            FrameCoordinate(0.5, nsamp / 2),
        ),
    )
    img = MemoryRasterImage(300, nsamp)
    img.file_names = ["h.cub"]
    inst = {"InstrumentId": "HRSC", "DetectorId": "MEX_HRSC_NADIR", "Summing": 1}
    h = isis_to_igc_mod.HrscIsisToIgc()
    found, igc = h.isis_to_igc(
        img, {"IsisCube": {"Instrument": inst}}, FakeKernelList()
    )
    assert found
    assert igc.pixel_time(ImageCoordinate(0, 0)) - T0 == pytest.approx(
        0.5 * TSPACE, abs=1e-6
    )
    assert igc.pixel_time(ImageCoordinate(260, 0)) - T0 == pytest.approx(
        0.25 + 10.5 * 2 * TSPACE, abs=1e-6
    )
    found, sub = h.isis_to_igc(
        img,
        {"IsisCube": {"Instrument": inst}},
        FakeKernelList(),
        subset=[240, 50, 30, 100],
    )
    dt, dg = compare_subset(igc, sub, 240, 50)
    assert dt < 1e-7
    assert dg < 1e-3
    for k, v in (("DetectorId", "MEX_HRSC_S1"), ("Summing", 2)):
        bad = dict(inst, **{k: v})
        with pytest.raises(RuntimeError):
            h.isis_to_igc(img, {"IsisCube": {"Instrument": bad}}, FakeKernelList())
    assert any(
        isinstance(x, isis_to_igc_mod.HrscIsisToIgc)
        for x in _default_handles(isis_to_igc_mod.IsisToIgcHandleSet)
    )


def _default_handles(cls):
    hs = cls.default_handle_set()
    for attr in ("handle_set", "handles", "_handle_set"):
        if hasattr(hs, attr):
            v = getattr(hs, attr)
            if isinstance(v, dict):
                return [h for lst in v.values() for h in lst]
            return list(v)
    return []
