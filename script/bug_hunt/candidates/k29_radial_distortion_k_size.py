"""Candidate K29: CameraRadialDistortion with a k_distort that isn't of size
3 or 4; and Ipi.image_coordinate_extended not bound in python.

Run: py.sh python candidates/k29_radial_distortion_k_size.py
     py128.sh candidates/k29_radial_distortion_k_size.py   (1.28)

(a) The constructor refuses only a size > 4 (camera_radial_distortion.h:52,
:71; its comment: "We currently limit kdistort.rows() <= 4"), and the class
comment gives dr/r = k0 + r^2 (k1 + r^2 k2). dr_over_r_calc (:96) throws
"Unsupported k_distort_ size" for any size but 3 or 4. For sizes 0 to 5:
construct, then sc_look_vector and frame_coordinate. The right answer for
size 1 and 2 is the 3 term model with the missing terms 0, computed here
with the same k padded to 3.
(b) Which image_coordinate*_extended names Ipi and IpiImageGroundConnection
have in python.
"""

import geocal
import numpy as np

q = geocal.Quaternion_double(1, 0, 0, 0)
fc = geocal.FrameCoordinate(300.25, 700.75)


def cam(k):
    return geocal.CameraRadialDistortion(
        q,
        np.array(k, dtype=float),
        1024,
        1024,
        1e-2,
        1e-2,
        100.0,
        geocal.FrameCoordinate(512, 512),
    )


print("(a) k_distort size: construct | sc_look_vector | frame_coordinate")
for k in ([], [1e-3], [1e-3, 2e-5], [1e-3, 2e-5, 0.0], [1e-3, 2e-5, 0, 0], [0] * 5):
    try:
        c = cam(k)
    except Exception as e:  # noqa: BLE001
        print(f"  {len(k)}: constructor raises {type(e).__name__}: {e}")
        continue
    res = []
    for f in (
        lambda c=c: c.sc_look_vector(fc, 0),
        lambda c=c: c.frame_coordinate(c.sc_look_vector(fc, 0), 0),
    ):
        try:
            res.append(str(f()).replace("\n", " "))
        except Exception as e:  # noqa: BLE001
            res.append(f"{type(e).__name__}: {e}")
    print(f"  {len(k)}: constructed | {res[0]} | {res[1]}")
    if len(k) in (1, 2):
        kp = (list(k) + [0.0, 0.0])[:3]
        print(f"     right answer (k padded to {kp}): {cam(kp).sc_look_vector(fc, 0)}")

print("(b) python names")
for cls in ("Ipi", "IpiImageGroundConnection"):
    names = [
        n
        for n in dir(getattr(geocal, cls))
        if n.startswith("image_coordinate") and "extended" in n
    ]
    print(f"  {cls}: {names}")
