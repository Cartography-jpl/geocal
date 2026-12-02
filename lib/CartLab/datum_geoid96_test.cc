#include "unit_test_support.h"
#include "datum_geoid96.h"
#include "ecr.h"
using namespace GeoCal;

BOOST_FIXTURE_TEST_SUITE(datum_geoid96, GlobalFixture)

BOOST_AUTO_TEST_CASE(basic_test)
{
  if(!VicarFile::vicar_available())
    return;
  try {
    DatumGeoid96 d;
    // We compare this the geoid calculation found at 
    // http://earth-info.nga.mil/nga-bin/gandg-bin/intpt.cgi
    BOOST_CHECK_CLOSE(d.undulation(Geodetic(34.2,-118.03)), -33.3435, 1e-4);
  } catch(const Exception&) {
    BOOST_WARN_MESSAGE(false, "Skipping DatumGeoid96 test, data wasn't found");
    // Don't worry if we can't find the data.
  }
}

BOOST_AUTO_TEST_CASE(poles)
{
  // Bug hunt finding 133: the half line between the first or last line
  // and the pole raised. It takes that line's value now.
  // EGM96 is about +13.6 m at the north pole and -29.5 m at the south
  // pole; this grid is coarse, so a loose check)
  if(!VicarFile::vicar_available())
    return;
  boost::shared_ptr<DatumGeoid96> d;
  try {
    d.reset(new DatumGeoid96());
  } catch(const Exception&) {
    BOOST_WARN_MESSAGE(false, "Skipping DatumGeoid96 test, data wasn't found");
    return;
  }
  for(int i = 0; i < 2; ++i) {
    double lon = (i == 0 ? 0 : 123.4);
    BOOST_CHECK(fabs(d->undulation(Geodetic(90, lon)) - 13.6) < 1.0);
    BOOST_CHECK(fabs(d->undulation(Geodetic(-90, lon)) + 29.5) < 1.0);
    BOOST_CHECK(fabs(d->undulation(Geodetic(89.99, lon)) - 13.6) < 1.0);
    BOOST_CHECK(fabs(d->undulation(Geodetic(-89.99, lon)) + 29.5) < 1.0);
  }
}

BOOST_AUTO_TEST_CASE(datum_dateline)
{
  // Don't normally run, since we might not have the data available
  return;
  if(!VicarFile::vicar_available())
    return;
  DatumGeoid96 d;
  // Point we found that triggered an error in earlier version of
  // DatumGeoid96.
  Ecr pt(-5221153.4541370645, -2243.3630535693374, -3651177.4652836625);
  std::cerr << d.undulation(pt);
}

BOOST_AUTO_TEST_CASE(serialization)
{
  if(!VicarFile::vicar_available())
    return;
  if(!have_serialize_supported())
    return;

  boost::shared_ptr<Datum> datum;
  try {
    datum.reset(new DatumGeoid96());
  } catch(const Exception&) {
    // Don't worry if we can't find the data.
  }
  if(!datum)
    return;
  std::string d = serialize_write_string(datum);
  if(false)
    std::cerr << d;
  boost::shared_ptr<Datum> datumr = 
    serialize_read_string<Datum>(d);

  BOOST_CHECK_CLOSE(datumr->undulation(Geodetic(34.2,-118.03)), -33.3435, 1e-4);
}

BOOST_AUTO_TEST_SUITE_END()


