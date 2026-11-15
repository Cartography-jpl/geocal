#include "geocal_build_config.h"
#include "air_mspi_igc.h"
#include "unit_test_support.h"
#include <iostream>
#include <filesystem>

using namespace GeoCal;
BOOST_FIXTURE_TEST_SUITE(air_mspi_igc, GlobalFixture)

#ifdef HAVE_MSPI_SHARED
namespace {
boost::shared_ptr<AirMspiIgc> chain_igc(const std::string& Dir)
{
  return boost::make_shared<AirMspiIgc>(Dir + "3.master.config",
                                        Dir + "3.nav_gimbal.hdf4",
                                        Dir + "3.l1b1.hdf5", "660-I", Dir);
}
} // namespace
#endif

BOOST_AUTO_TEST_CASE(chain_test)
{
#ifdef HAVE_MSPI_SHARED
  boost::shared_ptr<AirMspiIgc> igc = chain_igc(mspi_test_data_dir());
  // The time table covers L1B1 lines 0 to 7 that have navigation data.
  BOOST_CHECK_EQUAL(igc->number_line(), 8);
  BOOST_CHECK_EQUAL(igc->number_sample(), 1536);
  BOOST_CHECK_EQUAL(igc->band(), 6);
  BOOST_CHECK_EQUAL(igc->title(), "Image");
  boost::shared_ptr<GroundCoordinate> gc =
      igc->ground_coordinate(ImageCoordinate(4, 768));
  Geodetic g(*gc);
  BOOST_CHECK_CLOSE(g.latitude(), 34.60222895, 1e-6);
  BOOST_CHECK_CLOSE(g.longitude(), -118.01454988, 1e-6);
  // Sample spacing is about 18 m, line spacing (the gimbal sweep) about
  // 1.2 km.
  BOOST_CHECK_CLOSE(
      distance(*gc, *igc->ground_coordinate(ImageCoordinate(4, 769))), 17.94,
      0.5);
  BOOST_CHECK_CLOSE(
      distance(*gc, *igc->ground_coordinate(ImageCoordinate(5, 768))), 1164.0,
      0.5);
  // Round trip over the whole image, not just one point. Aircraft data
  // can be multiple valued, so check the ground point we get back as
  // well as the image coordinate. A line is about 1.2 km, so 0.01 line
  // is about 12 m on the ground.
  for(int ln = 0; ln < igc->number_line(); ++ln)
    for(int smp = 0; smp < igc->number_sample(); smp += 64) {
      ImageCoordinate ic(ln, smp);
      boost::shared_ptr<GroundCoordinate> gp = igc->ground_coordinate(ic);
      ImageCoordinate ic2 = igc->image_coordinate(*gp);
      BOOST_CHECK_MESSAGE(fabs(ic2.line - ln) < 0.01 &&
                              fabs(ic2.sample - smp) < 0.01,
                          "Round trip " << ic << " gave " << ic2);
      BOOST_CHECK(distance(*gp, *igc->ground_coordinate(ic2)) < 12.0);
    }
#else
  BOOST_WARN_MESSAGE(false, "Skipping AirMspiIgc test, because we haven't "
                            "build ith MSPI_SHARED support");
#endif
}

BOOST_AUTO_TEST_CASE(serialization)
{
#ifdef HAVE_MSPI_SHARED
  if(!have_serialize_supported())
    return;
  boost::shared_ptr<AirMspiIgc> igc = chain_igc(mspi_test_data_dir());
  std::string d = serialize_write_string(igc);
  if(false)
    std::cerr << d;
  boost::shared_ptr<AirMspiIgc> igcr = serialize_read_string<AirMspiIgc>(d);
  BOOST_CHECK_EQUAL(igcr->number_line(), igc->number_line());
  BOOST_CHECK_EQUAL(igcr->number_sample(), igc->number_sample());
  BOOST_CHECK_EQUAL(igcr->band(), igc->band());
  for(const ImageCoordinate& ic :
      {ImageCoordinate(0, 0), ImageCoordinate(4, 768),
       ImageCoordinate(7, 1535)})
    BOOST_CHECK(distance(*igc->ground_coordinate(ic),
                         *igcr->ground_coordinate(ic)) < 1e-3);
#else
  BOOST_WARN_MESSAGE(false, "Skipping AirMspiIgc test, because we haven't "
                            "build ith MSPI_SHARED support");
#endif
}
BOOST_AUTO_TEST_SUITE_END()
