#include "unit_test_support.h"
#include "orbit.h"
#include "camera.h"
#include "geodetic.h"
#include "geocal_quaternion.h"
#include "refraction_msp.h"
#include "velocity_aberration_exact.h"
#include "ecr.h"
#include <atomic>
#include <latch>
#include <thread>
#include <vector>

using namespace GeoCal;
using namespace blitz;

BOOST_FIXTURE_TEST_SUITE(orbit, GlobalFixture)

BOOST_AUTO_TEST_CASE(kepler_orbit_data)
{
  Time t = Time::parse_time("1998-06-30T10:51:28.32Z");
  KeplerOrbit orb(t, t + 100.0);
  BOOST_CHECK_CLOSE(orb.min_time() - t, 0.0, 1e-4);
  BOOST_CHECK_CLOSE(orb.max_time() - t, 100.0, 1e-4);
  BOOST_CHECK_CLOSE(orb.position_ci(t)->position[0], -1788501.0, 1e-4);
  BOOST_CHECK_CLOSE(orb.position_ci(t)->position[1], -6854177.0, 1e-4);
  BOOST_CHECK_CLOSE(orb.position_ci(t)->position[2], -16811.0, 1e-3);
  TimeWithDerivative t2(t);
  BOOST_CHECK_CLOSE(orb.orbit_data(t)->position_ci()->position[0], -1788501.0,
                    1e-4);
  BOOST_CHECK_CLOSE(orb.orbit_data(t)->position_ci()->position[1], -6854177.0,
                    1e-4);
  BOOST_CHECK_CLOSE(orb.orbit_data(t)->position_ci()->position[2], -16811.0,
                    1e-3);
  BOOST_CHECK_CLOSE(orb.orbit_data(t2)->position_ci()->position[0], -1788501.0,
                    1e-4);
  BOOST_CHECK_CLOSE(orb.orbit_data(t2)->position_ci()->position[1], -6854177.0,
                    1e-4);
  BOOST_CHECK_CLOSE(orb.orbit_data(t2)->position_ci()->position[2], -16811.0,
                    1e-3);
  try {
    orb.position_ci(t - 10);
    BOOST_FAIL("Should have thrown exception");
  } catch(const Exception& e) {
    BOOST_CHECK(true);
  }
  try {
    orb.position_ci(t + 110);
    BOOST_FAIL("Should have thrown exception");
  } catch(const Exception& e) {
    BOOST_CHECK(true);
  }
  std::array<double, 3> velci = orb.velocity_ci(t);
  double tspace = 0.1;
  std::array<double, 3> p1 = orb.position_ci(t + tspace)->position;
  std::array<double, 3> p2 = orb.position_ci(t)->position;
  for(std::size_t i = 0; i < 3; ++i)
    BOOST_CHECK_CLOSE((p1[i] - p2[i]) / tspace, velci[i], 1.0);
}

// At perigee (eccentric anomaly 0: here the epoch, with mean anomaly 0)
// the velocity is finite and matches a central difference of the position
// (finding 145: it was 0 / 0, NaN), for an eccentric and a circular orbit
BOOST_AUTO_TEST_CASE(kepler_orbit_at_perigee)
{
  Time t = Time::parse_time("2015-02-03T10:00:00Z");
  for(double e : {0.00128162, 0.0}) {
    KeplerOrbit orb(t - 100, t + 6000, t, 7086930, e, 98.2, 255.3, 69.0, 0.0);
    std::array<double, 3> v = orb.velocity_ci(t);
    // 1 s: the truncation error is about 1e-3 m/s, and the Kepler
    // equation's solution doesn't add more than that
    double h = 1.0;
    std::array<double, 3> pp = orb.position_ci(t + h)->position;
    std::array<double, 3> pm = orb.position_ci(t - h)->position;
    for(std::size_t i = 0; i < 3; ++i) {
      BOOST_CHECK(std::isfinite(v[i]));
      BOOST_CHECK(fabs((pp[i] - pm[i]) / (2 * h) - v[i]) < 1e-2);
    }
    std::shared_ptr<OrbitData> od = orb.orbit_data(TimeWithDerivative(t));
    for(const auto& x : od->velocity_ci_with_derivative())
      BOOST_CHECK(std::isfinite(x.value()));
  }
}

BOOST_AUTO_TEST_CASE(kepler_orbit_data_derivative_ci)
{
  Time t = Time::parse_time("1998-06-30T10:51:28.32Z");
  KeplerOrbit orb(t, t + 100.0);
  TimeWithDerivative t2 =
      TimeWithDerivative::time_pgs(AutoDerivative<double>(t.pgs(), 0, 1));
  double eps = 1e-3;
  std::shared_ptr<CartesianInertial> p0 = orb.position_ci(t2.value());
  std::shared_ptr<CartesianInertial> p1 = orb.position_ci(t2.value() + eps);
  Array<double, 2> jac_fd(3, 1);
  jac_fd(0, 0) = (p1->position[0] - p0->position[0]) / eps;
  jac_fd(1, 0) = (p1->position[1] - p0->position[1]) / eps;
  jac_fd(2, 0) = (p1->position[2] - p0->position[2]) / eps;
  Array<double, 2> jac_calc(3, 1);
  std::array<AutoDerivative<double>, 3> p2 =
      orb.position_ci_with_derivative(t2);
  jac_calc(0, Range::all()) = p2[0].gradient();
  jac_calc(1, Range::all()) = p2[1].gradient();
  jac_calc(2, Range::all()) = p2[2].gradient();
  BOOST_CHECK_MATRIX_CLOSE_TOL(jac_fd, jac_calc, 0.1);
}

BOOST_AUTO_TEST_CASE(kepler_orbit_data_derivative_ci_look)
{
  Time t = Time::parse_time("1998-06-30T10:51:28.32Z");
  KeplerOrbit orb(t, t + 100.0);
  TimeWithDerivative t2 =
      TimeWithDerivative::time_pgs(AutoDerivative<double>(t.pgs(), 0, 1));
  double eps = 1e-3;
  SimpleCamera cam;
  ScLookVector sl = cam.sc_look_vector(FrameCoordinate(0, 0), 0);
  ScLookVectorWithDerivative sl_wd = cam.sc_look_vector_with_derivative(
      FrameCoordinateWithDerivative(0, 0), 0);
  CartesianInertialLookVector p0 = orb.ci_look_vector(t2.value(), sl);
  CartesianInertialLookVector p1 = orb.ci_look_vector(t2.value() + eps, sl);
  Array<double, 2> jac_fd(3, 1);
  jac_fd(0, 0) = (p1.look_vector[0] - p0.look_vector[0]) / eps;
  jac_fd(1, 0) = (p1.look_vector[1] - p0.look_vector[1]) / eps;
  jac_fd(2, 0) = (p1.look_vector[2] - p0.look_vector[2]) / eps;
  Array<double, 2> jac_calc(3, 1);
  CartesianInertialLookVectorWithDerivative p2 = orb.ci_look_vector(t2, sl_wd);
  jac_calc(0, Range::all()) = p2.look_vector[0].gradient();
  jac_calc(1, Range::all()) = p2.look_vector[1].gradient();
  jac_calc(2, Range::all()) = p2.look_vector[2].gradient();
  BOOST_CHECK_MATRIX_CLOSE_TOL(jac_fd, jac_calc, 0.1);
}

BOOST_AUTO_TEST_CASE(kepler_orbit_data_derivative_sc_look1)
{
  Time t = Time::parse_time("1998-06-30T10:51:28.32Z");
  KeplerOrbit orb(t, t + 100.0);
  TimeWithDerivative t2 =
      TimeWithDerivative::time_pgs(AutoDerivative<double>(t.pgs(), 0, 1));
  double eps = 1e-3;
  SimpleCamera cam;
  ScLookVector sl = cam.sc_look_vector(FrameCoordinate(0, 0), 0);
  CartesianInertialLookVector clv = orb.ci_look_vector(t2.value(), sl);
  CartesianInertialLookVectorWithDerivative clv_wd(
      clv.look_vector[0], clv.look_vector[1], clv.look_vector[2]);
  ScLookVector p0 = orb.sc_look_vector(t2.value(), clv);
  ScLookVector p1 = orb.sc_look_vector(t2.value() + eps, clv);
  Array<double, 2> jac_fd(3, 1);
  jac_fd(0, 0) = (p1.look_vector[0] - p0.look_vector[0]) / eps;
  jac_fd(1, 0) = (p1.look_vector[1] - p0.look_vector[1]) / eps;
  jac_fd(2, 0) = (p1.look_vector[2] - p0.look_vector[2]) / eps;
  Array<double, 2> jac_calc(3, 1);
  ScLookVectorWithDerivative p2 = orb.sc_look_vector(t2, clv_wd);
  jac_calc(0, Range::all()) = p2.look_vector[0].gradient();
  jac_calc(1, Range::all()) = p2.look_vector[1].gradient();
  jac_calc(2, Range::all()) = p2.look_vector[2].gradient();
  BOOST_CHECK_MATRIX_CLOSE_TOL(jac_fd, jac_calc, 0.1);
}

BOOST_AUTO_TEST_CASE(kepler_orbit_data_derivative_cf_look)
{
  Time t = Time::parse_time("1998-06-30T10:51:28.32Z");
  KeplerOrbit orb(t, t + 100.0);
  TimeWithDerivative t2 =
      TimeWithDerivative::time_pgs(AutoDerivative<double>(t.pgs(), 0, 1));
  double eps = 1e-3;
  SimpleCamera cam;
  ScLookVector sl = cam.sc_look_vector(FrameCoordinate(0, 0), 0);
  ScLookVectorWithDerivative sl_wd = cam.sc_look_vector_with_derivative(
      FrameCoordinateWithDerivative(0, 0), 0);
  CartesianFixedLookVector p0 = orb.cf_look_vector(t2.value(), sl);
  CartesianFixedLookVector p1 = orb.cf_look_vector(t2.value() + eps, sl);
  Array<double, 2> jac_fd(3, 1);
  jac_fd(0, 0) = (p1.look_vector[0] - p0.look_vector[0]) / eps;
  jac_fd(1, 0) = (p1.look_vector[1] - p0.look_vector[1]) / eps;
  jac_fd(2, 0) = (p1.look_vector[2] - p0.look_vector[2]) / eps;
  Array<double, 2> jac_calc(3, 1);
  CartesianFixedLookVectorWithDerivative p2 = orb.cf_look_vector(t2, sl_wd);
  jac_calc(0, Range::all()) = p2.look_vector[0].gradient();
  jac_calc(1, Range::all()) = p2.look_vector[1].gradient();
  jac_calc(2, Range::all()) = p2.look_vector[2].gradient();
  BOOST_CHECK_MATRIX_CLOSE_TOL(jac_fd, jac_calc, 0.1);
}

BOOST_AUTO_TEST_CASE(kepler_orbit_data_derivative_sc_look2)
{
  Time t = Time::parse_time("1998-06-30T10:51:28.32Z");
  KeplerOrbit orb(t, t + 100.0);
  TimeWithDerivative t2 =
      TimeWithDerivative::time_pgs(AutoDerivative<double>(t.pgs(), 0, 1));
  double eps = 1e-3;
  SimpleCamera cam;
  ScLookVector sl = cam.sc_look_vector(FrameCoordinate(0, 0), 0);
  CartesianFixedLookVector clv = orb.cf_look_vector(t2.value(), sl);
  CartesianFixedLookVectorWithDerivative clv_wd(
      clv.look_vector[0], clv.look_vector[1], clv.look_vector[2]);
  ScLookVector p0 = orb.sc_look_vector(t2.value(), clv);
  ScLookVector p1 = orb.sc_look_vector(t2.value() + eps, clv);
  Array<double, 2> jac_fd(3, 1);
  jac_fd(0, 0) = (p1.look_vector[0] - p0.look_vector[0]) / eps;
  jac_fd(1, 0) = (p1.look_vector[1] - p0.look_vector[1]) / eps;
  jac_fd(2, 0) = (p1.look_vector[2] - p0.look_vector[2]) / eps;
  Array<double, 2> jac_calc(3, 1);
  ScLookVectorWithDerivative p2 = orb.sc_look_vector(t2, clv_wd);
  jac_calc(0, Range::all()) = p2.look_vector[0].gradient();
  jac_calc(1, Range::all()) = p2.look_vector[1].gradient();
  jac_calc(2, Range::all()) = p2.look_vector[2].gradient();
  BOOST_CHECK_MATRIX_CLOSE_TOL(jac_fd, jac_calc, 0.1);
}

BOOST_AUTO_TEST_CASE(kepler_orbit_data_derivative_cf)
{
  Time t = Time::parse_time("1998-06-30T10:51:28.32Z");
  KeplerOrbit orb(t, t + 100.0);
  TimeWithDerivative t2 =
      TimeWithDerivative::time_pgs(AutoDerivative<double>(t.pgs(), 0, 1));
  double eps = 1e-3;
  std::shared_ptr<CartesianFixed> p0 = orb.position_cf(t2.value());
  std::shared_ptr<CartesianFixed> p1 = orb.position_cf(t2.value() + eps);
  Array<double, 2> jac_fd(3, 1);
  jac_fd(0, 0) = (p1->position[0] - p0->position[0]) / eps;
  jac_fd(1, 0) = (p1->position[1] - p0->position[1]) / eps;
  jac_fd(2, 0) = (p1->position[2] - p0->position[2]) / eps;
  Array<double, 2> jac_calc(3, 1);
  std::array<AutoDerivative<double>, 3> p2 =
      orb.position_cf_with_derivative(t2);
  jac_calc(0, Range::all()) = p2[0].gradient();
  jac_calc(1, Range::all()) = p2[1].gradient();
  jac_calc(2, Range::all()) = p2[2].gradient();
  BOOST_CHECK_MATRIX_CLOSE_TOL(jac_fd, jac_calc, 0.1);
}

class OrbitTest : public KeplerOrbit {
public:
  void interpolate_t(const std::array<double, 3>& P1,
                     const std::array<double, 3>& V1,
                     const std::array<double, 3>& P2,
                     const std::array<double, 3>& V2, double toffset,
                     double tspace, std::array<double, 3>& Pres,
                     std::array<double, 3>& Vres) const
  {
    interpolate(P1, V1, P2, V2, toffset, tspace, Pres, Vres);
  }
  boost::math::quaternion<double>
  interpolate_t(const boost::math::quaternion<double>& Q1,
                const boost::math::quaternion<double>& Q2, double toffset,
                double tspace) const
  {
    return interpolate(Q1, Q2, toffset, tspace);
  }
};

BOOST_AUTO_TEST_CASE(basic_test)
{
  OrbitTest ot;
  std::array<double, 3> p1 = {{1, 2, 3}};
  std::array<double, 3> v1 = {{4, 5, 6}};
  std::array<double, 3> p2 = {{7, 8, 9}};
  std::array<double, 3> v2 = {{10, 11, 12}};
  std::array<double, 3> pres{}, vres{};
  ot.interpolate_t(p1, v1, p2, v2, 0, 2, pres, vres);
  BOOST_CHECK_CLOSE(pres[0], 1.0, 1e-4);
  BOOST_CHECK_CLOSE(pres[1], 2.0, 1e-4);
  BOOST_CHECK_CLOSE(pres[2], 3.0, 1e-4);
  BOOST_CHECK_CLOSE(vres[0], 4.0, 1e-4);
  BOOST_CHECK_CLOSE(vres[1], 5.0, 1e-4);
  BOOST_CHECK_CLOSE(vres[2], 6.0, 1e-4);
  ot.interpolate_t(p1, v1, p2, v2, 2, 2, pres, vres);
  BOOST_CHECK_CLOSE(pres[0], 7.0, 1e-4);
  BOOST_CHECK_CLOSE(pres[1], 8.0, 1e-4);
  BOOST_CHECK_CLOSE(pres[2], 9.0, 1e-4);
  BOOST_CHECK_CLOSE(vres[0], 10.0, 1e-4);
  BOOST_CHECK_CLOSE(vres[1], 11.0, 1e-4);
  BOOST_CHECK_CLOSE(vres[2], 12.0, 1e-4);
  boost::math::quaternion<double> q1(-0.3087939999536268, -0.8376664361461180,
                                     0.3189198092995629, -0.3182001926197278);
  boost::math::quaternion<double> q2(-0.3423342205519756, -0.7019587136127043,
                                     0.5494114237300394, -0.2969988776025926);
  boost::math::quaternion<double> qres = ot.interpolate_t(q1, q2, 0, 2);
  BOOST_CHECK(l1(qres - q1) < 1e-8);
  qres = ot.interpolate_t(q1, q2, 2, 2);
  BOOST_CHECK(l1(qres - q2) < 1e-8);
}

BOOST_AUTO_TEST_CASE(orbit_data_offset)
{
  Time t = Time::parse_time("1998-06-30T10:51:28.32Z");
  KeplerOrbit orb(t, t + 100.0);
  std::shared_ptr<QuaternionOrbitData> od =
      std::dynamic_pointer_cast<QuaternionOrbitData>(orb.orbit_data(t + 50));
  std::array<AutoDerivative<double>, 3> poff = {
      {AutoDerivative<double>(10, 0, 6), AutoDerivative<double>(20, 1, 6),
       AutoDerivative<double>(30, 2, 6)}};
  boost::math::quaternion<AutoDerivative<double>> sc_corr = quat_rot(
      "xyz", AutoDerivative<double>(0.01, 3, 6),
      AutoDerivative<double>(0.02, 4, 6), AutoDerivative<double>(0.03, 5, 6));
  QuaternionOrbitData od2(*od, poff, sc_corr);
  BOOST_CHECK_CLOSE(od->position_ci()->position[0] + 10,
                    od2.position_ci()->position[0], 1e-4);
  BOOST_CHECK_CLOSE(od->position_ci()->position[1] + 20,
                    od2.position_ci()->position[1], 1e-4);
  BOOST_CHECK_CLOSE(od->position_ci()->position[2] + 30,
                    od2.position_ci()->position[2], 1e-4);
  BOOST_CHECK_CLOSE(od->position_ci_with_derivative()[0].value() + 10,
                    od2.position_ci_with_derivative()[0], 1e-4);
  BOOST_CHECK_CLOSE(od->position_ci_with_derivative()[1].value() + 20,
                    od2.position_ci_with_derivative()[1], 1e-4);
  BOOST_CHECK_CLOSE(od->position_ci_with_derivative()[2].value() + 30,
                    od2.position_ci_with_derivative()[2], 1e-4);
  BOOST_CHECK_CLOSE(od2.position_cf()->position[0] -
                        od->position_cf()->position[0],
                    21.272, 1e-2);
  BOOST_CHECK_CLOSE(od2.position_cf()->position[1] -
                        od->position_cf()->position[1],
                    -6.90276, 1e-2);
  BOOST_CHECK_CLOSE(od2.position_cf()->position[2] -
                        od->position_cf()->position[2],
                    29.9975, 1e-2);
}

BOOST_AUTO_TEST_CASE(serialization_quaternion_orbit_data)
{
  if(!have_serialize_supported())
    return;
  Time t = Time::parse_time("1998-06-30T10:51:28.32Z");
  KeplerOrbit orb(t, t + 100.0);
  std::shared_ptr<QuaternionOrbitData> od =
      std::dynamic_pointer_cast<QuaternionOrbitData>(orb.orbit_data(t + 50));
  std::string d = serialize_write_string(od);
  if(false)
    std::cerr << d;
  std::shared_ptr<QuaternionOrbitData> odr =
      serialize_read_string<QuaternionOrbitData>(d);
}

BOOST_AUTO_TEST_CASE(serialization_kepler_orbit)
{
  if(!have_serialize_supported())
    return;
  Time t = Time::parse_time("1998-06-30T10:51:28.32Z");
  std::shared_ptr<Orbit> orb(new KeplerOrbit(t, t + 100.0));
  std::string d = serialize_write_string(orb);
  if(false)
    std::cerr << d;
  std::shared_ptr<KeplerOrbit> orbr = serialize_read_string<KeplerOrbit>(d);
  BOOST_CHECK_CLOSE(orbr->min_time() - t, 0.0, 1e-4);
  BOOST_CHECK_CLOSE(orbr->max_time() - t, 100.0, 1e-4);
  BOOST_CHECK_CLOSE(orbr->position_ci(t)->position[0], -1788501.0, 1e-4);
  BOOST_CHECK_CLOSE(orbr->position_ci(t)->position[1], -6854177.0, 1e-4);
  BOOST_CHECK_CLOSE(orbr->position_ci(t)->position[2], -16811.0, 1e-3);
}

namespace {
double vec_length(const std::array<double, 3>& v)
{
  return std::sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
}
}

BOOST_AUTO_TEST_CASE(quaternion_orbit_data_interpolate)
{
  // Interpolating with derivatives (TimeWithDerivative) gives the same
  // positions as without. The inertial position's z used to be taken from
  // the fixed position.
  Time t = Time::parse_time("1998-06-30T10:51:28.32Z");
  KeplerOrbit orb(t, t + 100.0);
  std::shared_ptr<QuaternionOrbitData> od1 =
      std::dynamic_pointer_cast<QuaternionOrbitData>(orb.orbit_data(t));
  std::shared_ptr<QuaternionOrbitData> od2 =
      std::dynamic_pointer_cast<QuaternionOrbitData>(orb.orbit_data(t + 10.0));
  BOOST_REQUIRE(od1 && od2);
  Time tm = t + 4.0;
  std::shared_ptr<QuaternionOrbitData> r1 =
      QuaternionOrbitData::interpolate(*od1, *od2, tm);
  std::shared_ptr<QuaternionOrbitData> r2 =
      QuaternionOrbitData::interpolate(*od1, *od2, TimeWithDerivative(tm));
  for(std::size_t i = 0; i < 3; ++i) {
    BOOST_CHECK_CLOSE(r2->position_cf()->position[i],
                      r1->position_cf()->position[i], 1e-8);
    BOOST_CHECK_CLOSE(r2->position_ci()->position[i],
                      r1->position_ci()->position[i], 1e-8);
  }
  // And both agree with the orbit itself, to the interpolation error
  std::shared_ptr<CartesianInertial> pci = orb.position_ci(tm);
  for(std::size_t i = 0; i < 3; ++i)
    BOOST_CHECK(fabs(r2->position_ci()->position[i] - pci->position[i]) < 1.0);
}

BOOST_AUTO_TEST_CASE(quaternion_orbit_data_offset)
{
  Time t = Time::parse_time("1998-06-30T10:51:28.32Z");
  KeplerOrbit orb(t, t + 100.0);
  // Orbit data from the Kepler orbit is built from inertial coordinates.
  std::shared_ptr<QuaternionOrbitData> od_ci =
      std::dynamic_pointer_cast<QuaternionOrbitData>(orb.orbit_data(t));
  BOOST_REQUIRE(od_ci);
  // And the same data, but built from cartesian fixed.
  QuaternionOrbitData od_cf(t, od_ci->position_cf(), od_ci->velocity_cf(),
                            od_ci->sc_to_cf());
  BOOST_CHECK(od_ci->position_ci());
  for(const QuaternionOrbitData* od : {od_ci.get(), &od_cf}) {
    // The position offset is applied in the frame that Start was
    // created in (inertial for od_ci, fixed for od_cf).
    bool native_cf = (od == &od_cf);
    std::array<double, 3> poff = {{10.0, -20.0, 30.0}};
    QuaternionOrbitData odo(*od, poff,
                            boost::math::quaternion<double>(1, 0, 0, 0));
    std::array<double, 3> pcf1 = od->position_cf()->position;
    std::array<double, 3> pcf2 = odo.position_cf()->position;
    std::array<double, 3> pci1 = od->position_ci()->position;
    std::array<double, 3> pci2 = odo.position_ci()->position;
    std::array<double, 3> dcf = {
        {pcf2[0] - pcf1[0], pcf2[1] - pcf1[1], pcf2[2] - pcf1[2]}};
    std::array<double, 3> dci = {
        {pci2[0] - pci1[0], pci2[1] - pci1[1], pci2[2] - pci1[2]}};
    // In the other frame it is rotated, so the length is the same
    BOOST_CHECK_CLOSE(vec_length(dcf), vec_length(poff), 1e-4);
    BOOST_CHECK_CLOSE(vec_length(dci), vec_length(poff), 1e-4);
    for(std::size_t i = 0; i < 3; ++i)
      BOOST_CHECK_SMALL((native_cf ? dcf[i] : dci[i]) - poff[i], 1e-4);
    // Velocity and time are unchanged
    BOOST_CHECK(fabs(odo.time() - od->time()) < 1e-9);
    for(std::size_t i = 0; i < 3; ++i)
      BOOST_CHECK_CLOSE(odo.velocity_cf()[i], od->velocity_cf()[i], 1e-8);
    // Attitude correction: rotate by 0.01 radian about spacecraft z. A
    // look vector straight along sc x ends up at the angle -0.01 / +0.01
    // depending on convention, but in either case the angle between
    // the look vector in cf with and without the correction is 0.01.
    boost::math::quaternion<double> q = quat_rot_z(0.01);
    QuaternionOrbitData odq(*od, std::array<double, 3>{{0, 0, 0}}, q);
    ScLookVector sl(1.0, 0.0, 0.0);
    CartesianFixedLookVector l1 = od->cf_look_vector(sl, false);
    CartesianFixedLookVector l2 = odq.cf_look_vector(sl, false);
    double dotp = l1.look_vector[0] * l2.look_vector[0] +
                  l1.look_vector[1] * l2.look_vector[1] +
                  l1.look_vector[2] * l2.look_vector[2];
    BOOST_CHECK_CLOSE(std::acos(dotp / (l1.length() * l2.length())), 0.01,
                      1e-4);
    // Copy constructor
    // NOLINTNEXTLINE(performance-unnecessary-copy-initialization): tests the copy
    QuaternionOrbitData odc(odq);
    CartesianFixedLookVector l3 = odc.cf_look_vector(sl, false);
    for(std::size_t i = 0; i < 3; ++i)
      BOOST_CHECK_CLOSE(l3.look_vector[i] + 10.0, l2.look_vector[i] + 10.0,
                        1e-8);
    BOOST_CHECK(distance(*odc.position_cf(), *odq.position_cf()) < 1e-8);
    // Versions with derivative give same values, and the derivative of
    // the position is the identity for the offset variables
    std::array<AutoDerivative<double>, 3> poffd;
    poffd[0] = AutoDerivative<double>(10.0, 0, 3);
    poffd[1] = AutoDerivative<double>(-20.0, 1, 3);
    poffd[2] = AutoDerivative<double>(30.0, 2, 3);
    boost::math::quaternion<AutoDerivative<double>> qd(
        AutoDerivative<double>(1.0, 0, 3), AutoDerivative<double>(0.0, 1, 3),
        AutoDerivative<double>(0.0, 2, 3), AutoDerivative<double>(0.0));
    QuaternionOrbitData odd(
        *od, poffd,
        boost::math::quaternion<AutoDerivative<double>>(
            AutoDerivative<double>(1.0, 0, 3), AutoDerivative<double>(0.0),
            AutoDerivative<double>(0.0), AutoDerivative<double>(0.0)));
    // Gradient of the position, in the native frame, is the identity
    std::array<AutoDerivative<double>, 3> pd =
        native_cf ? odd.position_cf_with_derivative()
                  : odd.position_ci_with_derivative();
    std::array<double, 3> pnative =
        native_cf ? odo.position_cf()->position : odo.position_ci()->position;
    for(int i = 0; i < 3; ++i) {
      BOOST_CHECK_SMALL(pd[static_cast<std::size_t>(i)].value() -
                            pnative[static_cast<std::size_t>(i)],
                        1e-3);
      for(int j = 0; j < 3; ++j)
        BOOST_CHECK_SMALL(pd[static_cast<std::size_t>(i)].gradient()(j) -
                              (i == j ? 1.0 : 0.0),
                          1e-10);
    }
  }
}

BOOST_AUTO_TEST_CASE(quaternion_orbit_data_look_vectors)
{
  Time t = Time::parse_time("1998-06-30T10:51:28.32Z");
  KeplerOrbit orb(t, t + 100.0);
  std::shared_ptr<OrbitData> od = orb.orbit_data(t);
  ScLookVector sl(0.01, -0.02, 1.0);
  for(bool aberration : {false, true}) {
    // Round trips between spacecraft, cartesian fixed and inertial. With
    // aberration the round trip is approximate (the conversion in each
    // direction uses a first order approximation), no aberration it is
    // just a rotation.
    double tol = aberration ? 1e-4 : 1e-9;
    CartesianFixedLookVector cf = od->cf_look_vector(sl, aberration);
    ScLookVector sl2 = od->sc_look_vector(cf, aberration);
    BOOST_CHECK_SMALL(sl2.look_vector[0] - sl.look_vector[0], tol);
    BOOST_CHECK_SMALL(sl2.look_vector[1] - sl.look_vector[1], tol);
    BOOST_CHECK_SMALL(sl2.look_vector[2] - sl.look_vector[2], tol);
    CartesianInertialLookVector ci = od->ci_look_vector(sl, aberration);
    ScLookVector sl3 = od->sc_look_vector(ci, aberration);
    BOOST_CHECK_SMALL(sl3.look_vector[0] - sl.look_vector[0], tol);
    BOOST_CHECK_SMALL(sl3.look_vector[1] - sl.look_vector[1], tol);
    BOOST_CHECK_SMALL(sl3.look_vector[2] - sl.look_vector[2], tol);
    // Length is preserved with no aberration
    if(!aberration) {
      BOOST_CHECK_CLOSE(cf.length(), sl.length(), 1e-8);
      BOOST_CHECK_CLOSE(ci.length(), sl.length(), 1e-8);
    }
    // Derivative versions agree with the plain versions
    ScLookVectorWithDerivative sld(sl);
    CartesianFixedLookVectorWithDerivative cfd =
        od->cf_look_vector(sld, aberration);
    for(std::size_t i = 0; i < 3; ++i)
      BOOST_CHECK_SMALL(cfd.look_vector[i].value() - cf.look_vector[i], 1e-9);
    ScLookVectorWithDerivative sld2 = od->sc_look_vector(cfd, aberration);
    BOOST_CHECK_SMALL(sld2.look_vector[0].value() - sl2.look_vector[0], 1e-9);
    BOOST_CHECK_SMALL(sld2.look_vector[2].value() - sl2.look_vector[2], 1e-9);
    CartesianInertialLookVectorWithDerivative cid =
        od->ci_look_vector(sld, aberration);
    for(std::size_t i = 0; i < 3; ++i)
      BOOST_CHECK_SMALL(cid.look_vector[i].value() - ci.look_vector[i], 1e-9);
    ScLookVectorWithDerivative sld3 = od->sc_look_vector(cid, aberration);
    BOOST_CHECK_SMALL(sld3.look_vector[1].value() - sl3.look_vector[1], 1e-9);
  }
  // Aberration changes the answer, by about velocity / c = 7500 / 3e8 = 2.5e-5
  CartesianFixedLookVector cf0 = od->cf_look_vector(sl, false);
  CartesianFixedLookVector cf1 = od->cf_look_vector(sl, true);
  double d = 0;
  for(std::size_t i = 0; i < 3; ++i)
    d += (cf0.look_vector[i] - cf1.look_vector[i]) *
         (cf0.look_vector[i] - cf1.look_vector[i]);
  BOOST_CHECK(std::sqrt(d) > 1e-5 * cf0.length());
  BOOST_CHECK(std::sqrt(d) < 1e-4 * cf0.length());
  // Look vector to a ground point is the difference of positions, in
  // spacecraft coordinates. Includes refraction, which bends the ray
  // a small amount, and a version with derivative.
  std::shared_ptr<CartesianFixed> gp =
      od->reference_surface_intersect_approximate(SimpleCamera(),
                                                  FrameCoordinate(0, 700));
  // Default includes first order velocity aberration
  ScLookVector slg = od->sc_look_vector(*gp);
  CartesianFixedLookVector cfg(*od->position_cf(), *gp);
  ScLookVector slg2 = od->sc_look_vector(cfg, true);
  BOOST_CHECK_CLOSE(slg.length(), slg2.length(), 1e-6);
  for(std::size_t i = 0; i < 3; ++i)
    BOOST_CHECK_SMALL(slg.look_vector[i] - slg2.look_vector[i], 1e-3);
  ScLookVectorWithDerivative slgd = od->sc_look_vector_with_derivative(*gp);
  for(std::size_t i = 0; i < 3; ++i)
    BOOST_CHECK_SMALL(slgd.look_vector[i].value() - slg.look_vector[i], 1e-3);
  // With refraction the look direction changes slightly, much less than
  // a pixel (about 1.4e-4 radian). The length of the vector is only
  // meaningful as a direction in the refraction case, so compare angles.
  std::shared_ptr<Refraction> ref = std::make_shared<RefractionMsp>();
  ScLookVector slr = od->sc_look_vector(*gp, ref);
  ScLookVectorWithDerivative slrd =
      od->sc_look_vector_with_derivative(*gp, ref);
  auto angle = [](double a0, double a1, double a2, double b0, double b1,
                  double b2) {
    double cx = a1 * b2 - a2 * b1;
    double cy = a2 * b0 - a0 * b2;
    double cz = a0 * b1 - a1 * b0;
    double dd = a0 * b0 + a1 * b1 + a2 * b2;
    return std::atan2(std::sqrt(cx * cx + cy * cy + cz * cz), dd);
  };
  double a_deriv_vs_plain =
      angle(slrd.look_vector[0].value(), slrd.look_vector[1].value(),
            slrd.look_vector[2].value(), slr.look_vector[0], slr.look_vector[1],
            slr.look_vector[2]);
  BOOST_CHECK_SMALL(a_deriv_vs_plain, 1e-7);
  double a_ref =
      angle(slr.look_vector[0], slr.look_vector[1], slr.look_vector[2],
            slg.look_vector[0], slg.look_vector[1], slg.look_vector[2]);
  BOOST_CHECK(a_ref < 1.4e-4);
  // Velocities
  std::array<double, 3> vci = od->velocity_ci();
  std::array<double, 3> vcf = od->velocity_cf();
  // Kepler orbit of a ~700 km orbit has speed about 7.5 km/s in inertial
  BOOST_CHECK(vec_length(vci) > 7000 && vec_length(vci) < 8000);
  std::array<AutoDerivative<double>, 3> vcid =
      od->velocity_ci_with_derivative();
  std::array<AutoDerivative<double>, 3> vcfd =
      od->velocity_cf_with_derivative();
  for(std::size_t i = 0; i < 3; ++i) {
    BOOST_CHECK_SMALL(vcid[i].value() - vci[i], 1e-9);
    BOOST_CHECK_SMALL(vcfd[i].value() - vcf[i], 1e-9);
  }
  // Fixed frame speed differs from inertial because of earth rotation,
  // by at most omega * r = 7.29e-5 * 7e6 = 510 m/s
  BOOST_CHECK(std::abs(vec_length(vcf) - vec_length(vci)) < 520);
  std::ostringstream os;
  os << *od;
  BOOST_CHECK(os.str().contains("Quaternion Orbit Data"));
}

BOOST_AUTO_TEST_CASE(kepler_orbit_physics)
{
  Time t = Time::parse_time("1998-06-30T10:51:28.32Z");
  KeplerOrbit orb(t, t + 10000.0);
  // The default orbit is nearly circular, so the radius is about
  // constant and the speed is sqrt(GM / r).
  const double GM = 3.986004418e14;
  double r0 = 0, rmin = 1e20, rmax = 0;
  for(int i = 0; i < 20; ++i) {
    std::shared_ptr<CartesianInertial> p = orb.position_ci(t + 400.0 * i);
    double r = std::sqrt(p->position[0] * p->position[0] +
                         p->position[1] * p->position[1] +
                         p->position[2] * p->position[2]);
    rmin = std::min(rmin, r);
    rmax = std::max(rmax, r);
    r0 += r / 20;
    std::array<double, 3> v = orb.velocity_ci(t + 400.0 * i);
    // vis-viva with a = r0
    BOOST_CHECK_CLOSE(vec_length(v), std::sqrt(GM / r), 2.0);
  }
  BOOST_CHECK((rmax - rmin) / r0 < 0.01);
  // Print
  std::ostringstream os;
  os << orb;
  BOOST_CHECK(os.str().contains("Kepler orbit"));
  BOOST_CHECK(os.str().contains("Semimajor axis"));
  // Orbit data at the end point is allowed, but past it is not
  BOOST_CHECK(orb.orbit_data(t + 10000.0));
  BOOST_CHECK_THROW(orb.orbit_data(t + 10001.0), Exception);
  BOOST_CHECK_THROW(orb.orbit_data(t - 1.0), Exception);
  // Orbit data with derivative agrees with plain
  TimeWithDerivative td = TimeWithDerivative::time_pgs(
      AutoDerivative<double>(t.pgs() + 500.0, 0, 1));
  std::shared_ptr<OrbitData> od = orb.orbit_data(t + 500.0);
  std::shared_ptr<OrbitData> odd = orb.orbit_data(td);
  for(std::size_t i = 0; i < 3; ++i) {
    BOOST_CHECK_SMALL(
        odd->position_cf()->position[i] - od->position_cf()->position[i], 1e-3);
    BOOST_CHECK_SMALL(odd->velocity_cf()[i] - od->velocity_cf()[i], 1e-6);
  }
  // Derivative of position with respect to time is the velocity
  std::array<AutoDerivative<double>, 3> pcid =
      odd->position_ci_with_derivative();
  std::array<double, 3> vci = od->velocity_ci();
  for(std::size_t i = 0; i < 3; ++i)
    BOOST_CHECK_SMALL(pcid[i].gradient()(0) - vci[i], 1e-3);
}

BOOST_AUTO_TEST_CASE(quaternion_orbit_data_threads)
{
  // Several threads sharing QuaternionOrbitData made from CartesianFixed
  // data, so the CartesianInertial values are filled in while they run.
  // The threads count what is wrong and we check here (Boost.Test isn't
  // thread safe).
  Time t = Time::parse_time("1998-06-30T10:51:28.32Z");
  KeplerOrbit orb(t, t + 100.0);
  auto make = [&](std::size_t I) {
    std::shared_ptr<QuaternionOrbitData> od =
        std::dynamic_pointer_cast<QuaternionOrbitData>(
            orb.orbit_data(t + static_cast<double>(I)));
    return std::make_shared<QuaternionOrbitData>(
        od->time(), od->position_cf(), od->velocity_cf(), od->sc_to_cf());
  };
  const std::size_t nod = 50;
  std::vector<std::shared_ptr<QuaternionOrbitData>> shared, expect;
  shared.reserve(nod);
  expect.reserve(nod);
  for(std::size_t i = 0; i < nod; ++i) {
    shared.push_back(make(i));
    expect.push_back(make(i));
  }
  BOOST_REQUIRE(shared[0]->from_cf());
  const ScLookVector sl(0.01, -0.02, 1.0);
  struct Value {
    std::array<double, 3> pos_ci, vel_ci, look_ci, copy_vel_ci;
    bool operator==(const Value&) const = default;
  };
  auto value = [&](const QuaternionOrbitData& Od) {
    // A copy made while other threads may be filling in Od.
    auto od2 = std::make_shared<QuaternionOrbitData>(Od);
    return Value{.pos_ci = Od.position_ci()->position,
                 .vel_ci = Od.velocity_ci(),
                 .look_ci = Od.ci_look_vector(sl).look_vector,
                 .copy_vel_ci = od2->velocity_ci()};
  };
  std::vector<Value> expect_value;
  expect_value.reserve(nod);
  for(const auto& od : expect)
    expect_value.push_back(value(*od));
  const std::size_t nthread = 4;
  std::atomic<int> nbad{0};
  // Start together, so the first calls overlap.
  std::latch start(static_cast<std::ptrdiff_t>(nthread));
  ThreadErrors errs;
  std::vector<std::thread> workers;
  workers.reserve(nthread);
  for(std::size_t th = 0; th < nthread; ++th)
    workers.emplace_back(errs.wrap([&] {
      start.arrive_and_wait();
      for(std::size_t i = 0; i < nod; ++i)
        if(!(value(*shared[i]) == expect_value[i]))
          ++nbad;
    }));
  for(auto& w : workers)
    w.join();
  errs.rethrow();
  BOOST_CHECK_EQUAL(nbad.load(), 0);
}

BOOST_AUTO_TEST_CASE(quaternion_orbit_data_interpolate_threads)
{
  // Several threads interpolating between shared QuaternionOrbitData
  // made from CartesianFixed data, where t1 has its CartesianInertial
  // values and t2 doesn't: interpolate fills in t2's. The threads count
  // what is wrong and we check here (Boost.Test isn't thread safe).
  Time t = Time::parse_time("1998-06-30T10:51:28.32Z");
  KeplerOrbit orb(t, t + 100.0);
  auto make = [&](std::size_t I) {
    std::shared_ptr<QuaternionOrbitData> od =
        std::dynamic_pointer_cast<QuaternionOrbitData>(
            orb.orbit_data(t + static_cast<double>(I)));
    return std::make_shared<QuaternionOrbitData>(
        od->time(), od->position_cf(), od->velocity_cf(), od->sc_to_cf());
  };
  const std::size_t nod = 50;
  std::vector<std::shared_ptr<QuaternionOrbitData>> shared, expect;
  shared.reserve(nod + 1);
  expect.reserve(nod + 1);
  for(std::size_t i = 0; i <= nod; ++i) {
    shared.push_back(make(i));
    expect.push_back(make(i));
  }
  // Only the first has its CartesianInertial values.
  shared[0]->position_ci();
  expect[0]->position_ci();
  const ScLookVector sl(0.01, -0.02, 1.0);
  struct Value {
    std::array<double, 3> pos_ci, look_ci;
    bool operator==(const Value&) const = default;
  };
  auto value = [&](const std::vector<std::shared_ptr<QuaternionOrbitData>>& Od,
                   std::size_t I) {
    std::shared_ptr<QuaternionOrbitData> q =
        QuaternionOrbitData::interpolate(*Od[0], *Od[I], t + 0.5);
    return Value{.pos_ci = q->position_ci()->position,
                 .look_ci = q->ci_look_vector(sl).look_vector};
  };
  std::vector<Value> expect_value;
  expect_value.reserve(nod);
  for(std::size_t i = 1; i <= nod; ++i)
    expect_value.push_back(value(expect, i));
  const std::size_t nthread = 4;
  std::atomic<int> nbad{0};
  // Start together, so the first calls overlap.
  std::latch start(static_cast<std::ptrdiff_t>(nthread));
  ThreadErrors errs;
  std::vector<std::thread> workers;
  workers.reserve(nthread);
  for(std::size_t th = 0; th < nthread; ++th)
    workers.emplace_back(errs.wrap([&] {
      start.arrive_and_wait();
      for(std::size_t i = 1; i <= nod; ++i)
        if(!(value(shared, i) == expect_value[i - 1]))
          ++nbad;
    }));
  for(auto& w : workers)
    w.join();
  errs.rethrow();
  BOOST_CHECK_EQUAL(nbad.load(), 0);
}

// Each KeplerOrbit setter notifies the orbit's observers, so an image
// ground connection on it follows (finding 65)
BOOST_AUTO_TEST_CASE(kepler_orbit_setters_notify)
{
  auto k = std::make_shared<KeplerOrbit>();
  CountObserver<Orbit> obs;
  k->add_observer(obs);
  k->epoch(k->epoch() + 1.0);
  BOOST_CHECK_EQUAL(obs.count, 1);
  k->semimajor_axis(k->semimajor_axis() + 1.0);
  BOOST_CHECK_EQUAL(obs.count, 2);
  k->argument_of_perigee(10.0);
  BOOST_CHECK_EQUAL(obs.count, 3);
  k->eccentricity(0.01);
  BOOST_CHECK_EQUAL(obs.count, 4);
  k->mean_anomoly(10.0);
  BOOST_CHECK_EQUAL(obs.count, 5);
  k->inclination(60.0);
  BOOST_CHECK_EQUAL(obs.count, 6);
  k->right_ascension(10.0);
  BOOST_CHECK_EQUAL(obs.count, 7);
}

BOOST_AUTO_TEST_SUITE_END()
