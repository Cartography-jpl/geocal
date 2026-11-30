#include "unit_test_support.h"
#include "tle_orbit.h"
#include "spice_helper.h"
#include "geodetic.h"
#include <thread>
#include <vector>

using namespace GeoCal;

// TLE comes from http://www.n2yo.com/satellite/?s=25544, and this is
// for ISS
const std::string test_tle =
    "1 25544U 98067A   15299.90708094  .00011146  00000-0  17215-3 0  9995\n"
    "2 25544  51.6444 146.6664 0006740  82.5539   7.0440 15.54629204968532\n";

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

BOOST_FIXTURE_TEST_SUITE(tle_orbit, GlobalFixture)

BOOST_AUTO_TEST_CASE(basic)
{
  if(!SpiceHelper::spice_available()) {
    BOOST_WARN_MESSAGE(
        false, "Not configured to use SPICE library, so skipping Spice tests.");
    return;
  }
  TleOrbit orb(test_tle);
  Time tepoch_expect = Time::parse_time("2015-10-26T21:46:11.793215Z");
  BOOST_CHECK(fabs(orb.epoch() - tepoch_expect) < 1.0);
  Time t = Time::parse_time("2015-10-27T00:05:10Z");
  Geodetic pexpect(-51.75326134, 20.06286501, 425523.669914);
  BOOST_CHECK(distance(*orb.position_cf(t), pexpect) < 1.0);
  BOOST_CHECK_EQUAL(orb.revolution_number_at_epoch(), 96853);
}

BOOST_AUTO_TEST_CASE(derivative_and_print)
{
  if(!SpiceHelper::spice_available()) {
    BOOST_WARN_MESSAGE(
        false, "Not configured to use SPICE library, so skipping Spice tests.");
    return;
  }
  TleOrbit orb(test_tle);
  BOOST_CHECK_EQUAL(orb.tle(), test_tle);
  Time t = Time::parse_time("2015-10-27T00:05:10Z");
  // The derivative version just ignores the derivative
  std::shared_ptr<OrbitData> od1 = orb.orbit_data(t);
  std::shared_ptr<OrbitData> od2 = orb.orbit_data(TimeWithDerivative(t));
  BOOST_CHECK(distance(*od1->position_cf(), *od2->position_cf()) < 1e-6);
  // Position is a low earth orbit
  Geodetic g(*od1->position_cf());
  BOOST_CHECK(g.height_reference_surface() > 300e3 &&
              g.height_reference_surface() < 500e3);
  // Orbital speed is about 7.7 km/s in inertial frame
  std::array<double, 3> v = od1->velocity_ci();
  double sp = sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
  BOOST_CHECK(sp > 7.5e3 && sp < 7.9e3);
  std::ostringstream os;
  os << orb;
  BOOST_CHECK(os.str().contains("25544"));
}

BOOST_AUTO_TEST_CASE(serialization)
{
  if(!SpiceHelper::spice_available()) {
    BOOST_WARN_MESSAGE(
        false, "Not configured to use SPICE library, so skipping Spice tests.");
    return;
  }
  if(!have_serialize_supported())
    return;
  Time t = Time::parse_time("1998-06-30T10:51:28.32Z");
  std::shared_ptr<Orbit> orb(new TleOrbit(test_tle));
  std::string d = serialize_write_string(orb);
  if(false)
    std::cerr << d;
  std::shared_ptr<TleOrbit> orbr = serialize_read_string<TleOrbit>(d);
  BOOST_CHECK_EQUAL(orbr->tle(), test_tle);
}

BOOST_AUTO_TEST_CASE(threads)
{
  // Several threads sharing one TleOrbit: the elements are read the
  // first time while they race, and ev2lin_ (which keeps SAVEd state)
  // runs under the SPICE lock. The threads count what is wrong and we
  // check here (Boost.Test isn't thread safe).
  if(!SpiceHelper::spice_available()) {
    BOOST_WARN_MESSAGE(
        false, "Not configured to use SPICE library, so skipping Spice tests.");
    return;
  }
  Time t0 = Time::parse_time("2015-10-27T00:05:10Z");
  const int ntime = 50;
  std::vector<std::shared_ptr<CartesianInertial>> expect;
  {
    TleOrbit orb(test_tle);
    for(int i = 0; i < ntime; ++i)
      expect.push_back(orb.position_ci(t0 + i * 10.0));
  }
  TleOrbit orb(test_tle);
  const std::size_t nthread = 4;
  std::vector<int> nbad(nthread, 0);
  std::vector<std::thread> workers;
  workers.reserve(nthread);
  for(std::size_t i = 0; i < nthread; ++i)
    workers.emplace_back([&, i] {
      try {
        for(int j = 0; j < ntime; ++j) {
          int k = (j + static_cast<int>(i) * 7) % ntime;
          auto p = orb.position_ci(t0 + k * 10.0);
          const auto& pe = expect[static_cast<std::size_t>(k)]->position;
          for(std::size_t m = 0; m < 3; ++m)
            if(std::abs(p->position[m] - pe[m]) > 1e-6)
              ++nbad[i];
        }
      } catch(...) {
        nbad[i] += 1000;
      }
    });
  for(auto& th : workers)
    th.join();
  for(std::size_t i = 0; i < nthread; ++i)
    BOOST_CHECK_EQUAL(nbad[i], 0);
}

BOOST_AUTO_TEST_CASE(time_derivative)
{
  if(!SpiceHelper::spice_available()) {
    BOOST_WARN_MESSAGE(
        false, "Not configured to use SPICE library, so skipping Spice tests.");
    return;
  }
  TleOrbit orb(test_tle);
  check_time_derivative(orb, Time::parse_time("2015-10-27T00:05:10Z"), false);
}

BOOST_AUTO_TEST_SUITE_END()
