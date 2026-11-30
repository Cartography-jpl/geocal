"""Candidate K26: a failed read of a SPICE kernel ends geocal_test_all with
`terminate called after throwing an instance of 'GeoCal::SpiceException'`.
Where does the exception escape?

Run: py.sh python candidates/k26_spice_terminate.py

Runs single test cases of the installed build's geocal_test_all under strace
with one read of one kernel failing (the injections of the F9.1 fault runs,
fault.py), in a scratch directory, and prints whether the run ended in
std::terminate. The places, by reading:
- combine_orbit/threads (combine_orbit_test.cc:220): the test's own
  std::thread bodies call CombineOrbit::position_ci with no try; the first
  SPICE call of the test case is in a worker, so the SpiceException leaves a
  std::thread function. thread_safety_marking (hammer, :586, and :659) and
  gdal_thread (:125, :210, a GDAL error) are the same pattern.
- spice_helper/long_path_test (spice_helper_test.cc:396, also :449, :539):
  the test's `struct Reset` calls SpiceHelper::spice_setup("geocal.ker",
  true) in its destructor; that reloads every kernel, and a failure there
  throws out of a destructor (implicitly noexcept).
The library's own threads (ThreadPool) catch and rethrow
(geocal_thread_pool.h:115). A control: the same injection on a test case
with no thread or destructor (combine_orbit/nested_orbits) fails normally.
"""

import os
import subprocess

build = os.environ["GEOCAL_BUILD_ROOT"] + "/build-pixi"
spice = os.environ["BH_REPO"] + "/unit_test_data/spice"
work = os.environ["BH_WORK"] + "/work/k26"
os.makedirs(work, exist_ok=True)

bpc = spice + "/pck/earth_720101_070426.bpc"
runs = [
    ("combine_orbit/threads", spice + "/geocal.ker", 2),
    ("combine_orbit/nested_orbits", spice + "/geocal.ker", 2),
]
# The reads of the binary PCK by the test case alone: the first load, then
# the reload in Reset's destructor (the count differs from the suite run).
runs += [("spice_helper/long_path_test", bpc, w) for w in range(1, 41, 3)]


def one(case, f, when):
    cmd = [
        "timeout",
        "120",
        "/usr/bin/strace",
        "-f",
        "-o",
        "/dev/null",
        "-P",
        f,
        "-e",
        "trace=read",
        "-e",
        f"inject=read:error=EIO:when={when}",
        build + "/geocal_test_all",
        "--run_test=" + case,
        "--color_output=no",
    ]
    p = subprocess.run(cmd, cwd=work, capture_output=True, text=True, check=False)
    out = p.stdout + p.stderr
    term = "terminate called after throwing" in out
    first = next(
        (ln for ln in out.splitlines() if "SPICE(" in ln or "fatal error" in ln), ""
    )
    return (
        f"{case}, read {when} of {os.path.basename(f)} fails: exit {p.returncode}, "
        f"std::terminate {term}\n    {first.strip()[:150]}"
    )


for r in runs:
    print(one(*r))
