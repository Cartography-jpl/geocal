#include "unit_test_support.h"
#include "landsat7_panchromatic.h"
#include <filesystem>
#include "geodetic.h"
#include <iostream>
#include <memory>
#include <array>
using namespace GeoCal;

namespace {
// Value of the synthetic data (unit_test_data/landsat7_synthetic, see
// make_tiles.py there), which is exactly linear in lat/lon so bilinear
// interpolation reproduces it. Band 8 has 7580 pixels per degree.
double l7_value(double Lat, double Lon)
{
  const double n = 7580;
  return 20000 + n * (Lon + 80) + n * (Lat - 50);
}
}

BOOST_FIXTURE_TEST_SUITE(landsat7_panchromatic, GlobalFixture)

BOOST_AUTO_TEST_CASE(basic_test)
{
  if(!std::filesystem::is_directory(
         "/data/bank/anc/LANDSAT/LANDSAT7_PANCHROMATIC_15M/database"))
    return;
  Landsat7Panchromatic f(
      "/data/bank/anc/LANDSAT/LANDSAT7_PANCHROMATIC_15M/database");
  // We just found this value empirical, and check that we get the
  // same results back.
  BOOST_CHECK_CLOSE(f.interpolate(f.coordinate(Geodetic(42, -77))), 70.0, 1e-4);
}

BOOST_AUTO_TEST_CASE(serialization)
{
  if(!have_serialize_supported())
    return;
  if(!std::filesystem::is_directory(
         "/data/bank/anc/LANDSAT/LANDSAT7_PANCHROMATIC_15M/database"))
    return;
  std::shared_ptr<RasterImage> img;
  img = std::make_shared<Landsat7Panchromatic>(
      "/data/bank/anc/LANDSAT/LANDSAT7_PANCHROMATIC_15M/database");
  std::string d = serialize_write_string(img);
  if(false)
    std::cerr << d;
  std::shared_ptr<RasterImage> imgr = serialize_read_string<RasterImage>(d);
  BOOST_CHECK_CLOSE(imgr->interpolate(imgr->coordinate(Geodetic(42, -77))),
                    70.0, 1e-4);
}

BOOST_AUTO_TEST_CASE(synthetic_data)
{
  const double n = 7580;
  Landsat7Panchromatic f(test_data_dir() + "landsat7_synthetic");
  BOOST_CHECK_EQUAL(f.directory_base(), test_data_dir() + "landsat7_synthetic");
  // Pixel centers are (i + 1) / n from the corner of the tile n40w80, which
  // is at (45 N, 80 W). Check a raw pixel, which is exact.
  Geodetic g(45 - 2.0 / n, -80 + 3.0 / n);
  ImageCoordinate ic = f.coordinate(g);
  BOOST_CHECK_SMALL(ic.line - round(ic.line), 1e-6);
  BOOST_CHECK_SMALL(ic.sample - round(ic.sample), 1e-6);
  BOOST_CHECK_CLOSE(static_cast<double>(f(static_cast<int>(round(ic.line)),
                                          static_cast<int>(round(ic.sample)))),
                    l7_value(45 - 2.0 / n, -80 + 3.0 / n), 1e-8);
  const auto pts = std::to_array<std::array<double, 2>>(
      {{45 - 1.5 / n, -79.9}, {45 - 2.5 / n, -77.123}, {45 - 2.5 / n, -75.2}});
  for(auto pt : pts)
    BOOST_CHECK_CLOSE(f.interpolate(f.coordinate(Geodetic(pt[0], pt[1]))),
                      l7_value(pt[0], pt[1]), 1e-8);
}

BOOST_AUTO_TEST_CASE(synthetic_cross_longitude_boundary)
{
  const double n = 7580;
  Landsat7Panchromatic f(test_data_dir() + "landsat7_synthetic");
  // n40w80 and n40w75 meet at lon -75.
  for(int i = -3; i <= 4; ++i) {
    double lat = 45 - 1.5 / n;
    double lon = -75 + (i + 0.5) / n;
    BOOST_CHECK_CLOSE(f.interpolate(f.coordinate(Geodetic(lat, lon))),
                      l7_value(lat, lon), 1e-8);
  }
  Geodetic g(45 - 1.5 / n, -70 - 2.5 / n);
  BOOST_CHECK_CLOSE(f.interpolate(f.coordinate(g)),
                    l7_value(45 - 1.5 / n, -70 - 2.5 / n), 1e-8);
}

BOOST_AUTO_TEST_CASE(synthetic_no_coverage)
{
  Landsat7Panchromatic f(test_data_dir() + "landsat7_synthetic");
  // In a tile, but not in the part of it we have data for.
  BOOST_CHECK_THROW(f.interpolate(f.coordinate(Geodetic(42, -77))), Exception);
  // Outside of the area of all the tiles
  BOOST_CHECK_THROW(f.interpolate(f.coordinate(Geodetic(46, -60))), Exception);
  BOOST_CHECK_THROW(Landsat7Panchromatic("test_out/no_landsat_dir"),
                    std::exception);
}

BOOST_AUTO_TEST_CASE(synthetic_serialization)
{
  if(!have_serialize_supported())
    return;
  const double n = 7580;
  std::shared_ptr<RasterImage> img(
      new Landsat7Panchromatic(test_data_dir() + "landsat7_synthetic"));
  std::string d = serialize_write_string(img);
  std::shared_ptr<Landsat7Panchromatic> imgr =
      serialize_read_string<Landsat7Panchromatic>(d);
  BOOST_CHECK_EQUAL(imgr->directory_base(),
                    test_data_dir() + "landsat7_synthetic");
  double lat = 45 - 1.5 / n, lon = -75 + 0.5 / n;
  BOOST_CHECK_CLOSE(imgr->interpolate(imgr->coordinate(Geodetic(lat, lon))),
                    l7_value(lat, lon), 1e-8);
}

BOOST_AUTO_TEST_SUITE_END()
