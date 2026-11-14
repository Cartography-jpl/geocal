#include "unit_test_support.h"
#include "rsm_nitf.h"
#include "rsm_fixture.h"
#include "ecr.h"
#include <boost/make_shared.hpp>
// Boost.Process, set up the way the library uses it.
#include "boost_pcall.h"
using namespace GeoCal;

BOOST_FIXTURE_TEST_SUITE(rsm_nitf, RsmFixtureRadian)
BOOST_AUTO_TEST_CASE(basic_test)
{
  // This test depends on having geocal and python scripts installed,
  // it is really a installcheck test rather than a check test. Check
  // to see if boost_nitf_rsm is in the path, if not then don't run this.
  if(boost::process::v2::environment::find_executable("boost_nitf_rsm").empty())
    return;
  // rsm_write_nitf passes the Rsm to the script as a serialized object.
  if(!have_serialize_supported())
    return;
  // A file name with a space in it (the command used to be split at
  // white space).
  rsm_write_nitf("test_out/rsm out.ntf", rsm);
  boost::shared_ptr<Rsm> rsmr =
      rsm_read_nitf("test_out/rsm out.ntf", Ecr::EARTH_NAIF_CODE);
  // The Rsm read back from the NITF file gives the same answers as the
  // original, to the precision of the TRE text.
  BOOST_REQUIRE(rsmr);
  for(double dlat : {-0.02, -0.01, 0.0})
    for(double dlon : {0.0, 0.04, 0.08})
      for(double h : {500.0, 1017.0, 1500.0}) {
        Geodetic g(gp.latitude() + dlat, gp.longitude() + dlon, h);
        ImageCoordinate ic1, ic2;
        bool ok1, ok2;
        rsm->image_coordinate(g, ic1, ok1);
        rsmr->image_coordinate(g, ic2, ok2);
        BOOST_CHECK(ok1);
        BOOST_CHECK(ok2);
        BOOST_CHECK_SMALL(ic1.line - ic2.line, 1e-3);
        BOOST_CHECK_SMALL(ic1.sample - ic2.sample, 1e-3);
      }
  BOOST_CHECK_EQUAL(rsmr->rsm_id()->min_line(), rsm->rsm_id()->min_line());
  BOOST_CHECK_EQUAL(rsmr->rsm_id()->max_sample(), rsm->rsm_id()->max_sample());
  BOOST_CHECK_EQUAL(rsmr->naif_code(), Ecr::EARTH_NAIF_CODE);
}

BOOST_AUTO_TEST_CASE(failures)
{
  if(boost::process::v2::environment::find_executable("boost_nitf_rsm").empty())
    return;
  // Reading a file that doesn't exist fails
  BOOST_CHECK_THROW(rsm_read_nitf("test_out/does_not_exist.ntf", 399),
                    std::exception);
}

BOOST_AUTO_TEST_SUITE_END()
