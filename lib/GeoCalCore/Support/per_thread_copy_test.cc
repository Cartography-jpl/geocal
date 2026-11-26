#include "unit_test_support.h"
#include "per_thread_copy.h"
#include "gdal_raster_image.h"
#include "geocal_thread_pool.h"
#include "igc_array.h"
#include "rpc_image_ground_connection.h"
#include "serialize_function.h"
#include "vicar_lite_file.h"
#include <filesystem>

using namespace GeoCal;

BOOST_FIXTURE_TEST_SUITE(per_thread_copy, GlobalFixture)

BOOST_AUTO_TEST_CASE(sharing)
{
  if(!have_serialize_supported())
    return;
  // Two image ground connections sharing one DEM.
  auto dem = std::make_shared<VicarLiteDem>(stereo_test_data_dir() +
                                            "nevada_elv_aoi.img");
  std::vector<std::shared_ptr<ImageGroundConnection>> igcv;
  for(const char* i : {"1", "2"}) {
    auto img = std::make_shared<VicarLiteRasterImage>(stereo_test_data_dir() +
                                                      "10MAY21-" + i + ".img");
    igcv.push_back(std::make_shared<RpcImageGroundConnection>(
        img->rpc(), dem, img, std::string("Image ") + i));
  }
  auto igccol = std::make_shared<IgcArray>(igcv);
  std::vector<std::shared_ptr<IgcArray>> c = GeoCal::per_thread_copy(igccol, 3);
  BOOST_REQUIRE_EQUAL(c.size(), 3U);
  ImageCoordinate ic(10, 20);
  std::shared_ptr<GroundCoordinate> gc = igccol->ground_coordinate(1, ic);
  for(std::size_t i = 0; i < c.size(); ++i) {
    BOOST_REQUIRE(c[i]);
    BOOST_CHECK(c[i] != igccol);
    // Shared within a copy, not between copies or with the original.
    const auto& d0 = c[i]->image_ground_connection(0)->dem_ptr();
    BOOST_CHECK(d0 == c[i]->image_ground_connection(1)->dem_ptr());
    BOOST_CHECK(d0 != dem);
    for(std::size_t j = 0; j < i; ++j)
      BOOST_CHECK(d0 != c[j]->image_ground_connection(0)->dem_ptr());
    BOOST_CHECK(distance(*c[i]->ground_coordinate(1, ic), *gc) < 1e-6);
  }
}

BOOST_AUTO_TEST_CASE(null_and_number)
{
  std::shared_ptr<GdalRasterImage> null;
  auto c = GeoCal::per_thread_copy(null, 2);
  BOOST_REQUIRE_EQUAL(c.size(), 2U);
  BOOST_CHECK(!c[0] && !c[1]);
  BOOST_CHECK_THROW((void)GeoCal::per_thread_copy(null, -1), Exception);
  if(!have_serialize_supported())
    return;
  auto img = std::make_shared<GdalRasterImage>(stereo_test_data_dir() +
                                               "10MAY21-1.tif");
  BOOST_CHECK_EQUAL(GeoCal::per_thread_copy(img, 0).size(), 0U);
}

BOOST_AUTO_TEST_CASE(no_serialization)
{
  if(have_serialize_supported())
    return;
  auto img = std::make_shared<GdalRasterImage>(stereo_test_data_dir() +
                                               "10MAY21-1.tif");
  BOOST_CHECK_THROW((void)GeoCal::per_thread_copy(img, 1), std::runtime_error);
}

BOOST_AUTO_TEST_CASE(file_names_and_threads)
{
  if(!have_serialize_supported())
    return;
  namespace fs = std::filesystem;
  fs::copy_file(stereo_test_data_dir() + "10MAY21-1.tif", "img.tif");
  fs::create_directory("sub");
  auto img = std::make_shared<GdalRasterImage>("img.tif");
  const int ntask = 4;
  std::vector<std::shared_ptr<GdalRasterImage>> c;
  {
    // Inside a file write, a string write saves names relative to the
    // file's directory ("../img.tif" here); a copy must not.
    const ArchiveWriteDirectory wdir(fs::current_path() / "sub");
    c = GeoCal::per_thread_copy(img, ntask);
    BOOST_CHECK(archive_write_directory() == fs::current_path() / "sub");
  }
  const std::string abs_name = (fs::current_path() / "img.tif").string();
  for(const auto& ci : c) {
    BOOST_CHECK_EQUAL(ci->file_names()[0], abs_name);
    BOOST_CHECK_EQUAL(ci->resolved_file_names()[0], abs_name);
  }
  // Each task reads through its own copy (a GdalRasterImage's tile
  // cache isn't thread safe), and gets what the original reads.
  const int nline = img->number_line();
  std::vector<long> sum(static_cast<std::size_t>(ntask), 0);
  parallel_row_blocks(nline, ntask, [&](int Task, int Istart, int Iend) {
    const GdalRasterImage& ti = *c[static_cast<std::size_t>(Task)];
    for(int i = Istart; i < Iend; ++i)
      for(int j = 0; j < ti.number_sample(); j += 7)
        sum[static_cast<std::size_t>(Task)] += ti.read(i, j);
  });
  long expect = 0;
  for(int i = 0; i < nline; ++i)
    for(int j = 0; j < img->number_sample(); j += 7)
      expect += img->read(i, j);
  long total = 0;
  for(long s : sum)
    total += s;
  BOOST_CHECK_EQUAL(total, expect);
}

BOOST_AUTO_TEST_SUITE_END()
