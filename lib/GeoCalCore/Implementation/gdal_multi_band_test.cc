#include "unit_test_support.h"
#include "gdal_multi_band.h"
#include "memory_raster_image.h"
#include "raster_image_multi_band_variable.h"
#include "rpc_fixture.h"
#include <memory>

using namespace GeoCal;

BOOST_FIXTURE_TEST_SUITE(gdal_multi_band, RpcFixture)

namespace {
RasterImageMultiBandVariable make_bands(int nline, int nsamp, int nband)
{
  std::vector<std::shared_ptr<RasterImage>> b;
  for(int k = 0; k < nband; ++k) {
    std::shared_ptr<MemoryRasterImage> m =
        std::make_shared<MemoryRasterImage>(nline, nsamp);
    for(int i = 0; i < nline; ++i)
      for(int j = 0; j < nsamp; ++j)
        m->data()(i, j) = 1000 * k + i * nsamp + j;
    b.emplace_back(m);
  }
  return RasterImageMultiBandVariable(b);
}
} // namespace

BOOST_AUTO_TEST_CASE(create_and_read)
{
  {
    GdalMultiBand m("test_out/gdal_mb_create.tif", "GTiff", 8, 10, 3,
                    GdalRasterImage::Int16);
    BOOST_CHECK_EQUAL(m.number_band(), 3);
    BOOST_CHECK_EQUAL(m.raster_image(0).number_line(), 8);
    BOOST_CHECK_EQUAL(m.raster_image(2).number_sample(), 10);
    for(int k = 0; k < 3; ++k)
      for(int i = 0; i < 8; ++i)
        for(int j = 0; j < 10; ++j)
          m.raster_image(k).write(i, j, 100 * k + i - j);
    m.flush();
    BOOST_CHECK(m.gdal_raster_image(1));
    BOOST_CHECK_EQUAL(m.gdal_raster_image(1)->band_id(), 2);
    BOOST_CHECK(m.data_set());
    BOOST_CHECK(m.print_to_string().contains("GdalMultiBand"));
  }
  GdalMultiBand r("test_out/gdal_mb_create.tif");
  BOOST_CHECK_EQUAL(r.number_band(), 3);
  for(int k = 0; k < 3; ++k)
    BOOST_CHECK_EQUAL(r.raster_image(k)(5, 7), 100 * k + 5 - 7);
  blitz::Array<int, 3> all = r.read(2, 3, 4, 5);
  BOOST_CHECK_EQUAL(all.extent(0), 3);
  BOOST_CHECK_EQUAL(all(1, 0, 0), 100 + 2 - 3);
  BOOST_CHECK_EQUAL(all(2, 3, 4), 200 + 5 - 7);
  r.close();
  BOOST_CHECK(r.gdal_raster_image(0)->is_closed());
  // close releases the dataset (it used to keep its own reference)
  BOOST_CHECK(!r.data_set());
  BOOST_CHECK_THROW(r.set_rpc(Rpc()), Exception);
}

BOOST_AUTO_TEST_CASE(save_with_map_and_rpc)
{
  MapInfo mi(std::make_shared<GeodeticConverter>(), 44.5, 36.25, 44.6, 36.15,
             12, 9);
  std::vector<std::shared_ptr<RasterImage>> bands;
  std::shared_ptr<GdalRasterImage> b0(
      new GdalRasterImage("", "MEM", 9, 12, 1, GdalRasterImage::Int32));
  b0->set_map_info(mi);
  b0->set_rpc(rpc);
  for(int i = 0; i < 9; ++i)
    for(int j = 0; j < 12; ++j)
      b0->write(i, j, i * 12 + j);
  b0->flush(); // block reads for the copy only see flushed data
  bands.emplace_back(b0);
  RasterImageMultiBandVariable others = make_bands(9, 12, 4);
  for(int k = 1; k < 4; ++k)
    bands.push_back(others.raster_image_ptr(k));
  RasterImageMultiBandVariable src(bands);
  GdalMultiBand::save("test_out/gdal_mb_save.tif", "GTiff", src, false,
                      GDT_Int32);
  GdalMultiBand r("test_out/gdal_mb_save.tif");
  BOOST_CHECK_EQUAL(r.number_band(), 4);
  for(int k = 0; k < 4; ++k)
    BOOST_CHECK_EQUAL(r.raster_image(k)(8, 11), 1000 * k + 8 * 12 + 11);
  BOOST_CHECK(r.raster_image(0).has_map_info());
  BOOST_CHECK_CLOSE(r.raster_image(0).map_info().ulc_x(), 44.5, 1e-8);
  BOOST_CHECK(r.raster_image(0).has_rpc());
  BOOST_CHECK_CLOSE(r.raster_image(0).rpc().line_scale, rpc.line_scale, 1e-6);
  // Without map info and rpc
  RasterImageMultiBandVariable src2 = make_bands(5, 6, 2);
  GdalMultiBand::save("test_out/gdal_mb_save2.tif", "GTiff", src2);
  GdalMultiBand r2("test_out/gdal_mb_save2.tif");
  BOOST_CHECK_EQUAL(r2.number_band(), 2);
  BOOST_CHECK(!r2.raster_image(0).has_map_info());
  BOOST_CHECK_EQUAL(r2.raster_image(1)(0, 1), 1001 & 255); // Byte
}

BOOST_AUTO_TEST_CASE(set_map_and_rpc_after_creation)
{
  MapInfo mi(std::make_shared<GeodeticConverter>(), 1.0, 2.0, 1.5, 1.5, 10, 10);
  {
    GdalMultiBand m("test_out/gdal_mb_set.tif", "GTiff", 10, 10, 2,
                    GdalRasterImage::Byte);
    m.set_map_info(mi);
    m.set_rpc(rpc);
  }
  GdalMultiBand r("test_out/gdal_mb_set.tif");
  BOOST_CHECK(r.raster_image(1).has_map_info());
  BOOST_CHECK(r.raster_image(1).has_rpc());
  BOOST_CHECK_CLOSE(r.raster_image(0).map_info().ulc_y(), 2.0, 1e-8);
}

// set_map_info and set_rpc reach the band objects (finding 126: only
// the file had them until it was opened again)
BOOST_AUTO_TEST_CASE(set_map_and_rpc_reach_bands)
{
  MapInfo mi(std::make_shared<GeodeticConverter>(), 1.0, 2.0, 1.5, 1.5, 10, 10);
  GdalMultiBand m("test_out/gdal_mb_set_bands.tif", "GTiff", 10, 10, 3,
                  GdalRasterImage::Byte);
  m.set_map_info(mi);
  m.set_rpc(rpc);
  for(int b = 0; b < 3; ++b) {
    BOOST_CHECK(m.raster_image(b).has_map_info());
    BOOST_CHECK(m.raster_image(b).has_rpc());
    BOOST_CHECK_CLOSE(m.raster_image(b).map_info().ulc_y(), 2.0, 1e-8);
  }
}

BOOST_AUTO_TEST_CASE(copy_constructors_and_drivers)
{
  RasterImageMultiBandVariable src = make_bands(20, 30, 3);
  GdalMultiBand::save("test_out/gdal_mb_src.tif", "GTiff", src, false,
                      GDT_Int16);
  GdalMultiBand m("test_out/gdal_mb_src.tif");
  // Copy of a multi band to another driver
  {
    GdalMultiBand c("test_out/gdal_mb_copy.img", "HFA", m);
    BOOST_CHECK_EQUAL(c.number_band(), 3);
    BOOST_CHECK_EQUAL(c.raster_image(2)(10, 11), 2000 + 10 * 30 + 11);
  }
  GdalMultiBand cr("test_out/gdal_mb_copy.img");
  BOOST_CHECK_EQUAL(cr.raster_image(1)(19, 29), 1000 + 19 * 30 + 29);
  // Copy from a single band image
  GdalRasterImage b1("test_out/gdal_mb_src.tif", 2);
  GdalMultiBand c2("test_out/gdal_mb_copy2.tif", "GTiff", b1, "COMPRESS=LZW");
  BOOST_CHECK(c2.number_band() >= 1);
  // Restricting drivers
  GdalMultiBand rd("test_out/gdal_mb_src.tif", 4, "GTiff");
  BOOST_CHECK_EQUAL(rd.number_band(), 3);
  BOOST_CHECK_THROW(GdalMultiBand("test_out/gdal_mb_src.tif", 4, "HFA"),
                    Exception);
  // Failures
  BOOST_CHECK_THROW(GdalMultiBand("test_out/gdal_mb_missing.tif"), Exception);
  BOOST_CHECK_THROW(GdalMultiBand("test_out/x.tif", "NoSuchDriver", m),
                    Exception);
  BOOST_CHECK_THROW(GdalMultiBand("test_out/x.tif", "NoSuchDriver", 4, 4, 1,
                                  GdalRasterImage::Byte),
                    Exception);
  BOOST_CHECK_THROW(GdalMultiBand::save("test_out/x.tif", "NoSuchDriver", src),
                    Exception);
}

BOOST_AUTO_TEST_CASE(serialization)
{
  // Finding 55: a GdalMultiBand can be written to an archive (shelve_image
  // --multi-band of a GDAL file), and its bands share one dataset again.
  if(!have_serialize_supported())
    return;
  {
    GdalMultiBand m("test_out/gdal_mb_ser.tif", "GTiff", 8, 10, 3,
                    GdalRasterImage::Int16);
    for(int k = 0; k < 3; ++k)
      m.raster_image(k).write(5, 7, 100 * k + 3);
  }
  std::shared_ptr<RasterImageMultiBand> m =
      std::make_shared<GdalMultiBand>("test_out/gdal_mb_ser.tif", 2);
  std::string d = serialize_write_string(m);
  std::shared_ptr<RasterImageMultiBand> r =
      serialize_read_string<RasterImageMultiBand>(d);
  std::shared_ptr<GdalMultiBand> g =
      std::dynamic_pointer_cast<GdalMultiBand>(r);
  BOOST_REQUIRE(g);
  BOOST_CHECK_EQUAL(g->number_band(), 3);
  BOOST_CHECK_EQUAL(g->raster_image(0).number_line(), 8);
  BOOST_CHECK_EQUAL(g->raster_image(0).number_sample(), 10);
  for(int k = 0; k < 3; ++k)
    BOOST_CHECK_EQUAL(g->raster_image(k)(5, 7), 100 * k + 3);
  BOOST_CHECK_EQUAL(g->gdal_raster_image(0)->number_tile(), 2);
  BOOST_CHECK(g->gdal_raster_image(2)->data_set() == g->data_set());
  // A file made in memory can't be written
  std::shared_ptr<RasterImageMultiBand> mem = std::make_shared<GdalMultiBand>(
      "", "MEM", 2, 2, 2, GdalRasterImage::Byte);
  BOOST_CHECK_THROW(serialize_write_string(mem), Exception);
}

BOOST_AUTO_TEST_SUITE_END()
