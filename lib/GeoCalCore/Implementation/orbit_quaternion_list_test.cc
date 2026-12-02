#include <memory>
#include "unit_test_support.h"
#include "orbit_quaternion_list.h"
#include "aircraft_orbit_data.h"
#include "time_table.h"
#include "geodetic.h"
#include "ecr.h"
#include "orbit_quaternion_list_offset.h"
#include <atomic>
#include <latch>
#include <thread>
#include <vector>

using namespace GeoCal;
using namespace blitz;

class OrbitQuaternionListLazyTest : public OrbitQuaternionList {
public:
  OrbitQuaternionListLazyTest()
  {
    std::shared_ptr<QuaternionOrbitData> null;
    Time t1 = Time::time_pgs(100.0);
    Time t2 = Time::time_pgs(102.0);
    Geodetic p1(10, 20, 200);
    Geodetic p2(12, 22, 400);
    od1 = std::make_shared<AircraftOrbitData>(t1, p1, t2, p2, 10, 20, 30);
    od2 = std::make_shared<AircraftOrbitData>(t2, p2, t1, p1, 20, 30, 20);
    orbit_data_map[t1] = null;
    orbit_data_map[t2] = null;
    initialize();
  }
  std::shared_ptr<QuaternionOrbitData> orbit_data_create(Time T) const override
  {
    if(fabs(T - od1->time()) < 1e-4)
      return od1;
    else
      return od2;
  }
private:
  std::shared_ptr<QuaternionOrbitData> od1, od2;
};

class OrbitQuaternionListFixture : public GlobalFixture {
public:
  OrbitQuaternionListFixture()
  {
    Time t1 = Time::time_pgs(100.0);
    Time t2 = Time::time_pgs(102.0);
    Geodetic p1(10, 20, 200);
    Geodetic p2(12, 22, 400);
    od1 = std::make_shared<AircraftOrbitData>(t1, p1, t2, p2, 10, 20, 30);
    od2 = std::make_shared<AircraftOrbitData>(t2, p2, t1, p1, 20, 30, 20);
    std::vector<std::shared_ptr<QuaternionOrbitData>> v;
    v.emplace_back(od2);
    v.emplace_back(od1);
    orb = std::make_shared<OrbitQuaternionList>(v);
    t = Time::time_pgs(101);
    orb_lazy = std::make_shared<OrbitQuaternionListLazyTest>();
  }
  std::shared_ptr<OrbitQuaternionList> orb;
  std::shared_ptr<OrbitQuaternionList> orb_lazy;
  std::shared_ptr<AircraftOrbitData> od1, od2;
  Time t;
};

BOOST_FIXTURE_TEST_SUITE(orbit_quaternion_list, OrbitQuaternionListFixture)

BOOST_AUTO_TEST_CASE(basic)
{
  BOOST_CHECK_CLOSE(orb->min_time().pgs(), 100.0, 1e-6);
  BOOST_CHECK_CLOSE(orb->max_time().pgs(), 102.0, 1e-6);
  BOOST_CHECK(distance(*orb->orbit_data(Time::time_pgs(100.0))->position_cf(),
                       od1->position_geodetic()) < 10);
  Geodetic g1(*orb->orbit_data(Time::time_pgs(101.999))->position_cf());
  BOOST_CHECK(
      distance(*orb->orbit_data(Time::time_pgs(101.99999))->position_cf(),
               od2->position_geodetic()) < 10);
  Geodetic g2(*orb->orbit_data(Time::time_pgs(101))->position_cf());
  BOOST_CHECK_CLOSE(
      orb->orbit_data(Time::time_pgs(101))->position_cf()->latitude(), 11.0,
      1.0);
  BOOST_CHECK_CLOSE(
      orb->orbit_data(Time::time_pgs(101))->position_cf()->longitude(), 21.0,
      1.0);

  BOOST_CHECK_CLOSE(orb_lazy->min_time().pgs(), 100.0, 1e-6);
  BOOST_CHECK_CLOSE(orb_lazy->max_time().pgs(), 102.0, 1e-6);
  BOOST_CHECK(
      distance(*orb_lazy->orbit_data(Time::time_pgs(100.0))->position_cf(),
               od1->position_geodetic()) < 10);
  g1 = Geodetic(*orb_lazy->orbit_data(Time::time_pgs(101.999))->position_cf());
  BOOST_CHECK(
      distance(*orb_lazy->orbit_data(Time::time_pgs(101.99999))->position_cf(),
               od2->position_geodetic()) < 10);
  g2 = Geodetic(*orb_lazy->orbit_data(Time::time_pgs(101))->position_cf());
  BOOST_CHECK_CLOSE(
      orb_lazy->orbit_data(Time::time_pgs(101))->position_cf()->latitude(),
      11.0, 1.0);
  BOOST_CHECK_CLOSE(
      orb_lazy->orbit_data(Time::time_pgs(101))->position_cf()->longitude(),
      21.0, 1.0);
}

BOOST_AUTO_TEST_CASE(sc_look_vector_overloads)
{
  // P16 S44: Orbit's sc_look_vector(Time, CartesianFixed, Refraction,
  // VelocityAberration) is reachable on an OrbitQuaternionList (the using
  // declaration), called with its refraction argument, and agrees with
  // OrbitQuaternionList's own sc_look_vector(Time, CartesianFixed). (A call
  // with just the two arguments is ambiguous between the two; name the
  // override with a member pointer, as below.)
  Geodetic g(11, 21, 0);
  Ecr pt(g);
  ScLookVector (OrbitQuaternionList::*slv)(Time, const CartesianFixed&) const =
      &OrbitQuaternionList::sc_look_vector;
  ScLookVector s1 = (orb.get()->*slv)(t, pt);
  ScLookVector s2 = orb->sc_look_vector(t, pt, std::shared_ptr<Refraction>());
  for(std::size_t i = 0; i < 3; ++i)
    BOOST_CHECK_CLOSE(s1.direction()[i], s2.direction()[i], 1e-6);
}

BOOST_AUTO_TEST_CASE(one_point)
{
  // Bug hunt finding 102 (K8): a list of one point gives that point at
  // its time (it raised "orbit_data_create not implemented").
  std::vector<std::shared_ptr<QuaternionOrbitData>> v;
  v.emplace_back(od1);
  OrbitQuaternionList orb1(v);
  Time t1 = od1->time();
  BOOST_CHECK(distance(*orb1.orbit_data(t1)->position_cf(),
                       *od1->position_cf()) < 1e-6);
  BOOST_CHECK(distance(*orb1.position_cf(t1), *od1->position_cf()) < 1e-6);
  std::shared_ptr<OrbitData> odd = orb1.orbit_data(TimeWithDerivative(t1));
  BOOST_CHECK(distance(*odd->position_cf(), *od1->position_cf()) < 1e-6);
  // sc_look_vector(Time, const CartesianFixed&) is ambiguous with
  // Orbit's (refraction and aberration defaulted), so name it
  ScLookVector (OrbitQuaternionList::*slv)(Time, const CartesianFixed&) const =
      &OrbitQuaternionList::sc_look_vector;
  ScLookVector lv1 = (orb1.*slv)(t1, *od2->position_cf());
  ScLookVector lv2 = od1->sc_look_vector(
      CartesianFixedLookVector(*od1->position_cf(), *od2->position_cf()));
  for(std::size_t i = 0; i < 3; ++i)
    BOOST_CHECK_CLOSE(lv1.look_vector[i], lv2.look_vector[i], 1e-8);
  // Only at its time, even with the range widened
  orb1.set_max_time(t1 + 1.0);
  BOOST_CHECK_THROW(orb1.orbit_data(t1 + 0.5), Exception);
  BOOST_CHECK_THROW(orb1.orbit_data(TimeWithDerivative(t1 + 0.5)), Exception);
}

BOOST_AUTO_TEST_CASE(derivative_ci)
{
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

BOOST_AUTO_TEST_CASE(serialization)
{
  if(!have_serialize_supported())
    return;
  std::string d = serialize_write_string(orb);
  if(false)
    std::cerr << d;
  std::shared_ptr<OrbitQuaternionList> orbr =
      serialize_read_string<OrbitQuaternionList>(d);
  BOOST_CHECK_CLOSE(orbr->min_time().pgs(), 100.0, 1e-6);
  BOOST_CHECK_CLOSE(orbr->max_time().pgs(), 102.0, 1e-6);
  BOOST_CHECK(distance(*orbr->orbit_data(Time::time_pgs(100.0))->position_cf(),
                       od1->position_geodetic()) < 10);
}

BOOST_AUTO_TEST_CASE(list_accessors)
{
  BOOST_CHECK_EQUAL(orb->quaternion_orbit_data_size(), 2);
  std::vector<std::shared_ptr<QuaternionOrbitData>> v =
      orb->quaternion_orbit_data();
  BOOST_REQUIRE_EQUAL(static_cast<int>(v.size()), 2);
  // Sorted by time, even though we passed them in reverse order
  BOOST_CHECK(v[0] == od1);
  BOOST_CHECK(v[1] == od2);
  BOOST_CHECK(orb->quaternion_orbit_data_i(0) == od1);
  BOOST_CHECK(orb->quaternion_orbit_data_i(1) == od2);
  BOOST_CHECK_THROW(orb->quaternion_orbit_data_i(2), Exception);
  BOOST_CHECK_THROW(orb->quaternion_orbit_data_i(-1), Exception);
  std::vector<std::shared_ptr<Time>> tv = orb->quaternion_orbit_data_time();
  BOOST_REQUIRE_EQUAL(static_cast<int>(tv.size()), 2);
  BOOST_CHECK_SMALL(*tv[0] - Time::time_pgs(100.0), 1e-8);
  BOOST_CHECK_SMALL(*tv[1] - Time::time_pgs(102.0), 1e-8);
  std::ostringstream os;
  os << *orb;
  BOOST_CHECK(os.str().contains("OrbitQuaternionList"));
  BOOST_CHECK(os.str().contains("Number points: 2"));
  // Lazy orbit, accessing a point calculates it
  std::shared_ptr<QuaternionOrbitData> lz =
      orb_lazy->quaternion_orbit_data_i(1);
  BOOST_REQUIRE(lz);
  BOOST_CHECK_SMALL(lz->time() - Time::time_pgs(102.0), 1e-8);
}

BOOST_AUTO_TEST_CASE(interpolation_at_points_and_range)
{
  // At the points we get the data back
  for(int i = 0; i < 3; ++i) {
    std::shared_ptr<QuaternionOrbitData> o1 =
        std::dynamic_pointer_cast<QuaternionOrbitData>(
            orb->orbit_data(Time::time_pgs(100.0)));
    BOOST_CHECK_SMALL(distance(*o1->position_cf(), *od1->position_cf()), 1e-4);
    BOOST_CHECK_SMALL(boost::math::abs(o1->sc_to_cf() - od1->sc_to_cf()), 1e-9);
  }
  std::shared_ptr<QuaternionOrbitData> o2 =
      std::dynamic_pointer_cast<QuaternionOrbitData>(
          orb->orbit_data(Time::time_pgs(102.0)));
  BOOST_CHECK_SMALL(distance(*o2->position_cf(), *od2->position_cf()), 1e-4);
  // Outside of the range we have no data
  BOOST_CHECK_THROW(orb->orbit_data(Time::time_pgs(99.0)), Exception);
  BOOST_CHECK_THROW(orb->orbit_data(Time::time_pgs(103.0)), Exception);
  BOOST_CHECK_THROW(orb->orbit_data(TimeWithDerivative(Time::time_pgs(103.0))),
                    Exception);
  // The range can be extended, and then we extrapolate from the last two
  // points
  orb->set_max_time(Time::time_pgs(102.5));
  orb->set_min_time(Time::time_pgs(99.5));
  BOOST_CHECK_SMALL(orb->max_time() - Time::time_pgs(102.5), 1e-8);
  BOOST_CHECK_SMALL(orb->min_time() - Time::time_pgs(99.5), 1e-8);
  std::shared_ptr<OrbitData> oe = orb->orbit_data(Time::time_pgs(102.4));
  BOOST_CHECK_SMALL(oe->time() - Time::time_pgs(102.4), 1e-8);
  std::shared_ptr<OrbitData> oe2 = orb->orbit_data(Time::time_pgs(99.6));
  BOOST_CHECK_SMALL(oe2->time() - Time::time_pgs(99.6), 1e-8);
  // The extrapolation continues the trend of the closest two points: the
  // time is just beyond the end, so the position should be near the last
  // point (speeds are about 150 km/s in this contrived data, so use 0.4 s
  // to scale)
  double d = distance(*oe->position_cf(), *od2->position_cf());
  BOOST_CHECK(d > 0 && d < 0.4 * 3.0e5);
  BOOST_CHECK_THROW(orb->orbit_data(Time::time_pgs(103.0)), Exception);
}

// The position_cf override must agree with orbit_data(T)->position_cf(). It
// used to use the velocity at the first point of the interval for both end
// points of the interpolation.
BOOST_AUTO_TEST_CASE(position_cf_consistent_with_orbit_data)
{
  // Need the two points to have different velocities, otherwise this isn't
  // sensitive to the problem.
  Time t1 = Time::time_pgs(100.0);
  Time t2 = Time::time_pgs(102.0);
  std::vector<std::shared_ptr<QuaternionOrbitData>> v;
  v.emplace_back(std::make_shared<AircraftOrbitData>(
      t1, Geodetic(10, 20, 200), t1 + 1.0, Geodetic(10.001, 20, 200), 10, 20,
      30));
  v.emplace_back(std::make_shared<AircraftOrbitData>(
      t2, Geodetic(12, 22, 400), t2 + 1.0, Geodetic(12, 22.01, 400), 10, 20,
      30));
  OrbitQuaternionList o(v);
  Time tm = Time::time_pgs(101.0);
  BOOST_CHECK_SMALL(
      distance(*o.position_cf(tm), *o.orbit_data(tm)->position_cf()), 1e-3);
}

BOOST_AUTO_TEST_CASE(sc_look_vector_consistent)
{
  // The sc_look_vector override should agree with using the orbit data
  Time tm = Time::time_pgs(100.7);
  std::shared_ptr<OrbitData> od = orb->orbit_data(tm);
  Geodetic target(od->position_cf()->latitude() - 0.5,
                  od->position_cf()->longitude() + 0.2, 0.0);
  // Pointer to member, to pick the override (the base class version has
  // extra default arguments, which makes the plain call ambiguous)
  ScLookVector (OrbitQuaternionList::*slv_func)(Time, const CartesianFixed&)
      const = &OrbitQuaternionList::sc_look_vector;
  std::shared_ptr<CartesianFixed> tcf = target.convert_to_cf();
  ScLookVector slv1 = (orb.get()->*slv_func)(tm, *tcf);
  CartesianFixedLookVector lv(*od->position_cf(), *tcf);
  ScLookVector slv2 = od->sc_look_vector(lv);
  for(std::size_t i = 0; i < 3; ++i)
    BOOST_CHECK_SMALL(slv1.look_vector[i] - slv2.look_vector[i], 1e-6);
  // And it round trips through cf_look_vector
  CartesianFixedLookVector lv2 = od->cf_look_vector(slv1);
  for(std::size_t i = 0; i < 3; ++i)
    BOOST_CHECK_SMALL(lv2.look_vector[i] - lv.look_vector[i], 0.05);
}

BOOST_AUTO_TEST_SUITE_END()

BOOST_FIXTURE_TEST_SUITE(orbit_list_cache, GlobalFixture)

BOOST_AUTO_TEST_CASE(basic)
{
  Time t = Time::parse_time("1998-06-30T10:51:28.32Z");
  std::shared_ptr<TimeTable> tt =
      std::make_shared<ConstantSpacingTimeTable>(t, t + 100.0);
  std::shared_ptr<Orbit> orb_underlying =
      std::make_shared<KeplerOrbit>(tt->min_time(), tt->max_time());
  OrbitListCache orb(orb_underlying, tt);
  BOOST_CHECK_CLOSE(orb.min_time().pgs(), orb_underlying->min_time().pgs(),
                    1e-6);
  BOOST_CHECK_CLOSE(orb.max_time().pgs(), orb_underlying->max_time().pgs(),
                    1e-6);
  BOOST_CHECK_CLOSE(orb.position_ci(t)->position[0], -1788501.0, 1e-4);
  BOOST_CHECK_CLOSE(orb.position_ci(t)->position[1], -6854177.0, 1e-4);
  BOOST_CHECK_CLOSE(orb.position_ci(t)->position[2], -16811.0, 1e-3);
}

BOOST_AUTO_TEST_CASE(serialization)
{
  if(!have_serialize_supported())
    return;
  Time t = Time::parse_time("1998-06-30T10:51:28.32Z");
  std::shared_ptr<TimeTable> tt =
      std::make_shared<ConstantSpacingTimeTable>(t, t + 100.0);
  std::shared_ptr<Orbit> orb_underlying =
      std::make_shared<KeplerOrbit>(tt->min_time(), tt->max_time());
  std::shared_ptr<Orbit> orb(new OrbitListCache(orb_underlying, tt));
  std::string d = serialize_write_string(orb);
  if(false)
    std::cerr << d;
  std::shared_ptr<OrbitListCache> orbr =
      serialize_read_string<OrbitListCache>(d);

  BOOST_CHECK_CLOSE(orbr->min_time().pgs(), orb_underlying->min_time().pgs(),
                    1e-6);
  BOOST_CHECK_CLOSE(orbr->max_time().pgs(), orb_underlying->max_time().pgs(),
                    1e-6);
  BOOST_CHECK_CLOSE(orbr->position_ci(t)->position[0], -1788501.0, 1e-4);
  BOOST_CHECK_CLOSE(orbr->position_ci(t)->position[1], -6854177.0, 1e-4);
  BOOST_CHECK_CLOSE(orbr->position_ci(t)->position[2], -16811.0, 1e-3);
}

BOOST_AUTO_TEST_CASE(accuracy_and_cache_reset)
{
  Time t = Time::parse_time("1998-06-30T10:51:28.32Z");
  std::shared_ptr<TimeTable> tt =
      std::make_shared<ConstantSpacingTimeTable>(t, t + 100.0, 1.0);
  std::shared_ptr<Orbit> korb =
      std::make_shared<KeplerOrbit>(tt->min_time(), tt->max_time());
  OrbitListCache orb(korb, tt);
  BOOST_CHECK(orb.orbit_underlying() == korb);
  BOOST_CHECK(orb.time_table() == tt);
  BOOST_CHECK_CLOSE(orb.sample(), 0.0, 1e-8);
  // The cache interpolates between samples that are 1 second apart. The
  // Hermite interpolation using position and velocity is accurate to well
  // under a millimeter for such a smooth orbit.
  for(double dt : {10.0, 10.3, 33.77, 80.5}) {
    std::array<double, 3> p1 = orb.position_ci(t + dt)->position;
    std::array<double, 3> p2 = korb->position_ci(t + dt)->position;
    for(std::size_t i = 0; i < 3; ++i)
      BOOST_CHECK_SMALL(p1[i] - p2[i], 1e-3);
  }
  // The samples are calculated on demand, and thrown away if told the
  // underlying orbit changed. We should get the same answer after
  // a notify_update, calculated again.
  std::array<double, 3> pbefore = orb.position_ci(t + 10.3)->position;
  orb.notify_update();
  std::array<double, 3> pafter = orb.position_ci(t + 10.3)->position;
  for(std::size_t i = 0; i < 3; ++i)
    BOOST_CHECK_SMALL(pbefore[i] - pafter[i], 1e-9);
  // Change the underlying orbit, and tell the cache. Now the cache should
  // match the changed orbit.
  std::shared_ptr<KeplerOrbit> k2 =
      std::make_shared<KeplerOrbit>(tt->min_time(), tt->max_time());
  OrbitListCache orb2(k2, tt);
  std::array<double, 3> p0 = orb2.position_ci(t + 10.3)->position;
  k2->semimajor_axis(k2->semimajor_axis() + 1000.0);
  orb2.notify_update();
  std::array<double, 3> p1 = orb2.position_ci(t + 10.3)->position;
  std::array<double, 3> p2 = k2->position_ci(t + 10.3)->position;
  BOOST_CHECK(fabs(p1[0] - p0[0]) + fabs(p1[1] - p0[1]) > 100.0);
  for(std::size_t i = 0; i < 3; ++i)
    BOOST_CHECK_SMALL(p1[i] - p2[i], 1e-3);
  std::ostringstream os;
  os << orb;
  BOOST_CHECK(os.str().contains("OrbitListCache"));
  BOOST_CHECK(os.str().contains("Sample: 0"));
  BOOST_CHECK(os.str().contains("Underlying orbit"));
}

BOOST_AUTO_TEST_CASE(threads)
{
  // Several threads sharing an OrbitListCache, and an
  // OrbitQuaternionListOffset of it, while their entries are filled in
  // lazily. The threads count what is wrong and we check here
  // (Boost.Test isn't thread safe).
  Time t = Time::parse_time("1998-06-30T10:51:28.32Z");
  std::shared_ptr<TimeTable> tt =
      std::make_shared<ConstantSpacingTimeTable>(t, t + 100.0, 1.0);
  std::shared_ptr<Orbit> korb =
      std::make_shared<KeplerOrbit>(tt->min_time(), tt->max_time());
  blitz::Array<double, 1> off(3);
  off = 10, 20, 30;
  auto shared = std::make_shared<OrbitListCache>(korb, tt);
  const OrbitQuaternionListOffset shared_off(shared, off);
  auto expect = std::make_shared<OrbitListCache>(korb, tt);
  const OrbitQuaternionListOffset expect_off(expect, off);
  const ScLookVector sl(0.01, -0.02, 1.0);
  struct Value {
    std::array<double, 3> pos_ci, look_ci, off_pos_cf, pos_cf;
    bool operator==(const Value&) const = default;
  };
  auto value = [&](const OrbitQuaternionList& Orb,
                   const OrbitQuaternionList& Orb_off, Time T) {
    std::shared_ptr<OrbitData> od = Orb.orbit_data(T);
    return Value{.pos_ci = od->position_ci()->position,
                 .look_ci = od->ci_look_vector(sl).look_vector,
                 .off_pos_cf = Orb_off.orbit_data(T)->position_cf()->position,
                 .pos_cf = Orb.position_cf(T)->position};
  };
  const std::size_t npt = 197;
  auto tpt = [&](std::size_t I) {
    return t + 0.5 + static_cast<double>(I) * 0.5;
  };
  std::vector<Value> expect_value;
  expect_value.reserve(npt);
  for(std::size_t i = 0; i < npt; ++i)
    expect_value.push_back(value(*expect, expect_off, tpt(i)));
  const std::size_t nthread = 4;
  std::atomic<int> nbad{0};
  // Start together, so the first calls overlap.
  std::latch start(static_cast<std::ptrdiff_t>(nthread));
  ThreadErrors errs;
  std::vector<std::thread> workers;
  workers.reserve(nthread);
  for(std::size_t th = 0; th < nthread; ++th)
    workers.emplace_back(errs.wrap([&, th] {
      start.arrive_and_wait();
      // Each thread goes through the times from a different start, so
      // they fill in different entries at once as well as the same ones.
      for(std::size_t j = 0; j < npt; ++j) {
        std::size_t i = (j + th * npt / nthread) % npt;
        if(!(value(*shared, shared_off, tpt(i)) == expect_value[i]))
          ++nbad;
      }
    }));
  for(auto& w : workers)
    w.join();
  errs.rethrow();
  BOOST_CHECK_EQUAL(nbad.load(), 0);
}

BOOST_AUTO_TEST_SUITE_END()
