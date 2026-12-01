#include "unit_test_support.h"
#include "gdal_raster_image.h"
#include "gdal_dem.h"
#include "gdal_datum.h"
#include "dem_map_info_offset.h"
#include "memory_dem.h"
#include "vicar_lite_file.h"
#include "geodetic.h"
#include <atomic>
#include <cmath>
#include <filesystem>
#include <random>
#include <thread>
#include <vector>

using namespace GeoCal;

namespace {
// A class marked copyable that holds an image, to check that an image
// open for update makes it not thread safe (a copy would open the file
// for update again).
class CopyableHolder : public GenericObject {
public:
  explicit CopyableHolder(const std::shared_ptr<RasterImage>& Img) : img(Img) {}
  GEOCAL_COPYABLE(CopyableHolder)
  void
  thread_safety_members(std::vector<const GenericObject*>& Res) const override
  {
    thread_safety_add(Res, img);
  }
  std::shared_ptr<RasterImage> img;
};

// A VRT over a GeoTIFF, written as a file.
std::string make_vrt(const std::string& Src, const std::string& Vrt)
{
  GdalRasterImage src(Src);
  gdal_create_copy(Vrt, "VRT", *src.data_set(), "");
  return Vrt;
}
} // namespace

BOOST_FIXTURE_TEST_SUITE(gdal_thread, GlobalFixture)

BOOST_AUTO_TEST_CASE(marks)
{
  const std::string tif = stereo_test_data_dir() + "10MAY21-1.tif";
  auto img = std::make_shared<GdalRasterImage>(tif);
  BOOST_CHECK_MESSAGE(img->thread_safety() == ThreadSafety::THREAD_SAFE,
                      img->thread_unsafe_reason());
  check_thread_safety_members(img);
  // A second object on the same dataset is safe too (they share its
  // lock).
  auto img2 = std::make_shared<GdalRasterImage>(img->data_set(), 1);
  BOOST_CHECK(img2->thread_safety() == ThreadSafety::THREAD_SAFE);
  // Open for update, or created: not thread safe.
  std::filesystem::copy_file(tif, "upd.tif");
  auto upd = std::make_shared<GdalRasterImage>("upd.tif", 1, 4, true);
  BOOST_CHECK(upd->thread_safety() == ThreadSafety::NOT_THREAD_SAFE);
  auto created = std::make_shared<GdalRasterImage>(
      "created.tif", "GTiff", 10, 10, 1, GdalRasterImage::Byte);
  BOOST_CHECK(created->thread_safety() == ThreadSafety::NOT_THREAD_SAFE);
  // A read only object on a dataset another opened for update.
  auto on_upd = std::make_shared<GdalRasterImage>(upd->data_set(), 1);
  BOOST_CHECK(on_upd->thread_safety() == ThreadSafety::NOT_THREAD_SAFE);
  // An update open makes a copyable holder not thread safe.
  // (COPYABLE counts as NOT_THREAD_SAFE without boost serialization.)
  BOOST_CHECK(CopyableHolder(img).thread_safety() ==
              (have_serialize_supported() ? ThreadSafety::COPYABLE
                                          : ThreadSafety::NOT_THREAD_SAFE));
  BOOST_CHECK(CopyableHolder(upd).thread_safety() ==
              ThreadSafety::NOT_THREAD_SAFE);
  // A driver on the deny list.
  auto vrt = std::make_shared<GdalRasterImage>(make_vrt(tif, "img.vrt"));
  BOOST_CHECK(vrt->thread_safety() == ThreadSafety::NOT_THREAD_SAFE);
  BOOST_CHECK(vrt->thread_unsafe_reason().contains("Gdal"));
  // Closed.
  auto closed = std::make_shared<GdalRasterImage>(tif);
  closed->close();
  BOOST_CHECK(closed->thread_safety() == ThreadSafety::NOT_THREAD_SAFE);
  // DEM and datum.
  auto dem =
      std::make_shared<GdalDem>(test_data_dir() + "usgs_dem/n44w069_10m.tif");
  BOOST_CHECK_MESSAGE(dem->thread_safety() == ThreadSafety::THREAD_SAFE,
                      dem->thread_unsafe_reason());
  check_thread_safety_members(dem);
  auto datum = std::make_shared<GdalDatum>(tif);
  BOOST_CHECK(datum->thread_safety() == ThreadSafety::THREAD_SAFE);
  check_thread_safety_members(datum);
}

BOOST_AUTO_TEST_CASE(hammer)
{
  // One image read per pixel and by area from 8 threads, a second
  // object on the same dataset read at the same time, and a DEM: the
  // values match a serial read.
  auto img = std::make_shared<GdalRasterImage>(stereo_test_data_dir() +
                                               "10MAY21-1.tif");
  auto img2 = std::make_shared<GdalRasterImage>(img->data_set(), 1, 2, 16, -1);
  auto dem =
      std::make_shared<GdalDem>(test_data_dir() + "usgs_dem/n44w069_10m.tif");
  const int nl = img->number_line();
  const int ns = img->number_sample();
  blitz::Array<int, 2> expect = img->read(0, 0, nl, ns);
  const MapInfo& dmi = dem->map_info();
  std::vector<std::shared_ptr<GroundCoordinate>> pts;
  std::vector<double> hexpect;
  for(int i = 0; i < 400; ++i) {
    pts.push_back(dmi.ground_coordinate(
        10 + (dmi.number_x_pixel() - 20) * (i % 20) / 20.0,
        10 + (dmi.number_y_pixel() - 20) * (i / 20) / 20.0));
    hexpect.push_back(dem->height_reference_surface(*pts.back()));
  }
  // Fresh objects, so the threads do the tile reads.
  img = std::make_shared<GdalRasterImage>(stereo_test_data_dir() +
                                          "10MAY21-1.tif");
  img2 = std::make_shared<GdalRasterImage>(img->data_set(), 1, 2, 16, -1);
  dem = std::make_shared<GdalDem>(test_data_dir() + "usgs_dem/n44w069_10m.tif");
  std::atomic<int> bad_pixel{0};
  std::atomic<int> bad_area{0};
  std::atomic<int> bad_height{0};
  ThreadErrors errs;
  std::vector<std::thread> th;
  th.reserve(8);
  for(int t = 0; t < 8; ++t)
    th.emplace_back(errs.wrap([&, t] {
      std::mt19937 gen(static_cast<unsigned>(t));
      std::uniform_int_distribution<int> line(0, nl - 1);
      std::uniform_int_distribution<int> samp(0, ns - 1);
      for(int k = 0; k < 20000; ++k) {
        const int i = line(gen);
        const int j = samp(gen);
        const RasterImage& r = (k % 2 == 0) ? *img : *img2;
        if(r(i, j) != expect(i, j))
          ++bad_pixel;
        if(k % 500 == 0) {
          const int i0 = std::min(i, nl - 17);
          const int j0 = std::min(j, ns - 17);
          blitz::Array<int, 2> a = r.read(i0, j0, 16, 16);
          if(blitz::any(a != expect(blitz::Range(i0, i0 + 15),
                                    blitz::Range(j0, j0 + 15))))
            ++bad_area;
        }
        if(k % 50 == 0) {
          const auto u = static_cast<std::size_t>((k / 50 + t) % 400);
          // Not exact: a height through a projected map can differ in
          // the last bits between two objects for the same file (seen
          // serially too, before any threading, about 1e-11 m).
          if(std::abs(dem->height_reference_surface(*pts[u]) - hexpect[u]) >
             1e-6)
            ++bad_height;
        }
      }
    }));
  for(auto& x : th)
    x.join();
  errs.rethrow();
  BOOST_CHECK_EQUAL(bad_pixel.load(), 0);
  BOOST_CHECK_EQUAL(bad_area.load(), 0);
  BOOST_CHECK_EQUAL(bad_height.load(), 0);
}

BOOST_AUTO_TEST_CASE(vicar_lite_and_memory)
{
  // Marks: VicarLite read only is thread safe, update isn't; MemoryDem
  // and DemMapInfoOffset.
  const std::string img_name = stereo_test_data_dir() + "10MAY21-1.img";
  auto vimg = std::make_shared<VicarLiteRasterImage>(img_name);
  BOOST_CHECK_MESSAGE(vimg->thread_safety() == ThreadSafety::THREAD_SAFE,
                      vimg->thread_unsafe_reason());
  check_thread_safety_members(vimg);
  std::filesystem::copy_file(img_name, "upd.img");
  auto vupd = std::make_shared<VicarLiteRasterImage>("upd.img", 1,
                                                     VicarLiteFile::UPDATE);
  BOOST_CHECK(vupd->thread_safety() == ThreadSafety::NOT_THREAD_SAFE);
  BOOST_CHECK(CopyableHolder(vupd).thread_safety() ==
              ThreadSafety::NOT_THREAD_SAFE);
  auto vdem = std::make_shared<VicarLiteDem>(stereo_test_data_dir() +
                                             "nevada_elv_aoi.img");
  BOOST_CHECK_MESSAGE(vdem->thread_safety() == ThreadSafety::THREAD_SAFE,
                      vdem->thread_unsafe_reason());
  check_thread_safety_members(vdem);
  auto off = std::make_shared<DemMapInfoOffset>(vdem, 10.0);
  BOOST_CHECK(off->thread_safety() == ThreadSafety::THREAD_SAFE);
  check_thread_safety_members(off);
  MapInfo mi = vdem->map_info().subset(0, 0, 50, 40);
  auto mdem = std::make_shared<MemoryDem>(std::make_shared<SimpleDatum>(5), mi);
  mdem->elevation_data = 100;
  BOOST_CHECK(mdem->thread_safety() == ThreadSafety::THREAD_SAFE);
  check_thread_safety_members(mdem);

  // Hammer: VicarLite image pixels and areas, and heights through the
  // offset DEM, from 8 threads.
  const int nl = vimg->number_line();
  const int ns = vimg->number_sample();
  blitz::Array<int, 2> expect = vimg->read(0, 0, nl, ns);
  const MapInfo& dmi = vdem->map_info();
  // The file's map conversion (VicarOgr, which runs one at a time).
  const double ulc_expect = vdem->file().map_info().ulc_x();
  std::vector<std::shared_ptr<GroundCoordinate>> pts;
  std::vector<double> hexpect;
  for(int i = 0; i < 400; ++i) {
    pts.push_back(dmi.ground_coordinate(
        5 + (dmi.number_x_pixel() - 10) * (i % 20) / 20.0,
        5 + (dmi.number_y_pixel() - 10) * (i / 20) / 20.0));
    hexpect.push_back(off->height_reference_surface(*pts.back()));
  }
  std::atomic<int> bad{0};
  ThreadErrors errs;
  std::vector<std::thread> th;
  th.reserve(8);
  for(int t = 0; t < 8; ++t)
    th.emplace_back(errs.wrap([&, t] {
      std::mt19937 gen(static_cast<unsigned>(t));
      std::uniform_int_distribution<int> line(0, nl - 17);
      std::uniform_int_distribution<int> samp(0, ns - 17);
      for(int k = 0; k < 20000; ++k) {
        const int i = line(gen);
        const int j = samp(gen);
        if((*vimg)(i, j) != expect(i, j))
          ++bad;
        if(k % 500 == 0 &&
           blitz::any(vimg->read(i, j, 16, 16) !=
                      expect(blitz::Range(i, i + 15), blitz::Range(j, j + 15))))
          ++bad;
        if(k % 50 == 0) {
          const auto u = static_cast<std::size_t>((k / 50 + t) % 400);
          if(std::abs(off->height_reference_surface(*pts[u]) - hexpect[u]) >
             1e-6)
            ++bad;
        }
        if(k % 4000 == 0 && vdem->file().map_info().ulc_x() != ulc_expect)
          ++bad;
      }
    }));
  for(auto& x : th)
    x.join();
  errs.rethrow();
  BOOST_CHECK_EQUAL(bad.load(), 0);
}

BOOST_AUTO_TEST_SUITE_END()
