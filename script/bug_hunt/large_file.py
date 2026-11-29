"""Step F7.3: files that are large but valid.

Usage: py.sh python large_file.py [check ...]     (results on stdout)

An image of 70000 x 70000 pixels (4.9e9, more than 2**32) is made as a
sparse file, so it takes almost no disk: a BigTIFF written by GDAL itself,
and VICAR files (BYTE, and HALF: 9.8 GB) made from a small file geocal
wrote, with the label's NL changed and the file lengthened. A few pixels
are set, at the places where a pixel index or a byte offset kept in 32
bits would wrap: index 2**31 - 1, 2**31, 2**32 - 1, 2**32, and the last
pixel. Each pixel is written by plain file I/O (or by GDAL for the TIFF),
not by geocal, so the truth doesn't come from the code under test.

Then each geocal reader reads those pixels and their neighbours, by single
pixel, by small window and by interpolation, and each geocal writer writes
them in a new file that is read back by plain file I/O. One process per
check, with a time limit. A line per check: OK, or what was wrong.
"""

import os
import re
import subprocess
import sys

import numpy as np

N = 70000
TIMEOUT = int(os.environ.get("BH_TIMEOUT", "900"))


def marks():
    """(line, sample, value): the pixels that are set."""
    r = [(0, 0, 11), (N - 1, N - 1, 99)]
    for k, idx in enumerate((2**31 - 1, 2**31, 2**32 - 1, 2**32, 2**30)):
        r.append((idx // N, idx % N, 21 + k))
    return r


def work():
    import factory

    d = os.path.join(factory.WORK, "large")
    os.makedirs(d, exist_ok=True)
    return d


# --------------------------------------------------------------------------
# Making the files
# --------------------------------------------------------------------------


def make_tif(fname):
    from osgeo import gdal

    ds = gdal.GetDriverByName("GTiff").Create(
        fname,
        N,
        N,
        1,
        gdal.GDT_Byte,
        ["BIGTIFF=YES", "SPARSE_OK=TRUE", "TILED=YES", "COMPRESS=NONE"],
    )
    b = ds.GetRasterBand(1)
    for ln, s, v in marks():
        b.WriteArray(np.array([[v]], dtype=np.uint8), s, ln)
    ds = None


def make_vicar(fname, typ):
    """A small VICAR file written by geocal, made N lines long."""
    import geocal

    f = geocal.VicarRasterImage(fname, typ, 4, N)
    f.close()
    del f
    with open(fname, "rb") as fh:
        head = fh.read(200)
        lblsize = int(re.match(rb"LBLSIZE=(\d+)", head).group(1))
        fh.seek(0)
        lab = fh.read(lblsize)
    txt = lab.rstrip(b"\0")
    if b"EOL=0" not in txt:
        raise RuntimeError("the small file has end of file labels")
    new = re.sub(rb"NL=4 ", b"NL=%d " % N, txt)
    new = re.sub(rb"N2=4 ", b"N2=%d " % N, new)
    if new == txt or len(new) > lblsize:
        raise RuntimeError("could not change the label")
    bpp = {"BYTE": 1, "HALF": 2}[typ]
    with open(fname, "r+b") as fh:
        fh.write(new.ljust(lblsize, b"\0"))
        fh.truncate(lblsize + N * N * bpp)
        # The four lines of the small file hold memory that was never set
        # (finding 73): zero them.
        fh.seek(lblsize)
        fh.write(b"\0" * (4 * N * bpp))
        for ln, s, v in marks():
            fh.seek(lblsize + (ln * N + s) * bpp)
            fh.write(int(v).to_bytes(bpp, sys.byteorder))
    return lblsize


def raw_pixel(fname, lblsize, bpp, ln, s):
    with open(fname, "rb") as fh:
        fh.seek(lblsize + (ln * N + s) * bpp)
        return int.from_bytes(fh.read(bpp), sys.byteorder)


# --------------------------------------------------------------------------
# The checks. Each returns a list of what was wrong.
# --------------------------------------------------------------------------


def read_checks(img):
    bad = []
    if (img.number_line, img.number_sample) != (N, N):
        bad.append(f"size {img.number_line} x {img.number_sample}")
    for ln, s, v in marks():
        got = img.read(ln, s)
        if got != v:
            bad.append(f"read({ln}, {s}) = {got}, not {v}")
        got = img.unchecked_read_double(ln, s)
        if got != v:
            bad.append(f"unchecked_read_double({ln}, {s}) = {got}, not {v}")
        # A window around the pixel: only the pixel itself is set (the
        # marks at index 2**31 - 1 and 2**31 are neighbours).
        l0, s0 = max(ln - 2, 0), max(s - 2, 0)
        nl, ns = min(5, N - l0), min(5, N - s0)
        want = np.zeros((nl, ns))
        for l2, s2, v2 in marks():
            if l0 <= l2 < l0 + nl and s0 <= s2 < s0 + ns:
                want[l2 - l0, s2 - s0] = v2
        for nm in ("read", "read_double"):
            got = getattr(img, nm)(l0, s0, nl, ns)
            if not np.array_equal(got, want):
                bad.append(f"{nm}({l0}, {s0}, {nl}, {ns}) is wrong: {got.tolist()}")
        if ln < N - 1 and s < N - 1:
            got = img.interpolate(float(ln), float(s))
            if abs(got - v) > 1e-9:
                bad.append(f"interpolate({ln}, {s}) = {got}, not {v}")
    return bad


def c_gdal_read(d):
    import geocal

    f = os.path.join(d, "big.tif")
    make_tif(f)
    return read_checks(geocal.GdalRasterImage(f))


def c_gdal_read_tile(d):
    """The same with tiles of geocal's own choosing, large and small."""
    import geocal

    f = os.path.join(d, "big.tif")
    bad = []
    for tl, ts in ((1, N), (4096, 4096), (7, 13)):
        img = geocal.GdalRasterImage(f, 1, 4, False, tl, ts)
        bad += [f"tile {tl} x {ts}: {b}" for b in read_checks(img)]
    return bad


def c_gdal_write(d):
    import geocal
    from osgeo import gdal

    f = os.path.join(d, "big_w.tif")
    img = geocal.GdalRasterImage(
        f,
        "GTiff",
        N,
        N,
        1,
        geocal.GdalRasterImage.Byte,
        "BIGTIFF=YES SPARSE_OK=TRUE TILED=YES",
    )
    for ln, s, v in marks():
        img.write(ln, s, v)
    img.close()
    del img
    ds = gdal.Open(f)
    b = ds.GetRasterBand(1)
    bad = []
    for ln, s, v in marks():
        l0, s0 = max(ln - 1, 0), max(s - 1, 0)
        got = b.ReadAsArray(s0, l0, 2, 2)
        if got[ln - l0, s - s0] != v or np.count_nonzero(got) > 2:
            bad.append(f"written ({ln}, {s}) reads back {got.tolist()}")
    return bad


def c_sub_image(d):
    """Classes over the large image."""
    import geocal

    img = geocal.GdalRasterImage(os.path.join(d, "big.tif"))
    bad = []
    for ln, s, v in marks():
        l0, s0 = max(ln - 3, 0), max(s - 3, 0)
        sub = geocal.SubRasterImage(img, l0, s0, min(8, N - l0), min(8, N - s0))
        got = sub.read(ln - l0, s - s0)
        if got != v:
            bad.append(f"SubRasterImage at ({ln}, {s}) = {got}, not {v}")
    mag = geocal.MagnifyReplicate(img, 2)
    if (mag.number_line, mag.number_sample) != (2 * N, 2 * N):
        bad.append(f"MagnifyReplicate size {mag.number_line} x {mag.number_sample}")
    for ln, s, v in marks():
        got = mag.read(2 * ln + 1, 2 * s + 1)
        if got != v:
            bad.append(f"MagnifyReplicate at 2 x ({ln}, {s}) = {got}, not {v}")
    avg = geocal.RasterAveraged(img, 2, 2)
    for ln, s, v in marks():
        if ln // 2 < avg.number_line and s // 2 < avg.number_sample:
            got = avg.read_double(ln // 2, s // 2, 1, 1)[0, 0]
            others = sum(
                v2 for l2, s2, v2 in marks() if (l2 // 2, s2 // 2) == (ln // 2, s // 2)
            )
            if abs(got - others / 4.0) > 1.0:
                bad.append(
                    f"RasterAveraged at ({ln}, {s}) / 2 = {got}, not {others / 4.0}"
                )
    return bad


def vicar_read(d, typ, cls):
    import geocal

    f = os.path.join(d, f"big_{typ}.vic")
    if not os.path.exists(f):
        make_vicar(f, typ)
    return read_checks(getattr(geocal, cls)(f))


def c_vicar_lite_byte(d):
    return vicar_read(d, "BYTE", "VicarLiteRasterImage")


def c_vicar_lite_half(d):
    return vicar_read(d, "HALF", "VicarLiteRasterImage")


def c_vicar_rtl_byte(d):
    return vicar_read(d, "BYTE", "VicarRasterImage")


def c_vicar_rtl_half(d):
    return vicar_read(d, "HALF", "VicarRasterImage")


def c_vicar_gdal_byte(d):
    return vicar_read(d, "BYTE", "GdalRasterImage")


def c_vicar_gdal_half(d):
    return vicar_read(d, "HALF", "GdalRasterImage")


def vicar_write(d, cls, typ):
    """geocal writes the marked pixels of a copy with no pixel set."""
    import geocal

    f = os.path.join(d, f"big_w_{cls}_{typ}.vic")
    lblsize = make_vicar(f, typ)
    bpp = {"BYTE": 1, "HALF": 2}[typ]
    with open(f, "r+b") as fh:  # take the marks out again
        for ln, s, _ in marks():
            fh.seek(lblsize + (ln * N + s) * bpp)
            fh.write(b"\0" * bpp)
    c = getattr(geocal, cls)
    acc = (geocal.VicarLiteFile if "Lite" in cls else geocal.VicarFile).UPDATE
    img = c(f, 1, acc)
    for ln, s, v in marks():
        img.write(ln, s, v)
    if hasattr(img, "close"):
        img.close()
    del img
    bad = []
    for ln, s, v in marks():
        got = raw_pixel(f, lblsize, bpp, ln, s)
        if got != v:
            bad.append(f"written ({ln}, {s}) is {got} in the file, not {v}")
    if os.path.getsize(f) != lblsize + N * N * bpp:
        bad.append(f"file size is now {os.path.getsize(f)}")
    return bad


def c_vicar_lite_write_byte(d):
    return vicar_write(d, "VicarLiteRasterImage", "BYTE")


def c_vicar_lite_write_half(d):
    return vicar_write(d, "VicarLiteRasterImage", "HALF")


def vicar_rtl_new(d, typ):
    """A new file of the full size written through the VICAR library (a
    VicarRasterImage can only write a file it made: finding 74)."""
    import geocal

    f = os.path.join(d, f"big_new_{typ}.vic")
    if os.path.exists(f):
        os.remove(f)
    img = geocal.VicarRasterImage(f, typ, N, N)
    for ln, s, v in marks():
        img.write(ln, s, v)
    img.close()
    del img
    with open(f, "rb") as fh:
        lblsize = int(re.match(rb"LBLSIZE=(\d+)", fh.read(200)).group(1))
    bpp = {"BYTE": 1, "HALF": 2}[typ]
    bad = []
    for ln, s, v in marks():
        got = raw_pixel(f, lblsize, bpp, ln, s)
        if got != v:
            bad.append(f"written ({ln}, {s}) is {got} in the file, not {v}")
    if os.path.getsize(f) < lblsize + N * N * bpp:
        bad.append(f"file size is {os.path.getsize(f)}")
    return bad


def c_vicar_rtl_new_byte(d):
    return vicar_rtl_new(d, "BYTE")


def c_vicar_rtl_new_half(d):
    return vicar_rtl_new(d, "HALF")


CHECKS = {k[2:]: v for k, v in list(globals().items()) if k.startswith("c_")}

if __name__ == "__main__":
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    a = sys.argv[1:]
    if a[:1] == ["--one"]:
        d = work()
        os.chdir(d)
        res = CHECKS[a[1]](d)
        print("RESULT " + ("OK" if not res else "WRONG"))
        for b in res[:12]:
            print("   ", b[:300])
        sys.exit(0)
    for nm in a or list(CHECKS):
        try:
            p = subprocess.run(
                [sys.executable, __file__, "--one", nm],
                capture_output=True,
                text=True,
                timeout=TIMEOUT,
                check=False,
            )
            out = p.stdout[p.stdout.find("RESULT") :] if "RESULT" in p.stdout else ""
            if not out:
                out = f"FAILED (exit {p.returncode}): " + p.stderr.strip()[-600:]
        except subprocess.TimeoutExpired:
            out = f"HANG (over {TIMEOUT} s)"
        print(f"{nm}: {out.strip()}", flush=True)
