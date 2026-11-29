"""Step F9.1, without strace: writers under a limit on the file size.

Usage: py.sh python full_disk.py [writer ...]        (results on stdout)

With RLIMIT_FSIZE at 4096 bytes (200 for the archives) and SIGXFSZ ignored, a write past that
point fails with EFBIG, as a full disk fails it with ENOSPC. Each writer
writes a file larger than that in a process of its own. Right: an
exception. Wrong: no error (the line says how large the file is), or a
crash (the exit status is negative).
"""

import os
import resource
import signal
import subprocess
import sys

import numpy as np


def limit(n=4096):
    signal.signal(signal.SIGXFSZ, signal.SIG_IGN)
    resource.setrlimit(resource.RLIMIT_FSIZE, (n, resource.RLIM_INFINITY))


def w_gdal_tif(g):
    limit()
    f = g.GdalRasterImage("fd.tif", "GTiff", 200, 200, 1, g.GdalRasterImage.Byte)
    f.write(0, 0, np.full((200, 200), 7, dtype=np.int32))
    f.close()
    return "fd.tif"


def w_gdal_copy(g):
    src = g.GdalRasterImage("fd_src.tif", "GTiff", 200, 200, 1, g.GdalRasterImage.Byte)
    src.write(0, 0, np.full((200, 200), 7, dtype=np.int32))
    src.flush()
    limit()
    f = g.GdalRasterImage("fd_copy.tif", "GTiff", src)
    f.close()
    return "fd_copy.tif"


def w_vicar(g):
    limit()
    f = g.VicarRasterImage("fd.img", "BYTE", 200, 200)
    f.write(0, 0, np.full((200, 200), 7, dtype=np.int32))
    f.close()
    return "fd.img"


def w_vicar_gdal(g):
    limit()
    f = g.GdalRasterImage("fd_g.img", "VICAR", 200, 200, 1, g.GdalRasterImage.Byte)
    f.write(0, 0, np.full((200, 200), 7, dtype=np.int32))
    f.close()
    return "fd_g.img"


def w_vicar_lite(g):
    f = g.VicarRasterImage("fd_l.img", "BYTE", 200, 200)
    f.write(0, 0, np.full((200, 200), 7, dtype=np.int32))
    f.close()
    limit()
    f = g.VicarLiteRasterImage("fd_l.img", 1, g.VicarLiteFile.UPDATE)
    f.write(150, 150, 9)
    del f
    return "fd_l.img"


def w_ibis(g):
    limit()
    f = g.IbisFile("fd.ibis", 2000, ["DOUB", "DOUB"])
    f.close()
    return "fd.ibis"


def w_shelve_xml(g):
    limit(200)
    g.write_shelve("fd.xml", g.read_shelve(U + "golden/cxx/KeplerOrbit.xml"))
    return "fd.xml"


def w_shelve_json(g):
    limit(200)
    g.write_shelve("fd.json", [g.KeplerOrbit()] * 100)
    return "fd.json"


def w_pickle(g):
    import pickle

    limit()
    with open("fd.pkl", "wb") as fh:
        pickle.dump([g.KeplerOrbit()] * 2000, fh)
    return "fd.pkl"


def w_hdf_copy(g):
    import h5py

    limit()
    with h5py.File("fd.h5", "w") as fh:
        fh["d"] = np.ones((200, 200))
    return "fd.h5"


WRITERS = {k[2:]: v for k, v in list(globals().items()) if k.startswith("w_")}

if __name__ == "__main__":
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    import factory

    U = factory.U
    a = sys.argv[1:]
    if a[:1] == ["--one"]:
        import geocal

        d = os.path.join(factory.WORK, "full_disk")
        os.makedirs(d, exist_ok=True)
        os.chdir(d)
        for f in os.listdir("."):
            os.remove(f)
        try:
            f = WRITERS[a[1]](geocal)
            print(
                f"RESULT NO ERROR; the file is {os.path.getsize(f)} bytes", flush=True
            )
        except Exception as e:  # noqa: BLE001  every exception is a result
            print(
                "RESULT raised",
                type(e).__name__,
                " ".join(str(e).split())[:200],
                flush=True,
            )
        os._exit(0)  # the objects' destructors are another matter (finding 83)
    for nm in a or list(WRITERS):
        p = subprocess.run(
            [sys.executable, __file__, "--one", nm],
            capture_output=True,
            text=True,
            timeout=300,
            check=False,
        )
        out = (
            p.stdout[p.stdout.find("RESULT") :].strip() if "RESULT" in p.stdout else ""
        )
        print(f"{nm}: {out or 'no result'} (exit {p.returncode})", flush=True)
        if not out:
            print("   ", p.stderr.strip()[-300:])
