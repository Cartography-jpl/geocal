"""Candidate K13: MemoryMapArray leaks its file descriptor when it throws.

Run: py.sh python candidates/k13_memory_map_array_fd.py

The constructor opens the file and then checks its size ("File too small",
memory_map_array.h:61, :82 to :92); when it throws, the destructor (which
closes) does not run. Reached here through DidDatum with a file that is too
small (it needs 2160 x 4320 x 2 bytes). Printed: the number of open file
descriptors of the process before and after 50 failed constructions, and
that with the descriptor limit lowered a later, unrelated open then fails.
"""

import gc
import os
import resource

import geocal


def nfd():
    return len(os.listdir("/proc/self/fd"))


with open("k13_small.half", "wb") as fh:
    fh.write(b"\0" * 1000)
n0 = nfd()
nerr = 0
msg = ""
for _ in range(50):
    try:
        geocal.DidDatum("k13_small.half")
    except RuntimeError as e:
        nerr += 1
        msg = str(e).split("\n")[0]
gc.collect()
n1 = nfd()
print(f"50 constructions, {nerr} raised ({msg!r})")
print(f"open descriptors before {n0}, after {n1}: {n1 - n0} left open (0 expected)")
left = [
    os.readlink(f"/proc/self/fd/{f}")
    for f in os.listdir("/proc/self/fd")
    if os.path.exists(f"/proc/self/fd/{f}")
]
print("of them on k13_small.half:", sum(x.endswith("k13_small.half") for x in left))

soft, hard = resource.getrlimit(resource.RLIMIT_NOFILE)
resource.setrlimit(resource.RLIMIT_NOFILE, (n1 + 20, hard))
for _ in range(40):
    try:
        geocal.DidDatum("k13_small.half")
    except RuntimeError:
        pass
try:
    with open("k13_small.half", "rb"):
        print("an ordinary open after 40 more failures with a limit of 20 spare: works")
except OSError as e:
    print("an ordinary open after 40 more failures with a limit of 20 spare:", e)
