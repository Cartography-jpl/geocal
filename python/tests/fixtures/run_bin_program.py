# Helpers for the bintest tests that run a program in python/bin for real.
#
# We run the program from the source tree (not the installed copy), with the
# source tree geocal package, and with python/bin at the front of PATH so
# programs that run other programs (e.g., rsm_tiepoint runs rsm_project) also
# use the source tree version. Matplotlib uses the non-interactive Agg
# backend, so programs that call plt.show() don't block.
import os
import subprocess
import sys
from pathlib import Path

import geocal

python_dir = Path(__file__).parent.parent.parent.absolute()
bin_dir = python_dir / "bin"


def bin_env():
    env = dict(os.environ)
    env["PYTHONPATH"] = os.pathsep.join(
        [str(python_dir)] + ([env["PYTHONPATH"]] if env.get("PYTHONPATH") else [])
    )
    env["PATH"] = os.pathsep.join([str(bin_dir), env.get("PATH", "")])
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


def make_stereo_shelf(stereo_unit_test_data, shelf="sqlite_shelf.db"):
    """Create a shelf with the Stereo test data DEM as 'dem_initial' and an
    IgcArray of the 3 images as 'igc'. This is what the shelve_dem and
    shelve_igccol programs do (see tp_collect_test), but done in process
    since starting each program takes a few seconds."""
    dem = geocal.VicarLiteDem(str(stereo_unit_test_data / "nevada_elv_aoi.img"), True)
    geocal.write_shelve(f"{shelf}:dem_initial", dem)
    igc = geocal.IgcArray(
        [
            geocal.VicarImageGroundConnection(
                str(stereo_unit_test_data / f"10MAY21-{i}.img"), dem, title=f"Image {i}"
            )
            for i in (1, 2, 3)
        ]
    )
    geocal.write_shelve(f"{shelf}:igc", igc)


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
