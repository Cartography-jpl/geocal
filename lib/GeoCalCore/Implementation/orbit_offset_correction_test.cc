#include <memory>
#include "unit_test_support.h"
#include "geocal_build_config.h"
#ifdef HAVE_HDF5
#include "hdf_orbit.h"
#endif
#include "eci_tod.h"
#include "orbit_offset_correction.h"
#include "geocal_quaternion.h"
#include "aircraft_orbit_data.h"
#include "orbit_quaternion_list.h"
#include "orbit_quaternion_list_offset.h"
#include "orbit_time_shift.h"
#include "orbit_piecewise_correction.h"
#include "combine_orbit.h"
#include "time_table.h"
#include "geodetic.h"
#include "constant.h"
#include "wgs84_constant.h"
#include <array>
#include <atomic>
#include <thread>
#include <vector>
using namespace GeoCal;
using namespace blitz;

class OrbitOffsetCorrectionFixture : public GlobalFixture {
public:
  OrbitOffsetCorrectionFixture()
  {
    std::string fname = test_data_dir() + "sample_orbit.h5";
#ifdef HAVE_HDF5
    orb_uncorr = std::make_shared<HdfOrbit<EciTod, TimeAcsCreator>>(fname);
#endif
    t = Time::time_acs(215077459.472);
    if(orb_uncorr) {
      orb = std::make_shared<OrbitOffsetCorrection>(orb_uncorr);
    }
  }
  boost::math::quaternion<double> sc_to_sc_corr(const Time& T) const
  {
    std::shared_ptr<QuaternionOrbitData> od =
        std::dynamic_pointer_cast<QuaternionOrbitData>(orb->orbit_data(T));
    std::shared_ptr<QuaternionOrbitData> od_uncorr =
        std::dynamic_pointer_cast<QuaternionOrbitData>(
            orb_uncorr->orbit_data(T));
    // Od has sc in corrected frame, so if you work it this expression
    // below is sc_to_sc_corr.
    return conj(conj(od_uncorr->sc_to_cf()) * od->sc_to_cf());
  }
  boost::math::quaternion<AutoDerivative<double>>
  sc_to_sc_corr_with_derivative(const TimeWithDerivative& T) const
  {
    std::shared_ptr<QuaternionOrbitData> od =
        std::dynamic_pointer_cast<QuaternionOrbitData>(orb->orbit_data(T));
    std::shared_ptr<QuaternionOrbitData> od_uncorr =
        std::dynamic_pointer_cast<QuaternionOrbitData>(
            orb_uncorr->orbit_data(T));
    // Od has sc in corrected frame, so if you work it this expression
    // below is sc_to_sc_corr.
    return conj(conj(od_uncorr->sc_to_cf_with_derivative()) *
                od->sc_to_cf_with_derivative());
  }
  std::shared_ptr<Orbit> orb_uncorr;
  std::shared_ptr<OrbitOffsetCorrection> orb;
  Time t;
};

BOOST_FIXTURE_TEST_SUITE(orbit_offset_correction, OrbitOffsetCorrectionFixture)

BOOST_AUTO_TEST_CASE(basic)
{
  // Skip test if we don't have HDF5 support
  if(!orb_uncorr)
    return;
  orb->insert_position_time_point(t);
  orb->insert_attitude_time_point(t);
  orb->insert_attitude_time_point(t + 10);
  blitz::Array<double, 1> parm(9);
  parm = 1, 2, 3, 4, 5, 6, 7, 8, 9;
  orb->parameter(parm);
  orb->add_identity_gradient();
  BOOST_CHECK_MATRIX_CLOSE_TOL(orb->parameter(), parm, 1e-4);
  std::vector<Time> tp = orb->attitude_time_point();
  BOOST_CHECK(fabs(t - tp[0]) < 1e-4);
  BOOST_CHECK((t + 10 - tp[1]) < 1e-4);
  blitz::Array<bool, 1> pm(9);
  pm = true, true, true, true, true, true, true, true, true;
  BOOST_CHECK(blitz::all(orb->parameter_mask() == pm));
  orb->fit_position_x(false);
  orb->fit_position_y(false);
  orb->fit_position_z(false);
  pm = false, false, false, true, true, true, true, true, true;
  BOOST_CHECK(blitz::all(orb->parameter_mask() == pm));
  orb->fit_position_x(true);
  orb->fit_position_y(true);
  orb->fit_position_z(true);
  orb->fit_yaw(false);
  pm = true, true, true, false, true, true, false, true, true;
  BOOST_CHECK(blitz::all(orb->parameter_mask() == pm));
  orb->fit_yaw(true);
  orb->fit_pitch(false);
  pm = true, true, true, true, false, true, true, false, true;
  BOOST_CHECK(blitz::all(orb->parameter_mask() == pm));
  orb->fit_pitch(true);
  orb->fit_roll(false);
  pm = true, true, true, true, true, false, true, true, false;
  BOOST_CHECK(blitz::all(orb->parameter_mask() == pm));
  orb->fit_roll(true);
  for(int i = 0; i < 3; ++i)
    BOOST_CHECK_CLOSE(
        orb->position_ci(t + 5)->position[static_cast<std::size_t>(i)] -
            orb_uncorr->position_ci(t + 5)
                ->position[static_cast<std::size_t>(i)],
        parm(i), 1e-4);
  TimeWithDerivative td(t + 5);
  for(int i = 0; i < 3; ++i) {
    BOOST_CHECK_CLOSE(
        orb->position_ci_with_derivative(td)[static_cast<std::size_t>(i)]
                .value() -
            orb_uncorr
                ->position_ci_with_derivative(td)[static_cast<std::size_t>(i)]
                .value(),
        parm(i), 1e-4);
    blitz::Array<double, 1> gexp(9);
    gexp = 0;
    gexp(i) = 1;
    BOOST_CHECK_MATRIX_CLOSE_TOL(
        orb->position_ci_with_derivative(td)[static_cast<std::size_t>(i)]
            .gradient(),
        gexp, 1e-4);
  }
}

BOOST_AUTO_TEST_CASE(check_attitude)
{
  // Skip test if we don't have HDF5 support
  if(!orb_uncorr)
    return;
  // We have a separate test for the attitude, just because it is so long
  orb->insert_position_time_point(t);
  orb->insert_attitude_time_point(t);
  orb->insert_attitude_time_point(t + 10);
  blitz::Array<double, 1> parm(9);
  parm = 1, 2, 3, 4, 5, 6, 7, 8, 9;
  orb->parameter(parm);
  orb->add_identity_gradient();
  double yaw, pitch, roll;
  // Check past edge cases
  quat_to_ypr(sc_to_sc_corr(t - 5), yaw, pitch, roll);
  yaw /= Constant::arcsecond_to_rad;
  pitch /= Constant::arcsecond_to_rad;
  roll /= Constant::arcsecond_to_rad;
  BOOST_CHECK_CLOSE(yaw, parm(3 + 0), 1e-4);
  BOOST_CHECK_CLOSE(pitch, parm(3 + 1), 1e-4);
  BOOST_CHECK_CLOSE(roll, parm(3 + 2), 1e-4);
  quat_to_ypr(sc_to_sc_corr(t + 15), yaw, pitch, roll);
  yaw /= Constant::arcsecond_to_rad;
  pitch /= Constant::arcsecond_to_rad;
  roll /= Constant::arcsecond_to_rad;
  BOOST_CHECK_CLOSE(yaw, parm(6 + 0), 1e-4);
  BOOST_CHECK_CLOSE(pitch, parm(6 + 1), 1e-4);
  BOOST_CHECK_CLOSE(roll, parm(6 + 2), 1e-4);
  // Check in between time points case.
  boost::math::quaternion<AutoDerivative<double>> qexpect =
      interpolate_quaternion_rotation(sc_to_sc_corr_with_derivative(t - 5),
                                      sc_to_sc_corr_with_derivative(t + 15),
                                      AutoDerivative<double>(3.0), 10.0);
  AutoDerivative<double> yaw_expect, pitch_expect, roll_expect;
  quat_to_ypr(qexpect, yaw_expect, pitch_expect, roll_expect);
  yaw_expect /= Constant::arcsecond_to_rad;
  pitch_expect /= Constant::arcsecond_to_rad;
  roll_expect /= Constant::arcsecond_to_rad;
  quat_to_ypr(sc_to_sc_corr(t + 3), yaw, pitch, roll);
  yaw /= Constant::arcsecond_to_rad;
  pitch /= Constant::arcsecond_to_rad;
  roll /= Constant::arcsecond_to_rad;
  BOOST_CHECK_CLOSE(yaw, yaw_expect.value(), 1e-4);
  BOOST_CHECK_CLOSE(pitch, pitch_expect.value(), 1e-4);
  BOOST_CHECK_CLOSE(roll, roll_expect.value(), 1e-4);

  // Now check with gradients.
  AutoDerivative<double> yawd, pitchd, rolld;
  blitz::Array<double, 1> gexp(9);
  quat_to_ypr(sc_to_sc_corr_with_derivative(t - 5), yawd, pitchd, rolld);
  yawd /= Constant::arcsecond_to_rad;
  pitchd /= Constant::arcsecond_to_rad;
  rolld /= Constant::arcsecond_to_rad;
  BOOST_CHECK_CLOSE(yawd.value(), parm(3 + 0), 1e-4);
  BOOST_CHECK_CLOSE(pitchd.value(), parm(3 + 1), 1e-4);
  BOOST_CHECK_CLOSE(rolld.value(), parm(3 + 2), 1e-4);
  gexp = 0;
  gexp(3 + 0) = 1;
  BOOST_CHECK_MATRIX_CLOSE_TOL(yawd.gradient(), gexp, 1e-4);
  gexp = 0;
  gexp(3 + 1) = 1;
  BOOST_CHECK_MATRIX_CLOSE_TOL(pitchd.gradient(), gexp, 1e-4);
  gexp = 0;
  gexp(3 + 2) = 1;
  BOOST_CHECK_MATRIX_CLOSE_TOL(rolld.gradient(), gexp, 1e-4);

  quat_to_ypr(sc_to_sc_corr_with_derivative(t + 15), yawd, pitchd, rolld);
  yawd /= Constant::arcsecond_to_rad;
  pitchd /= Constant::arcsecond_to_rad;
  rolld /= Constant::arcsecond_to_rad;
  BOOST_CHECK_CLOSE(yawd.value(), parm(6 + 0), 1e-4);
  BOOST_CHECK_CLOSE(pitchd.value(), parm(6 + 1), 1e-4);
  BOOST_CHECK_CLOSE(rolld.value(), parm(6 + 2), 1e-4);
  gexp = 0;
  gexp(6 + 0) = 1;
  BOOST_CHECK_MATRIX_CLOSE_TOL(yawd.gradient(), gexp, 1e-4);
  gexp = 0;
  gexp(6 + 1) = 1;
  BOOST_CHECK_MATRIX_CLOSE_TOL(pitchd.gradient(), gexp, 1e-4);
  gexp = 0;
  gexp(6 + 2) = 1;
  BOOST_CHECK_MATRIX_CLOSE_TOL(rolld.gradient(), gexp, 1e-4);

  quat_to_ypr(sc_to_sc_corr_with_derivative(t + 3), yawd, pitchd, rolld);
  yawd /= Constant::arcsecond_to_rad;
  pitchd /= Constant::arcsecond_to_rad;
  rolld /= Constant::arcsecond_to_rad;
  BOOST_CHECK_CLOSE(yawd.value(), yaw_expect.value(), 1e-4);
  BOOST_CHECK_CLOSE(pitchd.value(), pitch_expect.value(), 1e-4);
  BOOST_CHECK_CLOSE(rolld.value(), roll_expect.value(), 1e-4);
  BOOST_CHECK_MATRIX_CLOSE_TOL(yawd.gradient(), yaw_expect.gradient(), 1e-4);
  BOOST_CHECK_MATRIX_CLOSE_TOL(pitchd.gradient(), pitch_expect.gradient(),
                               1e-4);
  BOOST_CHECK_MATRIX_CLOSE_TOL(rolld.gradient(), roll_expect.gradient(), 1e-4);
}

BOOST_AUTO_TEST_CASE(serialization)
{
  // Skip test if we don't have HDF5 or serialization support
  if(!orb_uncorr || !have_serialize_supported())
    return;
  orb->insert_position_time_point(t);
  orb->insert_attitude_time_point(t);
  orb->insert_attitude_time_point(t + 10);
  blitz::Array<double, 1> parm(9);
  parm = 1, 2, 3, 4, 5, 6, 7, 8, 9;
  orb->parameter(parm);
  std::string d = serialize_write_string(orb);
  if(false)
    std::cerr << d;
  std::shared_ptr<Orbit> orbr = serialize_read_string<OrbitOffsetCorrection>(d);
  BOOST_CHECK(fabs(orb->min_time() - orbr->min_time()) < 1e-3);
  BOOST_CHECK(fabs(orb->max_time() - orbr->max_time()) < 1e-3);
  BOOST_CHECK_MATRIX_CLOSE_TOL(orb->parameter(), orbr->parameter(), 1e-4);
}

BOOST_AUTO_TEST_CASE(parameter_wrong_size)
{
  if(!orb)
    return;
  orb->insert_position_time_point(t);
  orb->insert_attitude_time_point(t);
  orb->insert_attitude_time_point(t + 10);
  // Should have 9 parameters. Make sure we get an error rather than reading
  // past the end of the array.
  blitz::Array<double, 1> parm(6);
  parm = 1, 2, 3, 4, 5, 6;
  BOOST_CHECK_THROW(orb->parameter(parm), Exception);
  blitz::Array<double, 1> parm2(12);
  parm2 = 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12;
  BOOST_CHECK_THROW(orb->parameter(parm2), Exception);
  BOOST_CHECK_EQUAL(orb->parameter().rows(), 9);
}

// The tests below don't need HDF5. They use a KeplerOrbit (position
// correction in CartesianInertial) and a short orbit made of
// AircraftOrbitData (position correction in CartesianFixed).

namespace {
Time kepler_time()
{
  return Time::time_pgs(173357492.32 + 3600);
}
std::shared_ptr<Orbit> kepler_orbit()
{
  return std::make_shared<KeplerOrbit>(kepler_time() - 1000,
                                       kepler_time() + 1000);
}

std::shared_ptr<OrbitQuaternionList> aircraft_orbit()
{
  Time t1 = Time::time_pgs(100.0);
  Time t2 = Time::time_pgs(102.0);
  Geodetic p1(10, 20, 200);
  Geodetic p2(12, 22, 400);
  std::vector<std::shared_ptr<QuaternionOrbitData>> v;
  v.emplace_back(
      std::make_shared<AircraftOrbitData>(t1, p1, t2, p2, 10, 20, 30));
  v.emplace_back(
      std::make_shared<AircraftOrbitData>(t2, p2, t1, p1, 20, 30, 20));
  return std::make_shared<OrbitQuaternionList>(v);
}

double quat_diff(const boost::math::quaternion<double>& a,
                 const boost::math::quaternion<double>& b)
{
  return boost::math::abs(a - b);
}
}

BOOST_AUTO_TEST_CASE(zero_correction_equals_uncorrected)
{
  std::shared_ptr<Orbit> ok = kepler_orbit();
  Time tk = kepler_time();
  OrbitOffsetCorrection oc(ok);
  // No time points at all: no correction.
  BOOST_CHECK_EQUAL(oc.parameter().rows(), 0);
  for(std::size_t i = 0; i < 3; ++i)
    BOOST_CHECK_CLOSE(oc.position_ci(tk)->position[i],
                      ok->position_ci(tk)->position[i], 1e-10);
  // Time points all with zero correction.
  oc.insert_position_time_point(tk);
  oc.insert_position_time_point(tk + 20);
  oc.insert_attitude_time_point(tk);
  oc.insert_attitude_time_point(tk + 20);
  BOOST_CHECK_EQUAL(oc.parameter().rows(), 12);
  BOOST_CHECK(blitz::all(oc.parameter() == 0.0));
  for(double dt : {-5.0, 0.0, 7.3, 20.0, 30.0}) {
    std::shared_ptr<QuaternionOrbitData> o1 =
        std::dynamic_pointer_cast<QuaternionOrbitData>(oc.orbit_data(tk + dt));
    std::shared_ptr<QuaternionOrbitData> o2 =
        std::dynamic_pointer_cast<QuaternionOrbitData>(ok->orbit_data(tk + dt));
    BOOST_REQUIRE(o1 && o2);
    for(std::size_t i = 0; i < 3; ++i) {
      BOOST_CHECK_SMALL(o1->position_cf()->position[i] -
                            o2->position_cf()->position[i],
                        1e-6);
      BOOST_CHECK_SMALL(o1->position_ci()->position[i] -
                            o2->position_ci()->position[i],
                        1e-6);
    }
    BOOST_CHECK_SMALL(quat_diff(o1->sc_to_cf(), o2->sc_to_cf()), 1e-9);
  }
}

BOOST_AUTO_TEST_CASE(position_offset_eci)
{
  std::shared_ptr<Orbit> ok = kepler_orbit();
  Time tk = kepler_time();
  OrbitOffsetCorrection oc(ok);
  oc.insert_position_time_point(tk);
  oc.insert_position_time_point(tk + 20);
  blitz::Array<double, 1> parm(6);
  parm = 1, 2, 3, 5, -4, 9;
  oc.parameter(parm);
  oc.add_identity_gradient();
  // At the time points, exactly the offset. Between, linear interpolation.
  // Outside, the nearest value is held (outside_is_error is false).
  struct Case {
    double dt;
    std::array<double, 3> expect{};
  };
  auto cases = std::to_array<Case>({{.dt = -10, .expect = {1, 2, 3}},
                                    {.dt = 0, .expect = {1, 2, 3}},
                                    {.dt = 5, .expect = {2, 0.5, 4.5}},
                                    {.dt = 10, .expect = {3, -1, 6}},
                                    {.dt = 20, .expect = {5, -4, 9}},
                                    {.dt = 40, .expect = {5, -4, 9}}});
  for(const Case& c : cases) {
    std::shared_ptr<CartesianInertial> p0 = ok->position_ci(tk + c.dt);
    std::shared_ptr<CartesianInertial> p1 = oc.position_ci(tk + c.dt);
    for(std::size_t i = 0; i < 3; ++i)
      BOOST_CHECK_SMALL(p1->position[static_cast<std::size_t>(i)] -
                            p0->position[static_cast<std::size_t>(i)] -
                            c.expect[i],
                        1e-5);
    // With derivative version agrees.
    TimeWithDerivative td(tk + c.dt);
    std::array<AutoDerivative<double>, 3> pd =
        oc.position_ci_with_derivative(td);
    for(std::size_t i = 0; i < 3; ++i)
      BOOST_CHECK_SMALL(pd[i].value() - p1->position[i], 1e-5);
  }
  // Gradient at the midpoint: weights 0.5 on each time point
  TimeWithDerivative td(tk + 10);
  std::array<AutoDerivative<double>, 3> pd = oc.position_ci_with_derivative(td);
  for(int i = 0; i < 3; ++i) {
    blitz::Array<double, 1> gexp(6);
    gexp = 0;
    gexp(i) = 0.5;
    gexp(3 + i) = 0.5;
    BOOST_CHECK_MATRIX_CLOSE_TOL(pd[static_cast<std::size_t>(i)].gradient(),
                                 gexp, 1e-8);
  }
  // Position offsets don't change the attitude of the spacecraft in the
  // inertial frame
  std::shared_ptr<QuaternionOrbitData> o1 =
      std::dynamic_pointer_cast<QuaternionOrbitData>(oc.orbit_data(tk + 5));
  std::shared_ptr<QuaternionOrbitData> o2 =
      std::dynamic_pointer_cast<QuaternionOrbitData>(ok->orbit_data(tk + 5));
  BOOST_CHECK_SMALL(quat_diff(o1->sc_to_ci(), o2->sc_to_ci()), 1e-12);
}

BOOST_AUTO_TEST_CASE(outside_is_error)
{
  std::shared_ptr<Orbit> ok = kepler_orbit();
  Time tk = kepler_time();
  // No time points and outside_is_error
  OrbitOffsetCorrection oc0(ok, true);
  BOOST_CHECK(oc0.outside_is_error());
  BOOST_CHECK_THROW(oc0.orbit_data(tk), Exception);
  BOOST_CHECK_THROW(oc0.orbit_data(TimeWithDerivative(tk)), Exception);

  OrbitOffsetCorrection oc(ok, true);
  oc.insert_position_time_point(tk);
  oc.insert_position_time_point(tk + 20);
  oc.insert_attitude_time_point(tk);
  oc.insert_attitude_time_point(tk + 20);
  // Inside range is fine, and so are the endpoints
  BOOST_CHECK_NO_THROW(oc.orbit_data(tk + 10));
  BOOST_CHECK_NO_THROW(oc.orbit_data(TimeWithDerivative(tk + 10)));
  // Outside range, either side, is an error. Both the value and
  // derivative versions.
  BOOST_CHECK_THROW(oc.orbit_data(tk - 1), Exception);
  BOOST_CHECK_THROW(oc.orbit_data(tk + 21), Exception);
  BOOST_CHECK_THROW(oc.orbit_data(TimeWithDerivative(tk - 1)), Exception);
  BOOST_CHECK_THROW(oc.orbit_data(TimeWithDerivative(tk + 21)), Exception);
  BOOST_CHECK_THROW(oc.position_ci(tk + 21), Exception);
  BOOST_CHECK_THROW(oc.acorr(tk - 1), Exception);
  BOOST_CHECK_THROW(oc.acorr(tk + 21), Exception);
  // Switching the flag off allows it again, and notifies (finding 65),
  // as use_local_north_coordinate does
  CountObserver<Orbit> obs;
  oc.add_observer(obs);
  oc.outside_is_error(false);
  BOOST_CHECK_EQUAL(obs.count, 1);
  oc.use_local_north_coordinate(true);
  BOOST_CHECK_EQUAL(obs.count, 2);
  oc.use_local_north_coordinate(false);
  BOOST_CHECK_NO_THROW(oc.orbit_data(tk - 1));
  BOOST_CHECK_NO_THROW(oc.orbit_data(tk + 21));
}

BOOST_AUTO_TEST_CASE(local_north_coordinate)
{
  std::shared_ptr<OrbitQuaternionList> oa = aircraft_orbit();
  Time t0 = Time::time_pgs(100.5);
  Time t1 = Time::time_pgs(101.5);
  Time tm = Time::time_pgs(101.0);
  OrbitOffsetCorrection oc(oa, false, true);
  BOOST_CHECK(oc.use_local_north_coordinate());
  oc.insert_position_time_point(t0);
  oc.insert_position_time_point(t1);
  blitz::Array<double, 1> parm(6);
  // Offsets are east, north, up (meters)
  parm = 0, 0, 50, 0, 0, 50;
  oc.parameter(parm);
  Geodetic g0(*oa->position_cf(tm));
  Geodetic g1(*oc.position_cf(tm));
  // 50 m up: height changes by 50 m, latitude and longitude don't
  // (to within the curvature over 50 m, millimeters).
  BOOST_CHECK_SMALL(
      g1.height_reference_surface() - g0.height_reference_surface() - 50, 1e-2);
  BOOST_CHECK_SMALL(
      (g1.latitude() - g0.latitude()) * Constant::deg_to_rad * 6.4e6, 1e-2);
  BOOST_CHECK_SMALL(
      (g1.longitude() - g0.longitude()) * Constant::deg_to_rad * 6.4e6, 1e-2);
  // 100 m east: longitude changes by 100 / (N cos(lat)), where N is the
  // prime vertical radius of curvature. Latitude and height don't change.
  parm = 100, 0, 0, 100, 0, 0;
  oc.parameter(parm);
  g1 = Geodetic(*oc.position_cf(tm));
  double a = Constant::wgs84_a, e2 = Constant::wgs84_esq;
  double slat = sin(g0.latitude() * Constant::deg_to_rad);
  double nrad = a / sqrt(1 - e2 * slat * slat);
  double dlon_expect = 100 /
                       (nrad * cos(g0.latitude() * Constant::deg_to_rad)) *
                       Constant::rad_to_deg;
  BOOST_CHECK_CLOSE(g1.longitude() - g0.longitude(), dlon_expect, 0.5);
  BOOST_CHECK_SMALL(
      (g1.latitude() - g0.latitude()) * Constant::deg_to_rad * 6.4e6, 0.5);
  // 100 m north.
  parm = 0, 100, 0, 0, 100, 0;
  oc.parameter(parm);
  g1 = Geodetic(*oc.position_cf(tm));
  BOOST_CHECK_SMALL(
      (g1.longitude() - g0.longitude()) * Constant::deg_to_rad * 6.4e6, 0.5);
  BOOST_CHECK(g1.latitude() > g0.latitude());
  // Total displacement is the size of the offset in all cases
  BOOST_CHECK_CLOSE(distance(*oc.position_cf(tm), *oa->position_cf(tm)), 100.0,
                    1e-3);
  // Derivative version agrees with value version
  oc.add_identity_gradient();
  std::array<AutoDerivative<double>, 3> pd =
      oc.position_cf_with_derivative(TimeWithDerivative(tm));
  std::shared_ptr<CartesianFixed> pv = oc.position_cf(tm);
  for(std::size_t i = 0; i < 3; ++i)
    BOOST_CHECK_SMALL(pd[i].value() - pv->position[i], 1e-4);

  // Local north coordinates make no sense if the offset is applied in
  // an inertial frame
  OrbitOffsetCorrection oce(kepler_orbit(), false, true);
  oce.insert_position_time_point(kepler_time());
  BOOST_CHECK_THROW(oce.orbit_data(kepler_time()), Exception);
  BOOST_CHECK_THROW(oce.orbit_data(TimeWithDerivative(kepler_time())),
                    Exception);
}

BOOST_AUTO_TEST_CASE(position_offset_cf)
{
  // Same as position_offset_eci, but for orbit with position in CartesianFixed
  std::shared_ptr<OrbitQuaternionList> oa = aircraft_orbit();
  Time t0 = Time::time_pgs(100.5);
  Time t1 = Time::time_pgs(101.5);
  OrbitOffsetCorrection oc(oa);
  oc.insert_position_time_point(t0);
  oc.insert_position_time_point(t1);
  blitz::Array<double, 1> parm(6);
  parm = 10, 20, 30, 20, 40, 60;
  oc.parameter(parm);
  Time tm = Time::time_pgs(101.0);
  for(int i = 0; i < 3; ++i) {
    BOOST_CHECK_SMALL(
        oc.position_cf(tm)->position[static_cast<std::size_t>(i)] -
            oa->position_cf(tm)->position[static_cast<std::size_t>(i)] -
            15 * (i + 1),
        1e-5);
    BOOST_CHECK_SMALL(
        oc.position_cf(t0 - 0.2)->position[static_cast<std::size_t>(i)] -
            oa->position_cf(t0 - 0.2)->position[static_cast<std::size_t>(i)] -
            10 * (i + 1),
        1e-5);
    // Position in inertial should also move (by about the same offset)
  }
  {
    std::shared_ptr<CartesianInertial> c1 = oc.position_ci(tm);
    std::shared_ptr<CartesianInertial> c2 = oa->position_ci(tm);
    double d2 = 0;
    for(std::size_t i = 0; i < 3; ++i)
      d2 += (c1->position[i] - c2->position[i]) *
            (c1->position[i] - c2->position[i]);
    BOOST_CHECK_CLOSE(sqrt(d2), sqrt(15.0 * 15 + 30 * 30 + 45 * 45), 1e-4);
  }
}

BOOST_AUTO_TEST_CASE(attitude_offset)
{
  std::shared_ptr<Orbit> ok = kepler_orbit();
  Time tk = kepler_time();
  OrbitOffsetCorrection oc(ok);
  oc.insert_attitude_time_point(tk);
  oc.insert_attitude_time_point(tk + 20);
  blitz::Array<double, 1> parm(6);
  // Yaw, pitch, roll in arcseconds
  parm = 10, 20, 30, 10, 20, 30;
  oc.parameter(parm);
  // A constant attitude offset rotates the spacecraft by an angle
  // sqrt(y^2 + p^2 + r^2) (small angles), regardless of frame.
  double ang_expect = sqrt(10.0 * 10 + 20 * 20 + 30 * 30);
  for(double dt : {-5.0, 0.0, 12.0, 25.0}) {
    std::shared_ptr<QuaternionOrbitData> o1 =
        std::dynamic_pointer_cast<QuaternionOrbitData>(oc.orbit_data(tk + dt));
    std::shared_ptr<QuaternionOrbitData> o2 =
        std::dynamic_pointer_cast<QuaternionOrbitData>(ok->orbit_data(tk + dt));
    BOOST_CHECK_CLOSE(quaternion_delta_angle(o1->sc_to_cf(), o2->sc_to_cf()) *
                          Constant::rad_to_arcsecond,
                      ang_expect, 1e-2);
    // Position unchanged
    for(std::size_t i = 0; i < 3; ++i)
      BOOST_CHECK_SMALL(o1->position_cf()->position[i] -
                            o2->position_cf()->position[i],
                        1e-6);
  }
  // Rows from orbit_correction_parameter
  std::vector<std::shared_ptr<Time>> atp, ptp;
  blitz::Array<double, 2> acorr, pcorr;
  oc.orbit_correction_parameter(atp, acorr, ptp, pcorr);
  BOOST_CHECK_EQUAL(static_cast<int>(atp.size()), 2);
  BOOST_CHECK_EQUAL(static_cast<int>(ptp.size()), 0);
  BOOST_CHECK_EQUAL(acorr.rows(), 2);
  BOOST_CHECK_EQUAL(acorr.cols(), 3);
  BOOST_CHECK_EQUAL(pcorr.rows(), 0);
  BOOST_CHECK(fabs(*atp[1] - (tk + 20)) < 1e-6);
  for(int i = 0; i < 2; ++i)
    for(int j = 0; j < 3; ++j)
      BOOST_CHECK_CLOSE(acorr(i, j), parm(3 * i + j), 1e-6);
  // Rows from orbit_correction_yprt: total angle in last column
  std::vector<std::shared_ptr<Time>> atp2;
  blitz::Array<double, 2> yprt;
  oc.orbit_correction_yprt(atp2, yprt);
  BOOST_CHECK_EQUAL(yprt.rows(), 2);
  BOOST_CHECK_EQUAL(yprt.cols(), 4);
  for(int i = 0; i < 2; ++i)
    BOOST_CHECK_CLOSE(yprt(i, 3), ang_expect, 1e-2);
  // att_parm_to_match at a time point reproduces the parameters there
  blitz::Array<double, 1> am = oc.att_parm_to_match(tk);
  BOOST_CHECK_CLOSE(am(0), 10.0, 1e-4);
  BOOST_CHECK_CLOSE(am(1), 20.0, 1e-4);
  BOOST_CHECK_CLOSE(am(2), 30.0, 1e-4);
  // update_quaterion replaces the correction for a time point
  boost::math::quaternion<double> q =
      quat_rot("xyz", 5 * Constant::arcsecond_to_rad,
               6 * Constant::arcsecond_to_rad, 7 * Constant::arcsecond_to_rad);
  oc.update_quaterion(1, q);
  BOOST_CHECK_SMALL(quat_diff(oc.acorr(tk + 20), q), 1e-12);
  BOOST_CHECK_THROW(oc.update_quaterion(2, q), Exception);
  BOOST_CHECK_THROW(oc.update_quaterion(-1, q), Exception);
}

BOOST_AUTO_TEST_CASE(attitude_derivative_finite_difference)
{
  std::shared_ptr<Orbit> ok = kepler_orbit();
  Time tk = kepler_time();
  OrbitOffsetCorrection oc(ok);
  oc.insert_position_time_point(tk);
  oc.insert_attitude_time_point(tk);
  oc.insert_attitude_time_point(tk + 20);
  blitz::Array<double, 1> parm(9);
  parm = 1, 2, 3, 10, 20, 30, -15, 25, 5;
  oc.parameter(parm);
  oc.add_identity_gradient();
  Time local_t = tk + 8;
  std::shared_ptr<QuaternionOrbitData> od =
      std::dynamic_pointer_cast<QuaternionOrbitData>(
          oc.orbit_data(TimeWithDerivative(local_t)));
  boost::math::quaternion<AutoDerivative<double>> q =
      od->sc_to_cf_with_derivative();
  std::array<AutoDerivative<double>, 4> qc = {
      q.R_component_1(), q.R_component_2(), q.R_component_3(),
      q.R_component_4()};
  double h = 0.5; // arcsecond
  for(int j = 3; j < 9; ++j) {
    blitz::Array<double, 1> pp(parm.copy()), pm(parm.copy());
    pp(j) += h;
    pm(j) -= h;
    oc.parameter(pp);
    boost::math::quaternion<double> qp =
        std::dynamic_pointer_cast<QuaternionOrbitData>(oc.orbit_data(local_t))
            ->sc_to_cf();
    oc.parameter(pm);
    boost::math::quaternion<double> qm =
        std::dynamic_pointer_cast<QuaternionOrbitData>(oc.orbit_data(local_t))
            ->sc_to_cf();
    std::array<double, 4> fd = {
        (qp.R_component_1() - qm.R_component_1()) / (2 * h),
        (qp.R_component_2() - qm.R_component_2()) / (2 * h),
        (qp.R_component_3() - qm.R_component_3()) / (2 * h),
        (qp.R_component_4() - qm.R_component_4()) / (2 * h)};
    for(std::size_t k = 0; k < 4; ++k)
      BOOST_CHECK_SMALL(qc[k].gradient()(j) - fd[k], 1e-10);
  }
}

BOOST_AUTO_TEST_CASE(names_and_print)
{
  std::shared_ptr<Orbit> ok = kepler_orbit();
  Time tk = kepler_time();
  OrbitOffsetCorrection oc(ok, false, false, true, false, true, false, true,
                           false);
  BOOST_CHECK(oc.fit_position_x());
  BOOST_CHECK(!oc.fit_position_y());
  BOOST_CHECK(oc.fit_position_z());
  BOOST_CHECK(!oc.fit_yaw());
  BOOST_CHECK(oc.fit_pitch());
  BOOST_CHECK(!oc.fit_roll());
  // The e, n, u names are aliases for x, y, z
  BOOST_CHECK(oc.fit_position_e());
  BOOST_CHECK(!oc.fit_position_n());
  BOOST_CHECK(oc.fit_position_u());
  oc.fit_position_n(true);
  BOOST_CHECK(oc.fit_position_y());
  oc.insert_position_time_point(tk);
  oc.insert_attitude_time_point(tk);
  oc.insert_attitude_time_point(tk + 10);
  BOOST_CHECK_EQUAL(static_cast<int>(oc.position_time_point().size()), 1);
  BOOST_CHECK_EQUAL(static_cast<int>(oc.attitude_time_point().size()), 2);
  std::vector<std::string> nm = oc.parameter_name();
  BOOST_REQUIRE_EQUAL(static_cast<int>(nm.size()), 9);
  BOOST_CHECK(nm[0].contains("Position X"));
  BOOST_CHECK(nm[1].contains("Position Y"));
  BOOST_CHECK(nm[2].contains("Position Z"));
  BOOST_CHECK(nm[3].contains("Yaw"));
  BOOST_CHECK(nm[4].contains("Pitch"));
  BOOST_CHECK(nm[8].contains("Roll"));
  std::ostringstream os;
  os << oc;
  BOOST_CHECK(os.str().contains("OrbitOffsetCorrection"));
  BOOST_CHECK(os.str().contains("Fit pitch:      True"));
  BOOST_CHECK(os.str().contains("Fit roll:       False"));
}

BOOST_AUTO_TEST_CASE(serialization_settings)
{
  if(!have_serialize_supported())
    return;
  std::shared_ptr<Orbit> oa = aircraft_orbit();
  Time t0 = Time::time_pgs(100.5);
  Time t1 = Time::time_pgs(101.5);
  auto oc = std::make_shared<OrbitOffsetCorrection>(oa, true, true, true, false,
                                                    true, false, true, false);
  oc->insert_position_time_point(t0);
  oc->insert_position_time_point(t1);
  oc->insert_attitude_time_point(t0);
  oc->insert_attitude_time_point(t1);
  blitz::Array<double, 1> parm(12);
  parm = 10, 20, 30, 20, 40, 60, 5, 6, 7, 8, 9, 10;
  oc->parameter(parm);
  std::string d = serialize_write_string(oc);
  std::shared_ptr<OrbitOffsetCorrection> ocr =
      serialize_read_string<OrbitOffsetCorrection>(d);
  BOOST_CHECK(ocr->outside_is_error());
  BOOST_CHECK(ocr->use_local_north_coordinate());
  BOOST_CHECK(ocr->fit_position_x());
  BOOST_CHECK(!ocr->fit_position_y());
  BOOST_CHECK(ocr->fit_position_z());
  BOOST_CHECK(!ocr->fit_yaw());
  BOOST_CHECK(ocr->fit_pitch());
  BOOST_CHECK(!ocr->fit_roll());
  BOOST_CHECK_MATRIX_CLOSE_TOL(ocr->parameter(), parm, 1e-8);
  Time tm = Time::time_pgs(101.0);
  BOOST_CHECK_SMALL(distance(*ocr->position_cf(tm), *oc->position_cf(tm)),
                    1e-6);
  BOOST_CHECK_SMALL(
      quat_diff(
          std::dynamic_pointer_cast<QuaternionOrbitData>(ocr->orbit_data(tm))
              ->sc_to_cf(),
          std::dynamic_pointer_cast<QuaternionOrbitData>(oc->orbit_data(tm))
              ->sc_to_cf()),
      1e-10);
  // outside_is_error survived
  BOOST_CHECK_THROW(ocr->orbit_data(Time::time_pgs(100.0)), Exception);
}

BOOST_AUTO_TEST_CASE(threads)
{
  // Several threads sharing one OrbitOffsetCorrection, before anything
  // has found whether the uncorrected orbit uses CartesianFixed. The
  // threads count what is wrong and we check here (Boost.Test isn't
  // thread safe).
  std::shared_ptr<Orbit> ok = kepler_orbit();
  Time tk = kepler_time();
  auto make = [&] {
    auto oc = std::make_shared<OrbitOffsetCorrection>(ok);
    oc->insert_position_time_point(tk);
    oc->insert_position_time_point(tk + 20);
    oc->insert_attitude_time_point(tk);
    oc->insert_attitude_time_point(tk + 20);
    blitz::Array<double, 1> parm(12);
    parm = 1, 2, 3, 5, -4, 9, 10, 20, 30, -10, 5, 15;
    oc->parameter(parm);
    return oc;
  };
  // The expected values, from another object.
  std::shared_ptr<OrbitOffsetCorrection> oc_expect = make();
  const std::vector<double> dtlist = {-5, 0, 7.3, 20, 30};
  std::vector<std::array<double, 3>> expect;
  expect.reserve(dtlist.size());
  for(double dt : dtlist)
    expect.push_back(oc_expect->position_cf(tk + dt)->position);
  std::shared_ptr<OrbitOffsetCorrection> oc = make();
  const std::size_t nthread = 4;
  std::atomic<int> nbad{0};
  ThreadErrors errs;
  std::vector<std::thread> workers;
  workers.reserve(nthread);
  for(std::size_t th = 0; th < nthread; ++th)
    workers.emplace_back(errs.wrap([&, th] {
      for(int rep = 0; rep < 20; ++rep)
        for(std::size_t i = 0; i < dtlist.size(); ++i) {
          std::size_t j = (i + th) % dtlist.size();
          std::array<double, 3> p = oc->position_cf(tk + dtlist[j])->position;
          for(std::size_t k = 0; k < 3; ++k)
            if(std::abs(p[k] - expect[j][k]) > 1e-6)
              ++nbad;
        }
    }));
  for(auto& w : workers)
    w.join();
  errs.rethrow();
  BOOST_CHECK_EQUAL(nbad.load(), 0);
}

// The orbits that wrap another observe it, and pass its changes on: a
// change of the inner orbit reaches their observers and their results,
// also after a serialization round trip (findings 64 and 66)
BOOST_AUTO_TEST_CASE(wrappers_follow_inner_orbit)
{
  Time tk = kepler_time();
  auto make_inner = [&]() {
    auto inner = std::make_shared<OrbitOffsetCorrection>(kepler_orbit());
    inner->insert_position_time_point(tk - 100);
    inner->insert_position_time_point(tk + 100);
    return inner;
  };
  blitz::Array<double, 1> off(3);
  off = 0, 0, 0;
  // Each wrapper, with the inner orbit it wraps
  std::vector<std::pair<std::shared_ptr<Orbit>, std::shared_ptr<Orbit>>> w;
  auto add = [&](const std::shared_ptr<Orbit>& Wrapper,
                 const std::shared_ptr<Orbit>& Inner) {
    w.emplace_back(Wrapper, Inner);
    if(!have_serialize_supported())
      return;
    // The same from an archive: the inner orbit is the loaded one
    auto r = serialize_read_string<Orbit>(serialize_write_string(Wrapper));
    std::shared_ptr<Orbit> ri;
    if(auto o1 = std::dynamic_pointer_cast<OrbitOffsetCorrection>(r))
      ri = o1->orbit_uncorrected();
    else if(auto o2 = std::dynamic_pointer_cast<OrbitTimeShift>(r))
      ri = o2->orbit_original();
    else if(auto o3 = std::dynamic_pointer_cast<OrbitScCoorOffset>(r))
      ri = o3->orbit_underlying();
    else if(auto o4 = std::dynamic_pointer_cast<CombineOrbit>(r))
      ri = o4->orbit_list()[0];
    else if(auto o5 = std::dynamic_pointer_cast<OrbitListCache>(r))
      ri = o5->orbit_underlying();
    BOOST_REQUIRE(ri);
    w.emplace_back(r, ri);
  };
  auto i1 = make_inner();
  add(std::make_shared<OrbitOffsetCorrection>(i1), i1);
  auto i2 = make_inner();
  add(std::make_shared<OrbitTimeShift>(i2, 0.0), i2);
  auto i3 = make_inner();
  add(std::make_shared<OrbitScCoorOffset>(i3, off), i3);
  auto i4 = make_inner();
  auto co = std::make_shared<CombineOrbit>();
  co->add_orbit(i4);
  add(co, i4);
  auto i5 = make_inner();
  add(std::make_shared<OrbitListCache>(
          i5,
          std::make_shared<ConstantSpacingTimeTable>(tk - 10, tk + 10, 1.0)),
      i5);
  for(std::size_t i = 0; i < w.size(); ++i) {
    const std::shared_ptr<Orbit>& wrapper = w[i].first;
    const std::shared_ptr<Orbit>& inner = w[i].second;
    CountObserver<Orbit> obs;
    wrapper->add_observer(obs);
    std::array<double, 3> before = wrapper->position_cf(tk + 2.5)->position;
    // The same offset at both time points
    blitz::Array<double, 1> p = inner->parameter();
    p = 1000, 2000, 3000, 1000, 2000, 3000;
    inner->parameter(p);
    BOOST_CHECK_MESSAGE(obs.count == 1, "wrapper " << i << " notified "
                                                   << obs.count << " times");
    std::array<double, 3> a = wrapper->position_cf(tk + 2.5)->position;
    std::array<double, 3> e = inner->position_cf(tk + 2.5)->position;
    double d = 0, moved = 0;
    for(std::size_t j = 0; j < 3; ++j) {
      d += (a[j] - e[j]) * (a[j] - e[j]);
      moved += (a[j] - before[j]) * (a[j] - before[j]);
    }
    // These wrappers don't move the position (an offset of 0, a shift of
    // 0, a cache interpolating), so each follows the inner orbit's move
    // of about 3742 m
    BOOST_CHECK_MESSAGE(std::sqrt(d) < 1.0, "wrapper " << i);
    BOOST_CHECK_MESSAGE(std::sqrt(moved) > 3000.0, "wrapper " << i);
  }
}

BOOST_AUTO_TEST_CASE(first_and_last_time_point)
{
  // Bug hunt finding 146: with outside_is_error, [first, last] is
  // inclusive at both ends (a time exactly at the first point raised).
  Time t0 = Time::parse_time("2015-02-03T10:00:00Z");
  auto k = std::make_shared<KeplerOrbit>(t0 - 100, t0 + 100);
  OrbitOffsetCorrection oc(k, true);
  oc.insert_position_time_point(t0);
  oc.insert_position_time_point(t0 + 10);
  oc.insert_attitude_time_point(t0);
  oc.insert_attitude_time_point(t0 + 10);
  for(double dt : {0.0, 1e-6, 5.0, 10.0}) {
    BOOST_CHECK_NO_THROW(oc.orbit_data(t0 + dt));
    BOOST_CHECK_NO_THROW(oc.orbit_data(TimeWithDerivative(t0 + dt)));
  }
  // With no correction set, the corrected orbit is the uncorrected one
  BOOST_CHECK(GeoCal::distance(*oc.position_cf(t0), *k->position_cf(t0)) <
              1e-6);
  BOOST_CHECK_THROW(oc.orbit_data(t0 - 1e-3), Exception);
  BOOST_CHECK_THROW(oc.orbit_data(t0 + 10 + 1e-3), Exception);
  BOOST_CHECK_THROW(oc.orbit_data(TimeWithDerivative(t0 - 1e-3)), Exception);
  // A single time point is inside at its own time
  OrbitOffsetCorrection oc1(k, true);
  oc1.insert_position_time_point(t0);
  oc1.insert_attitude_time_point(t0);
  BOOST_CHECK_NO_THROW(oc1.orbit_data(t0));
  BOOST_CHECK_THROW(oc1.orbit_data(t0 + 1e-3), Exception);
}

BOOST_AUTO_TEST_SUITE_END()
