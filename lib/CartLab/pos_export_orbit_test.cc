#include "unit_test_support.h"
#include <vector>
#include <iomanip>
#include <fstream>
#include <cmath>
#include "pos_export_orbit.h"
using namespace GeoCal;

BOOST_FIXTURE_TEST_SUITE(pos_export_orbit, GlobalFixture)

BOOST_AUTO_TEST_CASE(basic_test)
{
  Time epoch = Time::time_pgs(100);
  PosExportOrbit 
    orb(test_data_dir() + "s251_sbet_subset.txt", epoch);
  BOOST_CHECK_CLOSE(orb.min_time() - epoch, 380430.32656, 1e-4);
  BOOST_CHECK_CLOSE(orb.max_time() - epoch, 380431.99657, 1e-4);
  Time t = epoch + 380431.99158;
  const AircraftOrbitData& od = orb.aircraft_orbit_data(t);
  BOOST_CHECK_CLOSE(od.roll(), 0.080, 1e-2);
  BOOST_CHECK_CLOSE(od.pitch(), 0.183, 1e-2);
  BOOST_CHECK_CLOSE(od.heading(), 271.101, 1e-2);
  BOOST_CHECK(distance(od.position_geodetic(), *orb.position_cf(t)) < 1);
}

BOOST_AUTO_TEST_CASE(serialization)
{
  if(!have_serialize_supported())
    return;
  Time epoch = Time::time_pgs(100);
  boost::shared_ptr<PosExportOrbit> orb
    (new PosExportOrbit(test_data_dir() + "s251_sbet_subset.txt", epoch));
  std::string d = serialize_write_string(orb);
  if(false)
    std::cerr << d;
  boost::shared_ptr<PosExportOrbit> orbr =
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

BOOST_AUTO_TEST_CASE(missing_file)
{
  // A missing file used to loop forever (eof is never set on a stream that
  // failed to open). Backport of the develop_2_0 fix.
  BOOST_CHECK_THROW(PosExportOrbit("test_out/does_not_exist.txt",
				   Time::time_pgs(100)), Exception);
}

namespace {
// A small POS export file: a header line, then a line per point of
// time, 4 unused columns, latitude, longitude, height, roll, pitch,
// heading.
void write_pos_file(const std::string& Fname, const std::vector<double>& T,
                    bool Final_newline = true)
{
  std::ofstream f(Fname.c_str());
  f << "time lat lon\n" << std::setprecision(12);
  for(std::size_t i = 0; i < T.size(); ++i) {
    if(i > 0)
      f << "\n";
    f << T[i] << " 0 0 0 0 " << 34.0 + 0.001 * i
      << " -118.0 1000.0 0.5 0.5 10.0";
  }
  if(Final_newline)
    f << "\n";
}
}

BOOST_AUTO_TEST_CASE(first_point_velocity)
{
  // geocal 2.0 Phase 10 finding 7: the first line was read twice, so the
  // first point's velocity was 0/0. The aircraft is parked at the start
  // of this file, so the velocity is about zero, like the next point's.
  Time epoch = Time::time_pgs(100);
  PosExportOrbit orb(test_data_dir() + "s251_sbet_subset.txt", epoch);
  boost::array<double, 3> v0 =
    orb.aircraft_orbit_data(orb.min_time()).velocity_cf();
  boost::array<double, 3> v1 =
    orb.aircraft_orbit_data(orb.min_time() + 0.005).velocity_cf();
  for(int i = 0; i < 3; ++i) {
    BOOST_CHECK(std::isfinite(v0[i]));
    BOOST_CHECK_SMALL(v0[i] - v1[i], 1e-3);
  }
}

BOOST_AUTO_TEST_CASE(synthetic_file)
{
  Time epoch = Time::time_pgs(100);
  // The last line has no newline: it is still read. The first point's
  // velocity is from the interval after it, the same as the second
  // point's. The aircraft moves 0.001 degree north a second.
  std::vector<double> t;
  t.push_back(1.0); t.push_back(2.0); t.push_back(3.0);
  write_pos_file("test_out/pos_test.txt", t, false);
  PosExportOrbit orb("test_out/pos_test.txt", epoch);
  BOOST_CHECK_CLOSE(orb.max_time() - orb.min_time(), 2.0, 1e-8);
  boost::array<double, 3> v0 =
    orb.aircraft_orbit_data(orb.min_time()).velocity_cf();
  boost::array<double, 3> v1 =
    orb.aircraft_orbit_data(orb.min_time() + 1.0).velocity_cf();
  double speed = 0;
  for(int i = 0; i < 3; ++i) {
    BOOST_CHECK_SMALL(v0[i] - v1[i], 1e-6);
    speed += v0[i] * v0[i];
  }
  BOOST_CHECK_CLOSE(std::sqrt(speed), 110.9, 0.5);
  // Two points at the same time have no velocity
  std::vector<double> t2(2, 1.0);
  write_pos_file("test_out/pos_test2.txt", t2);
  BOOST_CHECK_THROW(PosExportOrbit("test_out/pos_test2.txt", epoch), Exception);
  // One point: this read past the end of the points
  std::vector<double> t3(1, 1.0);
  write_pos_file("test_out/pos_test3.txt", t3);
  PosExportOrbit orb3("test_out/pos_test3.txt", epoch);
  BOOST_CHECK_EQUAL(orb3.max_time() - orb3.min_time(), 0.0);
}

BOOST_AUTO_TEST_SUITE_END()

