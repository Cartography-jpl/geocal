"""Candidate F193: numpy arguments that are not plain C order float64.

Run: py.sh python candidates/f193_array_strides_dtypes.py

blitz_array.h passes a numpy array of the right type as a view with its
strides (no copy), and converts anything else (other dtype, negative
strides, a list) with numpy.asarray. Each function below is called with
the same values given as: a contiguous float64 array (the reference), a
step-2 slice, a reversed view, a transposed (Fortran order) view, float32,
int64 and a list. A line is printed only if a result differs from the
reference or the call raises where the reference didn't, plus a summary.
"""

import os
import tempfile

import geocal
import numpy as np

rng = np.random.default_rng(3)
results = []


def variants(a):
    """Yield (label, array with the same values as a)."""
    yield "contig", np.ascontiguousarray(a, dtype=np.float64)
    big = np.zeros(tuple(2 * s for s in a.shape))
    sl = tuple(slice(None, None, 2) for _ in a.shape)
    big[sl] = a
    yield "step2", big[sl]
    rev = np.ascontiguousarray(a[tuple(slice(None, None, -1) for _ in a.shape)])
    yield "reversed", rev[tuple(slice(None, None, -1) for _ in a.shape)]
    if a.ndim >= 2:
        yield "fortran", np.asfortranarray(a)
        yield "transposeT", np.ascontiguousarray(a.T).T
    yield "float32", a.astype(np.float32)
    if np.all(a == np.round(a)):
        yield "int64", a.astype(np.int64)
    yield "list", a.tolist()


def check(name, a, f):
    ref = None
    for label, v in variants(a):
        try:
            r = f(v)
            r = np.array(r, dtype=float) if not isinstance(r, str) else r
            err = None
        except Exception as e:  # noqa: BLE001
            r = None
            err = f"{type(e).__name__}: {str(e).splitlines()[0][:80]}"
        if label == "contig":
            ref = r
            if err:
                print(f"{name}: reference call raises {err}")
                return
            continue
        if err:
            results.append((name, label, "raises " + err))
        elif isinstance(r, str) or not np.allclose(r, ref, atol=1e-6):
            results.append(
                (name, label, f"got {np.ravel(r)[:6]} want {np.ravel(ref)[:6]}")
            )


m_int = np.round(rng.uniform(0, 100, (4, 5)))
m = rng.uniform(-1, 1, (4, 5))
q = geocal.quat_rot("zyx", 0.1, 0.2, 0.3)
rot = np.array(geocal.quaternion_to_matrix(q))
mi = geocal.MapInfo(geocal.GeodeticConverter(), 10, 20, 11, 19, 100, 100)

check(
    "matrix_to_quaternion",
    rot,
    lambda v: geocal.quaternion_to_array(geocal.matrix_to_quaternion(v)),
)
check(
    "array_to_quaternion",
    np.array([1.0, 2, 3, 4]),
    lambda v: geocal.quaternion_to_array(geocal.array_to_quaternion(v)),
)
check("MapInfo.index_to_coordinate 2d", m * 10, lambda v: mi.index_to_coordinate(v, v))
check(
    "MapInfo.index_to_coordinate 1d",
    np.array([1.0, 2, 3, 4]),
    lambda v: mi.index_to_coordinate(v, v),
)


def mem_write(v):
    img = geocal.MemoryRasterImage(4, 5)
    img.write(0, 0, v)
    return img.read(0, 0, 4, 5)


check("MemoryRasterImage.write", m_int, mem_write)


def mem_dbl_write(v):
    img = (
        geocal.MemoryRasterImageDouble(4, 5)
        if hasattr(geocal, "MemoryRasterImageDouble")
        else None
    )
    if img is None:
        img = geocal.MemoryRasterImageFloat(4, 5)
    img.write(0, 0, v)
    return img.read_double(0, 0, 4, 5)


check("MemoryRasterImage(Float/Double).write", m * 3, mem_dbl_write)


def gdal_write(v):
    d = tempfile.mkdtemp()
    fn = os.path.join(d, "a.tif")
    img = geocal.GdalRasterImage(fn, "GTiff", 4, 5, 1, geocal.GdalRasterImage.Float64)
    img.write(0, 0, v)
    img.close()
    return geocal.GdalRasterImage(fn).read_double(0, 0, 4, 5)


check("GdalRasterImage.write", m * 3, gdal_write)


def mb_write(v):
    mb = geocal.RasterImageMultiBandVariable()
    for _ in range(2):
        mb.add_raster_image(geocal.MemoryRasterImage(4, 5))
    mb.write(0, 0, v)
    return mb.read(0, 0, 4, 5)


check("RasterImageMultiBand.write", np.round(rng.uniform(0, 100, (2, 4, 5))), mb_write)


def ad(v):
    a = geocal.ArrayAd_double_1(np.array([1.0, 2, 3, 4]), v)
    return a.jacobian


check("ArrayAd_double_1(value, jacobian)", m[:, :3].copy(), ad)


def rpc_set(v):
    r = geocal.Rpc()
    r.line_numerator = v
    return r.line_numerator


check("Rpc.line_numerator set", rng.uniform(-1, 1, 20), rpc_set)


for name, label, what in results:
    print(f"{name} [{label}]: {what}")
print(f"{len(results)} differences or new errors")
