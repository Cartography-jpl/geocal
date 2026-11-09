import glob
import os

import pytest
from fixtures.require_check import require_mars_spice

from geocal import SpiceKernelByTime, Time, pds_label, pds_label_text


def test_pds_label_text(unit_test_data):
    fname = unit_test_data / "mars_kernel/mro_kernel/spk/mro_psp6_ssd_mro110c.lbl"
    txt = pds_label_text(fname)
    assert (
        txt
        == b"""PDS_VERSION_ID               = PDS3
RECORD_TYPE                  = FIXED_LENGTH
RECORD_BYTES                 = 1024
^SPICE_KERNEL                = "mro_psp6_ssd_mro110c.bsp"
MISSION_NAME                 = "MARS RECONNAISSANCE ORBITER"
SPACECRAFT_NAME              = "MARS RECONNAISSANCE ORBITER"
DATA_SET_ID                  = "MRO-M-SPICE-6-V1.0"
KERNEL_TYPE_ID               = SPK
PRODUCT_ID                   = "mro_psp6_ssd_mro110c.bsp"
PRODUCT_CREATION_TIME        = 2015-08-27T11:21:49
PRODUCER_ID                  = "SSD/JPL"
MISSION_PHASE_NAME           = "PRIMARY SCIENCE"
PRODUCT_VERSION_TYPE         = ACTUAL
PLATFORM_OR_MOUNTING_NAME    = "N/A"
START_TIME                   = 2008-01-01T00:00:00
STOP_TIME                    = 2008-04-01T01:00:00
SPACECRAFT_CLOCK_START_COUNT = "N/A"
SPACECRAFT_CLOCK_STOP_COUNT  = "N/A"
TARGET_NAME                  = MARS
INSTRUMENT_NAME              = "N/A"
NAIF_INSTRUMENT_ID           = "N/A"
SOURCE_PRODUCT_ID            = "N/A"
NOTE                         = "See comments in the file for details"
OBJECT                       = SPICE_KERNEL
  INTERCHANGE_FORMAT         = BINARY
  KERNEL_TYPE                = EPHEMERIS
  DESCRIPTION                = "MRO SPICE SPK file providing MRO spacecraft
trajectory, determined using Mars gravity field MRO110C, for a part of the
Primary Science phase of the mission, created by the Solar System Dynamics
group, JPL. "
END_OBJECT                   = SPICE_KERNEL
END
"""
    )


def test_pds_label(unit_test_data):
    fname = unit_test_data / "mars_kernel/mro_kernel/spk/mro_psp6_ssd_mro110c.lbl"
    d = pds_label(fname)
    assert d["KERNEL_TYPE"] == "EPHEMERIS"


def test_spice_kernel_by_time(unit_test_data):
    bdir = str(unit_test_data / "mars_kernel/mro_kernel/spk") + "/"
    kdata = SpiceKernelByTime(glob.glob(bdir + "mro_*_ssd_mro110c.lbl"))
    tstart = Time.parse_time("2008-02-23T03:36:10.894Z")
    assert kdata.kernel(tstart) == bdir + "mro_psp6_ssd_mro110c.bsp"


@require_mars_spice
def test_spice_kernel_by_time_binary():
    """Test that works with actual mars spice kernel data"""
    kfile = os.environ["MARS_KERNEL"] + "/mro_kernel/mro_create_json.ker"
    flist = [os.environ["MARS_KERNEL"] + "/mro_kernel/spk/mro_psp6_ssd_mro95a.bsp"]
    if not os.path.exists(flist[0]) or not os.path.exists(kfile):
        pytest.skip("kernel data not found")
    kdata = SpiceKernelByTime(flist, kernel_file=kfile)
    tstart = Time.parse_time("2008-02-23T03:36:10.894Z")
    assert kdata.kernel(tstart) == flist[0]
    flist = [os.environ["MARS_KERNEL"] + "/mro_kernel/ck/mro_sc_psp_080219_080225.bc"]
    kdata = SpiceKernelByTime(flist, kernel_file=kfile)
    tstart = Time.parse_time("2008-02-23T03:36:10.894Z")
    assert kdata.kernel(tstart) == flist[0]


# Depends on data we don't want to assume is available
@pytest.mark.skip(
    reason="Depends on a HiRISE ISIS cube in /data/smyth that we don't want to assume is available"
)
def test_pds_label_isis():
    """ISIS is almost the same as PDS, test this on a file"""
    fname = "/data/smyth/MarsHirise/Gale/esp_025012_1745_red2.norm.cub"
    lbl = pds_label(fname)
    print(lbl["SpacecraftClockStartCount"])
    print(lbl["StartTime"])
    print(lbl["InstrumentId"])


def test_spice_kernel_by_time_errors(unit_test_data):
    bdir = str(unit_test_data / "mars_kernel/mro_kernel/spk") + "/"
    flist = glob.glob(bdir + "mro_*_ssd_mro110c.lbl")
    kdata = SpiceKernelByTime(flist)
    # Before the start of the kernel
    with pytest.raises(ValueError):
        kdata.kernel(Time.parse_time("2000-01-01T00:00:00Z"))
    # After the end of the kernel (stop time 2008-04-01T01:00:00)
    with pytest.raises(ValueError, match="Kernel file"):
        kdata.kernel(Time.parse_time("2012-01-01T00:00:00Z"))
    with pytest.raises(RuntimeError, match="Unrecognized file extension"):
        SpiceKernelByTime(["foo.txt"])
    with pytest.raises(RuntimeError, match="Need kernel_file"):
        SpiceKernelByTime(["foo.bsp"])
    with pytest.raises(RuntimeError, match="Need kernel_file"):
        SpiceKernelByTime(["foo.bc"])


def test_spice_kernel_by_time_pickle(unit_test_data):
    import pickle

    bdir = str(unit_test_data / "mars_kernel/mro_kernel/spk") + "/"
    kdata = SpiceKernelByTime(glob.glob(bdir + "mro_*_ssd_mro110c.lbl"))
    kdata2 = pickle.loads(pickle.dumps(kdata))
    tm = Time.parse_time("2008-02-23T03:36:10.894Z")
    assert kdata2.kernel(tm) == kdata.kernel(tm)
    assert kdata2.tstart_et == kdata.tstart_et
    assert kdata2.tend_et == kdata.tend_et


def test_spice_kernel_by_time_binary_fake(monkeypatch):
    """Test parsing of the output of brief and ckbrief, using canned output
    in place of running the SPICE utilities (which need Mars kernels)."""
    import subprocess
    from types import SimpleNamespace

    t1 = "2008-01-01T00:00:00"
    t2 = "2008-02-01T00:00:00"
    # brief: the last-but-two line has the two times, 40 character split
    brief_out = b"header\n\n" + (t1.encode().ljust(40) + t2.encode()) + b"\nfooter\n"
    # ckbrief: "date time date time" separated by spaces
    ck_out = b"header\n\n  2008-01-01 00:00:00 2008-02-01 00:00:00\nfooter\n"

    def fake_run(cmd, check, capture_output):
        return SimpleNamespace(stdout=brief_out if cmd[0] == "brief" else ck_out)

    monkeypatch.setattr(subprocess, "run", fake_run)
    kdata = SpiceKernelByTime(["a.bsp", "b.bc"], kernel_file="k.ker")
    tm = Time.parse_time("2008-01-15T00:00:00")
    assert kdata.kernel(tm) in (os.path.abspath("a.bsp"), os.path.abspath("b.bc"))
    assert kdata.tstart_et[0] == pytest.approx(Time.parse_time(t1).et)
    assert kdata.tend_et[0] == pytest.approx(Time.parse_time(t2).et)
    assert len(kdata.kernel_file) == 2
