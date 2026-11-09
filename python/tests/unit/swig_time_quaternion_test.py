# Time conversions, TimeWithDerivative, and quaternion functions/classes with
# AutoDerivative elements.
import math

import numpy as np
import pytest

import geocal
from geocal import (
    AutoDerivativeDouble as AD,
)
from geocal import (
    Quaternion_double,
    Time,
    TimeWithDerivative,
    quat_rot_x,
    quat_rot_y,
    quat_rot_z,
)


def test_time_unix():
    # This "unix time" doesn't count leap seconds (see the notes in Time), it
    # is PGS time (seconds since 1993-01-01) plus a fixed offset
    t = Time.parse_time("2015-02-03T10:00:00Z")
    assert t.unix_time() == t.pgs + 725846400
    assert Time.time_unix(0.0).pgs == -725846400
    assert Time.time_unix(t.unix_time()) - t == pytest.approx(0.0, abs=1e-6)
    assert Time.time_unix(1.4e9).unix_time() == pytest.approx(1.4e9)


def test_time_gps():
    assert str(Time.time_gps(0.0)).startswith("1980-01-06T00:00:00")
    # week form, 7 days per week
    assert Time.time_gps(2, 10.0) - Time.time_gps(0.0) == pytest.approx(
        2 * 7 * 86400 + 10.0
    )
    t = Time.parse_time("2015-02-03T10:00:00Z")
    assert Time.time_gps(t.gps) - t == pytest.approx(0.0, abs=1e-6)
    assert Time.time_gps(t.gps_week, t.gps_week_offset) - t == pytest.approx(
        0.0, abs=1e-6
    )


def test_time_et_ne():
    # ET 0 is the J2000 epoch
    assert Time.time_et(0.0).j2000 == 0.0
    t = Time.parse_time("2015-02-03T10:00:00Z")
    assert Time.time_et(t.et) - t == pytest.approx(0.0, abs=1e-6)
    t2 = Time.parse_time("2015-02-03T10:00:00Z")
    assert not (t != t2)  # noqa: SIM202
    assert t != t + 1.0


def test_time_sclk_unknown_spacecraft():
    # Needs the spice kernels for the spacecraft, which aren't there for this one
    t = Time.parse_time("2015-02-03T10:00:00Z")
    with pytest.raises(RuntimeError, match="NAIF"):
        t.sclk("NotASpacecraft")
    with pytest.raises(RuntimeError, match="NAIF"):
        Time.time_sclk("1/0000000000.000", "NotASpacecraft")


def test_time_with_derivative_constructors():
    a = AD(1000.0, 0, 2)
    for f, base in [
        (TimeWithDerivative.time_pgs, Time.time_pgs),
        (TimeWithDerivative.time_j2000, Time.time_j2000),
        (TimeWithDerivative.time_gps, Time.time_gps),
    ]:
        t = f(a)
        assert t.value - base(1000.0) == pytest.approx(0.0, abs=1e-9)
        assert list(t.gradient) == [1.0, 0.0]
    t = TimeWithDerivative.time_gps(5, a)
    assert t.value - Time.time_gps(5, 1000.0) == pytest.approx(0.0, abs=1e-9)
    # read back
    assert TimeWithDerivative.time_pgs(a).pgs.value == pytest.approx(1000.0)
    assert TimeWithDerivative.time_j2000(a).j2000.value == pytest.approx(1000.0)
    assert TimeWithDerivative.time_gps(a).gps.value == pytest.approx(1000.0)


def test_time_with_derivative_arithmetic():
    w = TimeWithDerivative.time_j2000(AD(1000.0, 0, 2))
    w2 = TimeWithDerivative.time_j2000(AD(10.0, 1, 2))
    d = w - w2
    assert d.value == 990.0
    assert list(d.gradient) == [1.0, -1.0]
    assert w.__cmp__(w2) > 0
    assert w2.__cmp__(w) < 0
    assert w.__cmp__(w) == 0


# Bug: TimeWithDerivative has __add__/__sub__ with an AutoDerivativeDouble
# or Time in C++, but the wrappers only exist as the Python 2 style
# (__cmp__, no rich comparison), and "+ float" doesn't work
@pytest.mark.xfail(strict=True, reason="no rich comparison for TimeWithDerivative")
def test_time_with_derivative_compare():
    w = TimeWithDerivative.time_j2000(AD(1000.0, 0, 2))
    w2 = TimeWithDerivative.time_j2000(AD(10.0, 1, 2))
    assert w2 < w


@pytest.mark.xfail(strict=True, reason="no + with a float for TimeWithDerivative")
def test_time_with_derivative_add_float():
    w = TimeWithDerivative.time_j2000(AD(1000.0, 0, 2))
    assert (w + 3.0).j2000.value == 1003.0


# ---------------------------------------------------------------------
# Quaternions
# ---------------------------------------------------------------------
def test_quat_rot_xyz():
    for f, axis in [(quat_rot_x, 1), (quat_rot_y, 2), (quat_rot_z, 3)]:
        q = f(0.3)
        assert q.R_component_1 == pytest.approx(math.cos(0.15))
        comps = [q.R_component_2, q.R_component_3, q.R_component_4]
        for i, c in enumerate(comps):
            assert c == pytest.approx(math.sin(0.15) if i == axis - 1 else 0.0)


def test_quat_to_ypr_euler():
    ypr = geocal.quat_to_ypr(quat_rot_z(0.3))
    assert ypr[0] == pytest.approx(0.3)
    assert ypr[1] == pytest.approx(0.0, abs=1e-12)
    assert ypr[2] == pytest.approx(0.0, abs=1e-12)
    eul = geocal.quat_to_euler(quat_rot_z(0.3))
    assert eul[0] == pytest.approx(0.3)
    assert eul[1] == pytest.approx(0.0, abs=1e-12)


def test_array_to_quaternion():
    q = geocal.array_to_quaternion(np.array([0.5, 0.5, -0.5, 0.5]))
    assert (q.R_component_1, q.R_component_2, q.R_component_3, q.R_component_4) == (
        0.5,
        0.5,
        -0.5,
        0.5,
    )


def test_quaternion_delta_angle_and_interpolation():
    q1, q3 = quat_rot_x(0.1), quat_rot_x(0.3)
    assert geocal.quaternion_delta_angle(q1, q3) == pytest.approx(0.2, abs=1e-12)
    # halfway through the interval gets the rotation halfway between
    qi = geocal.interpolate_quaternion_rotation(q1, q3, 5.0, 10.0)
    assert geocal.quaternion_delta_angle(q1, qi) == pytest.approx(0.1, abs=1e-12)
    assert geocal.quaternion_delta_angle(qi, quat_rot_x(0.2)) == pytest.approx(
        0.0, abs=1e-9
    )
    # at the ends we get back the ends
    q0 = geocal.interpolate_quaternion_rotation(q1, q3, 0.0, 10.0)
    assert geocal.quaternion_delta_angle(q0, q1) == pytest.approx(0.0, abs=1e-9)


def qvals(q):
    return np.array(
        [
            q.R_component_1.value,
            q.R_component_2.value,
            q.R_component_3.value,
            q.R_component_4.value,
        ]
    )


def qvals_d(q):
    return np.array(
        [
            q.R_component_1,
            q.R_component_2,
            q.R_component_3,
            q.R_component_4,
        ],
        dtype=object,
    )


def test_quaternion_autoderivative():
    a, b = AD(0.3, 0, 2), AD(0.2, 1, 2)
    qa, qb = quat_rot_x(a), quat_rot_y(b)
    ra, rb = quat_rot_x(0.3), quat_rot_y(0.2)

    def ref(q):
        return np.array(
            [q.R_component_1, q.R_component_2, q.R_component_3, q.R_component_4]
        )

    assert qvals(qa) == pytest.approx(ref(ra))
    assert qvals(qa + qb) == pytest.approx(ref(ra) + ref(rb))
    assert qvals(qa - qb) == pytest.approx(ref(ra) - ref(rb))
    prod = ref(ra * rb)
    assert qvals(qa * qb) == pytest.approx(prod)
    # derivative of the product wrt a: d(rot_x(a))/da * rb
    eps = 1e-6
    fd = (ref(quat_rot_x(0.3 + eps) * rb) - ref(quat_rot_x(0.3 - eps) * rb)) / (2 * eps)
    got = np.array([c.gradient[0] for c in qvals_d(qa * qb)])
    assert got == pytest.approx(fd, abs=1e-6)
    # scaled by an AutoDerivative
    assert qvals(qa * AD(2.0)) == pytest.approx(2 * ref(ra))
    # Python 2 style division
    assert qvals(qa.__div__(AD(2.0))) == pytest.approx(ref(ra) / 2)
    c = qa.conj()
    assert qvals(c) == pytest.approx(ref(ra.conj()))
    # round trip through the matrix
    m = qa.to_matrix()
    q2 = geocal.Quaternion_AutoDerivative_double.from_matrix(m)
    # A quaternion and its negative are the same rotation
    assert abs(np.dot(qvals(q2), qvals(qa))) == pytest.approx(1.0, abs=1e-9)


# Bug: no __truediv__ for Quaternion_AutoDerivative_double (same as for
# AutoDerivativeDouble), and to_matrix returns an opaque object
@pytest.mark.xfail(strict=True, reason="no __truediv__ for Quaternion_AutoDerivative")
def test_quaternion_autoderivative_truediv():
    qa = quat_rot_x(AD(0.3, 0, 2))
    assert qvals(qa / AD(2.0))[0] == pytest.approx(math.cos(0.15) / 2)


def test_quaternion_double_basic():
    q = Quaternion_double(1, 0, 0, 0)
    assert q.conj().R_component_1 == 1
