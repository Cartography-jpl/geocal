#include "unit_test_support.h"
#include "landsat7_global.h"
#include "vicar_file.h"
#include "geodetic.h"
#include <filesystem>
#include <iostream>
#include <memory>
#include <array>
using namespace GeoCal;

namespace {
// Value of the synthetic data (unit_test_data/landsat7_synthetic, see
// make_tiles.py there), which is exactly linear in lat/lon so bilinear
// interpolation reproduces it. Band 62 has 1895 pixels per degree.
double l7_value(double Lat, double Lon)
{
  const double n = 1895;
  return 20000 + n * (Lon + 80) + n * (Lat - 50);
}
}

BOOST_FIXTURE_TEST_SUITE(landsat7_global, GlobalFixture)

BOOST_AUTO_TEST_CASE(basic_test)
{
  if(!VicarFile::vicar_available())
    return;
  if(!std::filesystem::is_directory("/raid22/band62_VICAR"))
    return;
  Landsat7Global f("/raid22", Landsat7Global::BAND62);
  // We just found this value empirical, and check that we get the
  // same results back.
  BOOST_CHECK_CLOSE(f.interpolate(f.coordinate(Geodetic(42, -77))), 136.0,
                    1e-4);
}

BOOST_AUTO_TEST_CASE(create_subset_file)
{
  if(!VicarFile::vicar_available())
    return;
  if(!std::filesystem::is_directory("/raid22/band62_VICAR"))
    return;
  Landsat7Global f("/raid22", Landsat7Global::BAND62);
  std::vector<std::shared_ptr<GroundCoordinate>> pt;
  pt.emplace_back(std::make_shared<Geodetic>(64.9, 69.9));
  pt.emplace_back(std::make_shared<Geodetic>(65.1, 70.1));
  auto msub = std::make_shared<MapInfo>(f.map_info().cover(pt));
  std::vector<std::shared_ptr<GroundCoordinate>> pt2;
  //f.create_subset_file("subset_file.img", "VICAR", pt2, msub, "", "", 0, true);
  f.create_subset_file("subset_file.img", "VICAR", pt2, msub);
}

BOOST_AUTO_TEST_CASE(create_subset_file_dateline)
{
  if(!VicarFile::vicar_available())
    return;
  if(!std::filesystem::is_directory("/raid22/band62_VICAR"))
    return;
  Landsat7Global f("/raid22", Landsat7Global::BAND62);
  f.change_to_geodetic360();
  std::vector<std::shared_ptr<GroundCoordinate>> pt;
  pt.emplace_back(std::make_shared<Geodetic360>(64.9, 179.9));
  pt.emplace_back(std::make_shared<Geodetic360>(65.1, 180.1));
  auto msub = std::make_shared<MapInfo>(f.map_info().cover(pt));
  std::vector<std::shared_ptr<GroundCoordinate>> pt2;
  //f.create_subset_file("subset_file_dateline.img", "VICAR", pt2, msub, "", "", 0, true);
  f.create_subset_file("subset_file_dateline.img", "VICAR", pt2, msub);
}

BOOST_AUTO_TEST_CASE(serialization)
{
  if(!VicarFile::vicar_available())
    return;
  if(!have_serialize_supported())
    return;
  if(!std::filesystem::is_directory("/raid22/band62_VICAR"))
    return;
  std::shared_ptr<RasterImage> img;
  img = std::make_shared<Landsat7Global>("/raid22", Landsat7Global::BAND62);
  std::string d = serialize_write_string(img);
  if(false)
    std::cerr << d;
  std::shared_ptr<RasterImage> imgr = serialize_read_string<RasterImage>(d);
  BOOST_CHECK_CLOSE(imgr->interpolate(imgr->coordinate(Geodetic(42, -77))), 136,
                    1e-4);
}

BOOST_AUTO_TEST_CASE(synthetic_data)
{
  const double n = 1895;
  Landsat7Global f(test_data_dir() + "landsat7_synthetic",
                   Landsat7Global::BAND62);
  BOOST_CHECK_EQUAL(f.band(), Landsat7Global::BAND62);
  BOOST_CHECK_EQUAL(f.directory_base(),
                    test_data_dir() + "landsat7_synthetic/band62_VICAR");
  // Pixel centers are (i + 1) / n from the corner of the tile n40w80, which
  // is at (45 N, 80 W). Check a raw pixel, which is exact.
  Geodetic g(45 - 2.0 / n, -80 + 3.0 / n);
  ImageCoordinate ic = f.coordinate(g);
  BOOST_CHECK_SMALL(ic.line - round(ic.line), 1e-6);
  BOOST_CHECK_SMALL(ic.sample - round(ic.sample), 1e-6);
  BOOST_CHECK_CLOSE(static_cast<double>(f(static_cast<int>(round(ic.line)),
                                          static_cast<int>(round(ic.sample)))),
                    l7_value(45 - 2.0 / n, -80 + 3.0 / n), 1e-8);
  // Interpolated values inside the first tile
  const auto pts = std::to_array<std::array<double, 2>>(
      {{45 - 1.5 / n, -79.9}, {45 - 2.5 / n, -77.123}, {45 - 2.5 / n, -75.2}});
  for(auto pt : pts)
    BOOST_CHECK_CLOSE(f.interpolate(f.coordinate(Geodetic(pt[0], pt[1]))),
                      l7_value(pt[0], pt[1]), 1e-8);
}

BOOST_AUTO_TEST_CASE(synthetic_cross_longitude_boundary)
{
  const double n = 1895;
  Landsat7Global f(test_data_dir() + "landsat7_synthetic",
                   Landsat7Global::BAND62);
  // n40w80 and n40w75 meet at lon -75.
  for(int i = -3; i <= 4; ++i) {
    double lat = 45 - 1.5 / n;
    double lon = -75 + (i + 0.5) / n;
    BOOST_CHECK_CLOSE(f.interpolate(f.coordinate(Geodetic(lat, lon))),
                      l7_value(lat, lon), 1e-8);
  }
  // And the far side of the east tile
  Geodetic g(45 - 1.5 / n, -70 - 2.5 / n);
  BOOST_CHECK_CLOSE(f.interpolate(f.coordinate(g)),
                    l7_value(45 - 1.5 / n, -70 - 2.5 / n), 1e-8);
}

BOOST_AUTO_TEST_CASE(synthetic_cross_latitude_boundary)
{
  const double n = 1895;
  Landsat7Global f(test_data_dir() + "landsat7_synthetic",
                   Landsat7Global::BAND62);
  // n45w80 and n40w80 meet at lat 45. The north tile only has the first
  // few samples
  for(int i = -4; i <= 3; ++i) {
    double lat = 45 + (i + 0.5) / n;
    double lon = -80 + 2.5 / n;
    BOOST_CHECK_CLOSE(f.interpolate(f.coordinate(Geodetic(lat, lon))),
                      l7_value(lat, lon), 1e-8);
  }
}

BOOST_AUTO_TEST_CASE(synthetic_no_coverage)
{
  const double n = 1895;
  Landsat7Global f(test_data_dir() + "landsat7_synthetic",
                   Landsat7Global::BAND62);
  // In a tile, but not in the part of it we have data for.
  BOOST_CHECK_THROW(f.interpolate(f.coordinate(Geodetic(42, -77))), Exception);
  // Where there isn't a tile at all.
  BOOST_CHECK_THROW(f.interpolate(f.coordinate(Geodetic(46, -60))), Exception);
  // Band without a directory
  const auto others = std::to_array<Landsat7Global::Band>(
      {Landsat7Global::BAND1, Landsat7Global::BAND2, Landsat7Global::BAND3,
       Landsat7Global::BAND4, Landsat7Global::BAND5, Landsat7Global::BAND61,
       Landsat7Global::BAND7, Landsat7Global::BAND8});
  for(auto b : others)
    BOOST_CHECK_THROW(Landsat7Global(test_data_dir() + "landsat7_synthetic", b),
                      std::exception);
  BOOST_CHECK_THROW(
      Landsat7Global("test_out/no_landsat_dir", Landsat7Global::BAND62),
      std::exception);
  (void)n;
}

BOOST_AUTO_TEST_CASE(synthetic_print)
{
  Landsat7Global f(test_data_dir() + "landsat7_synthetic",
                   Landsat7Global::BAND62);
  std::ostringstream os;
  os << f;
  BOOST_CHECK(os.str().contains("Landsat7Global:"));
  BOOST_CHECK(os.str().contains("BAND62"));
  BOOST_CHECK(os.str().contains("landsat7_synthetic/band62_VICAR"));
}

BOOST_AUTO_TEST_CASE(synthetic_serialization)
{
  if(!have_serialize_supported())
    return;
  const double n = 1895;
  std::shared_ptr<RasterImage> img(new Landsat7Global(
      test_data_dir() + "landsat7_synthetic", Landsat7Global::BAND62));
  std::string d = serialize_write_string(img);
  std::shared_ptr<Landsat7Global> imgr =
      serialize_read_string<Landsat7Global>(d);
  BOOST_CHECK_EQUAL(imgr->band(), Landsat7Global::BAND62);
  BOOST_CHECK_EQUAL(imgr->directory_base(),
                    test_data_dir() + "landsat7_synthetic/band62_VICAR");
  double lat = 45 - 1.5 / n, lon = -75 + 0.5 / n;
  BOOST_CHECK_CLOSE(imgr->interpolate(imgr->coordinate(Geodetic(lat, lon))),
                    l7_value(lat, lon), 1e-8);
}

BOOST_AUTO_TEST_SUITE_END()
