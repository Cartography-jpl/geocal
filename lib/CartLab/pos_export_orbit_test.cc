#include "unit_test_support.h"
#include <vector>
#include <iomanip>
#include <fstream>
#include <cmath>
#include <array>
#include "pos_export_orbit.h"
using namespace GeoCal;

BOOST_FIXTURE_TEST_SUITE(pos_export_orbit, GlobalFixture)

BOOST_AUTO_TEST_CASE(basic_test)
{
  Time epoch = Time::time_pgs(100);
  PosExportOrbit orb(test_data_dir() + "s251_sbet_subset.txt", epoch);
  BOOST_CHECK_CLOSE(orb.min_time() - epoch, 380430.32656, 1e-4);
  BOOST_CHECK_CLOSE(orb.max_time() - epoch, 380431.99657, 1e-4);
  Time t = epoch + 380431.99158;
  const AircraftOrbitData& od = orb.aircraft_orbit_data(t);
  BOOST_CHECK_CLOSE(od.roll(), 0.080, 1e-2);
  BOOST_CHECK_CLOSE(od.pitch(), 0.183, 1e-2);
  BOOST_CHECK_CLOSE(od.heading(), 271.101, 1e-2);
  BOOST_CHECK(distance(od.position_geodetic(), *orb.position_cf(t)) < 1);
}

BOOST_AUTO_TEST_CASE(nearest_point_and_errors)
{
  Time epoch = Time::time_pgs(100);
  PosExportOrbit orb(test_data_dir() + "s251_sbet_subset.txt", epoch);
  // Values read by eye from the file. Points are 0.005 s apart, and
  // aircraft_orbit_data returns the nearest (it doesn't interpolate)
  // 380430.33656 ... roll 0.078 pitch 0.192 heading 271.104
  // 380430.34156 ... roll 0.079 pitch 0.191 heading 271.103
  const AircraftOrbitData& a = orb.aircraft_orbit_data(epoch + 380430.3386);
  BOOST_CHECK_CLOSE(a.roll(), 0.078, 1e-6);
  BOOST_CHECK_CLOSE(a.pitch(), 0.192, 1e-6);
  BOOST_CHECK_CLOSE(a.heading(), 271.104, 1e-6);
  const AircraftOrbitData& b = orb.aircraft_orbit_data(epoch + 380430.3396);
  BOOST_CHECK_CLOSE(b.roll(), 0.079, 1e-6);
  BOOST_CHECK_CLOSE(b.pitch(), 0.191, 1e-6);
  BOOST_CHECK_CLOSE(b.heading(), 271.103, 1e-6);
  BOOST_CHECK_CLOSE(b.position_geodetic().latitude(), 35.97443318, 1e-8);
  BOOST_CHECK_CLOSE(b.position_geodetic().longitude(), -115.13749165, 1e-8);
  BOOST_CHECK_CLOSE(b.position_geodetic().height_reference_surface(), 711.549,
                    1e-8);
  // At the very first time in the file
  const AircraftOrbitData& c = orb.aircraft_orbit_data(orb.min_time());
  BOOST_CHECK_CLOSE(c.heading(), 271.106, 1e-6);
  // Outside the file
  BOOST_CHECK_THROW(orb.aircraft_orbit_data(orb.min_time() - 1), Exception);
  BOOST_CHECK_THROW(orb.aircraft_orbit_data(orb.max_time() + 1), Exception);
  BOOST_CHECK_THROW(
      PosExportOrbit(test_data_dir() + "no_such_pos_file.txt", epoch),
      Exception);
}

BOOST_AUTO_TEST_CASE(serialization)
{
  if(!have_serialize_supported())
    return;
  Time epoch = Time::time_pgs(100);
  std::shared_ptr<PosExportOrbit> orb(
      new PosExportOrbit(test_data_dir() + "s251_sbet_subset.txt", epoch));
  std::string d = serialize_write_string(orb);
  if(false)
    std::cerr << d;
  std::shared_ptr<PosExportOrbit> orbr =
      serialize_read_string<PosExportOrbit>(d);
  BOOST_CHECK_CLOSE(orbr->min_time() - epoch, 380430.32656, 1e-4);
  BOOST_CHECK_CLOSE(orbr->max_time() - epoch, 380431.99657, 1e-4);
  Time t = epoch + 380431.99158;
  const AircraftOrbitData& od = orbr->aircraft_orbit_data(t);
  BOOST_CHECK_CLOSE(od.roll(), 0.080, 1e-2);
  BOOST_CHECK_CLOSE(od.pitch(), 0.183, 1e-2);
  BOOST_CHECK_CLOSE(od.heading(), 271.101, 1e-2);
  BOOST_CHECK(distance(od.position_geodetic(), *orbr->position_cf(t)) < 1);
}

namespace {
// A small POS export file: a header line, then a line per point of
// time, 4 unused columns, latitude, longitude, height, roll, pitch,
// heading.
void write_pos_file(const std::string& Fname, const std::vector<double>& T,
                    bool Final_newline = true)
{
  std::ofstream f(Fname);
  f << "time lat lon\n" << std::setprecision(12);
  for(std::size_t i = 0; i < T.size(); ++i) {
    if(i > 0)
      f << "\n";
    f << T[i] << " 0 0 0 0 " << 34.0 + 0.001 * static_cast<double>(i)
      << " -118.0 1000.0 0.5 0.5 10.0";
  }
  if(Final_newline)
    f << "\n";
}
} // namespace

BOOST_AUTO_TEST_CASE(first_point_velocity)
{
  // Phase 10 finding 7: the first line was read twice, so the first
  // point's velocity was 0/0. The aircraft is parked at the start of
  // this file, so the velocity is about zero, like the next point's.
  Time epoch = Time::time_pgs(100);
  PosExportOrbit orb(test_data_dir() + "s251_sbet_subset.txt", epoch);
  std::array<double, 3> v0 =
      orb.aircraft_orbit_data(orb.min_time()).velocity_cf();
  std::array<double, 3> v1 =
      orb.aircraft_orbit_data(orb.min_time() + 0.005).velocity_cf();
  for(size_t i = 0; i < 3; ++i) {
    BOOST_CHECK(std::isfinite(v0[i]));
    BOOST_CHECK_SMALL(v0[i] - v1[i], 1e-3);
  }
}

BOOST_AUTO_TEST_CASE(synthetic_file)
{
  Time epoch = Time::time_pgs(100);
  // The last line has no newline: it is still read (finding 7). The
  // first point's velocity is from the interval after it, the same as
  // the second point's. The aircraft moves 0.001 degree north a second.
  write_pos_file("test_out/p.txt", {1.0, 2.0, 3.0}, false);
  PosExportOrbit orb("test_out/p.txt", epoch);
  BOOST_CHECK_CLOSE(orb.max_time() - orb.min_time(), 2.0, 1e-8);
  std::array<double, 3> v0 =
      orb.aircraft_orbit_data(orb.min_time()).velocity_cf();
  std::array<double, 3> v1 =
      orb.aircraft_orbit_data(orb.min_time() + 1.0).velocity_cf();
  double speed = 0;
  for(size_t i = 0; i < 3; ++i) {
    BOOST_CHECK_SMALL(v0[i] - v1[i], 1e-6);
    speed += v0[i] * v0[i];
  }
  BOOST_CHECK_CLOSE(std::sqrt(speed), 110.9, 0.5);
  // Two points at the same time have no velocity
  write_pos_file("test_out/p2.txt", {1.0, 1.0});
  BOOST_CHECK_THROW(PosExportOrbit("test_out/p2.txt", epoch), Exception);
  // One point: this read past the end of the points. The orbit has no
  // time in it (the range is [min_time, max_time)), but is made.
  write_pos_file("test_out/p3.txt", {1.0});
  PosExportOrbit orb3("test_out/p3.txt", epoch);
  BOOST_CHECK_EQUAL(orb3.max_time() - orb3.min_time(), 0.0);
}

BOOST_AUTO_TEST_SUITE_END()
