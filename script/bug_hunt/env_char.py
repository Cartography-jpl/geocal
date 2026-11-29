"""Step F14, T3: the characterization suite for comparing two environments.

Usage: python env_char.py OUT.txt            (inside an env with geocal installed)
       python env_char.py --compare A.txt B.txt

Writes one text file of "key: value" lines: digests of pixels for integer
images, statistics for resampled ones, and numbers as text. Run in two envs
with geocal at the same commit, the two files differ only by what the
libraries do differently (claude_notes/third_party_testing_plan.md,
section 4). What is in it:

  versions   GDAL, PROJ, HDF5, numpy (reported, expected to differ)
  proj       a grid of points through OGR/PROJ in the projections we use,
             there and back, by geocal and by osgeo
  tiles      two BASIC compressed VICAR tiles and two GeoTIFF tiles of
             1200 x 1200 with exact content, a VRT over each pair, and the
             gdal_translate command lines ECOSTRESS and EMIT use: plain,
             -ot Int16, -outsize with each resampling, -separate; the
             pixels read back in a child process
  subset     CartLabMultifile.create_subset_file over the VICAR tiles with
             each resampling
  warp       gdalwarp of a geodetic image to UTM, three resamplings
  meta       map_info, the projection and an RPC written and read back for
             GTiff, the VICAR plugin, ENVI, HFA and NITF, and gdalinfo of
             each file (without the file names)
  hdf        datasets of a test HDF5 file by HdfFile and by h5py

--compare prints the keys whose values differ: text exactly, numbers with
their largest relative difference (the same to 1e-9 counts as the same).
"""

import hashlib
import os
import re
import subprocess
import sys

import numpy as np

OUT = []


def put(key, val):
    OUT.append(f"{key}: {val}")


def digest(a):
    a = np.ascontiguousarray(a)
    return f"{a.shape} {a.dtype} sha1 {hashlib.sha1(a.tobytes()).hexdigest()[:16]}"


def stats(a):
    a = np.asarray(a, dtype=float)
    return (
        f"{a.shape} mean {a.mean():.9g} std {a.std():.9g} min {a.min():.9g} max {a.max():.9g}"
        f" corner {a[0, 0]:.9g} {a[-1, -1]:.9g} mid {a[a.shape[0] // 2, a.shape[1] // 2]:.9g}"
    )


def sh(cmd):
    p = subprocess.run(cmd, capture_output=True, text=True, check=False)
    return p.returncode, p.stdout + p.stderr


def read_child(fname, band=1):
    """The pixels of a file read by osgeo in a child process (a crash is a
    result, not the end of the suite)."""
    code = (
        "import sys, numpy as np\nfrom osgeo import gdal\ngdal.UseExceptions()\n"
        f"d = gdal.Open({fname!r})\na = d.GetRasterBand({band}).ReadAsArray()\n"
        "np.save(sys.argv[1], a)\n"
    )
    tmp = fname + ".npy"
    p = subprocess.run(
        [sys.executable, "-c", code, tmp], capture_output=True, text=True, check=False
    )
    if p.returncode:
        return None, f"FAILED exit {p.returncode}: {p.stderr.strip()[-200:]}"
    a = np.load(tmp)
    os.remove(tmp)
    return a, ""


def versions():
    import h5py
    from osgeo import gdal, osr

    put("version gdal", gdal.__version__)
    put(
        "version proj",
        f"{osr.GetPROJVersionMajor()}.{osr.GetPROJVersionMinor()}.{osr.GetPROJVersionMicro()}",
    )
    put("version hdf5", h5py.version.hdf5_version)
    put("version numpy", np.__version__)
    d = gdal.GetDriverByName("VICAR")
    put("driver VICAR", d.GetMetadataItem("DMD_LONGNAME") if d else "missing")


EPSG = [32611, 32733, 32601, 3413, 3031, 3857, 6933, 4326, 4979, 26911]
PTS = [(34.2, -118.2, 100.0), (-21.5, 149.0, 0.0), (0.0, 0.0, 10.0), (84.0, 179.9, 0.0),
       (-80.0, -179.9, 500.0), (45.0, 3.0, 2000.0), (10.0, 180.0, 0.0)]  # fmt: skip


def proj():
    import geocal
    from osgeo import osr

    for code in EPSG:
        try:
            w = geocal.OgrWrapper.from_epsg(code)
            cv = geocal.OgrCoordinateConverter(w)
        except Exception as e:  # noqa: BLE001  every exception is a result
            put(f"proj {code}", f"FAILED {str(e).splitlines()[-1][:100]}")
            continue
        s = osr.SpatialReference()
        s.ImportFromEPSG(code)
        s.SetAxisMappingStrategy(osr.OAMS_TRADITIONAL_GIS_ORDER)
        g = osr.SpatialReference()
        g.ImportFromEPSG(4326)
        g.SetAxisMappingStrategy(osr.OAMS_TRADITIONAL_GIS_ORDER)
        ct = osr.CoordinateTransformation(g, s)
        for lat, lon, h in PTS:
            key = f"proj {code} {lat} {lon}"
            try:
                x, y, z = cv.convert_to_coordinate(geocal.Geodetic(lat, lon, h))
                b = cv.convert_from_coordinate(x, y, z)
                put(
                    key + " geocal",
                    f"{x:.6f} {y:.6f} {z:.4f} back {b.latitude:.10f} {b.longitude:.10f}",
                )
            except Exception as e:  # noqa: BLE001
                put(key + " geocal", f"FAILED {str(e).splitlines()[-1][:100]}")
            try:
                x, y, z = ct.TransformPoint(lon, lat, h)
                put(key + " osgeo", f"{x:.6f} {y:.6f} {z:.4f}")
            except Exception as e:  # noqa: BLE001
                put(key + " osgeo", f"FAILED {str(e).splitlines()[-1][:100]}")
    for lat, lon, h in PTS:
        try:
            u = geocal.OgrCoordinate.to_utm(geocal.Geodetic(lat, lon, h))
            put(f"proj to_utm {lat} {lon}", f"{u.x:.6f} {u.y:.6f} zone {u.utm_zone}")
        except Exception as e:  # noqa: BLE001
            put(f"proj to_utm {lat} {lon}", f"FAILED {str(e).splitlines()[-1][:100]}")


N = 1200


def value(ln, sm):
    return (7 * ln + 13 * sm) % 4000


def tiles():
    import geocal

    mi = geocal.MapInfo(geocal.GeodeticConverter(), 10, 20, 11, 18, N, 2 * N)
    ll, ss = np.meshgrid(np.arange(2 * N), np.arange(N), indexing="ij")
    want = value(ll, ss).astype(np.int32)
    for t in range(2):
        sub = mi.subset(0, t * N, N, N)
        f = geocal.VicarRasterImage(
            f"vt{t}.img", sub, "HALF", 1, "BSQ", 100, geocal.VicarFile.BASIC
        )
        f.write(0, 0, want[t * N : (t + 1) * N])
        f.close()
        g = geocal.GdalRasterImage(
            f"gt{t}.tif",
            "GTiff",
            sub,
            1,
            geocal.GdalRasterImage.Int16,
            "COMPRESS=DEFLATE TILED=YES",
        )
        g.write(0, 0, want[t * N : (t + 1) * N])
        g.close()
    put("tiles truth", digest(want.astype(np.int16)))
    for kind, names in (
        ("vicar", ["vt0.img", "vt1.img"]),
        ("gtiff", ["gt0.tif", "gt1.tif"]),
    ):
        vrt = f"{kind}.vrt"
        rc, log = sh(["gdalbuildvrt", "-q", "-overwrite", vrt, *names])
        if rc:
            put(f"tiles {kind} gdalbuildvrt", f"FAILED {log.strip()[-150:]}")
            continue
        a, err = read_child(vrt)
        put(
            f"tiles {kind} vrt read",
            err
            or digest(a) + (" RIGHT" if np.array_equal(a, want) else " WRONG PIXELS"),
        )
        cases = [
            ("plain", []),
            ("int16", ["-ot", "Int16"]),
            ("window", ["-srcwin", "100", str(N - 500), "1000", "1000"]),
        ]
        cases += [
            (f"half {r}", ["-outsize", "50%", "50%", "-r", r])
            for r in ("nearest", "average", "bilinear", "cubic", "lanczos", "mode")
        ]
        cases += [
            (f"third {r}", ["-outsize", "33%", "33%", "-r", r])
            for r in ("nearest", "average")
        ]
        cases += [
            (
                "double bilinear",
                [
                    "-srcwin",
                    "0",
                    "0",
                    "300",
                    "300",
                    "-outsize",
                    "200%",
                    "200%",
                    "-r",
                    "bilinear",
                ],
            )
        ]
        for cname, arg in cases:
            out = f"{kind}_{cname.replace(' ', '_')}.tif"
            rc, log = sh(["gdal_translate", "-q", *arg, vrt, out])
            if rc:
                put(
                    f"tiles {kind} translate {cname}",
                    f"FAILED exit {rc} {log.strip()[-150:]}",
                )
                continue
            a, err = read_child(out)
            if a is None:
                put(f"tiles {kind} translate {cname}", err)
                continue
            exact = cname in ("plain", "int16")
            note = (
                (" RIGHT" if np.array_equal(a, want) else " WRONG PIXELS")
                if exact
                else ""
            )
            put(f"tiles {kind} translate {cname}", digest(a) + note)
            put(f"tiles {kind} translate {cname} stats", stats(a))
        sep = f"{kind}_sep.vrt"
        rc, log = sh(["gdalbuildvrt", "-q", "-overwrite", "-separate", sep, *names])
        out = f"{kind}_sep.tif"
        rc2, log2 = sh(
            [
                "gdal_translate",
                "-q",
                "-ot",
                "Byte",
                "-scale",
                "0",
                "4000",
                "0",
                "255",
                sep,
                out,
            ]
        )
        if rc or rc2:
            put(f"tiles {kind} separate", f"FAILED {(log + log2).strip()[-150:]}")
        else:
            for b in (1, 2):
                a, err = read_child(out, b)
                put(f"tiles {kind} separate band {b}", err or digest(a))
    return mi, want


def subset(mi, want):
    import geocal

    m = geocal.VicarCartLabMultifileSetup(mi, 100, -1, 4, 4, False)
    m.file_add(0, 0, N, N, "vt0.img")
    m.file_add(N, 0, 2 * N, N, "vt1.img")
    l0, s0, nl, ns = N - 500, 100, 1000, 1000
    msub = mi.subset(s0, l0, ns, nl)
    for name, mi2, arg in (
        ("same resolution", msub, ""),
        ("half average", msub.scale(2, 2), "-r average"),
        ("half bilinear", msub.scale(2, 2), "-r bilinear"),
        ("half nearest", msub.scale(2, 2), "-r near"),
        ("third average int16", msub.scale(3, 3), "-r average -ot Int16"),
        ("double cubic", msub.scale(0.5, 0.5), "-r cubic"),
    ):
        out = f"subset_{name.replace(' ', '_')}.tif"
        try:
            m.create_subset_file(out, "GTiff", [], mi2, arg)
            a, err = read_child(out)
        except Exception as e:  # noqa: BLE001
            a, err = None, f"FAILED {str(e).splitlines()[-1][:150]}"
        if a is None:
            put(f"subset {name}", err)
            continue
        note = ""
        if name == "same resolution":
            note = (
                " RIGHT"
                if np.array_equal(a, want[l0 : l0 + nl, s0 : s0 + ns])
                else " WRONG PIXELS"
            )
        put(f"subset {name}", digest(a) + note)
        put(f"subset {name} stats", stats(a))


def warp():
    import geocal

    mi = geocal.MapInfo(
        geocal.GeodeticConverter(), -118.3, 34.3, -118.2, 34.2, 600, 600
    )
    ll, ss = np.meshgrid(np.arange(600), np.arange(600), indexing="ij")
    v = (1000 + 500 * np.sin(ll / 30.0) * np.cos(ss / 45.0)).astype(np.int32)
    g = geocal.GdalRasterImage(
        "warp_in.tif", "GTiff", mi, 1, geocal.GdalRasterImage.Int16
    )
    g.write(0, 0, v)
    g.close()
    for r in ("near", "bilinear", "cubic"):
        out = f"warp_{r}.tif"
        rc, log = sh(
            [
                "gdalwarp",
                "-q",
                "-overwrite",
                "-t_srs",
                "EPSG:32611",
                "-tr",
                "20",
                "20",
                "-r",
                r,
                "warp_in.tif",
                out,
            ]
        )
        if rc:
            put(f"warp {r}", f"FAILED {log.strip()[-150:]}")
            continue
        a, err = read_child(out)
        put(f"warp {r}", err or digest(a))
        if a is not None:
            put(f"warp {r} stats", stats(a))
            _, info = sh(["gdalinfo", out])
            for ln in info.splitlines():
                if re.match(
                    r"(Origin|Pixel Size|Size is|Upper Left|Lower Right)", ln.strip()
                ):
                    put(
                        f"warp {r} {ln.strip().split('=')[0].split('(')[0].strip()}",
                        ln.strip(),
                    )


def meta():
    import geocal
    from osgeo import gdal

    gdal.SetConfigOption("GDAL_PAM_ENABLED", "YES")
    rpc = geocal.read_shelve(
        os.environ["BH_REPO"] + "/unit_test_data/golden/cxx/Rpc.xml"
    )
    utm = geocal.OgrCoordinateConverter(geocal.OgrWrapper.from_epsg(32611))
    maps = {
        "geodetic": geocal.MapInfo(
            geocal.GeodeticConverter(), -118.3, 34.3, -118.2, 34.2, 40, 30
        ),
        "utm": geocal.MapInfo(utm, 380000.0, 3790000.0, 381200.0, 3789100.0, 40, 30),
    }
    for drv, ext in (
        ("GTiff", "tif"),
        ("VICAR", "vic"),
        ("ENVI", "dat"),
        ("HFA", "img"),
        ("NITF", "ntf"),
    ):
        for mname, mi in maps.items():
            f = f"meta_{drv}_{mname}.{ext}"
            key = f"meta {drv} {mname}"
            try:
                g = geocal.GdalRasterImage(f, drv, mi, 1, geocal.GdalRasterImage.Int16)
                g.write(0, 0, np.arange(30 * 40, dtype=np.int32).reshape(30, 40))
                g.set_rpc(rpc)
                g.close()
                r = geocal.GdalRasterImage(f)
                put(key + " pixels", digest(r.read(0, 0, 30, 40)))
                if r.has_map_info:
                    m2 = r.map_info
                    put(key + " transform", " ".join(f"{x:.9g}" for x in m2.transform))
                    put(
                        key + " corner",
                        " ".join(
                            f"{x:.9f}"
                            for x in (
                                m2.ground_coordinate(0, 0).latitude,
                                m2.ground_coordinate(0, 0).longitude,
                            )
                        ),
                    )
                    put(
                        key + " converter",
                        str(m2.coordinate_converter).split("\n")[0][:80],
                    )
                else:
                    put(key + " transform", "no map info")
                put(
                    key + " rpc",
                    "none"
                    if not r.has_rpc
                    else f"{r.rpc.line_offset:.6g} {r.rpc.height_scale:.6g} {np.abs(r.rpc.line_numerator).sum():.9g}",
                )
            except Exception as e:  # noqa: BLE001
                put(key, f"FAILED {str(e).strip().splitlines()[-1][:150]}")
                continue
            _, info = sh(["gdalinfo", f])
            keep = [
                ln.strip()
                for ln in info.splitlines()
                if ln.strip()
                and not ln.startswith("Files:")
                and "meta_" not in ln
                and "DAT_TIM" not in ln
            ]
            put(
                key + " gdalinfo",
                f"{len(keep)} lines sha1 {hashlib.sha1(chr(10).join(keep).encode()).hexdigest()[:16]}",
            )
            for k, ln in enumerate(keep):
                put(key + f" gdalinfo {k:03d}", ln)
    gdal.SetConfigOption("GDAL_PAM_ENABLED", "NO")


def hdf():
    import geocal
    import h5py

    f = os.environ["BH_REPO"] + "/unit_test_data/sample_orbit.h5"
    with h5py.File(f, "r") as h:
        names = []
        h.visititems(
            lambda n, o: names.append(n) if isinstance(o, h5py.Dataset) else None
        )
        for n in sorted(names)[:20]:
            a = np.asarray(h[n])
            put(
                f"hdf h5py {n}",
                f"{a.shape} {a.dtype} sum {np.nansum(a.astype(float)) if a.dtype.kind in 'fiu' else 'text'}",
            )
    hf = geocal.HdfFile(f)
    for n in sorted(names)[:20]:
        for fn in ("read_double_1d", "read_double_2d"):
            try:
                a = getattr(hf, fn)("/" + n)
                put(f"hdf HdfFile {n}", f"{a.shape} sum {a.sum()}")
                break
            except Exception:  # noqa: BLE001, S112  the other rank is tried next
                continue


def compare(fa, fb):
    def load(f):
        r = {}
        with open(f) as fh:
            for ln in fh:
                k, _, v = ln.rstrip("\n").partition(": ")
                r[k] = v
        return r

    a, b = load(fa), load(fb)
    num = re.compile(r"[-+]?(?:\d+\.\d*|\.\d+|\d+)(?:[eE][-+]?\d+)?")
    same = text = close = 0
    for k in sorted(set(a) | set(b)):
        if k not in a or k not in b:
            print(
                f"ONLY IN {'first' if k in a else 'second'}: {k}: {a.get(k, b.get(k))[:150]}"
            )
            text += 1
            continue
        if a[k] == b[k]:
            same += 1
            continue
        na, nb = num.findall(a[k]), num.findall(b[k])
        if (
            num.sub("#", a[k]) == num.sub("#", b[k])
            and len(na) == len(nb)
            and "sha1" not in a[k]
        ):
            rel = max(
                abs(float(x) - float(y)) / max(abs(float(x)), abs(float(y)), 1e-300)
                for x, y in zip(na, nb, strict=True)
            )
            if rel < 1e-9:
                close += 1
                continue
            print(
                f"NUMBERS {k}: largest relative difference {rel:.3g}\n    {a[k][:200]}\n    {b[k][:200]}"
            )
        else:
            print(f"TEXT {k}:\n    {a[k][:200]}\n    {b[k][:200]}")
        text += 1
    print(f"{same} keys the same, {close} the same to 1e-9, {text} differ")


if __name__ == "__main__":
    if sys.argv[1] == "--compare":
        compare(sys.argv[2], sys.argv[3])
        sys.exit(0)
    for part in (versions, proj, lambda: subset(*tiles()), warp, meta, hdf):
        try:
            part()
        except Exception as e:  # noqa: BLE001
            import traceback

            put(
                f"PART {getattr(part, '__name__', 'tiles')}",
                f"STOPPED {type(e).__name__}: {str(e).splitlines()[-1][:200]}",
            )
            traceback.print_exc()
    with open(sys.argv[1], "w") as fh:
        fh.write("\n".join(OUT) + "\n")
    print(len(OUT), "lines")
