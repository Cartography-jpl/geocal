"""Step F14, T1: generated files with exact truth (tier A of
claude_notes/third_party_testing_plan.md), read by every route.

Usage: py.sh python tier_a.py [--size N] [--repeat R] [--seed S] [--only TEXT]

The pixel value is known for every pixel (a formula of line and sample, or
a seeded random field), so no golden file is needed. For each case, a file
(or 2 x 2 tiles of it, one missing, under a VRT) is written by one route:

  format   VICAR by the VICAR library (no compression, BASIC, BASIC2), and
           through GDAL: GeoTIFF striped, tiled, DEFLATE and LZW, Erdas
           .img, ENVI, the VICAR plugin, NITF
  type     Byte, Int16, UInt16, Int32, Float32, Float64 (what the format has)
  content  formula, random

and read back by every route that can read it: the VICAR library, the
memory mapped VICAR reader, geocal through GDAL, GDAL itself (osgeo), a VRT
over the file, and the gdal_translate command. Each route reads the whole
image, a window inside it, a window across the middle (a tile or block
join), a window at the last row and column, and single pixels; every pixel
is compared with the truth; each read is done R times (default 5).

N (default 2000) is the image size: past GDAL's threshold for reading VRT
sources in threads, which is what the VICAR plugin problem of 2026-11
needed. One line per failure, and a count per route at the end, then the
threads each route left behind (T2: a library that starts threads). The seed
picks the windows and the random field and is printed.
"""

import os
import shutil
import subprocess
import sys

import numpy as np

A = sys.argv[1:]


def opt(name, default):
    return type(default)(A[A.index(name) + 1]) if name in A else default


N = opt("--size", 2000)
REPEAT = opt("--repeat", 5)
SEED = opt("--seed", 20261129)
ONLY = opt("--only", "")

NP = {
    "Byte": np.uint8,
    "Int16": np.int16,
    "UInt16": np.uint16,
    "Int32": np.int32,
    "Float32": np.float32,
    "Float64": np.float64,
}
VIC = {
    "Byte": "BYTE",
    "Int16": "HALF",
    "Int32": "FULL",
    "Float32": "REAL",
    "Float64": "DOUB",
}


def truth(typ, content, n, rng):
    ln, s = np.mgrid[0:n, 0:n]
    if content == "random":
        if typ.startswith("Float"):
            return rng.standard_normal((n, n)).astype(NP[typ])
        info = np.iinfo(NP[typ])
        lo, hi = max(info.min, -(2**30)), min(info.max, 2**30)
        return rng.integers(lo, hi, (n, n), endpoint=True).astype(NP[typ])
    v = 7 * ln + 13 * s + 5
    if typ == "Byte":
        v = v % 251
    elif typ == "Int16":
        v = v % 60001 - 30000
    elif typ == "UInt16":
        v = v % 65521
    elif typ.startswith("Float"):
        v = v * 0.25 + 0.125
    return v.astype(NP[typ])


# --------------------------------------------------------------------------
# Writers: name -> (file extension, types, function(fname, array, typ))
# --------------------------------------------------------------------------


def gdt(g, typ):
    return getattr(g.GdalRasterImage, typ)


def w_gdal(driver, options=""):
    def f(g, fname, a, typ):
        img = g.GdalRasterImage(
            fname, driver, a.shape[0], a.shape[1], 1, gdt(g, typ), options
        )
        img.write(0, 0, a)
        img.close()

    return f


def w_vicar(comp):
    def f(g, fname, a, typ):
        img = g.VicarRasterImage(
            fname,
            VIC[typ],
            a.shape[0],
            a.shape[1],
            1,
            "BSQ",
            100,
            getattr(g.VicarFile, comp),
        )
        img.write(0, 0, a)
        img.close()

    return f


ALLT = list(NP)
WRITERS = {
    "vicar": (".vic", list(VIC), w_vicar("NONE")),
    "vicar_basic": (".vic", ["Byte", "Int16", "Int32"], w_vicar("BASIC")),
    "vicar_basic2": (".vic", ["Byte", "Int16", "Int32"], w_vicar("BASIC2")),
    "vicar_plugin": (".vic", list(VIC), w_gdal("VICAR")),
    "tif": (".tif", ALLT, w_gdal("GTiff")),
    "tif_tiled": (".tif", ALLT, w_gdal("GTiff", "TILED=YES")),
    "tif_deflate": (".tif", ALLT, w_gdal("GTiff", "COMPRESS=DEFLATE TILED=YES")),
    "tif_lzw": (".tif", ALLT, w_gdal("GTiff", "COMPRESS=LZW")),
    "hfa": (".img", ALLT, w_gdal("HFA")),
    "envi": (".dat", ALLT, w_gdal("ENVI")),
    "nitf": (".ntf", ["Byte", "Int16", "UInt16", "Float32"], w_gdal("NITF")),
}

# --------------------------------------------------------------------------
# Readers: name -> function(fname) giving read(l, s, nl, ns), or None if
# the route can't read this file
# --------------------------------------------------------------------------


def r_geocal(cls, *arg):
    def f(g, fname, kind):
        img = getattr(g, cls)(fname, *arg)
        dbl = kind.startswith("Float")
        return lambda ln, s, nl, ns: (
            img.read_double(ln, s, nl, ns) if dbl else img.read(ln, s, nl, ns)
        )

    return f


def r_osgeo(g, fname, kind):
    from osgeo import gdal

    ds = gdal.Open(fname)
    b = ds.GetRasterBand(1)
    return lambda ln, s, nl, ns, ds=ds: b.ReadAsArray(s, ln, ns, nl)


def write_vrt(vrt, n, typ, sources):
    """A VRT of n x n pixels by hand (gdalbuildvrt wants a map projection):
    sources are (file, line, sample, size)."""
    with open(vrt, "w") as fh:
        fh.write(
            f'<VRTDataset rasterXSize="{n}" rasterYSize="{n}">'
            f'<VRTRasterBand dataType="{typ}" band="1">'
        )
        fh.writelines(
            f'<SimpleSource><SourceFilename relativeToVRT="1">{tn}'
            f"</SourceFilename><SourceBand>1</SourceBand>"
            f'<SrcRect xOff="0" yOff="0" xSize="{h}" ySize="{h}"/>'
            f'<DstRect xOff="{ts}" yOff="{tl}" xSize="{h}" ySize="{h}"/>'
            f"</SimpleSource>"
            for tn, tl, ts, h in sources
        )
        fh.write("</VRTRasterBand></VRTDataset>")


def r_vrt(g, fname, kind):
    from osgeo import gdal

    ds = gdal.Open(fname)
    v = fname + ".vrt"
    write_vrt(v, ds.RasterYSize, kind, [(fname, 0, 0, ds.RasterYSize)])
    return r_geocal("GdalRasterImage")(g, v, kind)


def r_translate(g, fname, kind):
    out = fname + ".tr.tif"
    p = subprocess.run(
        ["gdal_translate", "-q", fname, out],
        capture_output=True,
        text=True,
        check=False,
    )
    if p.returncode != 0:
        raise RuntimeError("gdal_translate: " + p.stderr[-200:])
    return r_osgeo(g, out, kind)


READERS = {
    "vicar_rtl": r_geocal("VicarRasterImage"),
    "vicar_lite": r_geocal("VicarLiteRasterImage"),
    "geocal_gdal": r_geocal("GdalRasterImage"),
    "geocal_gdal_tile7": r_geocal("GdalRasterImage", 1, 4, False, 7, 13),
    "osgeo": r_osgeo,
    "vrt": r_vrt,
    "gdal_translate": r_translate,
}


def routes(wname):
    r = ["geocal_gdal", "geocal_gdal_tile7", "osgeo", "vrt", "gdal_translate"]
    if wname.startswith("vicar"):
        r = ["vicar_rtl", *r]
        if wname in ("vicar", "vicar_plugin"):
            r = ["vicar_lite", *r]
    return r


def windows(n, rng):
    h = n // 2
    w = [
        ("whole", 0, 0, n, n),
        ("inside", n // 8, n // 8 + 3, 37, 53),
        ("across the middle", h - 20, h - 31, 41, 67),
        ("last row and column", n - 9, n - 11, 9, 11),
        ("one line", h, 0, 1, n),
        ("one column", 0, h - 1, n, 1),
    ]
    for k in range(4):
        w.append((f"pixel {k}", int(rng.integers(n)), int(rng.integers(n)), 1, 1))
    for k in range(3):
        ln, s = int(rng.integers(n - 1)), int(rng.integers(n - 1))
        w.append(
            (
                f"random {k}",
                ln,
                s,
                int(rng.integers(1, min(300, n - ln) + 1)),
                int(rng.integers(1, min(300, n - s) + 1)),
            )
        )
    return w


def threads():
    """The names of the threads of this process (T2, the thread watch)."""
    r = []
    for t in os.listdir("/proc/self/task"):
        try:
            with open(f"/proc/self/task/{t}/comm") as fh:
                r.append(fh.read().strip())
        except OSError:
            pass
    return sorted(r)


THREADS = {}


def check(g, label, fname, kind, want, rnames, rng, tally):
    for rn in rnames:
        key = rn
        before = threads()
        try:
            rd = READERS[rn](g, fname, kind)
        except Exception as e:  # noqa: BLE001  every exception is a result
            print(f"FAIL {label} {rn}: can't open: {' '.join(str(e).split())[:160]}")
            tally[key] = tally.get(key, [0, 0])
            tally[key][1] += 1
            continue
        bad = 0
        for wn, ln, s, nl, ns in windows(want.shape[0], np.random.default_rng(SEED)):
            for k in range(REPEAT):
                try:
                    got = np.asarray(rd(ln, s, nl, ns))
                except Exception as e:  # noqa: BLE001
                    print(
                        f"FAIL {label} {rn} {wn} ({ln}, {s}, {nl}, {ns}) read {k}:"
                        f" {' '.join(str(e).split())[:160]}"
                    )
                    bad += 1
                    break
                w = want[ln : ln + nl, s : s + ns]
                if got.shape != w.shape or not np.array_equal(got, w.astype(got.dtype)):
                    nbad = (
                        int((got != w.astype(got.dtype)).sum())
                        if got.shape == w.shape
                        else -1
                    )
                    print(
                        f"FAIL {label} {rn} {wn} ({ln}, {s}, {nl}, {ns}) read {k}:"
                        f" {nbad} of {w.size} pixels differ"
                    )
                    bad += 1
                    break
        t = tally.setdefault(key, [0, 0])
        t[0 if not bad else 1] += 1
        after = threads()
        if len(after) > len(before):
            new = list(after)
            for x in before:
                new.remove(x)
            k2 = (rn + (" mosaic" if "mosaic" in label else ""), label.split()[0])
            THREADS.setdefault(k2, set()).add(f"{len(new)} x {sorted(set(new))}")


def main():
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    import factory
    import geocal as g
    from osgeo import gdal

    d = os.path.join(factory.WORK, "tier_a")
    shutil.rmtree(d, ignore_errors=True)
    os.makedirs(d)
    os.chdir(d)
    print(f"seed {SEED}, size {N}, repeat {REPEAT}, GDAL {gdal.__version__}")
    rng = np.random.default_rng(SEED)
    tally = {}
    for wname, (ext, types, write) in WRITERS.items():
        for typ in types:
            for content in ("formula", "random"):
                label = f"{wname} {typ} {content}"
                if ONLY and ONLY not in label:
                    continue
                want = truth(typ, content, N, rng)
                fname = f"{wname}_{typ}_{content}{ext}"
                try:
                    write(g, fname, want, typ)
                except Exception as e:  # noqa: BLE001
                    print(
                        f"FAIL {label}: can't write: {' '.join(str(e).split())[:160]}"
                    )
                    continue
                check(g, label, fname, typ, want, routes(wname), rng, tally)
                # 2 x 2 tiles of half the size under a VRT, the last one
                # missing (it reads as 0): the layout of the multifile
                # databases.
                if content == "formula" and typ in ("Byte", "Int16", "Float32"):
                    h = N // 2
                    names = []
                    for i, (tl, ts) in enumerate(((0, 0), (0, h), (h, 0))):
                        tn = f"t{i}_{fname}"
                        write(g, tn, want[tl : tl + h, ts : ts + h], typ)
                        names.append((tn, tl, ts))
                    vrt = f"mosaic_{wname}_{typ}.vrt"
                    write_vrt(vrt, N, typ, [(*x, h) for x in names])
                    w2 = want.copy()
                    w2[h:, h:] = 0
                    check(
                        g,
                        label + " mosaic",
                        vrt,
                        typ,
                        w2,
                        ["geocal_gdal", "osgeo", "gdal_translate"],
                        rng,
                        tally,
                    )
                for f in os.listdir("."):
                    os.remove(f)
    print("\nroute: files read right, files with a failure")
    for k, (ok, bad) in sorted(tally.items()):
        print(f"  {k:20} {ok:5} {bad:5}")
    print("\nthreads that were there after a route and not before it (route, format):")
    for k, v in sorted(THREADS.items()):
        print(f"  {k[0]:26} {k[1]:14} {'; '.join(sorted(v))}")


if __name__ == "__main__":
    main()
