"""Candidate F191: a value read from a property changes when the property is set.

Run: py.sh python candidates/f191_property_reference_alias.py
(also py128.sh FILE)

Getters that return a C++ const reference to a member (KeplerOrbit::epoch,
QuaternionCamera::focal_length_with_derivative, InterestPoint's
image_coordinate, FrameCoordinateWithDerivative::line, ...) are bound with
def_prop_ro/def_prop_rw and nanobind's default policy for a reference,
reference_internal: python gets a view of the member, not a copy. So

    t0 = orb.epoch
    orb.epoch = t0 + 10
    orb.epoch - t0          # 0, not 10: t0 is now the new epoch too

and an in-place operator on the value writes into the object, past its
setter and without notify_update:

    f = cam.focal_length_with_derivative
    f *= 2                  # the camera's focal length is now doubled

Python values are expected to be independent of the object once read
(every other property returns a copy). Each line below prints what the
saved value is after the set, and what it should be (the value before).
"""

import geocal

tm = geocal.Time.parse_time("2015-02-03T10:00:00Z")


def show(name, f):
    try:
        got, want = f()
        flag = "OK" if abs(got - want) < 1e-9 else "CHANGED"
        print(f"{name}: saved value now {got}, should be {want}  {flag}")
    except Exception as e:  # noqa: BLE001
        print(f"{name}: raises {type(e).__name__}: {str(e)[:100]}")


def epoch():
    orb = geocal.KeplerOrbit(tm, tm + 100)
    t0 = orb.epoch
    want = t0 - tm
    orb.epoch = t0 + 10
    return t0 - tm, want


def epoch_diff():
    orb = geocal.KeplerOrbit(tm, tm + 100)
    t0 = orb.epoch
    orb.epoch = t0 + 10
    return orb.epoch - t0, 10.0


def cam():
    return geocal.QuaternionCamera(
        geocal.Quaternion_double(1, 0, 0, 0),
        1,
        1024,
        1e-3,
        1e-3,
        100.0,
        geocal.FrameCoordinate(0, 512),
    )


def focal_set():
    c = cam()
    f = c.focal_length_with_derivative
    c.focal_length = 200.0
    return f.value, 100.0


def focal_imul():
    c = cam()
    f = c.focal_length_with_derivative
    f *= 2
    # the camera should still have 100
    return c.focal_length, 100.0


def interest_point():
    ip = geocal.InterestPoint(geocal.ImageCoordinate(1, 2), 5.0)
    ic = ip.image_coordinate
    ip.image_coordinate = geocal.ImageCoordinate(7, 8)
    return ic.line, 1.0


def fc_line():
    fc = geocal.FrameCoordinateWithDerivative(
        geocal.AutoDerivativeDouble(1.0), geocal.AutoDerivativeDouble(2.0)
    )
    ln = fc.line
    fc.line = geocal.AutoDerivativeDouble(10.0)
    return ln.value, 1.0


def ic_line():
    ic = geocal.ImageCoordinateWithDerivative(
        geocal.AutoDerivativeDouble(1.0), geocal.AutoDerivativeDouble(2.0)
    )
    ln = ic.line
    ln += 5
    return ic.line.value, 1.0


show("KeplerOrbit: t0 = orb.epoch; orb.epoch = t0 + 10; t0 - tm", epoch)
show("KeplerOrbit: ... orb.epoch - t0", epoch_diff)
show(
    "QuaternionCamera: f = focal_length_with_derivative; focal_length = 200; f",
    focal_set,
)
show(
    "QuaternionCamera: f = focal_length_with_derivative; f *= 2; cam.focal_length",
    focal_imul,
)
show("InterestPoint: ic = ip.image_coordinate; set (7, 8); ic.line", interest_point)
show("FrameCoordinateWithDerivative: l = fc.line; fc.line = 10; l", fc_line)
show("ImageCoordinateWithDerivative: l = ic.line; l += 5; ic.line", ic_line)
