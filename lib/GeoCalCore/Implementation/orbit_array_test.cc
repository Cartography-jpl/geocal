#include "unit_test_support.h"
#include "orbit_array.h"
#include "geocal_quaternion.h"
using namespace GeoCal;
using namespace blitz;

class OrbitArrayFixture : public GlobalFixture {
public:
  OrbitArrayFixture()
    : t0(Time::time_pgs(173357492.32)), korb(t0 - 10, t0 + 130)
  {
    // Position and velocity every 2 seconds starting a bit before the
    // attitude, attitude every second.
    int neph = 61, natt = 101;
    eph_time.resize(neph);
    eph_pos.resize(neph, 3);
    eph_vel.resize(neph, 3);
    att_time.resize(natt);
    att_quat.resize(natt, 4);
    att_quat_inv.resize(natt, 4);
    for(int i = 0; i < neph; ++i) {
      Time t = t0 + 2.0 * i - 4.0;
      eph_time(i) = t.pgs();
      std::shared_ptr<OrbitData> od = korb.orbit_data(t);
      for(int j = 0; j < 3; ++j) {
        eph_pos(i, j) =
            od->position_ci()->position[static_cast<std::size_t>(j)];
        eph_vel(i, j) = od->velocity_ci()[static_cast<std::size_t>(j)];
      }
    }
    for(int i = 0; i < natt; ++i) {
      Time t = t0 + i;
      att_time(i) = t.pgs();
      boost::math::quaternion<double> q =
          std::dynamic_pointer_cast<QuaternionOrbitData>(korb.orbit_data(t))
              ->sc_to_ci();
      att_quat(i, 0) = q.R_component_1();
      att_quat(i, 1) = q.R_component_2();
      att_quat(i, 2) = q.R_component_3();
      att_quat(i, 3) = q.R_component_4();
      // Quaternion for the opposite direction, ci to sc
      att_quat_inv(i, 0) = q.R_component_1();
      att_quat_inv(i, 1) = -q.R_component_2();
      att_quat_inv(i, 2) = -q.R_component_3();
      att_quat_inv(i, 3) = -q.R_component_4();
    }
  }
  Time t0;
  KeplerOrbit korb;
  Array<double, 1> eph_time, att_time;
  Array<double, 2> eph_pos, eph_vel, att_quat, att_quat_inv;
};

BOOST_FIXTURE_TEST_SUITE(orbit_array, OrbitArrayFixture)

BOOST_AUTO_TEST_CASE(matches_source_orbit)
{
  OrbitArray_Eci_TimePgs orb(eph_time, eph_pos, eph_vel, att_time, att_quat);
  // Range is the overlap of ephemeris (t0 - 4 to t0 + 116) and attitude (t0
  // to t0 + 100)
  BOOST_CHECK_SMALL(orb.min_time() - t0, 1e-6);
  BOOST_CHECK_SMALL(orb.max_time() - (t0 + 100), 1e-6);
  for(double dt : {0.0, 0.4, 13.7, 50.0, 77.3, 99.9, 100.0}) {
    Time t = t0 + dt;
    std::shared_ptr<QuaternionOrbitData> od =
        std::dynamic_pointer_cast<QuaternionOrbitData>(orb.orbit_data(t));
    std::shared_ptr<QuaternionOrbitData> ok =
        std::dynamic_pointer_cast<QuaternionOrbitData>(korb.orbit_data(t));
    for(std::size_t j = 0; j < 3; ++j) {
      BOOST_CHECK_SMALL(od->position_ci()->position[j] -
                            ok->position_ci()->position[j],
                        1e-2);
      BOOST_CHECK_SMALL(od->velocity_ci()[j] - ok->velocity_ci()[j], 1e-3);
    }
    BOOST_CHECK_SMALL(quaternion_delta_angle(od->sc_to_ci(), ok->sc_to_ci()),
                      1e-6);
  }
  // At the sample times it is exact
  std::shared_ptr<QuaternionOrbitData> od =
      std::dynamic_pointer_cast<QuaternionOrbitData>(orb.orbit_data(t0 + 20.0));
  for(int j = 0; j < 3; ++j)
    BOOST_CHECK_SMALL(od->position_ci()->position[static_cast<std::size_t>(j)] -
                          eph_pos(12, j),
                      1e-6);
  BOOST_CHECK_THROW(orb.orbit_data(t0 - 1), Exception);
  BOOST_CHECK_THROW(orb.orbit_data(t0 + 101), Exception);
  std::ostringstream os;
  os << orb;
  BOOST_CHECK(os.str().contains("OrbitArray"));
}

BOOST_AUTO_TEST_CASE(attitude_reference_direction)
{
  // Attitude going from the reference frame to the spacecraft is the
  // conjugate. Passing that and saying so should give the same orbit.
  OrbitArray_Eci_TimePgs orb(eph_time, eph_pos, eph_vel, att_time, att_quat);
  OrbitArray_Eci_TimePgs orb2(eph_time, eph_pos, eph_vel, att_time,
                              att_quat_inv, false);
  for(double dt : {0.0, 13.7, 99.9}) {
    std::shared_ptr<QuaternionOrbitData> o1 =
        std::dynamic_pointer_cast<QuaternionOrbitData>(orb.orbit_data(t0 + dt));
    std::shared_ptr<QuaternionOrbitData> o2 =
        std::dynamic_pointer_cast<QuaternionOrbitData>(
            orb2.orbit_data(t0 + dt));
    BOOST_CHECK_SMALL(quaternion_delta_angle(o1->sc_to_ci(), o2->sc_to_ci()),
                      1e-6);
  }
  // And it is different if we lie about the direction (the rotation is not
  // small, so the conjugate is not the same rotation)
  OrbitArray_Eci_TimePgs orb3(eph_time, eph_pos, eph_vel, att_time,
                              att_quat_inv);
  std::shared_ptr<QuaternionOrbitData> o1 =
      std::dynamic_pointer_cast<QuaternionOrbitData>(orb.orbit_data(t0 + 13.7));
  std::shared_ptr<QuaternionOrbitData> o3 =
      std::dynamic_pointer_cast<QuaternionOrbitData>(
          orb3.orbit_data(t0 + 13.7));
  BOOST_CHECK(quaternion_delta_angle(o1->sc_to_ci(), o3->sc_to_ci()) > 0.1);
}

BOOST_AUTO_TEST_CASE(bad_arguments)
{
  Array<double, 1> short_time(eph_time(Range(0, 9)).copy());
  BOOST_CHECK_THROW(
      OrbitArray_Eci_TimePgs(short_time, eph_pos, eph_vel, att_time, att_quat),
      Exception);
  Array<double, 2> bad_pos(eph_pos.rows(), 2);
  bad_pos = 0;
  BOOST_CHECK_THROW(
      OrbitArray_Eci_TimePgs(eph_time, bad_pos, eph_vel, att_time, att_quat),
      Exception);
  BOOST_CHECK_THROW(
      OrbitArray_Eci_TimePgs(eph_time, eph_pos, bad_pos, att_time, att_quat),
      Exception);
  Array<double, 1> short_att(att_time(Range(0, 9)).copy());
  BOOST_CHECK_THROW(
      OrbitArray_Eci_TimePgs(eph_time, eph_pos, eph_vel, short_att, att_quat),
      Exception);
  Array<double, 2> bad_quat(att_quat.rows(), 3);
  bad_quat = 0;
  BOOST_CHECK_THROW(
      OrbitArray_Eci_TimePgs(eph_time, eph_pos, eph_vel, att_time, bad_quat),
      Exception);
  // P16 S37: ephemeris and attitude ranges that don't overlap are refused
  // when the orbit is made (every orbit_data raised later)
  Array<double, 1> late_att(att_time.copy());
  late_att += 1e6;
  try {
    OrbitArray_Eci_TimePgs o(eph_time, eph_pos, eph_vel, late_att, att_quat);
    BOOST_ERROR("Should have thrown");
  } catch(const Exception& e) {
    BOOST_CHECK(std::string(e.what()).contains("don't overlap"));
  }
}

BOOST_AUTO_TEST_CASE(serialization)
{
  if(!have_serialize_supported())
    return;
  std::shared_ptr<OrbitArray_Eci_TimePgs> orb =
      std::make_shared<OrbitArray_Eci_TimePgs>(eph_time, eph_pos, eph_vel,
                                               att_time, att_quat);
  std::string d = serialize_write_string(orb);
  std::shared_ptr<OrbitArray_Eci_TimePgs> orbr =
      serialize_read_string<OrbitArray_Eci_TimePgs>(d);
  BOOST_CHECK_SMALL(orbr->min_time() - orb->min_time(), 1e-6);
  BOOST_CHECK_SMALL(orbr->max_time() - orb->max_time(), 1e-6);
  for(double dt : {0.0, 13.7, 99.9}) {
    std::shared_ptr<QuaternionOrbitData> o1 =
        std::dynamic_pointer_cast<QuaternionOrbitData>(
            orb->orbit_data(t0 + dt));
    std::shared_ptr<QuaternionOrbitData> o2 =
        std::dynamic_pointer_cast<QuaternionOrbitData>(
            orbr->orbit_data(t0 + dt));
    for(std::size_t j = 0; j < 3; ++j)
      BOOST_CHECK_SMALL(o1->position_ci()->position[j] -
                            o2->position_ci()->position[j],
                        1e-6);
    BOOST_CHECK_SMALL(quaternion_delta_angle(o1->sc_to_ci(), o2->sc_to_ci()),
                      1e-6);
  }
}

BOOST_AUTO_TEST_CASE(no_points)
{
  // Bug hunt finding 56: no points was a segmentation fault (begin() of
  // an empty map).
  Array<double, 1> t_empty(0);
  Array<double, 2> p0(0, 3), q0(0, 4);
  BOOST_CHECK_THROW(OrbitArray_Eci_TimePgs(t_empty, p0, p0, att_time, att_quat),
                    Exception);
  BOOST_CHECK_THROW(
      OrbitArray_Eci_TimePgs(eph_time, eph_pos, eph_vel, t_empty, q0),
      Exception);
}

BOOST_AUTO_TEST_SUITE_END()
