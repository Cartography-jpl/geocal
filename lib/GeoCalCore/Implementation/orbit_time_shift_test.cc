#include <memory>
#include "unit_test_support.h"
#include "geocal_build_config.h"
#ifdef HAVE_HDF5
#include "hdf_orbit.h"
#endif
#include "eci_tod.h"
#include "orbit_time_shift.h"
#include "orbit.h"
#include "orbit_quaternion_list.h"
using namespace GeoCal;
using namespace blitz;

class OrbitTimeShiftFixture : public GlobalFixture {
public:
  OrbitTimeShiftFixture()
  {
    std::string fname = test_data_dir() + "sample_orbit.h5";
#ifdef HAVE_HDF5
    orb_orig = std::make_shared<HdfOrbit<EciTod, TimeAcsCreator>>(fname);
#endif
    tshift = 60.0;
    t = Time::time_acs(215077459.472) + tshift;
    if(orb_orig) {
      orb = std::make_shared<OrbitTimeShift>(orb_orig, tshift);
    }
  }
  std::shared_ptr<Orbit> orb_orig;
  std::shared_ptr<OrbitTimeShift> orb;
  double tshift;
  Time t;
};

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

BOOST_FIXTURE_TEST_SUITE(orbit_time_shift, OrbitTimeShiftFixture)

BOOST_AUTO_TEST_CASE(basic)
{
  // Skip test if we don't have HDF5 support
  if(!orb_orig)
    return;
  for(std::size_t i = 0; i < 3; ++i)
    BOOST_CHECK_CLOSE(orb->position_cf(t)->position[i],
                      orb_orig->position_cf(t - tshift)->position[i], 1e-4);
}

BOOST_AUTO_TEST_CASE(serialization)
{
  // Skip test if we don't have HDF5 or serialization support
  if(!orb_orig || !have_serialize_supported())
    return;
  std::string d = serialize_write_string(orb);
  if(false)
    std::cerr << d;
  std::shared_ptr<Orbit> orbr = serialize_read_string<OrbitTimeShift>(d);
  for(std::size_t i = 0; i < 3; ++i)
    BOOST_CHECK_CLOSE(orbr->position_cf(t)->position[i],
                      orb_orig->position_cf(t - tshift)->position[i], 1e-4);
}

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
}

BOOST_AUTO_TEST_CASE(shift_equals_evaluating_at_shifted_time)
{
  std::shared_ptr<Orbit> ok = kepler_orbit();
  Time tk = kepler_time();
  double dt = 3600.5;
  OrbitTimeShift os(ok, dt);
  BOOST_CHECK(os.orbit_original() == ok);
  BOOST_CHECK_CLOSE(os.time_shift(), dt, 1e-10);
  // The valid range is shifted too
  BOOST_CHECK_SMALL(os.min_time() - (ok->min_time() + dt), 1e-6);
  BOOST_CHECK_SMALL(os.max_time() - (ok->max_time() + dt), 1e-6);
  for(double d : {-900.0, 0.0, 123.456, 900.0}) {
    Time local_t = tk + dt + d;
    std::shared_ptr<QuaternionOrbitData> o1 =
        std::dynamic_pointer_cast<QuaternionOrbitData>(os.orbit_data(local_t));
    std::shared_ptr<QuaternionOrbitData> o2 =
        std::dynamic_pointer_cast<QuaternionOrbitData>(ok->orbit_data(tk + d));
    BOOST_REQUIRE(o1 && o2);
    // The orbit data is at the shifted time, but otherwise the same as
    // the underlying orbit data
    BOOST_CHECK_SMALL(o1->time() - local_t, 1e-6);
    for(std::size_t i = 0; i < 3; ++i) {
      BOOST_CHECK_SMALL(o1->position_cf()->position[i] -
                            o2->position_cf()->position[i],
                        1e-6);
      BOOST_CHECK_SMALL(o1->velocity_cf()[i] - o2->velocity_cf()[i], 1e-9);
    }
    BOOST_CHECK_SMALL(boost::math::abs(o1->sc_to_cf() - o2->sc_to_cf()), 1e-12);
    // Same through the Orbit interface
    BOOST_CHECK_SMALL(
        distance(*os.position_cf(local_t), *ok->position_cf(tk + d)), 1e-6);
    // The version with derivative doesn't carry time derivative, but it
    // gives the same values
    std::shared_ptr<QuaternionOrbitData> o3 =
        std::dynamic_pointer_cast<QuaternionOrbitData>(
            os.orbit_data(TimeWithDerivative(local_t)));
    BOOST_CHECK_SMALL(o3->time() - local_t, 1e-6);
    BOOST_CHECK_SMALL(boost::math::abs(o3->sc_to_cf() - o2->sc_to_cf()), 1e-12);
  }
  // A negative shift
  OrbitTimeShift osn(ok, -100.0);
  BOOST_CHECK_SMALL(distance(*osn.position_cf(tk), *ok->position_cf(tk + 100)),
                    1e-6);
}

BOOST_AUTO_TEST_CASE(zero_shift_is_identity)
{
  std::shared_ptr<Orbit> ok = kepler_orbit();
  Time tk = kepler_time();
  OrbitTimeShift os(ok, 0.0);
  BOOST_CHECK_SMALL(
      distance(*os.position_cf(tk + 10), *ok->position_cf(tk + 10)), 1e-6);
}

BOOST_AUTO_TEST_CASE(out_of_range)
{
  std::shared_ptr<Orbit> ok = kepler_orbit();
  Time tk = kepler_time();
  OrbitTimeShift os(ok, 50.0);
  // Underlying orbit only goes to tk + 1000, so shifted orbit stops at
  // tk + 1050 (and starts at tk - 950).
  BOOST_CHECK_NO_THROW(os.orbit_data(tk + 1049));
  BOOST_CHECK_THROW(os.orbit_data(tk + 1051), Exception);
  BOOST_CHECK_THROW(os.orbit_data(tk - 951), Exception);
}

BOOST_AUTO_TEST_CASE(print_and_serialization_kepler)
{
  std::shared_ptr<Orbit> ok = kepler_orbit();
  Time tk = kepler_time();
  auto os = std::make_shared<OrbitTimeShift>(ok, 77.0);
  std::ostringstream oss;
  oss << *os;
  BOOST_CHECK(oss.str().contains("OrbitTimeShift"));
  BOOST_CHECK(oss.str().contains("Time shift: 77"));
  if(!have_serialize_supported())
    return;
  std::string d = serialize_write_string(os);
  std::shared_ptr<OrbitTimeShift> osr =
      serialize_read_string<OrbitTimeShift>(d);
  BOOST_CHECK_CLOSE(osr->time_shift(), 77.0, 1e-10);
  BOOST_CHECK_SMALL(osr->min_time() - os->min_time(), 1e-6);
  BOOST_CHECK_SMALL(osr->max_time() - os->max_time(), 1e-6);
  BOOST_CHECK_SMALL(
      distance(*osr->position_cf(tk + 100), *os->position_cf(tk + 100)), 1e-6);
}

BOOST_AUTO_TEST_CASE(time_derivative)
{
  Time t0 = Time::parse_time("2015-02-03T10:00:00Z");
  auto korb = std::make_shared<KeplerOrbit>(t0 - 1000, t0 + 1000, t0);
  OrbitTimeShift o(korb, 100.0);
  check_time_derivative(o, t0 + 200, true);
}

BOOST_AUTO_TEST_SUITE_END()
