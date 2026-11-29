"""Finding 87: with a long SPICEDATA, a forked child that outlives its parent
can't use SPICE: the link directory the parent made is gone.

The kernel directory is reached through a path of over 250 characters, so
geocal makes /tmp/geocal-spice-XXXXXX/d0. The parent exits, the child then
makes its first SPICE call. Leaves a directory of two long names beside
this file's working copy: run it from a scratch directory.
"""

import glob
import os
import sys
import time

real = os.path.realpath(os.environ["SPICEDATA"])
long_dir = os.path.join(os.getcwd(), "L" * 120, "M" * 120)
os.makedirs(long_dir, exist_ok=True)
lnk = os.path.join(long_dir, "spice")
if not os.path.islink(lnk):
    os.symlink(real, lnk)
os.environ["SPICEDATA"] = lnk
import geocal

print(
    "parent:",
    geocal.Time.parse_time("2015-02-03T10:00:00Z"),
    glob.glob("/tmp/geocal-spice-*"),
    flush=True,
)
pid = os.fork()
if pid == 0:
    time.sleep(3)  # the parent is gone by now
    try:
        print(
            "child after the parent's exit:",
            glob.glob("/tmp/geocal-spice-*"),
            geocal.Time.parse_time("2016-02-03T10:00:00Z"),
            geocal.Ecr(7e6, 0, 0).convert_to_ci(geocal.Time.time_pgs(1e8)),
            flush=True,
        )
    except RuntimeError as e:
        print("child raised:", " ".join(str(e).split())[:300], flush=True)
    sys.exit(0)
sys.exit(0)
