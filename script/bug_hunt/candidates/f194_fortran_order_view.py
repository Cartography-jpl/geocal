"""Candidate F194: a Fortran order (or transposed) numpy array is taken for
C order where C++ checks the layout with blitz's ordering().

Run: py.sh python candidates/f194_fortran_order_view.py

The blitz caster passes a float64 (or int32) numpy array as a view with
its own strides (blitz_array.h view_of -> to_blitz, blitz_mdspan.h:158).
to_blitz makes the blitz array with the strides but the default storage,
so ordering() says C order (1, 0) whatever the strides are. Two places in
the library decide from ordering() whether the memory can be used as C
order, and isStorageContiguous() is true for a Fortran order array:

  blitz_c_order.h:15 to_c_order_const, used by RasterImageMultiBand::write
  (raster_image_multi_band.cc:63, :77) and TiledFile::write;
  blitz_array_serialize_support.cc:52 row_major, used by every archive
  (pickle, shelve) of a blitz array member.

So a Fortran order array (np.asfortranarray(a), a.T of a C array,
anything from a Fortran routine or scipy) is written transposed: the
values land in the wrong pixels, or the archive holds them transposed and
the unpickled object is different from the one pickled. Objects that keep
an array argument without copying (ArrayAd's value and jacobian,
CameraRationalPolyomial's kappa_inverse, camera_rational_polynomial.h:34)
keep the view. Each line compares a C order array with the same values in
Fortran order.
"""

import pickle

import geocal
import numpy as np

rng = np.random.default_rng(5)


def cmp(name, a, b):
    a = np.asarray(a, dtype=float)
    b = np.asarray(b, dtype=float)
    same = a.shape == b.shape and np.allclose(a, b)
    print(f"{name}: {'same' if same else 'DIFFERENT'}")
    if not same:
        print(f"   C order gives {a.ravel()[:6]}")
        print(f"   Fortran gives {b.ravel()[:6]}")


# 1. RasterImageMultiBand.write
d = np.round(rng.uniform(0, 100, (2, 3, 4)))


def mb_write(v):
    mb = geocal.RasterImageMultiBandVariable()
    for _ in range(2):
        mb.add_raster_image(geocal.MemoryRasterImage(3, 4))
    mb.write(0, 0, v)
    return mb.read(0, 0, 3, 4)


cmp("RasterImageMultiBand.write(float64)", mb_write(d), mb_write(np.asfortranarray(d)))
di = d.astype(np.int32)
cmp("RasterImageMultiBand.write(int32)", mb_write(di), mb_write(np.asfortranarray(di)))
print("   expected (the data written):", d.ravel()[:6])

# 2. ArrayAd value through pickle
v = rng.uniform(-1, 1, (3, 4))
a1 = geocal.ArrayAd_double_2(v, np.zeros((3, 4, 0)))
a2 = geocal.ArrayAd_double_2(np.asfortranarray(v), np.zeros((3, 4, 0)))
cmp("ArrayAd_double_2.value before pickle", a1.value, a2.value)
try:
    cmp(
        "ArrayAd_double_2.value after pickle",
        pickle.loads(pickle.dumps(a1)).value,
        pickle.loads(pickle.dumps(a2)).value,
    )
except Exception as e:  # noqa: BLE001
    print(f"ArrayAd_double_2 pickle raises {type(e).__name__} (1.28 can't pickle it)")

# 3. CameraRationalPolyomial: kappa_inverse is kept as given
# 3 rows (line and sample numerators, a common denominator), 6 columns
# (x^2, xy, y^2, x, y, 1): the identity plus a little
k = rng.uniform(-1e-4, 1e-4, (3, 6))
k[0, 3] += 1
k[1, 4] += 1
k[2, 5] += 1
kinv = k.copy()
kinv[0, 0] = 0.1
kinv[1, 1] = 0.05


def cam(kinv_arr):
    return geocal.CameraRationalPolyomial(
        2048,
        1024,
        2e-06,
        1023.5,
        511.5,
        geocal.Quaternion_double(1, 0, 0, 0),
        k,
        kinv_arr,
    )


c1 = cam(kinv)
c2 = cam(np.asfortranarray(kinv))
cmp(
    "CameraRationalPolyomial.kappa_inverse before pickle",
    c1.kappa_inverse,
    c2.kappa_inverse,
)
p1 = pickle.loads(pickle.dumps(c1))
p2 = pickle.loads(pickle.dumps(c2))
cmp(
    "CameraRationalPolyomial.kappa_inverse after pickle",
    p1.kappa_inverse,
    p2.kappa_inverse,
)


def frame_coordinate(c):
    fc = c.frame_coordinate(geocal.ScLookVector(0.001, 0.002, 1.0), 0)
    return [fc.line, fc.sample]


for name, f in [
    (
        "frame_coordinate",
        frame_coordinate,
    ),
    (
        "sc_look_vector",
        lambda c: c.sc_look_vector(geocal.FrameCoordinate(10, 20), 0).direction,
    ),
]:
    cmp(f"CameraRationalPolyomial.{name} after pickle", f(p1), f(p2))
