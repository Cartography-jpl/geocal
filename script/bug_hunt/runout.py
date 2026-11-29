"""Step F9.5: running out of open files and memory.

Usage: py.sh python runout.py [check ...]           (results on stdout)

Per file class (GDAL, VICAR, VICAR lite, IBIS, HDF5, and objects read from
an archive), in a process of its own:

  loop   the file is opened, one value read and the object dropped, 20000
         times; the number of open descriptors and the memory are noted at
         the start (after 200 rounds) and at the end. They should not grow.
  hold   objects are opened and kept until opening fails, with the limit
         on open files at 300. The right result is an exception on the
         first one that doesn't fit, the objects opened before still
         working, and opening working again once they are dropped.
  loopw  a small file is written and closed 3000 times, the same way.

A line per check: OK or what was wrong, with the numbers.
"""

import gc
import os
import resource
import subprocess
import sys

TIMEOUT = int(os.environ.get("BH_TIMEOUT", "1500"))
NLOOP = int(os.environ.get("BH_NLOOP", "20000"))


def nfd():
    return len(os.listdir("/proc/self/fd"))


def rss_mb():
    with open("/proc/self/statm") as fh:
        return int(fh.read().split()[1]) * resource.getpagesize() / 1e6


def openers():
    """name -> (open the test file, read a value from the object)."""
    import factory
    import geocal

    u = factory.U
    return {
        "gdal": (
            lambda: geocal.GdalRasterImage(u + "cib_sample.img"),
            lambda o: o.read(0, 0),
        ),
        "gdal_tif": (
            lambda: geocal.GdalRasterImage(u + "dem_foot.tif"),
            lambda o: o.read(0, 0),
        ),
        "vicar": (
            lambda: geocal.VicarRasterImage(u + "vicar.img"),
            lambda o: o.read(0, 0),
        ),
        "vicar_file": (
            lambda: geocal.VicarFile(u + "vicar.img"),
            lambda o: o.number_line,
        ),
        "vicar_lite": (
            lambda: geocal.VicarLiteRasterImage(u + "vicar.img"),
            lambda o: o.read(0, 0),
        ),
        "gdal_vicar": (
            lambda: geocal.GdalRasterImage(u + "vicar.img"),
            lambda o: o.read(0, 0),
        ),
        "ibis": (lambda: geocal.IbisFile(u + "argus.ibis"), lambda o: o.number_row),
        "hdf": (lambda: geocal.HdfFile(u + "sample_orbit.h5"), lambda o: str(o)[:10]),
        "hdf_orbit": (
            lambda: geocal.HdfOrbit_Eci_TimeJ2000(u + "sample_orbit.h5"),
            lambda o: o.min_time.pgs,
        ),
        "archive": (
            lambda: factory.read_archive("golden/cxx/QuaternionCamera.xml"),
            lambda o: str(o)[:10],
        ),
    }


def loop(name):
    op, use = openers()[name]
    bad = []
    for i in range(NLOOP):
        o = op()
        use(o)
        del o
        if i == 200:
            gc.collect()
            f0, m0 = nfd(), rss_mb()
    gc.collect()
    f1, m1 = nfd(), rss_mb()
    if f1 > f0:
        bad.append(f"open descriptors went from {f0} to {f1}")
    if m1 - m0 > 50:
        bad.append(f"memory went from {m0:.0f} to {m1:.0f} MB")
    return bad, f"descriptors {f0} -> {f1}, memory {m0:.0f} -> {m1:.0f} MB"


def hold(name):
    op, use = openers()[name]
    o = op()
    first = use(o)
    del o
    resource.setrlimit(resource.RLIMIT_NOFILE, (300, 300))
    kept, bad, err = [], [], None
    for _ in range(2000):
        try:
            o = op()
            use(o)
            kept.append(o)
        except Exception as e:  # noqa: BLE001  every exception is a result
            err = f"{type(e).__name__}: {str(e)[:150]}"
            break
    note = f"{len(kept)} held; then: {err}"
    if err is None:
        note = f"{len(kept)} held with no failure ({nfd()} descriptors)"
    else:
        try:
            if kept and use(kept[0]) != first:
                bad.append("the first object held gives another value now")
            if kept and use(kept[-1]) != first:
                bad.append("the last object held gives another value now")
        except Exception as e:  # noqa: BLE001
            bad.append(f"an object opened before fails now: {str(e)[:150]}")
        kept.clear()
        o = None
        gc.collect()
        try:
            if use(op()) != first:
                bad.append("another value after the objects were dropped")
        except Exception as e:  # noqa: BLE001
            bad.append(f"opening still fails after dropping them all: {str(e)[:150]}")
    return bad, note


def loopw(name):
    import geocal
    import numpy as np

    def w_gdal():
        f = geocal.GdalRasterImage(
            "w.tif", "GTiff", 10, 10, 1, geocal.GdalRasterImage.Byte
        )
        f.write(0, 0, np.ones((10, 10), dtype=np.int32))
        f.close()

    def w_vicar():
        f = geocal.VicarRasterImage("w.img", "BYTE", 10, 10)
        f.write(0, 0, np.ones((10, 10), dtype=np.int32))
        f.close()

    def w_archive():
        geocal.write_shelve("w.xml", geocal.Time.time_pgs(1.0))

    w = {"gdal": w_gdal, "vicar": w_vicar, "archive": w_archive}[name]
    bad = []
    for i in range(3000):
        w()
        if i == 200:
            gc.collect()
            f0, m0 = nfd(), rss_mb()
    gc.collect()
    f1, m1 = nfd(), rss_mb()
    if f1 > f0:
        bad.append(f"open descriptors went from {f0} to {f1}")
    if m1 - m0 > 50:
        bad.append(f"memory went from {m0:.0f} to {m1:.0f} MB")
    return bad, f"descriptors {f0} -> {f1}, memory {m0:.0f} -> {m1:.0f} MB"


if __name__ == "__main__":
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    a = sys.argv[1:]
    if a[:1] == ["--one"]:
        import factory

        d = os.path.join(factory.WORK, "runout")
        os.makedirs(d, exist_ok=True)
        os.chdir(d)
        bad, note = {"loop": loop, "hold": hold, "loopw": loopw}[a[1]](a[2])
        print("RESULT " + ("OK" if not bad else "WRONG") + " (" + note + ")")
        for b in bad:
            print("   ", b)
        sys.exit(0)
    names = [
        "gdal",
        "gdal_tif",
        "vicar",
        "vicar_file",
        "vicar_lite",
        "gdal_vicar",
        "ibis",
        "hdf",
        "hdf_orbit",
        "archive",
    ]
    todo = [("loop", n) for n in names] + [("hold", n) for n in names]
    todo += [("loopw", n) for n in ("gdal", "vicar", "archive")]
    for kind, nm in todo:
        if a and kind not in a and nm not in a:
            continue
        try:
            p = subprocess.run(
                [sys.executable, __file__, "--one", kind, nm],
                capture_output=True,
                text=True,
                timeout=TIMEOUT,
                check=False,
            )
            out = p.stdout[p.stdout.find("RESULT") :] if "RESULT" in p.stdout else ""
            if not out:
                out = f"FAILED (exit {p.returncode}): " + p.stderr.strip()[-500:]
        except subprocess.TimeoutExpired:
            out = f"HANG (over {TIMEOUT} s)"
        print(f"{kind} {nm}: {out.strip()}", flush=True)
