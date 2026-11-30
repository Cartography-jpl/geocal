#include "unit_test_support.h"
#include "orbit_quaternion_list_offset.h"
#include "hdf_orbit.h"
#include "eci_tod.h"
#include "quaternion_camera.h"
#include "geodetic.h"
#include "aircraft_orbit_data.h"
#include <memory>
using namespace GeoCal;
using namespace blitz;

class OrbitQuaternionListOffsetFixture : public GlobalFixture {
public:
  OrbitQuaternionListOffsetFixture()
  {
    std::string fname = test_data_dir() + "sample_orbit.h5";
    blitz::Array<double, 1> pos_off(3);
    pos_off = 10, 20, 30;
    orb = std::make_shared<OrbitQuaternionListOffset>(
        std::make_shared<HdfOrbit<EciTod, TimeAcsCreator>>(fname), pos_off);
    t = Time::time_acs(215077459.472);
  }
  std::shared_ptr<OrbitQuaternionListOffset> orb;
  Time t;
};

class OrbitScCoorOffsetFixture : public GlobalFixture {
public:
  OrbitScCoorOffsetFixture()
  {
    std::string fname = test_data_dir() + "sample_orbit.h5";
    blitz::Array<double, 1> pos_off(3);
    pos_off = 10, 20, 30;
    orb = std::make_shared<OrbitScCoorOffset>(
        std::make_shared<HdfOrbit<EciTod, TimeAcsCreator>>(fname), pos_off);
    t = Time::time_acs(215077459.472);
  }
  std::shared_ptr<OrbitScCoorOffset> orb;
  Time t;
};

BOOST_FIXTURE_TEST_SUITE(orbit_quaternion_list_offset,
                         OrbitQuaternionListOffsetFixture)

BOOST_AUTO_TEST_CASE(basic)
{
  std::shared_ptr<CartesianFixed> p1 = orb->position_cf(t);
  std::shared_ptr<CartesianFixed> p2 = orb->orbit_underlying()->position_cf(t);
  BOOST_CHECK_CLOSE(GeoCal::distance(*p1, *p2),
                    sqrt(10 * 10 + 20 * 20 + 30 * 30), 1e-4);
  CartesianFixedLookVector lv(p1->position[0] - p2->position[0],
                              p1->position[1] - p2->position[1],
                              p1->position[2] - p2->position[2]);
  ScLookVector slv = orb->sc_look_vector(t, lv);
  BOOST_CHECK_CLOSE(slv.look_vector[0], 10, 1e-3);
  BOOST_CHECK_CLOSE(slv.look_vector[1], 20, 1e-3);
  BOOST_CHECK_CLOSE(slv.look_vector[2], 30, 1e-3);
}

BOOST_AUTO_TEST_CASE(serialization)
{
  if(!have_serialize_supported())
    return;
  std::string d = serialize_write_string(orb);
  if(false)
    std::cerr << d;
  std::shared_ptr<Orbit> orbr = serialize_read_string<Orbit>(d);
  BOOST_CHECK(fabs(orb->min_time() - orbr->min_time()) < 1e-3);
  BOOST_CHECK(fabs(orb->max_time() - orbr->max_time()) < 1e-3);
}

namespace {
// OrbitQuaternionListOffset needs an underlying list that creates its data on
// demand (like HdfOrbit does), the base class doesn't.
class LazyAircraftList : public OrbitQuaternionList {
public:
  LazyAircraftList()
  {
    Time t1 = Time::time_pgs(100.0);
    Time t2 = Time::time_pgs(102.0);
    od1 = std::make_shared<AircraftOrbitData>(
        t1, Geodetic(10, 20, 200), t1 + 10.0, Geodetic(10.01, 20, 200), 10, 20,
        30);
    od2 = std::make_shared<AircraftOrbitData>(
        t2, Geodetic(12, 22, 400), t2 + 10.0, Geodetic(12, 22.01, 400), 20, 30,
        20);
    std::shared_ptr<QuaternionOrbitData> null;
    orbit_data_map[t1] = null;
    orbit_data_map[t2] = null;
    initialize();
  }
  std::shared_ptr<QuaternionOrbitData> orbit_data_create(Time T) const override
  {
    return (fabs(T - od1->time()) < 1e-4) ? od1 : od2;
  }

private:
  std::shared_ptr<QuaternionOrbitData> od1, od2;
};

std::shared_ptr<OrbitQuaternionList> aircraft_list()
{
  return std::make_shared<LazyAircraftList>();
}
}

BOOST_AUTO_TEST_CASE(offset_in_spacecraft_coordinates)
{
  std::shared_ptr<OrbitQuaternionList> under = aircraft_list();
  blitz::Array<double, 1> off(3);
  off = 0, 0, 100;
  OrbitQuaternionListOffset o(under, off);
  BOOST_CHECK(o.orbit_underlying() == under);
  BOOST_CHECK_MATRIX_CLOSE_TOL(o.position_offset_sc_coordinate(), off, 1e-12);
  BOOST_CHECK_SMALL(o.min_time() - under->min_time(), 1e-8);
  BOOST_CHECK_SMALL(o.max_time() - under->max_time(), 1e-8);
  BOOST_CHECK_EQUAL(o.quaternion_orbit_data_size(), 2);
  // Between the sample points the offsets (which have different attitudes
  // at each end) are interpolated, so we only get the exact offset at the sample
  // points.
  for(double local_t : {100.0, 102.0}) {
    Time tm = Time::time_pgs(local_t);
    std::shared_ptr<QuaternionOrbitData> d1 =
        std::dynamic_pointer_cast<QuaternionOrbitData>(o.orbit_data(tm));
    std::shared_ptr<QuaternionOrbitData> d2 =
        std::dynamic_pointer_cast<QuaternionOrbitData>(under->orbit_data(tm));
    // Displaced by exactly the offset length
    // (The look vector includes velocity aberration, about 4e-7 here)
    BOOST_CHECK_CLOSE(distance(*d1->position_cf(), *d2->position_cf()), 100.0,
                      1e-3);
    // The displacement is along the spacecraft z axis. This means looking
    // from the old position to the new in spacecraft coordinates gives
    // (0, 0, 100).
    CartesianFixedLookVector lv(*d2->position_cf(), *d1->position_cf());
    ScLookVector slv = d2->sc_look_vector(lv);
    BOOST_CHECK_SMALL(slv.look_vector[0], 1e-2);
    BOOST_CHECK_SMALL(slv.look_vector[1], 1e-2);
    BOOST_CHECK_CLOSE(slv.look_vector[2], 100.0, 1e-3);
    // Attitude is unchanged
    BOOST_CHECK_SMALL(boost::math::abs(d1->sc_to_cf() - d2->sc_to_cf()), 1e-12);
  }
  Time tm = Time::time_pgs(101.0);
  BOOST_CHECK_SMALL(
      distance(*o.position_cf(tm), *under->position_cf(tm)) - 100.0, 5.0);
  std::ostringstream os;
  os << o;
  BOOST_CHECK(os.str().contains("OrbitQuaternionListOffset"));
  BOOST_CHECK(os.str().contains("Position offset: (0, 0, 100)"));
  // Offset has to have 3 elements
  blitz::Array<double, 1> bad(2);
  bad = 1, 2;
  BOOST_CHECK_THROW(OrbitQuaternionListOffset(under, bad), Exception);
}

BOOST_AUTO_TEST_CASE(offset_serialization_keeps_values)
{
  if(!have_serialize_supported())
    return;
  std::string d = serialize_write_string(orb);
  std::shared_ptr<OrbitQuaternionListOffset> orr =
      serialize_read_string<OrbitQuaternionListOffset>(d);
  blitz::Array<double, 1> off(3);
  off = 10, 20, 30;
  BOOST_CHECK_MATRIX_CLOSE_TOL(orr->position_offset_sc_coordinate(), off,
                               1e-12);
  BOOST_CHECK_SMALL(distance(*orr->position_cf(t), *orb->position_cf(t)), 1e-6);
  BOOST_CHECK_SMALL(distance(*orr->orbit_underlying()->position_cf(t),
                             *orb->orbit_underlying()->position_cf(t)),
                    1e-6);
}

BOOST_AUTO_TEST_SUITE_END()

BOOST_FIXTURE_TEST_SUITE(orbit_sc_coord_offset, OrbitScCoorOffsetFixture)

BOOST_AUTO_TEST_CASE(basic)
{
  std::shared_ptr<CartesianFixed> p1 = orb->position_cf(t);
  std::shared_ptr<CartesianFixed> p2 = orb->orbit_underlying()->position_cf(t);
  BOOST_CHECK_CLOSE(GeoCal::distance(*p1, *p2),
                    sqrt(10 * 10 + 20 * 20 + 30 * 30), 1e-2);
  CartesianFixedLookVector lv(p1->position[0] - p2->position[0],
                              p1->position[1] - p2->position[1],
                              p1->position[2] - p2->position[2]);
  ScLookVector slv = orb->sc_look_vector(t, lv);
  BOOST_CHECK_CLOSE(slv.look_vector[0], 10, 2e-2);
  BOOST_CHECK_CLOSE(slv.look_vector[1], 20, 1e-2);
  BOOST_CHECK_CLOSE(slv.look_vector[2], 30, 1e-2);
}

BOOST_AUTO_TEST_CASE(serialization)
{
  if(!have_serialize_supported())
    return;
  std::string d = serialize_write_string(orb);
  if(false)
    std::cerr << d;
  std::shared_ptr<Orbit> orbr = serialize_read_string<Orbit>(d);
  BOOST_CHECK(fabs(orb->min_time() - orbr->min_time()) < 1e-3);
  BOOST_CHECK(fabs(orb->max_time() - orbr->max_time()) < 1e-3);
}

BOOST_AUTO_TEST_SUITE_END()

BOOST_AUTO_TEST_SUITE(orbit_sc_coord_offset_general)

BOOST_AUTO_TEST_CASE(kepler_orbit)
{
  // Inertial based orbit
  std::shared_ptr<Orbit> ko = std::make_shared<KeplerOrbit>();
  blitz::Array<double, 1> off(3);
  off = 30, 0, 40;
  OrbitScCoorOffset o(ko, off);
  BOOST_CHECK(o.orbit_underlying() == ko);
  BOOST_CHECK_MATRIX_CLOSE_TOL(o.position_offset_sc_coordinate(), off, 1e-12);
  Time t = Time::time_pgs(173357492.32 + 3600);
  std::shared_ptr<QuaternionOrbitData> d1 =
      std::dynamic_pointer_cast<QuaternionOrbitData>(o.orbit_data(t));
  std::shared_ptr<QuaternionOrbitData> d2 =
      std::dynamic_pointer_cast<QuaternionOrbitData>(ko->orbit_data(t));
  BOOST_REQUIRE(d1 && d2);
  std::array<double, 3> p1 = d1->position_ci()->position;
  std::array<double, 3> p2 = d2->position_ci()->position;
  double dist = sqrt((p1[0] - p2[0]) * (p1[0] - p2[0]) +
                     (p1[1] - p2[1]) * (p1[1] - p2[1]) +
                     (p1[2] - p2[2]) * (p1[2] - p2[2]));
  // (The look vector includes velocity aberration, about 2.5e-5)
  BOOST_CHECK_CLOSE(dist, 50.0, 1e-2);
  // The derivative version just gives the same
  std::shared_ptr<QuaternionOrbitData> d3 =
      std::dynamic_pointer_cast<QuaternionOrbitData>(
          o.orbit_data(TimeWithDerivative(t)));
  for(std::size_t i = 0; i < 3; ++i)
    BOOST_CHECK_SMALL(d3->position_ci()->position[i] - p1[i], 1e-6);
  std::ostringstream os;
  os << o;
  BOOST_CHECK(os.str().contains("OrbitScCoorOffset"));
  BOOST_CHECK(os.str().contains("Position offset: (30, 0, 40)"));
}

BOOST_AUTO_TEST_SUITE_END()

BOOST_FIXTURE_TEST_SUITE(orbit_sc_coor_offset_derivative, GlobalFixture)

// d position / d time of the derivative form against a central difference
// of the positions (finding 43: the derivative form had no gradient)
namespace {
void check_time_derivative(const Orbit& Orb, const Time& T, bool Use_cf)
{
  TimeWithDerivative td =
      TimeWithDerivative::time_pgs(AutoDerivative<double>(T.pgs(), 0, 1));
  std::shared_ptr<OrbitData> od = Orb.orbit_data(td);
  std::array<AutoDerivative<double>, 3> p =
      Use_cf ? od->position_cf_with_derivative()
             : od->position_ci_with_derivative();
  double h = 0.1;
  std::array<double, 3> pp = Use_cf ? Orb.position_cf(T + h)->position
                                    : Orb.position_ci(T + h)->position;
  std::array<double, 3> pm = Use_cf ? Orb.position_cf(T - h)->position
                                    : Orb.position_ci(T - h)->position;
  for(std::size_t i = 0; i < 3; ++i) {
    BOOST_CHECK(!p[i].is_constant());
    if(!p[i].is_constant())
      BOOST_CHECK(fabs(p[i].gradient()(0) - (pp[i] - pm[i]) / (2 * h)) < 0.1);
  }
}
} // namespace

BOOST_AUTO_TEST_CASE(time_derivative)
{
  Time t0 = Time::parse_time("2015-02-03T10:00:00Z");
  auto korb = std::make_shared<KeplerOrbit>(t0 - 1000, t0 + 1000, t0);
  blitz::Array<double, 1> off(3);
  off = 1, 2, 3;
  OrbitScCoorOffset o(korb, off);
  check_time_derivative(o, t0 + 200, false);
}

BOOST_AUTO_TEST_SUITE_END()
