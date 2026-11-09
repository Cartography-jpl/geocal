# PosCsephb / AttCsattb / OrbitDes method calls: these tabulate an orbit, so
# they have to reproduce the orbit they were made from.
import pytest

import geocal
from geocal import (
    AttCsattb,
    KeplerOrbit,
    OrbitDes,
    PosCsephb,
    ScLookVector,
    Time,
    TimeWithDerivative,
)


def make(fixed=True):
    tdata = Time.parse_time("2003-01-01T11:11:00Z")
    orb = KeplerOrbit()
    ref = PosCsephb.CARTESIAN_FIXED if fixed else PosCsephb.CARTESIAN_INERTIAL
    aref = AttCsattb.CARTESIAN_FIXED if fixed else AttCsattb.CARTESIAN_INERTIAL
    porb = PosCsephb(
        orb,
        tdata - 10.0,
        tdata + 10.0,
        0.5,
        PosCsephb.LINEAR,
        PosCsephb.NO_LAGRANGE,
        PosCsephb.EPHEMERIS_QUALITY_GOOD,
        PosCsephb.ACTUAL,
        ref,
    )
    aorb = AttCsattb(
        orb,
        tdata - 10.0,
        tdata + 10.0,
        0.5,
        AttCsattb.LINEAR,
        AttCsattb.NO_LAGRANGE,
        AttCsattb.ATTITUDE_QUALITY_GOOD,
        AttCsattb.ACTUAL,
        aref,
    )
    return orb, porb, aorb, OrbitDes(porb, aorb), tdata


def test_pos_vel_matches_orbit():
    orb, porb, _, _, tdata = make()
    t = tdata + 3.3
    pv = porb.pos_vel(t)
    od = orb.orbit_data(t)
    # Linear interpolation of a 0.5 s tabulated orbit: positions agree to
    # about a meter (the acceleration is ~8 m/s^2, so 0.25 s x 0.25 s x 8 / 2)
    assert pv[:3] == pytest.approx(od.position_cf.position, abs=1.0)
    assert pv[3:] == pytest.approx(od.velocity_cf, abs=10.0)
    pvd = porb.pos_vel(TimeWithDerivative(t))
    assert [pvd.read(i).value for i in range(6)] == pytest.approx(list(pv))


def test_att_q_matches_orbit():
    orb, _, aorb, _, tdata = make()
    t = tdata + 3.3
    q = aorb.att_q(t)
    ref = orb.orbit_data(t).sc_to_cf
    assert geocal.quaternion_delta_angle(q, ref) < 1e-4
    qd = aorb.att_q(TimeWithDerivative(t))
    assert qd.R_component_1.value == pytest.approx(q.R_component_1)


def test_orbit_des_orbit_data_and_conversions():
    orb, _, _, des, tdata = make()
    t = tdata + 3.3
    od = des.orbit_data(t)
    od0 = orb.orbit_data(t)
    assert od.position_cf.position == pytest.approx(od0.position_cf.position, abs=1.0)
    sl = ScLookVector(0.001, 0.0005, 1)
    assert od.cf_look_vector(sl).look_vector == pytest.approx(
        od0.cf_look_vector(sl).look_vector, abs=1e-5
    )
    # Convert the tabulated data to inertial and back, the orbit stays the same
    pos0 = od.position_cf.position
    des.convert_to_ci()
    od_ci = des.orbit_data(t)
    assert od_ci.position_cf.position == pytest.approx(pos0, abs=1.0)
    des.convert_to_cf()
    od_cf = des.orbit_data(t)
    assert od_cf.position_cf.position == pytest.approx(pos0, abs=1.0)
