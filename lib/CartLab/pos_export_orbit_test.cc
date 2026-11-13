#include "unit_test_support.h"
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

BOOST_AUTO_TEST_SUITE_END()

