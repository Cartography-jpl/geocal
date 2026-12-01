#include <memory>
#include "unit_test_support.h"
#include "spot_orbit.h"

using namespace GeoCal;
using namespace blitz;
class SpotOrbitFixture : public GlobalFixture {
public:
  SpotOrbitFixture()
  {
    // This data is test data from a particular Dimap file we used as a
    // test case. No particularly significance, other than these are
    // reasonable values.
    blitz::Array<double, 2> eph(2, 6);
    blitz::Array<double, 2> ypr(2, 3);
    tr.push_back(Time::time_unix(1268937566.0));
    tr.push_back(Time::time_unix(1268937596.0));
    eph = -2085112.0269, -4633286.4834, 5100226.2779, -3914.121458,
    -3891.038691, -5122.558975, -2201773.2664, -4747531.396, 4944120.8796,
    -3862.554142, -3724.717958, -5283.635313;
    ypr = 8.3039658465e-04, -4.3067777528e-04, 2.7552616219e-04,
    8.3045120787e-04, -4.3021004885e-04, 2.7427261489e-04;
    orb = std::make_shared<SpotOrbit>(tr, eph, tr, ypr);
    t = tr[0] + (tr[1] - tr[0]) / 2;
  }
  std::shared_ptr<SpotOrbit> orb;
  std::vector<Time> tr;
  Time t;
};
BOOST_FIXTURE_TEST_SUITE(spot_orbit, SpotOrbitFixture)
BOOST_AUTO_TEST_CASE(basic)
{
  BOOST_CHECK_CLOSE(orb->min_time() - tr[0], 0, 1e-6);
  BOOST_CHECK_CLOSE(orb->max_time() - tr[1], 0, 1e-6);
  BOOST_CHECK_CLOSE(orb->position_cf(t)->position[0], -2143442.64665, 1e-4);
  BOOST_CHECK_CLOSE(orb->position_cf(t)->position[1], -4690408.9397, 1e-4);
  BOOST_CHECK_CLOSE(orb->position_cf(t)->position[2], 5022173.5787499994, 1e-4);
}

BOOST_AUTO_TEST_CASE(nodes_and_errors)
{
  // At the ephemeris times we get back the ephemeris
  BOOST_CHECK_CLOSE(orb->position_cf(tr[0])->position[0], -2085112.0269, 1e-8);
  BOOST_CHECK_CLOSE(orb->position_cf(tr[0])->position[2], 5100226.2779, 1e-8);
  BOOST_CHECK_CLOSE(orb->position_cf(tr[1] - 1e-6)->position[1], -4747531.396,
                    1e-5);
  // With just two points the midpoint is the average.
  BOOST_CHECK_CLOSE(orb->position_cf(t)->position[0],
                    0.5 * (-2085112.0269 + -2201773.2664), 1e-4);
  // Time outside of the range
  BOOST_CHECK_THROW(orb->position_cf(tr[0] - 10), Exception);
  BOOST_CHECK_THROW(orb->position_cf(tr[1] + 10), Exception);
  // The derivative version isn't implemented
  BOOST_CHECK_THROW(orb->orbit_data(TimeWithDerivative(t)), Exception);
  std::ostringstream os;
  os << *orb;
  BOOST_CHECK_EQUAL(os.str(), "SpotOrbit");
  // Constructor argument checks
  blitz::Array<double, 2> eph(2, 6), ypr(2, 3);
  eph = 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12;
  ypr = 0.1, 0.2, 0.3, 0.1, 0.2, 0.3;
  std::vector<Time> one(1, tr[0]);
  BOOST_CHECK_THROW(SpotOrbit(one, eph, tr, ypr), Exception);
  BOOST_CHECK_THROW(SpotOrbit(tr, eph, one, ypr), Exception);
  blitz::Array<double, 2> eph5(2, 5), ypr2(2, 2);
  eph5 = 1;
  ypr2 = 1;
  BOOST_CHECK_THROW(SpotOrbit(tr, eph5, tr, ypr), Exception);
  BOOST_CHECK_THROW(SpotOrbit(tr, eph, tr, ypr2), Exception);
  std::vector<Time> unsorted;
  unsorted.push_back(tr[1]);
  unsorted.push_back(tr[0]);
  BOOST_CHECK_THROW(SpotOrbit(unsorted, eph, tr, ypr), Exception);
  // Note: unsorted attitude times are not checked by the constructor, only
  // the ephemeris times are.
}

BOOST_AUTO_TEST_CASE(serialization)
{
  if(!have_serialize_supported())
    return;
  std::string d = serialize_write_string(orb);
  if(false)
    std::cerr << d;
  std::shared_ptr<Orbit> orbr = serialize_read_string<Orbit>(d);
  BOOST_CHECK_CLOSE(orbr->min_time() - tr[0], 0, 1e-6);
  BOOST_CHECK_CLOSE(orbr->max_time() - tr[1], 0, 1e-6);
  BOOST_CHECK_CLOSE(orbr->position_cf(t)->position[0], -2143442.64665, 1e-4);
  BOOST_CHECK_CLOSE(orb->position_cf(t)->position[1], -4690408.9397, 1e-4);
  BOOST_CHECK_CLOSE(orbr->position_cf(t)->position[2], 5022173.5787499994,
                    1e-4);
}

BOOST_AUTO_TEST_CASE(derivative_ci)
{
  // Skip, we don't have this implemented. Not a high priority, we
  // aren't using SpotOrbit. But if this becomes an issue it wouldn't
  // be a lot of work to implement this.
  return;
  TimeWithDerivative t2 =
      TimeWithDerivative::time_pgs(AutoDerivative<double>(t.pgs(), 0, 1));
  double eps = 1e-3;
  std::shared_ptr<CartesianInertial> p0 = orb->position_ci(t2.value());
  std::shared_ptr<CartesianInertial> p1 = orb->position_ci(t2.value() + eps);
  Array<double, 2> jac_fd(3, 1);
  jac_fd(0, 0) = (p1->position[0] - p0->position[0]) / eps;
  jac_fd(1, 0) = (p1->position[1] - p0->position[1]) / eps;
  jac_fd(2, 0) = (p1->position[2] - p0->position[2]) / eps;
  Array<double, 2> jac_calc(3, 1);
  std::array<AutoDerivative<double>, 3> p2 =
      orb->position_ci_with_derivative(t2);
  jac_calc(0, Range::all()) = p2[0].gradient();
  jac_calc(1, Range::all()) = p2[1].gradient();
  jac_calc(2, Range::all()) = p2[2].gradient();
  BOOST_CHECK_MATRIX_CLOSE_TOL(jac_fd, jac_calc, 0.1);
}

BOOST_AUTO_TEST_CASE(derivative_cf)
{
  // Skip, we don't have this implemented. Not a high priority, we
  // aren't using SpotOrbit. But if this becomes an issue it wouldn't
  // be a lot of work to implement this.
  return;
  TimeWithDerivative t2 =
      TimeWithDerivative::time_pgs(AutoDerivative<double>(t.pgs(), 0, 1));
  double eps = 1e-3;
  std::shared_ptr<CartesianFixed> p0 = orb->position_cf(t2.value());
  std::shared_ptr<CartesianFixed> p1 = orb->position_cf(t2.value() + eps);
  Array<double, 2> jac_fd(3, 1);
  jac_fd(0, 0) = (p1->position[0] - p0->position[0]) / eps;
  jac_fd(1, 0) = (p1->position[1] - p0->position[1]) / eps;
  jac_fd(2, 0) = (p1->position[2] - p0->position[2]) / eps;
  Array<double, 2> jac_calc(3, 1);
  std::array<AutoDerivative<double>, 3> p2 =
      orb->position_cf_with_derivative(t2);
  jac_calc(0, Range::all()) = p2[0].gradient();
  jac_calc(1, Range::all()) = p2[1].gradient();
  jac_calc(2, Range::all()) = p2[2].gradient();
  BOOST_CHECK_MATRIX_CLOSE_TOL(jac_fd, jac_calc, 0.1);
}

BOOST_AUTO_TEST_CASE(derivative_ci_look)
{
  // Skip, we don't have this implemented. Not a high priority, we
  // aren't using SpotOrbit. But if this becomes an issue it wouldn't
  // be a lot of work to implement this.
  return;
  TimeWithDerivative t2 =
      TimeWithDerivative::time_pgs(AutoDerivative<double>(t.pgs(), 0, 1));
  double eps = 1e-3;
  SimpleCamera cam;
  ScLookVector sl = cam.sc_look_vector(FrameCoordinate(0, 0), 0);
  ScLookVectorWithDerivative sl_wd = cam.sc_look_vector_with_derivative(
      FrameCoordinateWithDerivative(0, 0), 0);
  CartesianInertialLookVector p0 = orb->ci_look_vector(t2.value(), sl);
  CartesianInertialLookVector p1 = orb->ci_look_vector(t2.value() + eps, sl);
  Array<double, 2> jac_fd(3, 1);
  jac_fd(0, 0) = (p1.look_vector[0] - p0.look_vector[0]) / eps;
  jac_fd(1, 0) = (p1.look_vector[1] - p0.look_vector[1]) / eps;
  jac_fd(2, 0) = (p1.look_vector[2] - p0.look_vector[2]) / eps;
  Array<double, 2> jac_calc(3, 1);
  CartesianInertialLookVectorWithDerivative p2 = orb->ci_look_vector(t2, sl_wd);
  jac_calc(0, Range::all()) = p2.look_vector[0].gradient();
  jac_calc(1, Range::all()) = p2.look_vector[1].gradient();
  jac_calc(2, Range::all()) = p2.look_vector[2].gradient();
  BOOST_CHECK_MATRIX_CLOSE_TOL(jac_fd, jac_calc, 0.1);
}

BOOST_AUTO_TEST_CASE(derivative_cf_look)
{
  // Skip, we don't have this implemented. Not a high priority, we
  // aren't using SpotOrbit. But if this becomes an issue it wouldn't
  // be a lot of work to implement this.
  return;
  TimeWithDerivative t2 =
      TimeWithDerivative::time_pgs(AutoDerivative<double>(t.pgs(), 0, 1));
  double eps = 1e-3;
  SimpleCamera cam;
  ScLookVector sl = cam.sc_look_vector(FrameCoordinate(0, 0), 0);
  ScLookVectorWithDerivative sl_wd = cam.sc_look_vector_with_derivative(
      FrameCoordinateWithDerivative(0, 0), 0);
  CartesianFixedLookVector p0 = orb->cf_look_vector(t2.value(), sl);
  CartesianFixedLookVector p1 = orb->cf_look_vector(t2.value() + eps, sl);
  Array<double, 2> jac_fd(3, 1);
  jac_fd(0, 0) = (p1.look_vector[0] - p0.look_vector[0]) / eps;
  jac_fd(1, 0) = (p1.look_vector[1] - p0.look_vector[1]) / eps;
  jac_fd(2, 0) = (p1.look_vector[2] - p0.look_vector[2]) / eps;
  Array<double, 2> jac_calc(3, 1);
  CartesianFixedLookVectorWithDerivative p2 = orb->cf_look_vector(t2, sl_wd);
  jac_calc(0, Range::all()) = p2.look_vector[0].gradient();
  jac_calc(1, Range::all()) = p2.look_vector[1].gradient();
  jac_calc(2, Range::all()) = p2.look_vector[2].gradient();
  BOOST_CHECK_MATRIX_CLOSE_TOL(jac_fd, jac_calc, 0.1);
}

BOOST_AUTO_TEST_CASE(derivative_sc_look1)
{
  // Skip, we don't have this implemented. Not a high priority, we
  // aren't using SpotOrbit. But if this becomes an issue it wouldn't
  // be a lot of work to implement this.
  return;
  TimeWithDerivative t2 =
      TimeWithDerivative::time_pgs(AutoDerivative<double>(t.pgs(), 0, 1));
  double eps = 1e-3;
  SimpleCamera cam;
  ScLookVector sl = cam.sc_look_vector(FrameCoordinate(0, 0), 0);
  CartesianInertialLookVector clv = orb->ci_look_vector(t2.value(), sl);
  CartesianInertialLookVectorWithDerivative clv_wd(
      clv.look_vector[0], clv.look_vector[1], clv.look_vector[2]);
  ScLookVector p0 = orb->sc_look_vector(t2.value(), clv);
  ScLookVector p1 = orb->sc_look_vector(t2.value() + eps, clv);
  Array<double, 2> jac_fd(3, 1);
  jac_fd(0, 0) = (p1.look_vector[0] - p0.look_vector[0]) / eps;
  jac_fd(1, 0) = (p1.look_vector[1] - p0.look_vector[1]) / eps;
  jac_fd(2, 0) = (p1.look_vector[2] - p0.look_vector[2]) / eps;
  Array<double, 2> jac_calc(3, 1);
  ScLookVectorWithDerivative p2 = orb->sc_look_vector(t2, clv_wd);
  jac_calc(0, Range::all()) = p2.look_vector[0].gradient();
  jac_calc(1, Range::all()) = p2.look_vector[1].gradient();
  jac_calc(2, Range::all()) = p2.look_vector[2].gradient();
  BOOST_CHECK_MATRIX_CLOSE_TOL(jac_fd, jac_calc, 0.1);
}

BOOST_AUTO_TEST_CASE(derivative_sc_look2)
{
  // Skip, we don't have this implemented. Not a high priority, we
  // aren't using SpotOrbit. But if this becomes an issue it wouldn't
  // be a lot of work to implement this.
  return;
  TimeWithDerivative t2 =
      TimeWithDerivative::time_pgs(AutoDerivative<double>(t.pgs(), 0, 1));
  double eps = 1e-3;
  SimpleCamera cam;
  ScLookVector sl = cam.sc_look_vector(FrameCoordinate(0, 0), 0);
  CartesianFixedLookVector clv = orb->cf_look_vector(t2.value(), sl);
  CartesianFixedLookVectorWithDerivative clv_wd(
      clv.look_vector[0], clv.look_vector[1], clv.look_vector[2]);
  ScLookVector p0 = orb->sc_look_vector(t2.value(), clv);
  ScLookVector p1 = orb->sc_look_vector(t2.value() + eps, clv);
  Array<double, 2> jac_fd(3, 1);
  jac_fd(0, 0) = (p1.look_vector[0] - p0.look_vector[0]) / eps;
  jac_fd(1, 0) = (p1.look_vector[1] - p0.look_vector[1]) / eps;
  jac_fd(2, 0) = (p1.look_vector[2] - p0.look_vector[2]) / eps;
  Array<double, 2> jac_calc(3, 1);
  ScLookVectorWithDerivative p2 = orb->sc_look_vector(t2, clv_wd);
  jac_calc(0, Range::all()) = p2.look_vector[0].gradient();
  jac_calc(1, Range::all()) = p2.look_vector[1].gradient();
  jac_calc(2, Range::all()) = p2.look_vector[2].gradient();
  BOOST_CHECK_MATRIX_CLOSE_TOL(jac_fd, jac_calc, 0.1);
}

BOOST_AUTO_TEST_CASE(too_few_points)
{
  // Bug hunt finding 56: no points aborted (front() of an empty vector).
  std::vector<Time> none;
  BOOST_CHECK_THROW(
      SpotOrbit(none, Array<double, 2>(0, 6), none, Array<double, 2>(0, 3)),
      Exception);
  std::vector<Time> one = {tr[0]};
  Array<double, 2> eph(1, 6), ypr(1, 3);
  eph = 0;
  ypr = 0;
  BOOST_CHECK_THROW(SpotOrbit(one, eph, one, ypr), Exception);
}

BOOST_AUTO_TEST_SUITE_END()
