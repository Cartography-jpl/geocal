#include "unit_test_support.h"
#include "datum_geoid96.h"
#include "ecr.h"
#include <boost/filesystem.hpp>
#include <boost/make_shared.hpp>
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
    BOOST_CHECK_CLOSE(d.undulation(Geodetic(34.2, -118.03)), -33.3435, 1e-4);
  } catch(const Exception&) {
    BOOST_WARN_MESSAGE(false, "Skipping DatumGeoid96 test, data wasn't found");
    // Don't worry if we can't find the data.
  }
}

namespace {
// Make a small synthetic version of the EGM96 file: whole globe,
// 1 degree pixels, values are 100 * undulation so heights are bilinear.
// undulation(lat, lon) = 0.01 * (2 * lat + 4 * lon), which is an integer
// at the pixel centers. Longitude in the file runs from 0 to 360.
std::string make_geoid_file()
{
  boost::filesystem::create_directories("test_out");
  std::string fname = "test_out/synthetic_geoid.hlf";
  MapInfo mi(boost::make_shared<GeodeticConverter>(), 0, 90, 360, -90, 360,
             180);
  VicarRasterImage out(fname, mi, "HALF");
  for(int i = 0; i < 180; ++i)
    for(int j = 0; j < 360; ++j) {
      double lat = 90 - (i + 0.5);
      double lon = j + 0.5;
      out.write(i, j, (int)round(2 * lat + 4 * lon));
    }
  out.close();
  return fname;
}
}

BOOST_AUTO_TEST_CASE(synthetic_file)
{
  if(!VicarFile::vicar_available())
    return;
  std::string fname = make_geoid_file();
  DatumGeoid96 d(fname);
  BOOST_CHECK_EQUAL(d.file_name(), fname);
  // Pixel values are integers (the real file has units of cm, so scaled
  // by 0.01), so bilinear interpolation is exact between pixel centers.
  // Point lat=30.25, lon=100.75: value = 60.5 + 403 = 463.5 -> 4.635
  BOOST_CHECK_CLOSE(d.undulation(Geodetic(30.25, 100.75)), 0.01 * 463.5, 1e-6);
  // The GroundCoordinate version agrees
  Ecr e(Geodetic(30.25, 100.75, 0));
  BOOST_CHECK_CLOSE(d.undulation(e), d.undulation(Geodetic(30.25, 100.75)),
                    1e-8);
  // Before the first sample (just past the dateline), the sample is
  // clamped to the first pixel center, lon 0.5
  BOOST_CHECK_CLOSE(d.undulation(Geodetic(30.5, 0.2)),
                    0.01 * (2 * 30.5 + 4 * 0.5), 1e-4);
  std::ostringstream os;
  os << d;
  BOOST_CHECK(os.str().find("Geoid 96 Datum") != std::string::npos);
  BOOST_CHECK(os.str().find(fname) != std::string::npos);
  BOOST_CHECK_THROW(DatumGeoid96("test_out/no_such_geoid.hlf"), VicarException);
  // No file name and no environment variable
  char* old = getenv("AFIDS_VDEV_DATA");
  std::string saved = old ? old : "";
  unsetenv("AFIDS_VDEV_DATA");
  BOOST_CHECK_THROW(DatumGeoid96(), Exception);
  if(old)
    setenv("AFIDS_VDEV_DATA", saved.c_str(), 1);
  if(have_serialize_supported()) {
    boost::shared_ptr<Datum> dp(new DatumGeoid96(fname));
    boost::shared_ptr<Datum> dr =
        serialize_read_string<Datum>(serialize_write_string(dp));
    BOOST_CHECK_CLOSE(dr->undulation(Geodetic(30.25, 100.75)), 0.01 * 463.5,
                      1e-6);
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
  boost::shared_ptr<Datum> datumr = serialize_read_string<Datum>(d);

  BOOST_CHECK_CLOSE(datumr->undulation(Geodetic(34.2, -118.03)), -33.3435,
                    1e-4);
}

BOOST_AUTO_TEST_SUITE_END()
