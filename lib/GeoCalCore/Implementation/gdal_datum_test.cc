#include "unit_test_support.h"
#include "gdal_datum.h"
#include "geodetic.h"
#include "gdal_raster_image.h"
#include <boost/make_shared.hpp>

using namespace GeoCal;

BOOST_FIXTURE_TEST_SUITE(gdal_datum, GlobalFixture)

BOOST_AUTO_TEST_CASE(basic_test)
{
  std::string fname = test_data_dir() + "egm96.img";
  GdalDatum datum(fname);
  BOOST_CHECK_CLOSE(datum.undulation(Geodetic(40, -100, 0)), -25.0, 1e-4);
}

BOOST_AUTO_TEST_CASE(synthetic_geoid)
{
  // Undulation is linear in lat/lon, bilinear interpolation reproduces it
  MapInfo mi(boost::make_shared<GeodeticConverter>(), 0.0, 90.0, 360.0, -90.0,
             72, 36);
  std::string fname = "test_out/gdal_datum_synth.tif";
  {
    GdalRasterImage img(fname, "GTiff", mi, 1, GdalRasterImage::Float32);
    for(int i = 0; i < 36; ++i)
      for(int j = 0; j < 72; ++j)
        img.write(i, j, 0.1 * (90 - (i + 0.5) * 5) + 0.01 * (j + 0.5) * 5);
  }
  GdalDatum d(fname);
  Geodetic g(20.0, 100.0, 0);
  double expect = 0.1 * 20.0 + 0.01 * 100.0;
  BOOST_CHECK_SMALL(d.undulation(g) - expect, 1e-3);
  // Undulation is what we add to get from ellipsoid to datum height
  BOOST_CHECK_SMALL(d.undulation(Geodetic(-30.5, 10.25, 0)) -
                        (0.1 * -30.5 + 0.01 * 10.25),
                    1e-3);
  BOOST_CHECK(d.print_to_string().find("GDAL Datum") != std::string::npos);
  BOOST_CHECK_THROW(GdalDatum("test_out/gdal_datum_missing.tif"), Exception);
}

BOOST_AUTO_TEST_CASE(serialization)
{
  if(!have_serialize_supported())
    return;
  std::string fname = test_data_dir() + "egm96.img";
  boost::shared_ptr<Datum> datum(new GdalDatum(fname));
  std::string d = serialize_write_string(datum);
  if(false)
    std::cerr << d;
  boost::shared_ptr<GdalDatum> datumr = serialize_read_string<GdalDatum>(d);

  BOOST_CHECK_CLOSE(datumr->undulation(Geodetic(40, -100, 0)), -25.0, 1e-4);
}

BOOST_AUTO_TEST_SUITE_END()
