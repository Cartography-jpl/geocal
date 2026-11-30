# Helpers for the bintest tests that run a program in python/bin for real.
#
# We run the program from the source tree (not the installed copy), with the
# source tree geocal package, and with wrappers for python/bin at the front
# of PATH so programs that run other programs (e.g., rsm_tiepoint runs
# rsm_project) also use the source tree version. Matplotlib uses the
# non-interactive Agg backend, so programs that call plt.show() don't block.
import atexit
import os
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

import numpy as np

import geocal

python_dir = Path(__file__).parent.parent.parent.absolute()
bin_dir = python_dir / "bin"


_shim_dir = None


def shim_dir():
    """The programs in python/bin aren't executable in the source tree (the
    install makes them so), so a program that runs another program (e.g.,
    rsm_improve runs sba) would find the installed copy. This makes a
    directory with an executable wrapper for each program in python/bin, that
    runs the source tree version."""
    global _shim_dir
    if _shim_dir is None:
        _shim_dir = tempfile.mkdtemp(prefix="geocal_bin_shim")
        atexit.register(shutil.rmtree, _shim_dir, True)
        for f in bin_dir.iterdir():
            if f.is_file() and f.suffix != ".pdf" and f.name != "bin.am":
                w = Path(_shim_dir) / f.name
                w.write_text(
                    f"#!{sys.executable}\n"
                    "import os\n"
                    "import sys\n"
                    f"os.execv({sys.executable!r}, [{sys.executable!r}, {str(f)!r}, "
                    "*sys.argv[1:]])\n"
                )
                w.chmod(0o755)
    return _shim_dir


def bin_env():
    env = dict(os.environ)
    env["PYTHONPATH"] = os.pathsep.join(
        [str(python_dir)] + ([env["PYTHONPATH"]] if env.get("PYTHONPATH") else [])
    )
    env["PATH"] = os.pathsep.join([shim_dir(), env.get("PATH", "")])
    env["MPLBACKEND"] = "Agg"
    return env


def run_bin(name, *args, check=True, timeout=300):
    """Run python/bin/<name> with the given arguments, return the
    CompletedProcess with stdout and stderr as text. If check is True (the
    default) a failing program raises an error that includes its stderr."""
    r = subprocess.run(
        [sys.executable, str(bin_dir / name), *[str(a) for a in args]],
        check=False,
        env=bin_env(),
        stdin=subprocess.DEVNULL,
        capture_output=True,
        text=True,
        timeout=timeout,
    )
    if check and r.returncode != 0:
        raise RuntimeError(
            f"{name} failed with return code {r.returncode}\n"
            f"stdout:\n{r.stdout}\nstderr:\n{r.stderr}"
        )
    return r


def make_stereo_shelf(stereo_unit_test_data):
    """Create dem_initial.xml with the Stereo test data DEM and igc.xml with an
    IgcArray of the 3 images. This is what the shelve_dem and
    shelve_igccol programs do (see tp_collect_test), but done in process
    since starting each program takes a few seconds."""
    dem = geocal.VicarLiteDem(str(stereo_unit_test_data / "nevada_elv_aoi.img"), True)
    geocal.write_shelve("dem_initial.xml", dem)
    igc = geocal.IgcArray(
        [
            geocal.VicarImageGroundConnection(
                str(stereo_unit_test_data / f"10MAY21-{i}.img"), dem, title=f"Image {i}"
            )
            for i in (1, 2, 3)
        ]
    )
    geocal.write_shelve("igc.xml", igc)


def make_stereo_tpcol(
    igccol, dem, pixels=((1000, 1000), (500, 500), (1500, 1200), (800, 1300)), gcp=()
):
    """Make a TiePointCollection for the Stereo igccol, with tie points at the
    given (x, y) DEM pixels. The image locations are exactly where the igccol
    predicts them, and the ground location is on the DEM. The tie points with
    index in gcp are flagged as GCPs."""
    mi = dem.map_info
    tpcol = geocal.TiePointCollection()
    for k, (x, y) in enumerate(pixels):
        gp = mi.ground_coordinate(x, y, geocal.SimpleDem(dem.elevation(y, x)))
        tp = geocal.TiePoint(igccol.number_image)
        tp.id = k + 1
        tp.is_gcp = k in gcp
        tp.ground_location = gp
        for i in range(igccol.number_image):
            tp.image_coordinate(i, igccol.image_coordinate(i, gp), 0.1, 0.2)
        tpcol.append(tp)
    return tpcol


def make_rsm_image(
    stereo_unit_test_data,
    fname,
    index=1,
    hmin=1000.0,
    hmax=1800.0,
    margin=50,
    local_rc=False,
):
    """Make a copy of the Stereo image <index> (which has a RPC) as the VICAR
    file fname, with a RSM fit to the RPC added (like the output of
    mars_generate_rsm). Returns the original RPC igc, to compare against."""
    dem = geocal.VicarLiteDem(str(stereo_unit_test_data / "nevada_elv_aoi.img"), True)
    igc = geocal.VicarImageGroundConnection(
        str(stereo_unit_test_data / f"10MAY21-{index}.img"), dem
    )
    # The ground adjustments of rsm_improve only work with a local rectangular
    # coordinate system.
    conv = (
        geocal.LocalRcConverter(geocal.LocalRcParameter(igc))
        if local_rc
        else geocal.GeodeticRadianConverter()
    )
    # Denominators of degree 1: a degree 3 fit of this small image has a
    # denominator that changes sign, which the fit refuses (finding 205)
    rp = geocal.RsmRationalPolynomial(3, 3, 3, 1, 1, 1, 3, 1)
    rp.fit(
        igc,
        conv,
        hmin,
        hmax,
        -margin,
        igc.number_line + margin,
        -margin,
        igc.number_sample + margin,
    )
    rsm = geocal.Rsm(rp, conv)
    rsm.fill_in_ground_domain_vertex(igc, hmin, hmax)
    shutil.copy(stereo_unit_test_data / f"10MAY21-{index}.img", fname)
    f = geocal.VicarRasterImage(str(fname), 1, geocal.VicarFile.UPDATE)
    f.set_rsm(rsm, geocal.VicarFile.RSM_XML_FILE)
    f.close()
    return igc


def small_map_file(stereo_unit_test_data, fname, x=300, y=300, nx=60, ny=50):
    """Write a small VICAR file with a map info (a subset of the DOQ, at
    about 1 m resolution), used for the --map-info options. Returns the
    MapInfo."""
    ref = geocal.VicarLiteRasterImage(str(stereo_unit_test_data / "nevada_doq_aoi.img"))
    mi = ref.map_info.subset(x, y, nx, ny)
    f = geocal.VicarRasterImage(str(fname), mi, "BYTE")
    f.close()
    return mi


GLAS_NLINE = 256
GLAS_NSAMP = 256


def make_glas_image(fname):
    """Make a small VICAR file with a GLAS/GFM IGC (a Kepler orbit pushbroom,
    about 2 m pixels), like the Mars VICAR files that rsm_project and
    rsm_improve work on. The image data is a ramp in the sample direction
    (value = sample). Returns the igc, and requires pynitf."""
    nl, ns = GLAS_NLINE, GLAS_NSAMP
    orb = geocal.KeplerOrbit()
    tm = geocal.Time.parse_time("2015-02-03T10:00:00Z")
    qcam = geocal.QuaternionCamera(
        geocal.Quaternion_double(1, 0, 0, 0),
        1,
        ns,
        2e-3,
        2e-3,
        2.85e3 / 4,
        geocal.FrameCoordinate(0, ns / 2),
    )
    tdelta = 7.5e-5 * 4
    tt = geocal.ConstantSpacingTimeTable(tm, tm + tdelta * (nl - 1), tdelta)
    cam = geocal.GlasGfmCamera(1, ns)
    cam.delta_sample_pair = ns
    cam.focal_length = qcam.focal_length * 1e-3
    slc1 = qcam.sc_look_vector(geocal.FrameCoordinate(0, 0), 0)
    slc2 = qcam.sc_look_vector(geocal.FrameCoordinate(0, ns), 0)
    t1 = slc1.look_vector[2] / cam.focal_length
    t2 = slc2.look_vector[2] / cam.focal_length
    cam.field_alignment = np.array(
        [
            [
                slc1.look_vector[0] / t1,
                slc1.look_vector[1] / t1,
                slc2.look_vector[0] / t2,
                slc2.look_vector[1] / t2,
            ]
        ]
    )
    tmin, tmax = tt.min_time - 10, tt.max_time + 10
    porb = geocal.PosCsephb(
        orb,
        tmin,
        tmax,
        0.5,
        geocal.PosCsephb.LAGRANGE,
        geocal.PosCsephb.LAGRANGE_5,
        geocal.PosCsephb.EPHEMERIS_QUALITY_GOOD,
        geocal.PosCsephb.ACTUAL,
        geocal.PosCsephb.CARTESIAN_FIXED,
    )
    aorb = geocal.AttCsattb(
        orb,
        tmin,
        tmax,
        0.5,
        geocal.AttCsattb.LAGRANGE,
        geocal.AttCsattb.LAGRANGE_7,
        geocal.AttCsattb.ATTITUDE_QUALITY_GOOD,
        geocal.AttCsattb.ACTUAL,
        geocal.AttCsattb.CARTESIAN_FIXED,
    )
    ipi = geocal.Ipi(geocal.OrbitDes(porb, aorb), cam, 0, tt.min_time, tt.max_time, tt)
    igc = geocal.IpiImageGroundConnection(ipi, geocal.SimpleDem(), None)
    igc.platform_id = "FAKEPL"
    igc.payload_id = "FAKEPY"
    igc.sensor_id = "FAKESN"
    f = geocal.VicarRasterImage(str(fname), "HALF", nl, ns)
    f.write(0, 0, np.tile(np.arange(ns, dtype=np.int32), (nl, 1)))
    f.set_igc_glas_gfm(igc)
    f.close()
    return igc
