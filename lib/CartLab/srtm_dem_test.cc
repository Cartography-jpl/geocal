#include "unit_test_support.h"
#include "srtm_dem.h"
#include <cstdlib>
#include "geocal_datum.h"
#include "geodetic.h"
#include <filesystem>
#include <memory>
#include <array>
#include <vector>
#include <thread>
#include <atomic>
using namespace GeoCal;

namespace {
// Synthetic tile set in unit_test_data/srtm_synthetic, see make_tiles.py
// there. The height (in the file's datum) is a linear function that bilinear
// interpolation reproduces exactly.
double synthetic_height(double Lat, double Lon)
{
  return 11000.5 + 7200 * (Lon + 119) + 3600 * (Lat - 37);
}

// Set the environment variable ELEV_ROOT for the life of the object (Unset
// if Value is empty), restoring the old value afterwards.
class ElevRoot {
public:
  explicit ElevRoot(const std::string& Value)
  {
    const char* old = getenv("ELEV_ROOT");
    had_old = (old != nullptr);
    if(old)
      old_value = old;
    if(Value.empty())
      unsetenv("ELEV_ROOT");
    else
      setenv("ELEV_ROOT", Value.c_str(), 1);
  }
  ElevRoot(const ElevRoot&) = delete;
  ElevRoot& operator=(const ElevRoot&) = delete;
  ~ElevRoot()
  {
    if(had_old)
      setenv("ELEV_ROOT", old_value.c_str(), 1);
    else
      unsetenv("ELEV_ROOT");
  }
private:
  bool had_old;
  std::string old_value;
};
}

BOOST_FIXTURE_TEST_SUITE(srtm_dem, GlobalFixture)

BOOST_AUTO_TEST_CASE(basic_test)
{

  if(!VicarFile::vicar_available())
    return;
  try {
    SrtmDem d;
    // Compared with google earth, using a datum undulation of -33.3435
    BOOST_CHECK_CLOSE(d.height_reference_surface(Geodetic(34.2, -118.03)),
                      888.656, 1e-4);
  } catch(const Exception&) {
    BOOST_WARN_MESSAGE(false, "Skipping SrtmDem test, data wasn't found");
    // Don't worry if we can't find the data.
  } catch(const std::filesystem::filesystem_error&) {
    BOOST_WARN_MESSAGE(false, "Skipping SrtmDem test, data wasn't found");
    // Don't worry if we can't find the data.
  }
}

BOOST_AUTO_TEST_CASE(near_dateline)
{
  if(!VicarFile::vicar_available())
    return;
  try {
    SrtmDem d;
    BOOST_CHECK_CLOSE(d.height_reference_surface(Geodetic(70, 179.99)), 2.56005,
                      1e-4);
  } catch(const Exception&) {
    BOOST_WARN_MESSAGE(false, "Skipping SrtmDem test, data wasn't found");
    // Don't worry if we can't find the data.
  } catch(const std::filesystem::filesystem_error&) {
    BOOST_WARN_MESSAGE(false, "Skipping SrtmDem test, data wasn't found");
    // Don't worry if we can't find the data.
  }
}

BOOST_AUTO_TEST_CASE(cache_problem)
{
  if(!VicarFile::vicar_available())
    return;
  try {
    // We found an issue with the no coverage caching. This was
    // extracted from a specific ECOSTRESS problem, but we tracked it
    // back to this.
    SrtmDem dem("", false);

    // On land
    Geodetic pt1(50.51221665841272, -4.222361227183813);
    // In water, with no tile
    Geodetic pt2(49.9907, -4.31486);

    // This works, because we already have the tile we need
    double h = dem.height_datum(pt1);
    BOOST_CHECK_CLOSE(h, 145.4403287192108, 1e-4);
    h = dem.height_datum(pt2);
    BOOST_CHECK_CLOSE(h, 0, 1e-4);
    h = dem.height_datum(pt1);
    BOOST_CHECK_CLOSE(h, 145.4403287192108, 1e-4);

    // This originally didn't work.
    SrtmDem dem2("", false);
    h = dem2.height_datum(pt2);
    BOOST_CHECK_CLOSE(h, 0, 1e-4);
    h = dem2.height_datum(pt1);
    BOOST_CHECK_CLOSE(h, 145.4403287192108, 1e-4);
  } catch(const Exception&) {
    BOOST_WARN_MESSAGE(false, "Skipping SrtmDem test, data wasn't found");
    // Don't worry if we can't find the data.
  } catch(const std::filesystem::filesystem_error&) {
    BOOST_WARN_MESSAGE(false, "Skipping SrtmDem test, data wasn't found");
    // Don't worry if we can't find the data.
  }
}

BOOST_AUTO_TEST_CASE(serialization)
{
  if(!have_serialize_supported() || !VicarFile::vicar_available())
    return;
  std::shared_ptr<Dem> dem;
  try {
    dem = std::make_shared<SrtmDem>();
    dem->height_reference_surface(Geodetic(34.2, -118.03));
  } catch(const Exception&) {
    // Don't worry if we can't find the data, just skip test.
    BOOST_WARN_MESSAGE(false, "Skipping SrtmDem test, data wasn't found");
    return;
  } catch(const std::filesystem::filesystem_error&) {
    BOOST_WARN_MESSAGE(false, "Skipping SrtmDem test, data wasn't found");
    return;
  }
  std::string d = serialize_write_string(dem);
  if(false)
    std::cerr << d;
  std::shared_ptr<SrtmDem> demr = serialize_read_string<SrtmDem>(d);

  BOOST_CHECK_CLOSE(demr->height_reference_surface(Geodetic(34.2, -118.03)),
                    888.656, 1e-4);
}

// Tests using the synthetic tile directory (see make_tiles.py there).
// The directory has tiles n34w119, n34w118, n35w119, n35w118 (narrow, only the
// first 4 samples but all 3601 lines), and n36w119, n36w118 (the top 6 lines of
// the tile but all 3601 samples).

BOOST_AUTO_TEST_CASE(synthetic_heights)
{
  std::shared_ptr<Datum> datum(new SimpleDatum(10.0));
  SrtmDem d(test_data_dir() + "srtm_synthetic", true, datum);
  BOOST_CHECK_EQUAL(d.directory_base(), test_data_dir() + "srtm_synthetic");
  BOOST_CHECK_EQUAL(d.datum().undulation(Geodetic(34.5, -118.9998)), 10.0);
  // Points inside the narrow tiles
  const auto pts = std::to_array<std::array<double, 2>>({{34.5, -118.99985},
                                                         {34.0001, -118.99985},
                                                         {34.2, -118.9997},
                                                         {35.5, -118.99985},
                                                         {36.9998, -118.9998}});
  for(auto pt : pts) {
    Geodetic g(pt[0], pt[1]);
    BOOST_CHECK_CLOSE(d.height_datum(g), synthetic_height(pt[0], pt[1]), 1e-8);
    // Height relative to the reference surface adds the datum undulation
    BOOST_CHECK_CLOSE(d.height_reference_surface(g),
                      synthetic_height(pt[0], pt[1]) + 10.0, 1e-8);
    // Also check the GroundCoordinate (not Geodetic) overload
    BOOST_CHECK_CLOSE(d.height_reference_surface(*g.convert_to_cf()),
                      synthetic_height(pt[0], pt[1]) + 10.0, 1e-6);
  }
}

BOOST_AUTO_TEST_CASE(synthetic_cross_latitude_boundary)
{
  std::shared_ptr<Datum> datum(new SimpleDatum(0.0));
  SrtmDem d(test_data_dir() + "srtm_synthetic", true, datum);
  // The tile boundary between n34 and n35 is at lat 35. Step through it
  // in sub pixel steps (a pixel is 1/3600 degree).
  for(int i = -6; i <= 6; ++i) {
    double lat = 35.0 + i * 0.3 / 3600.0;
    double lon = -118.99985;
    BOOST_CHECK_CLOSE(d.height_datum(Geodetic(lat, lon)),
                      synthetic_height(lat, lon), 1e-8);
  }
}

BOOST_AUTO_TEST_CASE(synthetic_cross_longitude_boundary)
{
  std::shared_ptr<Datum> datum(new SimpleDatum(0.0));
  SrtmDem d(test_data_dir() + "srtm_synthetic", true, datum);
  // The tile boundary between w119 and w118 is at lon -118. The n36 tiles
  // are wide enough to test this.
  for(int i = -6; i <= 6; ++i) {
    double lon = -118.0 + i * 0.3 / 3600.0;
    double lat = 36.9998;
    BOOST_CHECK_CLOSE(d.height_datum(Geodetic(lat, lon)),
                      synthetic_height(lat, lon), 1e-8);
  }
}

BOOST_AUTO_TEST_CASE(synthetic_pixel_values)
{
  SrtmDemData d(test_data_dir() + "srtm_synthetic");
  // Upper left corner of the full mosaic is (-119, 37), with pixel centers
  // 1/3600 degree apart. The value in the file is an exact integer, so
  // check the raw pixels against the formula at the pixel centers.
  BOOST_CHECK_EQUAL(d.number_line() > 7200, true);
  // Wide tiles n36w119 and n36w118 are lines 0 to 5, narrow tiles are
  // 3600 to 7200 (n35) and 7200 to 10800 (n34), samples 0 to 3 and 3600 to
  // 3603.
  const auto pix = std::to_array<std::array<int, 2>>({{0, 0},
                                                      {5, 3000},
                                                      {3, 3600},
                                                      {2, 7200},
                                                      {3600, 0},
                                                      {5000, 3},
                                                      {7210, 2},
                                                      {10000, 1},
                                                      {4000, 3601},
                                                      {10800, 3602}});
  for(auto i : pix) {
    int ln = i[0], smp = i[1];
    double lat = 37.0 - (ln + 0.5) / 3600.0;
    double lon = -119.0 + (smp + 0.5) / 3600.0;
    BOOST_CHECK_CLOSE(d(ln, smp), synthetic_height(lat, lon), 1e-8);
  }
}

BOOST_AUTO_TEST_CASE(synthetic_no_coverage)
{
  std::shared_ptr<Datum> datum(new SimpleDatum(10.0));
  // Inside the overall DEM area, but with no tile covering it (the narrow
  // tile has no data at the larger longitudes)
  Geodetic no_tile(34.5, -118.5);
  // Outside the overall area completely
  Geodetic far_away(50.0, 10.0);
  SrtmDem d(test_data_dir() + "srtm_synthetic", true, datum);
  BOOST_CHECK_THROW(d.height_datum(no_tile), Exception);
  BOOST_CHECK_THROW(d.height_reference_surface(no_tile), Exception);
  BOOST_CHECK_THROW(d.height_datum(far_away), Exception);
  BOOST_CHECK(d.outside_dem_is_error());

  // If we ask for no error, the height_datum is 0 where we have a map
  // location but no tile. Note that a missing tile is filled with a block of
  // 3600 x 3600 constant pixels, which would hide the data of our narrow
  // test tiles (real tiles are full size, so this doesn't happen with them).
  // So use a location with a missing tile that has no tile data in its block.
  Geodetic no_tile2(36.5, -116.5);
  BOOST_CHECK_THROW(d.height_datum(no_tile2), Exception);
  // The height_datum is 0 where we have a map location but no tile, and the height_reference_surface is just the
  // datum undulation.
  SrtmDem d2(test_data_dir() + "srtm_synthetic", false, datum);
  BOOST_CHECK(!d2.outside_dem_is_error());
  BOOST_CHECK_SMALL(d2.height_datum(no_tile2), 1e-8);
  BOOST_CHECK_CLOSE(d2.height_reference_surface(no_tile2), 10.0, 1e-8);
  // Outside the mosaic area, the reference surface is 0 (the height_datum
  // is minus the undulation).
  BOOST_CHECK_CLOSE(d2.height_datum(far_away), -10.0, 1e-8);
  BOOST_CHECK_SMALL(d2.height_reference_surface(far_away), 1e-8);
  // And data is still found
  BOOST_CHECK_CLOSE(d2.height_datum(Geodetic(34.5, -118.99985)),
                    synthetic_height(34.5, -118.99985), 1e-8);
  // A cached no coverage tile doesn't interfere with the data
  BOOST_CHECK_SMALL(d2.height_datum(no_tile2), 1e-8);
  BOOST_CHECK_CLOSE(d2.height_datum(Geodetic(34.5, -118.9997)),
                    synthetic_height(34.5, -118.9997), 1e-8);
}

BOOST_AUTO_TEST_CASE(synthetic_geodetic360)
{
  std::shared_ptr<Datum> datum(new SimpleDatum(10.0));
  SrtmDem d(test_data_dir() + "srtm_synthetic", true, datum);
  BOOST_CHECK(!d.is_geodetic_360());
  d.change_to_geodetic360();
  BOOST_CHECK(d.is_geodetic_360());
  BOOST_CHECK(d.map_info().is_geodetic_360());
  Geodetic360 g(34.5, 360 - 118.99985);
  BOOST_CHECK_CLOSE(d.height_datum(g), synthetic_height(34.5, -118.99985),
                    1e-8);
  Geodetic360 g2(36.9998, 360 - 118.0002);
  BOOST_CHECK_CLOSE(d.height_datum(g2), synthetic_height(36.9998, -118.0002),
                    1e-8);
  d.change_to_geodetic();
  BOOST_CHECK(!d.is_geodetic_360());
  BOOST_CHECK_CLOSE(d.height_datum(Geodetic(34.5, -118.99985)),
                    synthetic_height(34.5, -118.99985), 1e-8);
}

BOOST_AUTO_TEST_CASE(synthetic_elev_root)
{
  // Empty directory uses the environment variable ELEV_ROOT
  {
    ElevRoot er(test_data_dir() + "srtm_synthetic");
    SrtmDem d("", true, std::shared_ptr<Datum>(new SimpleDatum(0.0)));
    BOOST_CHECK_EQUAL(d.directory_base(), test_data_dir() + "srtm_synthetic");
    BOOST_CHECK_CLOSE(d.height_datum(Geodetic(34.5, -118.99985)),
                      synthetic_height(34.5, -118.99985), 1e-8);
  }
  ElevRoot er("");
  BOOST_CHECK_THROW(SrtmDemData(""), Exception);
  // The LWM data does not use the environment variable, so an empty
  // directory is just a directory that doesn't exist.
  BOOST_CHECK_THROW(SrtmLwmData(""), std::exception);
}

BOOST_AUTO_TEST_CASE(synthetic_empty_directory)
{
  std::filesystem::create_directories("test_out/srtm_empty");
  BOOST_CHECK_THROW(SrtmDemData("test_out/srtm_empty"), Exception);
  BOOST_CHECK_THROW(SrtmLwmData("test_out/srtm_empty"), Exception);
  BOOST_CHECK_THROW(SrtmDem("test_out/srtm_empty", true,
                            std::shared_ptr<Datum>(new SimpleDatum(0.0))),
                    Exception);
  // Directory that doesn't exist
  BOOST_CHECK_THROW(SrtmDemData("test_out/srtm_does_not_exist"),
                    std::exception);
}

BOOST_AUTO_TEST_CASE(synthetic_print)
{
  SrtmDem d(test_data_dir() + "srtm_synthetic", true,
            std::shared_ptr<Datum>(new SimpleDatum(10.0)));
  std::ostringstream os;
  os << d;
  BOOST_CHECK(os.str().contains("SRTM DEM:"));
  BOOST_CHECK(os.str().contains("Outside Dem is error: 1"));
}

BOOST_AUTO_TEST_CASE(synthetic_serialization)
{
  if(!have_serialize_supported())
    return;
  // Reading a SrtmDem creates a default SrtmDem() first, which looks for
  // the directory in ELEV_ROOT.
  ElevRoot er(test_data_dir() + "srtm_synthetic");
  std::shared_ptr<Datum> datum(new SimpleDatum(10.0));
  std::shared_ptr<Dem> dem(
      new SrtmDem(test_data_dir() + "srtm_synthetic", false, datum));
  std::string d = serialize_write_string(dem);
  std::shared_ptr<SrtmDem> demr = serialize_read_string<SrtmDem>(d);
  BOOST_CHECK_EQUAL(demr->directory_base(), test_data_dir() + "srtm_synthetic");
  BOOST_CHECK(!demr->outside_dem_is_error());
  BOOST_CHECK_CLOSE(demr->height_reference_surface(Geodetic(34.5, -118.99985)),
                    synthetic_height(34.5, -118.99985) + 10.0, 1e-8);
  BOOST_CHECK_CLOSE(demr->height_reference_surface(Geodetic(36.9998, -118.0)),
                    synthetic_height(36.9998, -118.0) + 10.0, 1e-8);
  // The data and LWM classes too
  std::shared_ptr<SrtmDemData> dd(
      new SrtmDemData(test_data_dir() + "srtm_synthetic"));
  std::shared_ptr<SrtmDemData> ddr =
      serialize_read_string<SrtmDemData>(serialize_write_string(dd));
  BOOST_CHECK_EQUAL(ddr->number_line(), dd->number_line());
  BOOST_CHECK_EQUAL((*ddr)(2, 3), (*dd)(2, 3));
  std::shared_ptr<SrtmLwmData> lw(
      new SrtmLwmData(test_data_dir() + "srtm_synthetic"));
  std::shared_ptr<SrtmLwmData> lwr =
      serialize_read_string<SrtmLwmData>(serialize_write_string(lw));
  BOOST_CHECK_EQUAL(lwr->number_line(), lw->number_line());
  BOOST_CHECK_EQUAL((*lwr)(100, 3), (*lw)(100, 3));
}

BOOST_AUTO_TEST_CASE(synthetic_lwm)
{
  SrtmLwmData d(test_data_dir() + "srtm_synthetic");
  // The mosaic is (-119, 36) at the upper left. Value is
  // 2 * (tile_lat - 34) + (sample_in_tile >= 2) + 4 * (tile_lon == -118)
  BOOST_CHECK_EQUAL(d(100, 0), 2);     // n35w119
  BOOST_CHECK_EQUAL(d(100, 3), 3);     // n35w119
  BOOST_CHECK_EQUAL(d(5000, 1), 0);    // n34w119
  BOOST_CHECK_EQUAL(d(5000, 2), 1);    // n34w119
  BOOST_CHECK_EQUAL(d(5000, 3601), 4); // n34w118, tile sample 1
  BOOST_CHECK_EQUAL(d(5000, 3603), 5); // n34w118, tile sample 3
  BOOST_CHECK_EQUAL(d(100, 3601), 6);  // n35w118, tile sample 1
  BOOST_CHECK_EQUAL(d(100, 3602), 7);  // n35w118, tile sample 2
  // Where the tiles overlap (line 3600) we get a value from one or the other
  // of the tiles.
  int v = d(3600, 1);
  BOOST_CHECK(v == 0 || v == 2);
  // No tile
  BOOST_CHECK_THROW(d(100, 1000), Exception);
  SrtmLwmData d2(test_data_dir() + "srtm_synthetic", false);
  BOOST_CHECK_EQUAL(d2(100, 8000), 0);
  BOOST_CHECK_EQUAL(d2(100, 3), 3);
}

BOOST_AUTO_TEST_CASE(synthetic_threads)
{
  // Marked thread safe (memory mapped VicarLite files), and heights from
  // 8 threads match a serial read of the same object, inside the narrow
  // tiles and where there is no file.
  std::shared_ptr<Datum> datum(new SimpleDatum(10.0));
  auto d = std::make_shared<SrtmDem>(test_data_dir() + "srtm_synthetic", false,
                                     datum);
  BOOST_CHECK_MESSAGE(d->thread_safety() == ThreadSafety::THREAD_SAFE,
                      d->thread_unsafe_reason());
  check_thread_safety_members(d);
  std::vector<Geodetic> pts;
  pts.reserve(2000);
  for(int i = 0; i < 2000; ++i)
    pts.emplace_back(34.0001 + 2.99 * i / 2000.0,
                     (i % 3 == 0) ? -118.5
                                  : -118.99995 + 0.0002 * (i % 7) / 7.0);
  std::vector<double> expect;
  expect.reserve(pts.size());
  for(const auto& p : pts)
    expect.push_back(d->height_reference_surface(p));
  std::atomic<int> bad{0};
  ThreadErrors errs;
  std::vector<std::thread> th;
  th.reserve(8);
  for(int t = 0; t < 8; ++t)
    th.emplace_back(errs.wrap([&, t] {
      for(int rep = 0; rep < 3; ++rep)
        for(std::size_t k = 0; k < pts.size(); ++k) {
          const std::size_t u =
              (k + 97 * static_cast<std::size_t>(t)) % pts.size();
          if(d->height_reference_surface(pts[u]) != expect[u])
            ++bad;
        }
    }));
  for(auto& x : th)
    x.join();
  errs.rethrow();
  BOOST_CHECK_EQUAL(bad.load(), 0);
}

BOOST_AUTO_TEST_CASE(synthetic_no_coverage_in_cell)
{
  // A pixel inside a narrow tile's cell but outside its file, with
  // No_coverage_is_error: NoCoverage, as for a pixel with no file at all.
  SrtmDemData d(test_data_dir() + "srtm_synthetic", true);
  ImageCoordinate ic = d.coordinate(Geodetic(34.5, -118.5));
  BOOST_CHECK_THROW(
      (void)d.read(static_cast<int>(ic.line), static_cast<int>(ic.sample)),
      NoCoverage);
  // And again (remembered as no coverage).
  BOOST_CHECK_THROW(
      (void)d.read(static_cast<int>(ic.line), static_cast<int>(ic.sample)),
      NoCoverage);
  // A pixel in the file still reads.
  ImageCoordinate ic2 = d.coordinate(Geodetic(34.5, -118.99985));
  (void)d.read(static_cast<int>(ic2.line), static_cast<int>(ic2.sample));
}

BOOST_AUTO_TEST_SUITE_END()
