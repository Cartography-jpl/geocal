#include "unit_test_support.h"
#include "cart_lab_multifile.h"
#include "vicar_raster_image.h"
#include "vicar_lite_file.h"
#include "geodetic.h"
#include "coordinate_converter.h"
#include "gdal_raster_image.h"
#include <filesystem>
#include <memory>
#include <array>
#include <tuple>

using namespace GeoCal;

// We build a tiny multifile database out of VICAR files, 3 tiles
// of 6 lines x 8 samples, each 1 degree on a side:
//
//     sample 0..7      sample 8..15
//   +---------------+---------------+
//   | n20e10        | n20e11        |  lines 0..5
//   +---------------+---------------+
//   | n19e10        | (no file)     |  lines 6..11
//   +---------------+---------------+
//
// The pixel value is 100 * (global line) + (global sample).

namespace {
struct TileDesc {
  const char* name;
  int line_off, sample_off;
  double ulc_lon, ulc_lat;
};
const auto tiles = std::to_array<TileDesc>({{.name = "n20e10",
                                             .line_off = 0,
                                             .sample_off = 0,
                                             .ulc_lon = 10,
                                             .ulc_lat = 20},
                                            {.name = "n20e11",
                                             .line_off = 0,
                                             .sample_off = 8,
                                             .ulc_lon = 11,
                                             .ulc_lat = 20},
                                            {.name = "n19e10",
                                             .line_off = 6,
                                             .sample_off = 0,
                                             .ulc_lon = 10,
                                             .ulc_lat = 19}});

int tile_value(int l, int s)
{
  return 100 * l + s;
}

MapInfo tile_map_info(double ulc_lon, double ulc_lat)
{
  return MapInfo(std::make_shared<GeodeticConverter>(), ulc_lon, ulc_lat,
                 ulc_lon + 1, ulc_lat - 1, 8, 6);
}

// Write the tiles to a directory. Returns the file names
std::vector<std::string> make_tiles(const std::string& dir)
{
  std::filesystem::remove_all(dir);
  std::filesystem::create_directories(dir);
  std::vector<std::string> res;
  for(const TileDesc& t : tiles) {
    std::string fname = dir + "/" + t.name + "_t.img";
    {
      VicarRasterImage d(fname, tile_map_info(t.ulc_lon, t.ulc_lat), "HALF");
      for(int i = 0; i < 6; ++i)
        for(int j = 0; j < 8; ++j)
          d.write(i, j, tile_value(t.line_off + i, t.sample_off + j));
      d.close();
    }
    res.push_back(fname);
  }
  return res;
}

// Exposes the protected constructor, and the setup of the file name
// convention that a derived class like UsgsDem does.
class TestMultifile : public VicarCartLabMultifile {
public:
  TestMultifile(const std::string& Dir, bool Favor_memory_mapped,
                bool No_coverage_is_error = true, int Fill = -1)
    : VicarCartLabMultifile(Dir, "", 100, -1, 4, 4, Favor_memory_mapped,
                            No_coverage_is_error, Fill)
  {
    file_name_end = "_t\\.img";
    lat_ref = 20;
    lon_ref = 10;
    mi_ref = tile_map_info(10, 20);
    file_spacing_number_line = 6;
    file_spacing_number_sample = 8;
    init_loc_to_file();
  }
};
}

BOOST_FIXTURE_TEST_SUITE(cart_lab_multifile, GlobalFixture)

BOOST_AUTO_TEST_CASE(directory_scan)
{
  if(!VicarFile::vicar_available())
    return;
  make_tiles("test_out/clm_dir");
  // Files we don't recognize are ignored
  {
    std::ofstream out("test_out/clm_dir/README");
    out << "not a data file\n";
  }
  for(bool mm : {true, false}) {
    TestMultifile mf("test_out/clm_dir", mm);
    BOOST_TEST_CONTEXT("memory mapped " << mm)
    {
      BOOST_CHECK_EQUAL(mf.directory_base(), "test_out/clm_dir");
      BOOST_CHECK_EQUAL(mf.number_line(), 12);
      BOOST_CHECK_EQUAL(mf.number_sample(), 16);
      BOOST_CHECK_CLOSE(mf.map_info().ulc_x(), 10, 1e-8);
      BOOST_CHECK_CLOSE(mf.map_info().ulc_y(), 20, 1e-8);
      BOOST_CHECK_CLOSE(mf.map_info().lrc_x(), 12, 1e-8);
      BOOST_CHECK_CLOSE(mf.map_info().lrc_y(), 18, 1e-8);
      // Read every pixel where we have a file, including pixels on either
      // side of the tile boundaries.
      for(int l = 0; l < 12; ++l)
        for(int s = 0; s < 16; ++s)
          if(!(l >= 6 && s >= 8))
            BOOST_CHECK_EQUAL(mf.unchecked_read(l, s), tile_value(l, s));
      BOOST_CHECK(mf.number_file_read() >= 3);
      // The same pixel from the ground location
      Geodetic g(*mf.ground_coordinate(ImageCoordinate(5, 8)));
      BOOST_CHECK_CLOSE(g.longitude(), 11.0625, 1e-8);
      BOOST_CHECK_CLOSE(g.latitude(), 20 - 5.5 / 6, 1e-8);
      ImageCoordinate ic = mf.coordinate(g);
      BOOST_CHECK_CLOSE(ic.line, 5, 1e-8);
      BOOST_CHECK_CLOSE(ic.sample, 8, 1e-8);
      // No coverage in the lower right
      BOOST_CHECK_THROW(mf.unchecked_read(6, 8), NoCoverage);
      BOOST_CHECK_THROW(mf.unchecked_read(11, 15), NoCoverage);
    }
  }
}

BOOST_AUTO_TEST_CASE(no_coverage_fill)
{
  if(!VicarFile::vicar_available())
    return;
  make_tiles("test_out/clm_dir");
  TestMultifile mf("test_out/clm_dir", true, false, -99);
  BOOST_CHECK_EQUAL(mf.unchecked_read(5, 8), tile_value(5, 8));
  BOOST_CHECK_EQUAL(mf.unchecked_read(6, 8), -99);
  BOOST_CHECK_EQUAL(mf.unchecked_read(11, 15), -99);
  BOOST_CHECK_EQUAL(mf.unchecked_read(6, 7), tile_value(6, 7));
}

BOOST_AUTO_TEST_CASE(empty_directory)
{
  std::filesystem::remove_all("test_out/clm_empty");
  std::filesystem::create_directories("test_out/clm_empty");
  {
    std::ofstream out("test_out/clm_empty/README");
    out << "nothing here\n";
  }
  BOOST_CHECK_THROW(TestMultifile("test_out/clm_empty", true), Exception);
  BOOST_CHECK_THROW(TestMultifile("test_out/does_not_exist_dir", true),
                    std::exception);
}

BOOST_AUTO_TEST_CASE(environment_variable_directory)
{
  // Directory from an environment variable
  struct T : public VicarCartLabMultifile {
    T(const std::string& d, const std::string& e) : VicarCartLabMultifile(d, e)
    {
    }
  };
  setenv("GEOCAL_CLM_TEST_DIR", "some/dir", 1);
  T t("", "GEOCAL_CLM_TEST_DIR");
  BOOST_CHECK_EQUAL(t.directory_base(), "some/dir");
  unsetenv("GEOCAL_CLM_TEST_DIR");
  BOOST_CHECK_THROW(T("", "GEOCAL_CLM_TEST_DIR"), Exception);
  T t2("given", "GEOCAL_CLM_TEST_DIR");
  BOOST_CHECK_EQUAL(t2.directory_base(), "given");
}

BOOST_AUTO_TEST_CASE(geodetic_360)
{
  if(!VicarFile::vicar_available())
    return;
  make_tiles("test_out/clm_dir");
  TestMultifile mf("test_out/clm_dir", true);
  BOOST_CHECK(!mf.is_geodetic_360());
  mf.change_to_geodetic360();
  BOOST_CHECK(mf.is_geodetic_360());
  BOOST_CHECK_EQUAL(mf.number_line(), 12);
  BOOST_CHECK_EQUAL(mf.number_sample(), 16);
  for(int l = 0; l < 12; l += 3)
    for(int s = 0; s < 16; s += 3)
      if(!(l >= 6 && s >= 8))
        BOOST_CHECK_EQUAL(mf.unchecked_read(l, s), tile_value(l, s));
  mf.change_to_geodetic();
  BOOST_CHECK(!mf.is_geodetic_360());
  BOOST_CHECK_EQUAL(mf.unchecked_read(6, 7), tile_value(6, 7));
  BOOST_CHECK_EQUAL(mf.unchecked_read(5, 12), tile_value(5, 12));
}

// change_to_geodetic360 and back place the files again: the old lookup
// and the open files are dropped (finding 128: a pixel read the file of
// its old place, or had no coverage)
BOOST_AUTO_TEST_CASE(geodetic_360_and_back_across_date_line)
{
  if(!VicarFile::vicar_available())
    return;
  std::string dir = "test_out/clm_dateline";
  std::filesystem::remove_all(dir);
  std::filesystem::create_directories(dir);
  for(auto [name, lon, val] : {std::tuple{"n20e179", 179.0, 1179},
                               std::tuple{"n20w180", -180.0, 2180}}) {
    VicarRasterImage d(dir + "/" + name + "_t.img", tile_map_info(lon, 20),
                       "HALF");
    for(int i = 0; i < 6; ++i)
      for(int j = 0; j < 8; ++j)
        d.write(i, j, val);
    d.close();
  }
  TestMultifile mf(dir, true);
  auto read = [&](const GroundCoordinate& Gc) {
    ImageCoordinate ic = mf.coordinate(Gc);
    return mf.read(static_cast<int>(std::round(ic.line)),
                   static_cast<int>(std::round(ic.sample)));
  };
  BOOST_CHECK_EQUAL(read(Geodetic(19.9, -179.9)), 2180);
  BOOST_CHECK_EQUAL(read(Geodetic(19.9, 179.1)), 1179);
  mf.change_to_geodetic360();
  BOOST_CHECK_EQUAL(read(Geodetic360(19.9, 179.1)), 1179);
  BOOST_CHECK_EQUAL(read(Geodetic360(19.9, 180.1)), 2180);
  // No file at longitude 100
  BOOST_CHECK_THROW(read(Geodetic360(19.9, 100.1)), Exception);
  mf.change_to_geodetic();
  BOOST_CHECK_EQUAL(read(Geodetic(19.9, -179.9)), 2180);
  BOOST_CHECK_EQUAL(read(Geodetic(19.9, 179.1)), 1179);
  // No file at longitude -100
  BOOST_CHECK_THROW(read(Geodetic(19.9, -100.9)), Exception);
}

BOOST_AUTO_TEST_CASE(setup_class)
{
  if(!VicarFile::vicar_available())
    return;
  std::vector<std::string> f = make_tiles("test_out/clm_setup");
  std::shared_ptr<MapInfo> mi(new MapInfo(std::make_shared<GeodeticConverter>(),
                                          10, 20, 12, 18, 16, 12));
  // Setup takes (line, sample) bounding boxes of each file.
  VicarCartLabMultifileSetup mf(mi, 100, -1, 4, 4, true, true);
  mf.file_add(0, 0, 6, 8, f[0]);
  mf.file_add(0, 8, 6, 16, f[1]);
  mf.file_add(6, 0, 12, 8, f[2]);
  BOOST_CHECK_EQUAL(mf.number_line(), 12);
  BOOST_CHECK_EQUAL(mf.number_sample(), 16);
  for(int l = 0; l < 12; ++l)
    for(int s = 0; s < 16; ++s)
      if(!(l >= 6 && s >= 8))
        BOOST_CHECK_EQUAL(mf.unchecked_read(l, s), tile_value(l, s));
  BOOST_CHECK_THROW(mf.unchecked_read(7, 9), NoCoverage);
  // Same thing without memory mapped
  VicarCartLabMultifileSetup mf2(mi, 100, -1, 4, 4, false, true);
  mf2.file_add(0, 0, 6, 8, f[0]);
  mf2.file_add(0, 8, 6, 16, f[1]);
  mf2.file_add(6, 0, 12, 8, f[2]);
  BOOST_CHECK_EQUAL(mf2.unchecked_read(5, 9), tile_value(5, 9));
  BOOST_CHECK_EQUAL(mf2.unchecked_read(10, 3), tile_value(10, 3));
}

BOOST_AUTO_TEST_CASE(set_tile_size)
{
  if(!VicarFile::vicar_available())
    return;
  make_tiles("test_out/clm_dir");
  TestMultifile mf("test_out/clm_dir", true);
  mf.set_tile_size(4, 5);
  BOOST_CHECK_EQUAL(mf.number_tile_line(), 4);
  BOOST_CHECK_EQUAL(mf.number_tile_sample(), 5);
}

BOOST_AUTO_TEST_CASE(create_subset)
{
  if(!VicarFile::vicar_available())
    return;
  // A directory with a space in its name (the file names used to go
  // through the shell).
  make_tiles("test_out/clm dir");
  TestMultifile mf("test_out/clm dir", true);
  // Subset crossing the tile boundary between n20e10 and n20e11.
  // Pixel (l 2..3, s 6..9)
  MapInfo msub = mf.map_info().subset(6, 2, 4, 2);
  std::filesystem::remove("test_out/clm_subset.tif");
  mf.create_subset_file("test_out/clm_subset.tif", "GTiff",
                        std::vector<std::shared_ptr<GroundCoordinate>>(),
                        std::make_shared<MapInfo>(msub));
  GdalRasterImage sub("test_out/clm_subset.tif");
  BOOST_CHECK_EQUAL(sub.number_line(), 2);
  BOOST_CHECK_EQUAL(sub.number_sample(), 4);
  for(int i = 0; i < 2; ++i)
    for(int j = 0; j < 4; ++j)
      BOOST_CHECK_EQUAL(sub(i, j), tile_value(2 + i, 6 + j));
  // With gdal_translate arguments: 2 x 2 averaging to Int16.
  mf.create_subset_file("test_out/clm_subset2.tif", "GTiff",
                        std::vector<std::shared_ptr<GroundCoordinate>>(),
                        std::make_shared<MapInfo>(msub),
                        "-ot Int16 -outsize 50% 50% -r average");
  GdalRasterImage sub2("test_out/clm_subset2.tif");
  BOOST_CHECK_EQUAL(sub2.number_line(), 1);
  BOOST_CHECK_EQUAL(sub2.number_sample(), 2);
  // Bad gdal_translate arguments are an error
  BOOST_CHECK_THROW(
      mf.create_subset_file("test_out/clm_bad.tif", "GTiff",
                            std::vector<std::shared_ptr<GroundCoordinate>>(),
                            std::make_shared<MapInfo>(msub), "-not_an_option"),
      Exception);
  // So is an output gdal_translate can't write (the source is open when
  // it fails, and has to be closed; the sanitizer build checks for leaks).
  BOOST_CHECK_THROW(
      mf.create_subset_file("test_out/no_such_dir/clm_bad.tif", "GTiff",
                            std::vector<std::shared_ptr<GroundCoordinate>>(),
                            std::make_shared<MapInfo>(msub)),
      Exception);
  // Map info in a different coordinate system is an error
  MapInfo m360 = mf.map_info();
  m360.change_to_geodetic360();
  BOOST_CHECK_THROW(
      mf.create_subset_file("test_out/clm_bad.tif", "GTiff",
                            std::vector<std::shared_ptr<GroundCoordinate>>(),
                            std::make_shared<MapInfo>(m360)),
      Exception);
}

// Reading a serialized VicarCartLabMultifileSetup (or any CartLabMultifile
// whose directory is gone) throws a GeoCal Exception naming the directory
// (it used to be a Boost filesystem_error). Accepted limitation: the
// directory has to exist.
BOOST_AUTO_TEST_CASE(load_missing_directory)
{
  if(!have_serialize_supported())
    return;
  std::shared_ptr<CoordinateConverter> cc(new GeodeticConverter());
  auto mi = std::make_shared<MapInfo>(cc, -120.0, 35.0, -119.9, 34.9, 10, 12);
  auto m = std::make_shared<VicarCartLabMultifileSetup>(mi);
  m->file_add(0, 0, 9, 11, "fake_file.img");
  std::string s = serialize_write_string(m);
  try {
    auto r = serialize_read_string<VicarCartLabMultifileSetup>(s);
    BOOST_CHECK(!r);
    BOOST_FAIL("Should have thrown");
  } catch(const Exception& e) {
    BOOST_CHECK(std::string(e.what()).contains("fake_dir"));
  }
}

BOOST_AUTO_TEST_CASE(empty_area_next_to_files)
{
  // Files only in the top half (their ranges overlap by a pixel); the
  // bottom half has no file. Reads there give the fill value (or
  // NoCoverage) without opening anything, and an area read there is
  // filled at once.
  auto mi = std::make_shared<MapInfo>(std::make_shared<GeodeticConverter>(), 10,
                                      20, 11, 19, 40, 40);
  for(bool err : {false, true}) {
    VicarCartLabMultifileSetup m(mi, 100, -1, 4, 4, true, err, -5);
    m.file_add(0, 0, 21, 21, "no_such_file_a.img");
    m.file_add(0, 20, 21, 40, "no_such_file_b.img");
    if(!err) {
      BOOST_CHECK_EQUAL(m(30, 5), -5);
      BOOST_CHECK_EQUAL(m(21, 39), -5);
      blitz::Array<int, 2> a = m.read(22, 1, 15, 35);
      BOOST_CHECK(blitz::all(a == -5));
    } else {
      BOOST_CHECK_THROW((void)m(30, 5), NoCoverage);
      BOOST_CHECK_THROW((void)m.read(22, 1, 15, 35), NoCoverage);
    }
    BOOST_CHECK_EQUAL(m.number_file_read(), 0);
  }
}

BOOST_AUTO_TEST_CASE(create_subset_two_compressed_tiles)
{
  // GDAL 3.10 and later reads VRT sources in parallel threads, and the
  // VICAR plugin isn't thread safe: a subset across two large BASIC
  // compressed VICAR tiles failed at random, or silently gave wrong
  // pixels (found in EMIT). create_subset_file reads the VRT in one
  // thread; check it gets every pixel right, a few times.
  if(!VicarFile::vicar_available())
    return;
  const int n = 2000;
  auto value = [](int l, int s) { return (7 * l + 13 * s) % 4000; };
  std::filesystem::create_directories("test_out");
  auto mi = std::make_shared<MapInfo>(std::make_shared<GeodeticConverter>(), 10,
                                      20, 11, 18, n, 2 * n);
  for(int t = 0; t < 2; ++t) {
    std::string fname = "test_out/big_tile_" + std::to_string(t) + ".img";
    VicarRasterImage d(fname, mi->subset(0, t * n, n, n), "HALF", 1, "BSQ", 100,
                       VicarFile::BASIC);
    blitz::Array<int, 2> block(100, n);
    for(int l0 = 0; l0 < n; l0 += 100) {
      for(int i = 0; i < 100; ++i)
        for(int j = 0; j < n; ++j)
          block(i, j) = value(t * n + l0 + i, j);
      d.write(l0, 0, block);
    }
    d.close();
  }
  VicarCartLabMultifileSetup m(mi, 100, -1, 4, 4, false);
  m.file_add(0, 0, n, n, "test_out/big_tile_0.img");
  m.file_add(n, 0, 2 * n, n, "test_out/big_tile_1.img");
  // About half in each tile.
  const int l0 = n - 500, s0 = 100, nl = 1000, ns = 1800;
  auto msub = std::make_shared<MapInfo>(mi->subset(s0, l0, ns, nl));
  for(int rep = 0; rep < 3; ++rep) {
    m.create_subset_file("test_out/big_subset.tif", "GTiff",
                         std::vector<std::shared_ptr<GroundCoordinate>>(),
                         msub);
    GdalRasterImage sub("test_out/big_subset.tif");
    BOOST_CHECK_EQUAL(sub.number_line(), nl);
    BOOST_CHECK_EQUAL(sub.number_sample(), ns);
    blitz::Array<int, 2> d = sub.read(0, 0, nl, ns);
    int nbad = 0;
    for(int i = 0; i < nl; ++i)
      for(int j = 0; j < ns; ++j)
        if(d(i, j) != value(l0 + i, s0 + j))
          ++nbad;
    BOOST_CHECK_EQUAL(nbad, 0);
  }
}

BOOST_AUTO_TEST_SUITE_END()
