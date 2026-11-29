"""Step F9.2: each environment variable the library reads, set wrongly.

Usage: py.sh python env_probe.py [VARIABLE ...]        (results on stdout)

For each variable a small operation that needs it runs in a process of its
own with the variable unset, empty, naming a directory that doesn't exist,
naming a file, naming an empty directory, and holding a path of 5000
characters. The right result is an exception that names the variable or the
path. A line per case: the exit status (negative: the signal), HANG, and
the last line the process printed. The first line of each variable is the
operation with the variable as the environment has it, for reference.
"""

import os
import subprocess
import sys
import tempfile

T = "2015-02-03T10:00:00Z"
OPS = {
    "SPICEDATA": [
        f"t = geocal.Time.parse_time('{T}'); print(t, t.et)",
        "print(geocal.Ecr(7e6, 0, 0).convert_to_ci(geocal.Time.time_pgs(1e8)))",
        "print(geocal.SpiceHelper.spice_available(), geocal.SpiceHelper.kernel_loaded('x.ker'))",
    ],
    "AFIDS_VDEV_DATA": [
        "print(geocal.DatumGeoid96().undulation(geocal.Geodetic(10, 20)))",
    ],
    "ELEV_ROOT": [
        "d = geocal.SrtmDem(); print(d.height_reference_surface(geocal.Geodetic(34.2, -118.2)))",
        "d = geocal.SrtmDemData(); print(d.number_line)",
        "d = geocal.SrtmLwmData(); print(d.number_line)",
    ],
    "TREX_DATA": [
        "d = geocal.TrexDem(); print(d.height_reference_surface(geocal.Geodetic(34.2, -118.2)))",
        "d = geocal.TrexDemData(); print(d.number_line)",
    ],
    "TREX_LWM_DATA": ["d = geocal.TrexLwmData(); print(d.number_line)"],
    "MARS_KERNEL": [
        "print(geocal.igc_mro_context('nothere.img'))",
    ],
    "CIB1_ROOT": ["print(geocal.cib01_data())"],
    "SHELVE_JOB_DIR": ["PROGRAM shelve_job_run"],
    "PBS_ARRAYID": ["PROGRAM shelve_job_run"],
    "HOME": [
        f"print(geocal.Time.parse_time('{T}'))",
    ],
    "TMPDIR": [
        "import pickle; print(len(pickle.dumps(geocal.Time.time_pgs(1.0))))",
        "PROGRAM shelve_show --help",
    ],
}


def values(tmp):
    f = os.path.join(tmp, "a_file")
    with open(f, "w") as fh:
        fh.write("x")
    e = os.path.join(tmp, "empty")
    os.makedirs(e, exist_ok=True)
    return [
        ("as is", None),
        ("unset", "UNSET"),
        ("empty", ""),
        ("no such directory", "/nonexistent/directory"),
        ("a file", f),
        ("an empty directory", e),
        ("5000 characters", "/" + "a" * 250 + ("/" + "b" * 249) * 19),
    ]


def run(var, val, op, tmp):
    env = dict(os.environ)
    if val == "UNSET":
        env.pop(var, None)
    elif val is not None:
        env[var] = val
    if var == "PBS_ARRAYID":
        env["SHELVE_JOB_DIR"] = tmp
    if op.startswith("PROGRAM "):
        cmd = op.split()[1:]
    else:
        cmd = [sys.executable, "-c", "import geocal\n" + op]
    try:
        p = subprocess.run(
            cmd,
            env=env,
            cwd=tmp,
            capture_output=True,
            text=True,
            timeout=120,
            check=False,
        )
    except subprocess.TimeoutExpired:
        return "HANG", ""
    except OSError as e:
        return "NOSTART", str(e)
    lines = [
        x for x in (p.stdout + p.stderr).splitlines() if x.strip() and "RDRND" not in x
    ]
    return p.returncode, (lines[-1] if lines else "")


if __name__ == "__main__":
    with tempfile.TemporaryDirectory() as tmp:
        for var in sys.argv[1:] or list(OPS):
            for op in OPS[var]:
                print(f"\n{var}: {op}")
                for name, val in values(tmp):
                    rc, last = run(var, val, op, tmp)
                    print(f"  {name:20} {rc!s:5} {last[:230]}", flush=True)
