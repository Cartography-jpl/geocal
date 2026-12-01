# Fix plan 2 (claude_notes/bug_hunt_fix_plan_2.md), step P15, the part done
# before rifle: the ISIS subsets and kernel list (findings 71 and 157). ISIS,
# the Mars and Moon SPICE kernels and the real cubes aren't needed: the
# handlers' SPICE parts (orbit, sclk times, kernel values, camera) are
# replaced by Earth stand-ins (a KeplerOrbit, a QuaternionCamera, SimpleDem),
# so what is tested is the handlers' own time and sample arithmetic. Rifle
# checks the same on the real cubes with
# script/bug_hunt/findings_rifle/0214_071_subset.py and 0215_157_kernels.py.
import importlib
import os
import subprocess
import types

import pytest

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

# geocal.isis_to_igc is also the name of the function, so get the modules
isis_support = importlib.import_module("geocal.isis_support")
isis_to_igc_mod = importlib.import_module("geocal.isis_to_igc")
mars_igc_mod = importlib.import_module("geocal.mars_igc")

T0 = Time.parse_time("2003-01-01T11:11:00Z")
NLINE_FULL = 4000
NSAMP_FULL = 2048
# Line time; the stand-in labels give it in each instrument's own unit
TSPACE = 1e-3


def stand_in_camera(nsamp: int = NSAMP_FULL) -> QuaternionCamera:
    """A push broom with a fixed principal point, so its geometry doesn't
    depend on nsamp (as the real SPICE cameras)."""
    return QuaternionCamera(
        Quaternion_double(1, 0, 0, 0),
        1,
        nsamp,
        1.5e-2,
        1.5e-2,
        1000.0,
        FrameCoordinate(0.5, NSAMP_FULL / 2),
    )


@pytest.fixture
def stand_ins(monkeypatch):
    """Replace the SPICE parts of isis_to_igc and mars_igc by Earth stand-ins."""
    for m in (isis_to_igc_mod, mars_igc_mod):
        monkeypatch.setattr(
            m, "SpicePlanetOrbit", lambda *a, **k: KeplerOrbit(T0 - 100, T0 + 100, T0)
        )
        monkeypatch.setattr(m, "PlanetSimpleDem", lambda *a: SimpleDem())
        monkeypatch.setattr(
            m,
            "Time",
            types.SimpleNamespace(time_sclk=lambda *a: T0, parse_time=lambda *a: T0),
        )

    def ctx_camera(start_sample=0, nsamp=None):
        # As spice_camera.ctx_camera: the full camera, then a SubCamera
        if nsamp is None:
            nsamp = NSAMP_FULL
        cam = stand_in_camera(nsamp + abs(start_sample))
        if start_sample != 0:
            return SubCamera(cam, 0, start_sample, 1, nsamp)
        return cam

    for m in (isis_to_igc_mod, mars_igc_mod):
        monkeypatch.setattr(m, "ctx_camera", ctx_camera)
        monkeypatch.setattr(m, "hirise_camera", lambda *a, **k: stand_in_camera())
    monkeypatch.setattr(
        isis_to_igc_mod, "lro_nac_camera", lambda *a, **k: stand_in_camera()
    )
    # CTX makes its own SpiceKernelList, which would find and load the kernels
    monkeypatch.setattr(isis_to_igc_mod, "SpiceKernelList", lambda *a: FakeKernelList())
    monkeypatch.setattr(
        isis_to_igc_mod,
        "SpiceHelper",
        types.SimpleNamespace(kernel_data_double=lambda *a: 0.0),
    )


def isis_label(instrument: str) -> dict:
    """The parts of an ISIS label each handler reads."""
    if instrument == "CTX":
        inst = {
            "InstrumentId": "CTX",
            "SpacecraftClockCount": "0",
            "LineExposureDuration": {"value": TSPACE * 1e3, "unit": "MSEC"},
            "SpatialSumming": 1,
            "SampleFirstPixel": 0,
        }
    elif instrument == "HIRISE":
        # tstart is moved by the TDI and summing terms; DeltaLineTimerCount
        # -1184 makes the unbinned rate 0, so tstart stays T0
        inst = {
            "InstrumentId": "HIRISE",
            "SpacecraftClockStartCount": "0",
            "DeltaLineTimerCount": -1184,
            "Tdi": 128,
            "Summing": 1,
            "LineExposureDuration": {"value": TSPACE * 1e6, "unit": "MICROSECONDS"},
            "CpmmNumber": 0,
        }
    elif instrument == "NACL":
        inst = {
            "InstrumentId": "NACL",
            "FrameId": "LEFT",
            "SpacecraftClockPrerollCount": "0",
            "LineExposureDuration": {"value": TSPACE * 1e3, "unit": "ms"},
            "SpatialSumming": 1,
        }
    return {"IsisCube": {"Instrument": inst}}


class FakeKernelList:
    def __init__(self) -> None:
        self.kernel_list: list[str] = []

    def load_kernel(self) -> None:
        pass


HANDLERS = {
    "CTX": isis_to_igc_mod.CtxIsisToIgc(),
    "HIRISE": isis_to_igc_mod.HiriseIsisToIgc(rad_scale=None),
    "NACL": isis_to_igc_mod.LroNacIsisToIgc(),
}


def handler_igc(instrument: str, subset=None):
    img = MemoryRasterImage(NLINE_FULL, NSAMP_FULL)
    kw = {"rad_scale": None} if instrument == "NACL" else {}
    found, igc = HANDLERS[instrument].isis_to_igc(
        img, isis_label(instrument), FakeKernelList(), subset=subset, **kw
    )
    assert found
    return igc


def compare_subset(full, sub, l0: int, s0: int) -> tuple[float, float]:
    """The largest time and ground differences between the subset's pixel
    (i, j) and the full image's (l0 + i, s0 + j)."""
    dt = dg = 0.0
    for i, j in ((0, 0), (sub.number_line // 2, 10), (sub.number_line - 1, 100)):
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


@pytest.mark.parametrize("instrument", ["CTX", "HIRISE", "NACL"])
@pytest.mark.parametrize("l0,s0,nsamp", [(3000, 0, NSAMP_FULL), (3000, 200, 400)])
def test_f71_f157_isis_subset(stand_ins, instrument, l0, s0, nsamp):
    """71 (HiRISE and LRO NAC lines, LRO NAC samples) and 157 (CTX samples):
    the subset's pixel (i, j) is the full image's (l0 + i, s0 + j), in time
    and on the ground. Before: HiRISE 3 s (3000 lines) late, LRO NAC the
    same, the sample subsets 200 samples off, HiRISE's raised."""
    full = handler_igc(instrument)
    sub = handler_igc(instrument, [l0, s0, 200, nsamp])
    assert sub.number_line == 200
    assert sub.number_sample == nsamp
    dt, dg = compare_subset(full, sub, l0, s0)
    assert dt < 1e-9
    assert dg < 1e-3
    # The stand-in is sensitive: a pixel off moves the ground point by metres
    assert (
        distance(
            full.ground_coordinate_approx_height(ImageCoordinate(l0, s0), 0),
            full.ground_coordinate_approx_height(ImageCoordinate(l0 + 1, s0 + 1), 0),
        )
        > 1
    )


@pytest.mark.parametrize("instrument", ["HIRISE", "NACL"])
def test_f71_isis_subset_outside_camera(stand_ins, instrument):
    with pytest.raises((RuntimeError, ValueError)):
        handler_igc(instrument, [0, NSAMP_FULL - 100, 100, 200])


def test_f71_hirise_full_width_keeps_camera(stand_ins):
    """A subset of all the samples keeps the camera itself (no SubCamera)."""
    igc = handler_igc("HIRISE", [10, 0, 100, NSAMP_FULL])
    assert not isinstance(igc.ipi.camera, SubCamera)
    igc = handler_igc("HIRISE", [10, 5, 100, 50])
    assert isinstance(igc.ipi.camera, SubCamera)


# --- 157: mars_igc (deprecated) uses all four subset values ---


@pytest.fixture
def mars_igc_stand_ins(stand_ins, monkeypatch, isolated_dir):
    monkeypatch.setenv("MARS_KERNEL", os.getcwd())
    kernel = types.SimpleNamespace(kernel=lambda t: "fake.bsp")
    monkeypatch.setattr(
        mars_igc_mod,
        "read_shelve",
        lambda f: {"ck_kernel": kernel, "spk_kernel": kernel},
    )
    left_mask, right_mask = 38, 18
    monkeypatch.setattr(
        mars_igc_mod,
        "GdalRasterImage",
        lambda f: MemoryRasterImage(NLINE_FULL, NSAMP_FULL + left_mask + right_mask),
    )


def ctx_pds_label():
    return {
        "INSTRUMENT_NAME": "CONTEXT CAMERA",
        "START_TIME": "x",
        "SAMPLE_BIT_MODE_ID": "LINEAR",
        "SPACECRAFT_CLOCK_START_COUNT": "0",
        "LINE_EXPOSURE_DURATION": f"{TSPACE * 1e3} <MSEC>",
        "SAMPLING_FACTOR": "1",
    }


def hirise_pds_label():
    # tspace = unbinned rate * Summing; DeltaLineTimerCount gives a 1 ms rate
    # and the TDI and summing terms cancel for Tdi 2, Summing 1 (- 0.5 + 0.5)
    return {
        "InstrumentId": "HIRISE",
        "StartTime": "x",
        "SpacecraftClockStartCount": "0",
        "DeltaLineTimerCount": (TSPACE * 1e6 - 74.0) * 16,
        "Summing": "1",
        "Tdi": "2",
        "ChannelNumber": "1",
        "CpmmNumber": "0",
    }


@pytest.mark.parametrize("instrument", ["CTX", "HIRISE"])
def test_f157_mars_igc_subset(mars_igc_stand_ins, instrument):
    if instrument == "CTX":

        def make(subset=None):
            return mars_igc_mod.igc_mro_context(
                "fake.img", lbl=ctx_pds_label(), subset=subset
            )

    else:

        def make(subset=None):
            return mars_igc_mod.igc_mro_hirise(
                "fake.img", lbl=hirise_pds_label(), subset=subset, rad_scale=1
            )

    full = make()
    assert full.number_sample == NSAMP_FULL
    l0, s0 = 3000, 200
    sub = make([l0, s0, 200, 400])
    assert sub.number_sample == 400
    dt, dg = compare_subset(full, sub, l0, s0)
    assert dt < 1e-9
    assert dg < 1e-3
    with pytest.raises(RuntimeError):
        make([l0, NSAMP_FULL - 100, 200, 400])


# --- 157: read_kernel_from_isis and find_isis_kernel_file ---


def kernels_label(**kw) -> dict:
    k = {
        "LeapSecond": "$base/kernels/lsk/naif0012.tls",
        "TargetAttitudeShape": [
            "$base/kernels/pck/pck00009.tpc",
            "$base/kernels/pck/mars_iau2000_v1.tpc",
        ],
        "TargetPosition": ["Table", "$base/kernels/spk/de430.bsp"],
        "InstrumentPointing": ["Table", "$mro/kernels/ck/a.bc", "$mro/kernels/fk/b.tf"],
        "Instrument": "$mro/kernels/ik/mro_ctx_v11.ti",
        "SpacecraftClock": "$mro/kernels/sclk/MRO_SCLKSCET.00112.65536.tsc",
        "InstrumentPosition": ["Table", "$mro/kernels/spk/c.bsp"],
        "InstrumentAddendum": "Null",
    }
    k.update(kw)
    return {"IsisCube": {"Kernels": k}}


def test_f157_kernel_list_keeps_first_entry():
    """Only "Table" is skipped, not the first entry of every list (rifle saw
    pck00009.tpc dropped from every cube)."""
    klist = geocal.kernel_list_from_isis_label(kernels_label())
    assert klist == [
        "$base/kernels/lsk/naif0012.tls",
        "$base/kernels/pck/pck00009.tpc",
        "$base/kernels/pck/mars_iau2000_v1.tpc",
        "$base/kernels/spk/de430.bsp",
        "$mro/kernels/ck/a.bc",
        "$mro/kernels/fk/b.tf",
        "$mro/kernels/ik/mro_ctx_v11.ti",
        "$mro/kernels/sclk/MRO_SCLKSCET.00112.65536.tsc",
        "$mro/kernels/spk/c.bsp",
    ]
    # A value that is only "Table" names no file
    klist = geocal.kernel_list_from_isis_label(
        kernels_label(InstrumentPointing="Table")
    )
    assert "Table" not in klist


def test_f157_read_kernel_from_isis_uses_label(monkeypatch):
    """read_kernel_from_isis goes through the same list."""

    class FakeImage:
        def __init__(self, fname):
            pass

        def metadata_list(self, domain):
            import json

            return [json.dumps(kernels_label())]

    monkeypatch.setattr(isis_support, "GdalRasterImage", FakeImage)
    klist = geocal.read_kernel_from_isis("fake.cub")
    assert "$base/kernels/pck/pck00009.tpc" in list(klist.kernel_list)


@pytest.fixture
def isis_dirs(isolated_dir, monkeypatch):
    os.makedirs("isisdata")
    with open("isisdata/rclone.conf", "w") as fh:
        fh.write("")
    monkeypatch.setenv("ISISROOT", os.getcwd())
    monkeypatch.setenv("ISISDATA", os.getcwd() + "/isisdata")
    monkeypatch.setenv("SPICECACHE", os.getcwd() + "/cache")


def fake_run(curl_status: int, curl_writes: bool):
    """subprocess.run stand-in: mkdir runs, rclone gets nothing, curl writes
    (or not) the output file and returns curl_status."""
    real_run = subprocess.run
    calls = []

    def run(cmd, *a, **k):
        calls.append(cmd)
        if cmd[0] == "mkdir":
            return real_run(cmd, *a, **k)
        if cmd[0] == "curl":
            assert "-f" in cmd[1] or "-f" in cmd, cmd
            if curl_writes:
                with open(cmd[cmd.index("-o") + 1], "w") as fh:
                    fh.write("<html>404 Not Found</html>")
            return subprocess.CompletedProcess(cmd, curl_status)
        return subprocess.CompletedProcess(cmd, 0)

    return run, calls


def test_f157_find_isis_kernel_file_http_error(isis_dirs, monkeypatch):
    """A failed download raises and leaves no file (it was returned, with
    the server's error page as the kernel)."""
    run, calls = fake_run(22, True)
    monkeypatch.setattr(isis_support.subprocess, "run", run)
    with pytest.raises(RuntimeError, match="downloading"):
        geocal.find_isis_kernel_file("$mro/kernels/spk/missing.bsp")
    assert not os.path.exists("cache/mro/kernels/spk/missing.bsp")
    assert any(c[0] == "curl" for c in calls)


def test_f157_find_isis_kernel_file_download_ok(isis_dirs, monkeypatch):
    run, _ = fake_run(0, True)
    monkeypatch.setattr(isis_support.subprocess, "run", run)
    f = geocal.find_isis_kernel_file("$mro/kernels/spk/there.bsp")
    assert f == os.getcwd() + "/cache/mro/kernels/spk/there.bsp"
    assert os.path.exists(f)
