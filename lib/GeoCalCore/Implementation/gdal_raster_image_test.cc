#include "geocal_build_config.h"
#include "unit_test_support.h"
#include "gdal_raster_image.h"
#include "rpc_fixture.h"
#include "memory_raster_image.h"
#include "raster_image_multi_band_variable.h"
#include "ogr_coordinate.h"
#include "geodetic.h"
#include <memory>
#include <fstream>
#include <filesystem>
#include <array>
using namespace GeoCal;

// Each test case runs in its own directory (GlobalFixture), so a test
// case that reads a file writes it first, with these.

// A small byte image with no map info or RPC.
namespace {
void write_plain_file(const std::string& fname)
{
  GdalRasterImage out(fname, "GTiff", 20, 30, 1, GdalRasterImage::Byte);
  for(int i = 0; i < 20; ++i)
    for(int j = 0; j < 30; ++j)
      out.write(i, j, (i + j) % 256);
}
} // namespace

// The image map_info_round_trip writes: 20 x 25, value i * 0.5 + j, with
// map info.
namespace {
void write_map_info_file(const std::string& fname)
{
  MapInfo mi(std::make_shared<GeodeticConverter>(), 44.5, 36.25, 44.75, 36.0,
             25, 20);
  GdalRasterImage out(fname, "GTiff", mi, 1, GdalRasterImage::Float32);
  for(int i = 0; i < 20; ++i)
    for(int j = 0; j < 25; ++j)
      out.write(i, j, (i * 0.5 + j));
}
} // namespace

// The image multi_band_round_trip writes: 12 x 14, 3 bands, band 1 is
// i * 100 + j, band 2 its negative, band 3 is 7.
namespace {
void write_three_band_file(const std::string& fname)
{
  GdalRasterImage b1(fname, "GTiff", 12, 14, 3, GdalRasterImage::Int16);
  GdalRasterImage b2(b1.data_set(), 2);
  GdalRasterImage b3(b1.data_set(), 3);
  for(int i = 0; i < 12; ++i)
    for(int j = 0; j < 14; ++j) {
      b1.write(i, j, i * 100 + j);
      b2.write(i, j, -(i * 100 + j));
      b3.write(i, j, 7);
    }
}
} // namespace

BOOST_FIXTURE_TEST_SUITE(gdal_raster_image, GlobalFixture)

BOOST_AUTO_TEST_CASE(basic_test)
{
  std::string fname = test_data_dir() + "cib_sample.img";
  GdalRasterImage d(fname);
  BOOST_CHECK_EQUAL(d.number_tile_line(), 64);
  BOOST_CHECK_EQUAL(d.number_tile_sample(), 64);
  BOOST_CHECK_EQUAL(d.number_line(), 200);
  BOOST_CHECK_EQUAL(d.number_sample(), 100);
  BOOST_CHECK_EQUAL(d(10, 20), 58);
  blitz::Array<int, 2> r = d.read(10, 20, 30, 40);
  BOOST_CHECK_EQUAL(r.rows(), 30);
  BOOST_CHECK_EQUAL(r.cols(), 40);
  BOOST_CHECK_EQUAL(r(0, 0), d(10, 20));
  GdalRasterImage d2(
      "test_out/test.tif", "gtiff", 100, 200, 1, GDT_Byte,
      "TILED=YES BLOCKXSIZE=16 BLOCKYSIZE=32 COMPRESS=JPEG JPEG_QUALITY=90");

  std::string fname2 = test_data_dir() + "argus_camera6.jpg";
  GdalRasterImage d3(fname2);
  BOOST_CHECK_CLOSE(d3.metadata<double>("EXIF_FocalPlaneXResolution"), 3957.72,
                    1e-4);
  BOOST_CHECK_CLOSE(d3.metadata<double>("EXIF_FocalPlaneYResolution"), 3961.9,
                    1e-4);
  BOOST_CHECK_CLOSE(d3.metadata<double>("EXIF_FocalLength"), 400.0, 1e-4);
  std::vector<std::shared_ptr<RasterImage>> a =
      GdalRasterImage::read_all_bands(fname2);
  BOOST_CHECK_EQUAL(static_cast<int>(a.size()), 3);
  BOOST_CHECK_EQUAL(a[0]->number_line(), 3744);
  BOOST_CHECK_EQUAL(a[0]->number_sample(), 5616);
  BOOST_CHECK_EQUAL((*a[0])(99, 100), 45);
  BOOST_CHECK_EQUAL((*a[1])(99, 100), 48);
  BOOST_CHECK_EQUAL((*a[2])(99, 100), 81);
  GdalRasterImage::save_to_erdas("test_out/cib_sample1.img", d);
  GdalRasterImage::save_to_erdas("test_out/cib_sample2.img", d, d, d);
  GdalRasterImage::save("test_out/cib_sample1.tif", "GTiff", d, GDT_Byte, "",
                        true);
  GdalRasterImage::save("test_out/cib_sample2.tif", "GTiff", d, d, d, GDT_Byte,
                        "PHOTOMETRIC=RGB", true);
}

BOOST_AUTO_TEST_CASE(rotated_image)
{
  // Prior to GDAL 1.11, this had mapinfo. The new version of GDAL
  // doesn't create a map, but rather has 4 GCPs for the 4
  // corners. This is actually more correct, but it is
  // different. Right now, I don't think this causes problem
  // anywhere. But we'll leave this commented out to make it clear
  // that this behavior has been changed.
  // std::string f = test_data_dir() + "rpc.ntf";
  // GdalRasterImage g(f);
  // MapInfo m = g.map_info();
  // BOOST_CHECK_CLOSE(m.ulc_x(), 44.826373456790115, 1e-7);
  // BOOST_CHECK_CLOSE(m.ulc_y(), 35.881944444444443, 1e-7);
  // BOOST_CHECK_CLOSE(m.lrc_x(), 44.826682098765467, 1e-7);
  // BOOST_CHECK_CLOSE(m.lrc_y(), 35.881944444444443, 1e-7);
}

BOOST_FIXTURE_TEST_CASE(create, RpcFixture)
{
  GdalRasterImage out("test_out/gdalrpc.tif", "gtiff", 10, 11, 1,
                      GdalRasterImage::Byte);
  out.set_rpc(rpc);
}

BOOST_AUTO_TEST_CASE(nitf_corner)
{
#ifndef HAVE_VICAR_GDALPLUGIN
  // Test requires VICAR gdalplugin, so skip if we don't have this.
  return;
#endif
  // File without NITF corner, should return null pointer.
  std::string f = test_data_dir() + "rpc.ntf";
  GdalRasterImage g(f);
  std::shared_ptr<MapInfo> m = g.map_info_from_nitf_corner();
  BOOST_CHECK(!m.get());
  // File with NITF corner
  f = test_data_dir() + "Stereo/10MAY21-1.img";
  GdalRasterImage g2(f);
  std::shared_ptr<MapInfo> m2 = g2.map_info_from_nitf_corner();
  BOOST_CHECK(m2.get());
  Geodetic gc_ulc(g2.metadata<double>("NITF_CORNERLAT1"),
                  g2.metadata<double>("NITF_CORNERLON1"));
  Geodetic gc_urc(g2.metadata<double>("NITF_CORNERLAT2"),
                  g2.metadata<double>("NITF_CORNERLON2"));
  Geodetic gc_lrc(g2.metadata<double>("NITF_CORNERLAT3"),
                  g2.metadata<double>("NITF_CORNERLON3"));
  Geodetic gc_llc(g2.metadata<double>("NITF_CORNERLAT4"),
                  g2.metadata<double>("NITF_CORNERLON4"));
  // The corners are the outer corners of the image (bug hunt finding
  // 122), MapInfo's -0.5 and size - 0.5.
  std::shared_ptr<GroundCoordinate> gc = m2->ground_coordinate(-0.5, -0.5);
  BOOST_CHECK(distance(gc_ulc, *gc) < 0.5);
  gc = m2->ground_coordinate(g2.number_sample() - 0.5, -0.5);
  BOOST_CHECK(distance(gc_urc, *gc) < 0.5);
  gc = m2->ground_coordinate(g2.number_sample() - 0.5, g2.number_line() - 0.5);
  BOOST_CHECK(distance(gc_lrc, *gc) < 0.5);
  gc = m2->ground_coordinate(-0.5, g2.number_line() - 0.5);
  BOOST_CHECK(distance(gc_llc, *gc) < 0.5);
}

BOOST_AUTO_TEST_CASE(serialization)
{
  if(!have_serialize_supported())
    return;
  std::string fname = test_data_dir() + "cib_sample.img";
  std::shared_ptr<RasterImage> img(new GdalRasterImage(fname));
  std::string d = serialize_write_string(img);
  if(false)
    std::cerr << d;
  std::shared_ptr<RasterImage> imgr = serialize_read_string<RasterImage>(d);
  BOOST_CHECK_EQUAL(imgr->number_tile_line(), 64);
  BOOST_CHECK_EQUAL(imgr->number_tile_sample(), 64);
  BOOST_CHECK_EQUAL(imgr->number_line(), 200);
  BOOST_CHECK_EQUAL(imgr->number_sample(), 100);
  BOOST_CHECK_EQUAL((*imgr)(10, 20), 58);
}

BOOST_AUTO_TEST_CASE(handle_point)
{
  // Test data where we have data as point instead of image.
  double ulc_x = 50;
  double ulc_y = 60;
  double x_pixel_res = 0.25;
  double y_pixel_res = -0.50;
  int number_x_pixel = 100;
  int number_y_pixel = 200;
  MapInfo mi(std::shared_ptr<CoordinateConverter>(new GeodeticConverter), ulc_x,
             ulc_y, ulc_x + x_pixel_res * number_x_pixel,
             ulc_y + y_pixel_res * number_y_pixel, number_x_pixel,
             number_y_pixel, true);
  GdalRasterImage d("test_out/gdal_point.tif", "gtiff", mi, 1,
                    GdalRasterImage::Int16);
  int val = 0;
  for(int i = 0; i < d.number_line(); ++i)
    for(int j = 0; j < d.number_sample(); ++j)
      d.write(i, j, ++val);
  d.close();
  GdalRasterImage d2("test_out/gdal_point.tif");
  BOOST_CHECK(d2.map_info().is_point());
  BOOST_CHECK(
      distance(*d.ground_coordinate(0, 0), *d2.ground_coordinate(0, 0)) < 0.1);
  BOOST_CHECK(distance(*d.ground_coordinate(50, 70),
                       *d2.ground_coordinate(50, 70)) < 0.1);
}

BOOST_AUTO_TEST_CASE(handle_point_read)
{
  // Normally skip, since this depends on specific file. Note that the
  // functionality of this is really tested already by the unit test
  // above.
  return;
  GdalRasterImage f("/data/smyth/Temp/N30E075.hgt");
  BOOST_CHECK(f.map_info().is_point());
}

// Pattern that fits in the range of every data type, with a fractional
// part for floating point.
namespace {
double test_pattern(int i, int j, bool fractional)
{
  double v = ((i * 31 + j * 7) % 200) + 1;
  return fractional ? v + 0.25 : v;
}
} // namespace

BOOST_AUTO_TEST_CASE(data_type_round_trip)
{
  auto types = std::to_array<int>(
      {GdalRasterImage::Byte, GdalRasterImage::UInt16, GdalRasterImage::Int16,
       GdalRasterImage::UInt32, GdalRasterImage::Int32,
       GdalRasterImage::Float32, GdalRasterImage::Float64});
  for(int dt : types) {
    std::string fname = "test_out/gdal_dt_" + std::to_string(dt) + ".tif";
    bool frac =
        (dt == GdalRasterImage::Float32 || dt == GdalRasterImage::Float64);
    {
      GdalRasterImage out(fname, "GTiff", 20, 30, 1, dt);
      BOOST_CHECK_EQUAL(out.raster_data_type(), dt);
      BOOST_CHECK_EQUAL(out.copy_needs_double(), frac);
      BOOST_CHECK_EQUAL(out.number_line(), 20);
      BOOST_CHECK_EQUAL(out.number_sample(), 30);
      for(int i = 0; i < 20; ++i)
        for(int j = 0; j < 30; ++j) {
          if(frac)
            out.write(i, j, test_pattern(i, j, true));
          else
            out.write(i, j, static_cast<int>(test_pattern(i, j, false)));
        }
      out.close();
      BOOST_CHECK(out.is_closed());
    }
    GdalRasterImage in(fname);
    BOOST_CHECK_EQUAL(in.raster_data_type(), dt);
    BOOST_CHECK_EQUAL(in.number_line(), 20);
    BOOST_CHECK_EQUAL(in.number_sample(), 30);
    BOOST_CHECK_EQUAL(gdal_band_type(fname), static_cast<GDALDataType>(dt));
    BOOST_CHECK_EQUAL(gdal_driver_name(fname), "GTiff");
    for(int i = 0; i < 20; ++i)
      for(int j = 0; j < 30; ++j) {
        if(frac)
          BOOST_CHECK_EQUAL(in.read_double(i, j, 1, 1)(0, 0),
                            test_pattern(i, j, true));
        else
          BOOST_CHECK_EQUAL(in(i, j),
                            static_cast<int>(test_pattern(i, j, false)));
      }
  }
  // Data types we don't support
  BOOST_CHECK_THROW(
      GdalRasterImage("test_out/gdal_cint.tif", "GTiff", 4, 4, 1, GDT_CInt16),
      Exception);
}

BOOST_AUTO_TEST_CASE(multi_band_round_trip)
{
  {
    GdalRasterImage b1("test_out/gdal_3band.tif", "GTiff", 12, 14, 3,
                       GdalRasterImage::Int16);
    GdalRasterImage b2(b1.data_set(), 2);
    GdalRasterImage b3(b1.data_set(), 3);
    BOOST_CHECK_EQUAL(b1.band_id(), 1);
    BOOST_CHECK_EQUAL(b2.band_id(), 2);
    BOOST_CHECK_EQUAL(b3.band_id(), 3);
    for(int i = 0; i < 12; ++i)
      for(int j = 0; j < 14; ++j) {
        b1.write(i, j, i * 100 + j);
        b2.write(i, j, -(i * 100 + j));
        b3.write(i, j, 7);
      }
  }
  GdalRasterImage r1("test_out/gdal_3band.tif", 1);
  GdalRasterImage r2("test_out/gdal_3band.tif", 2);
  GdalRasterImage r3("test_out/gdal_3band.tif", 3);
  BOOST_CHECK_EQUAL(r2.band_id(), 2);
  for(int i = 0; i < 12; ++i)
    for(int j = 0; j < 14; ++j) {
      BOOST_CHECK_EQUAL(r1(i, j), i * 100 + j);
      BOOST_CHECK_EQUAL(r2(i, j), -(i * 100 + j));
      BOOST_CHECK_EQUAL(r3(i, j), 7);
    }
  std::vector<std::shared_ptr<RasterImage>> all =
      GdalRasterImage::read_all_bands("test_out/gdal_3band.tif");
  BOOST_CHECK_EQUAL(static_cast<int>(all.size()), 3);
  BOOST_CHECK_EQUAL((*all[1])(3, 4), -304);
  BOOST_CHECK_EQUAL((*all[2])(11, 13), 7);
  // Failures: band out of range
  BOOST_CHECK_THROW(GdalRasterImage("test_out/gdal_3band.tif", 4), Exception);
  BOOST_CHECK_THROW(GdalRasterImage("test_out/gdal_3band.tif", 0), Exception);
  BOOST_CHECK_THROW(GdalRasterImage(r1.data_set(), 4), Exception);
  BOOST_CHECK_THROW(GdalRasterImage(std::shared_ptr<GDALDataset>(), 1),
                    Exception);
}

BOOST_AUTO_TEST_CASE(missing_and_bad_files)
{
  BOOST_CHECK_THROW(GdalRasterImage("test_out/does_not_exist.tif"), Exception);
  BOOST_CHECK_THROW(gdal_band_type("test_out/does_not_exist.tif"), Exception);
  BOOST_CHECK_THROW(gdal_driver_name("test_out/does_not_exist.tif"), Exception);
  BOOST_CHECK_THROW(gdal_has_map_info("test_out/does_not_exist.tif"),
                    Exception);
  BOOST_CHECK_THROW(gdal_rpc("test_out/does_not_exist.tif"), Exception);
  BOOST_CHECK_THROW(GdalRasterImage("test_out/x.tif", "NoSuchDriver", 4, 4, 1,
                                    GdalRasterImage::Byte),
                    Exception);
  // Creating in a directory that doesn't exist
  BOOST_CHECK_THROW(GdalRasterImage("test_out/no_such_dir/x.tif", "GTiff", 4, 4,
                                    1, GdalRasterImage::Byte),
                    Exception);
  // A file that isn't an image
  std::string bad = "test_out/not_an_image.tif";
  {
    std::ofstream os(bad.c_str());
    os << "This is not a TIFF file.\n";
  }
  BOOST_CHECK_THROW(GdalRasterImage g(bad), Exception);
  // Restricting the allowed drivers
  BOOST_CHECK_THROW(
      GdalRasterImage(test_data_dir() + "cib_sample.img", 1, "GTiff"),
      Exception);
  GdalRasterImage ok(test_data_dir() + "cib_sample.img", 1, "HFA");
  BOOST_CHECK_EQUAL(ok.number_line(), 200);
  BOOST_CHECK_EQUAL(ok(10, 20), 58);
  BOOST_CHECK_THROW(
      GdalRasterImage(test_data_dir() + "cib_sample.img", 2, "HFA"), Exception);
  // Copy constructor with a bad driver
  BOOST_CHECK_THROW(GdalRasterImage("test_out/x.tif", "NoSuchDriver", ok),
                    Exception);
}

BOOST_AUTO_TEST_CASE(map_info_round_trip)
{
  MapInfo mi(std::make_shared<GeodeticConverter>(), 44.5, 36.25, 44.75, 36.0,
             25, 20);
  {
    GdalRasterImage out("test_out/gdal_mapinfo.tif", "GTiff", mi, 1,
                        GdalRasterImage::Float32);
    BOOST_CHECK(out.has_map_info());
    BOOST_CHECK(!out.has_rpc());
    for(int i = 0; i < 20; ++i)
      for(int j = 0; j < 25; ++j)
        out.write(i, j, (i * 0.5 + j));
  }
  BOOST_CHECK(gdal_has_map_info("test_out/gdal_mapinfo.tif"));
  GdalRasterImage in("test_out/gdal_mapinfo.tif");
  BOOST_CHECK(in.has_map_info());
  BOOST_CHECK(!in.map_info().is_point());
  BOOST_CHECK_CLOSE(in.map_info().ulc_x(), 44.5, 1e-8);
  BOOST_CHECK_CLOSE(in.map_info().ulc_y(), 36.25, 1e-8);
  BOOST_CHECK_CLOSE(in.map_info().lrc_x(), 44.75, 1e-8);
  BOOST_CHECK_CLOSE(in.map_info().lrc_y(), 36.0, 1e-8);
  BOOST_CHECK_EQUAL(in.map_info().number_x_pixel(), 25);
  BOOST_CHECK_EQUAL(in.map_info().number_y_pixel(), 20);
  BOOST_CHECK(dynamic_cast<const GeodeticConverter*>(
      &in.map_info().coordinate_converter()));
  // Geographic coordinates: ground_coordinate agrees with the MapInfo
  std::shared_ptr<GroundCoordinate> g = in.ground_coordinate(5, 7);
  BOOST_CHECK_SMALL(g->longitude() - (44.5 + 7.5 * 0.01), 1e-9);
  BOOST_CHECK_SMALL(g->latitude() - (36.25 - 5.5 * 0.0125), 1e-9);
  BOOST_CHECK_EQUAL(in.read_double(5, 7, 1, 1)(0, 0), 5 * 0.5 + 7);
  // Set map info afterwards
  GdalRasterImage out2("test_out/gdal_mapinfo2.tif", "GTiff", 20, 25, 1,
                       GdalRasterImage::Byte);
  BOOST_CHECK(!out2.has_map_info());
  out2.set_map_info(mi);
  BOOST_CHECK(out2.has_map_info());
  BOOST_CHECK_CLOSE(out2.map_info().ulc_x(), 44.5, 1e-8);
  // Size must match the file
  MapInfo mi_bad(std::make_shared<GeodeticConverter>(), 44.5, 36.25, 44.75,
                 36.0, 26, 20);
  BOOST_CHECK_THROW(out2.set_map_info(mi_bad), Exception);
  MapInfo mi_bad2(std::make_shared<GeodeticConverter>(), 44.5, 36.25, 44.75,
                  36.0, 25, 21);
  BOOST_CHECK_THROW(out2.set_map_info(mi_bad2), Exception);
  // No map info: reading it is an error
  write_plain_file("test_out/gdal_plain.tif");
  GdalRasterImage nomap("test_out/gdal_plain.tif");
  BOOST_CHECK(!nomap.has_map_info());
  BOOST_CHECK_THROW(nomap.gdal_data_base().map_info(), Exception);
  BOOST_CHECK_THROW(nomap.gdal_data_base().linear_unit_name(), Exception);
  BOOST_CHECK_THROW(nomap.gdal_data_base().linear_unit_scale(), Exception);
}

BOOST_AUTO_TEST_CASE(projected_map_info)
{
  // UTM zone 11N (EPSG 32611) in meters.
  std::shared_ptr<CoordinateConverter> conv(
      new OgrCoordinateConverter(OgrWrapper::from_epsg(32611)));
  MapInfo mi(conv, 400000, 3800000, 400000 + 30 * 15, 3800000 - 30 * 10, 15,
             10);
  {
    GdalRasterImage out("test_out/gdal_utm.tif", "GTiff", mi, 1,
                        GdalRasterImage::UInt16);
    out.write(0, 0, 123);
  }
  GdalRasterImage in("test_out/gdal_utm.tif");
  BOOST_CHECK(in.has_map_info());
  BOOST_CHECK_EQUAL(in(0, 0), 123);
  BOOST_CHECK_CLOSE(in.map_info().ulc_x(), 400000, 1e-8);
  BOOST_CHECK_CLOSE(in.map_info().ulc_y(), 3800000, 1e-8);
  BOOST_CHECK_CLOSE(in.map_info().resolution_meter(), 30, 0.1);
  BOOST_CHECK(!dynamic_cast<const GeodeticConverter*>(
      &in.map_info().coordinate_converter()));
  BOOST_CHECK_EQUAL(in.gdal_data_base().linear_unit_name(), "metre");
  BOOST_CHECK_CLOSE(in.gdal_data_base().linear_unit_scale(), 1.0, 1e-8);
  // Pixel center (0.5, 0.5) of the upper left pixel
  std::shared_ptr<GroundCoordinate> g = in.ground_coordinate(0, 0);
  std::shared_ptr<GroundCoordinate> g2 = mi.ground_coordinate(0, 0);
  BOOST_CHECK(distance(*g, *g2) < 1e-3);
  // Zone 11N central meridian is -117 degrees; x=500000 is on it.
  std::shared_ptr<GroundCoordinate> gc = mi.ground_coordinate(100000.0 / 30, 0);
  BOOST_CHECK_SMALL(gc->longitude() + 117.0, 3e-4); // within half a pixel
}

BOOST_FIXTURE_TEST_CASE(rpc_round_trip, RpcFixture)
{
  {
    GdalRasterImage out("test_out/gdal_rpc_rt.tif", "GTiff", 10, 11, 1,
                        GdalRasterImage::Byte);
    BOOST_CHECK(!out.has_rpc());
    out.set_rpc(rpc);
    BOOST_CHECK(out.has_rpc());
    Rpc r = out.rpc();
    BOOST_CHECK_CLOSE(r.line_offset, rpc.line_offset, 1e-6);
  }
  BOOST_CHECK(
      gdal_has_rpc(*GdalRasterImage("test_out/gdal_rpc_rt.tif").data_set()));
  GdalRasterImage in("test_out/gdal_rpc_rt.tif");
  BOOST_CHECK(in.has_rpc());
  Rpc r = in.rpc();
  BOOST_CHECK(r.rpc_type == Rpc::RPC_B);
  BOOST_CHECK_CLOSE(r.height_offset, rpc.height_offset, 1e-6);
  BOOST_CHECK_CLOSE(r.longitude_offset, rpc.longitude_offset, 1e-6);
  // The RPC is usable for the same ground point
  ImageCoordinate ic = r.image_coordinate(gp);
  ImageCoordinate ic0 = rpc.image_coordinate(gp);
  BOOST_CHECK_SMALL(ic.line - ic0.line, 0.05);
  BOOST_CHECK_SMALL(ic.sample - ic0.sample, 0.05);
  // Also available straight from the file name
  Rpc r2 = gdal_rpc("test_out/gdal_rpc_rt.tif");
  BOOST_CHECK_CLOSE(r2.sample_scale, rpc.sample_scale, 1e-6);
  // Type A is preserved
  {
    GdalRasterImage out("test_out/gdal_rpc_a.tif", "GTiff", 10, 11, 1,
                        GdalRasterImage::Byte);
    out.set_rpc(rpc.rpc_type_a());
  }
  GdalRasterImage ina("test_out/gdal_rpc_a.tif");
  BOOST_CHECK(ina.rpc().rpc_type == Rpc::RPC_A);
  ic = ina.rpc().image_coordinate(gp);
  BOOST_CHECK_SMALL(ic.line - ic0.line, 0.05);
  // Planet RPC keeps its NAIF code
  Rpc mars(rpc);
  mars.naif_code(499);
  {
    GdalRasterImage out("test_out/gdal_rpc_mars.tif", "GTiff", 10, 11, 1,
                        GdalRasterImage::Byte);
    out.set_rpc(mars);
  }
  GdalRasterImage inm("test_out/gdal_rpc_mars.tif");
  BOOST_CHECK_EQUAL(inm.rpc().naif_code(), 499);
  // No RPC in a file without one
  write_plain_file("test_out/gdal_plain.tif");
  GdalRasterImage nor("test_out/gdal_plain.tif");
  BOOST_CHECK(!nor.has_rpc());
  BOOST_CHECK_THROW(nor.rpc(), MetadataMissing);
  // The file name of the RPC is also written as NITF corners
  BOOST_CHECK(in.has_metadata("NITF_CORNERLAT1"));
  std::shared_ptr<MapInfo> mc = in.map_info_from_nitf_corner(true);
  BOOST_CHECK(mc);
  // The corners are where the RPC puts them (at height offset)
  std::shared_ptr<GroundCoordinate> g1 =
      rpc.ground_coordinate(ImageCoordinate(-0.5, -0.5), rpc.height_offset);
  // The outer corner (bug hunt finding 122) agrees with the RPC's, to
  // the approximate (least squares) fit of the four corners (heights
  // differ, so compare latitude and longitude)
  std::shared_ptr<GroundCoordinate> gm = mc->ground_coordinate(-0.5, -0.5);
  BOOST_CHECK_SMALL(g1->latitude() - gm->latitude(), 3e-5);
  BOOST_CHECK_SMALL(g1->longitude() - gm->longitude(), 3e-5);
}

BOOST_AUTO_TEST_CASE(nitf_driver_round_trip)
{
  // NITF is limited in what it stores, but pixels and an RPC
  // with integer offsets survive. Uses the plain GDAL NITF driver.
  RpcFixture f;
  {
    GdalRasterImage out("test_out/gdal_rt.ntf", "NITF", 16, 24, 1,
                        GdalRasterImage::UInt16, "ICORDS=G");
    for(int i = 0; i < 16; ++i)
      for(int j = 0; j < 24; ++j)
        out.write(i, j, i * 1000 + j);
    out.set_rpc(f.rpc);
  }
  BOOST_CHECK_EQUAL(gdal_driver_name("test_out/gdal_rt.ntf"), "NITF");
  GdalRasterImage in("test_out/gdal_rt.ntf");
  BOOST_CHECK_EQUAL(in.number_line(), 16);
  BOOST_CHECK_EQUAL(in.number_sample(), 24);
  BOOST_CHECK_EQUAL(in(15, 23), 15023);
  BOOST_CHECK_EQUAL(in(3, 4), 3004);
  BOOST_CHECK(in.has_rpc());
  Rpc r = in.rpc();
  ImageCoordinate ic = r.image_coordinate(f.gp);
  ImageCoordinate ic0 = f.rpc.image_coordinate(f.gp);
  BOOST_CHECK_SMALL(ic.line - ic0.line, 0.5);
  BOOST_CHECK_SMALL(ic.sample - ic0.sample, 0.5);
}

BOOST_AUTO_TEST_CASE(metadata_handling)
{
  GdalRasterImage img("test_out/gdal_meta.tif", "GTiff", 5, 6, 1,
                      GdalRasterImage::Byte);
  BOOST_CHECK(!img.has_metadata("MY_KEY"));
  BOOST_CHECK_THROW(img.metadata<std::string>("MY_KEY"), MetadataMissing);
  img.set_metadata("MY_KEY", "12.5");
  img.set_metadata("MY_ARR", "1 2 3");
  img.set_metadata("OTHER", "abc", "MYDOMAIN");
  BOOST_CHECK(img.has_metadata("MY_KEY"));
  BOOST_CHECK(!img.has_metadata("MY_KEY", "MYDOMAIN"));
  BOOST_CHECK(img.has_metadata("OTHER", "MYDOMAIN"));
  BOOST_CHECK_EQUAL(img.metadata<std::string>("MY_KEY"), "12.5");
  BOOST_CHECK_CLOSE(img.metadata<double>("MY_KEY"), 12.5, 1e-8);
  BOOST_CHECK_EQUAL(img.metadata<int>("MY_KEY"), 12);
  std::array<int, 3> a = img.metadata<std::array<int, 3>>("MY_ARR");
  BOOST_CHECK_EQUAL(a[0], 1);
  BOOST_CHECK_EQUAL(a[2], 3);
  BOOST_CHECK_EQUAL(img.metadata<std::string>("OTHER", "MYDOMAIN"), "abc");
  std::vector<std::string> keys = img.metadata_list();
  BOOST_CHECK(std::ranges::find(keys, "MY_KEY") != keys.end());
  BOOST_CHECK(std::ranges::find(keys, "MY_ARR") != keys.end());
  BOOST_CHECK(std::ranges::find(keys, "OTHER") == keys.end());
  keys = img.metadata_list("MYDOMAIN");
  BOOST_CHECK_EQUAL(static_cast<int>(keys.size()), 1);
  BOOST_CHECK_EQUAL(keys[0], "OTHER");
  BOOST_CHECK_EQUAL(
      static_cast<int>(img.metadata_list("NO_SUCH_DOMAIN").size()), 0);
  // Metadata is saved in the file (TIFF stores the default domain in
  // its GDAL metadata tag)
  img.close();
  GdalRasterImage in("test_out/gdal_meta.tif");
  BOOST_CHECK_EQUAL(in.metadata<std::string>("MY_KEY"), "12.5");
  // After closing, access is an error
  BOOST_CHECK_THROW(img.metadata<std::string>("MY_KEY"), Exception);
  BOOST_CHECK_THROW(img.has_metadata("MY_KEY"), Exception);
  BOOST_CHECK_THROW(img.set_metadata("A", "b"), Exception);
  BOOST_CHECK_THROW(img.metadata_list(), Exception);
  BOOST_CHECK_THROW(img.rpc(), Exception);
}

BOOST_AUTO_TEST_CASE(band_properties)
{
  GdalRasterImage img("test_out/gdal_props.tif", "GTiff", 8, 8, 1,
                      GdalRasterImage::Float32);
  img.set_fill_value(-9999);
  img.set_scale(2.5);
  img.set_offset(10);
  BOOST_CHECK_EQUAL(img.gdal_data_base().no_data_value(), -9999);
  BOOST_CHECK_EQUAL(img.scale(), 2.5);
  BOOST_CHECK_EQUAL(img.offset(), 10);
  BOOST_CHECK(img.update());
  BOOST_CHECK_EQUAL(img.unit_type(), "");
  BOOST_CHECK_EQUAL(static_cast<int>(img.file_names().size()),
                    0); // Created, not opened
  img.close();
  GdalRasterImage in("test_out/gdal_props.tif");
  BOOST_CHECK(!in.update());
  BOOST_CHECK_EQUAL(in.gdal_data_base().no_data_value(), -9999);
  BOOST_CHECK_EQUAL(in.scale(), 2.5);
  BOOST_CHECK_EQUAL(in.offset(), 10);
  BOOST_CHECK_EQUAL(static_cast<int>(in.file_names().size()), 1);
  BOOST_CHECK_EQUAL(in.file_names()[0], "test_out/gdal_props.tif");
}

BOOST_AUTO_TEST_CASE(update_existing_file)
{
  {
    GdalRasterImage out("test_out/gdal_update.tif", "GTiff", 10, 10, 1,
                        GdalRasterImage::Int32);
    for(int i = 0; i < 10; ++i)
      for(int j = 0; j < 10; ++j)
        out.write(i, j, i + j);
  }
  {
    GdalRasterImage upd("test_out/gdal_update.tif", 1, 4, true);
    BOOST_CHECK(upd.update());
    BOOST_CHECK_EQUAL(upd(2, 3), 5);
    upd.write(2, 3, -77);
  }
  GdalRasterImage in("test_out/gdal_update.tif");
  BOOST_CHECK_EQUAL(in(2, 3), -77);
  BOOST_CHECK_EQUAL(in(2, 4), 6);
}

BOOST_AUTO_TEST_CASE(create_copy_and_overview)
{
  {
    GdalRasterImage out("test_out/gdal_ov_src.tif", "GTiff", 256, 300, 1,
                        GdalRasterImage::Byte,
                        "TILED=YES BLOCKXSIZE=64 BLOCKYSIZE=64");
    for(int i = 0; i < 256; ++i)
      for(int j = 0; j < 300; ++j)
        out.write(i, j, (i + j) % 250);
    out.flush();
    std::vector<int> levels = {2, 4};
    out.data_set()->BuildOverviews("NEAREST", 2, levels.data(), 0, nullptr,
                                   GDALDummyProgress, nullptr);
  }
  GdalRasterImage src("test_out/gdal_ov_src.tif");
  BOOST_CHECK_EQUAL(src.number_tile_line(), 64);
  BOOST_CHECK_EQUAL(src.number_tile_sample(), 64);
  // Overview with at least 100 samples is the 150 wide one
  std::shared_ptr<RasterImage> ov = src.overview(100);
  BOOST_REQUIRE(ov);
  BOOST_CHECK_EQUAL(ov->number_sample(), 150);
  BOOST_CHECK_EQUAL(ov->number_line(), 128);
  // Smaller than all: pick the smallest that is large enough
  ov = src.overview(60);
  BOOST_REQUIRE(ov);
  BOOST_CHECK_EQUAL(ov->number_sample(), 75);
  // Nothing bigger than the full image
  BOOST_CHECK(!src.overview(1000));
  // Nearest neighbor: overview pixel is every other pixel
  ov = src.overview(100);
  BOOST_CHECK_EQUAL((*ov)(10, 20), src(20, 40));
  // P16 S16: setting the map or the RPC through an overview would write
  // the overview's values as the full image's: it raises
  {
    GdalRasterImage srcu("test_out/gdal_ov_src.tif", 1, "GTiff", "", "", 4,
                         true);
    auto ovg = std::dynamic_pointer_cast<GdalRasterImage>(srcu.overview(100));
    BOOST_REQUIRE(ovg);
    MapInfo mi(std::make_shared<GeodeticConverter>(), 10, 50, 12, 48, 150, 128);
    BOOST_CHECK_THROW(ovg->set_map_info(mi), Exception);
    Rpc r;
    BOOST_CHECK_THROW(ovg->set_rpc(r), Exception);
  }
  // Copy constructor, with a different driver
  GdalRasterImage cp("test_out/gdal_ov_copy.img", "HFA", src);
  BOOST_CHECK_EQUAL(cp.number_line(), 256);
  BOOST_CHECK_EQUAL(cp.number_sample(), 300);
  BOOST_CHECK_EQUAL(cp(100, 200), src(100, 200));
  cp.close();
  GdalRasterImage cpr("test_out/gdal_ov_copy.img");
  BOOST_CHECK_EQUAL(gdal_driver_name("test_out/gdal_ov_copy.img"), "HFA");
  BOOST_CHECK_EQUAL(cpr(255, 299), src(255, 299));
  // write_gdal
  src.write_gdal("test_out/gdal_ov_copy2.tif", "GTiff", "COMPRESS=DEFLATE");
  GdalRasterImage cp2("test_out/gdal_ov_copy2.tif");
  BOOST_CHECK_EQUAL(cp2(17, 18), src(17, 18));
  // Image without overviews
  BOOST_CHECK(!cp2.overview(10));
}

BOOST_AUTO_TEST_CASE(gcps_test)
{
  GdalRasterImage img("test_out/gdal_gcp.tif", "GTiff", 20, 30, 1,
                      GdalRasterImage::Byte);
  BOOST_CHECK(!img.has_gcps());
  BOOST_CHECK_THROW(img.gcps(), Exception);
  std::array<GDAL_GCP, 2> g{};
  GDALInitGCPs(2, g.data());
  g[0].dfGCPLine = 1.5;
  g[0].dfGCPPixel = 2.5;
  g[0].dfGCPX = 44.1;
  g[0].dfGCPY = 35.2;
  g[0].dfGCPZ = 100;
  g[1].dfGCPLine = 10.5;
  g[1].dfGCPPixel = 20.5;
  g[1].dfGCPX = 44.3;
  g[1].dfGCPY = 35.0;
  g[1].dfGCPZ = 200;
  OGRSpatialReference ogr;
  ogr.SetWellKnownGeogCS("WGS84");
  img.data_set()->SetGCPs(2, g.data(), ogr.exportToWkt().c_str());
  GDALDeinitGCPs(2, g.data());
  BOOST_CHECK(img.has_gcps());
  blitz::Array<double, 2> gc = img.gcps();
  BOOST_CHECK_EQUAL(gc.rows(), 2);
  BOOST_CHECK_EQUAL(gc.cols(), 5);
  BOOST_CHECK_EQUAL(gc(0, 0), 1.5);
  BOOST_CHECK_EQUAL(gc(0, 1), 2.5);
  BOOST_CHECK_EQUAL(gc(0, 2), 44.1);
  BOOST_CHECK_EQUAL(gc(0, 3), 35.2);
  BOOST_CHECK_EQUAL(gc(0, 4), 100);
  BOOST_CHECK_EQUAL(gc(1, 1), 20.5);
  BOOST_CHECK_EQUAL(gc(1, 4), 200);
}

BOOST_AUTO_TEST_CASE(nitf_corner_synthetic)
{
  // map_info_from_nitf_corner, using metadata that we set ourselves, so
  // we don't need the VICAR plugin. Corners are the outer corners of
  // the image, (0, 0) etc. in GDAL's convention (bug hunt finding 122).
  GdalRasterImage img("test_out/gdal_corner.tif", "GTiff", 40, 50, 1,
                      GdalRasterImage::Byte);
  BOOST_CHECK(!img.map_info_from_nitf_corner());
  // Upper left (lat, lon) and an axis aligned box 50 x 40 pixels of
  // 0.001 degree each; the corners are the outer corners.
  double ulx = 10.0, uly = 20.0, res = 0.001;
  auto lat = [&](double l) { return uly - l * res; };
  auto lon = [&](double s) { return ulx + s * res; };
  img.set_metadata("NITF_CORNERLAT1", std::to_string(lat(0)));
  img.set_metadata("NITF_CORNERLON1", std::to_string(lon(0)));
  img.set_metadata("NITF_CORNERLAT2", std::to_string(lat(0)));
  img.set_metadata("NITF_CORNERLON2", std::to_string(lon(50)));
  img.set_metadata("NITF_CORNERLAT3", std::to_string(lat(40)));
  img.set_metadata("NITF_CORNERLON3", std::to_string(lon(50)));
  // Missing one corner
  BOOST_CHECK(!img.map_info_from_nitf_corner());
  img.set_metadata("NITF_CORNERLAT4", std::to_string(lat(40)));
  img.set_metadata("NITF_CORNERLON4", std::to_string(lon(0)));
  std::shared_ptr<MapInfo> mi = img.map_info_from_nitf_corner();
  BOOST_REQUIRE(mi);
  BOOST_CHECK_CLOSE(mi->ulc_x(), ulx, 1e-4);
  BOOST_CHECK_CLOSE(mi->ulc_y(), uly, 1e-4);
  BOOST_CHECK_CLOSE(mi->lrc_x(), ulx + 50 * res, 1e-4);
  BOOST_CHECK_CLOSE(mi->lrc_y(), uly - 40 * res, 1e-4);
  BOOST_CHECK_EQUAL(mi->number_x_pixel(), 50);
  BOOST_CHECK_EQUAL(mi->number_y_pixel(), 40);
  // A skewed (non affine) set of corners fails unless approximate is ok
  img.set_metadata("NITF_CORNERLAT4", std::to_string(lat(40) - 0.01));
  BOOST_CHECK_THROW(img.map_info_from_nitf_corner(), Exception);
  BOOST_CHECK(img.map_info_from_nitf_corner(true));
}

BOOST_AUTO_TEST_CASE(save_variants)
{
  MemoryRasterImage r(12, 16), g(12, 16), b(12, 16), ir(12, 16);
  for(int i = 0; i < 12; ++i)
    for(int j = 0; j < 16; ++j) {
      r.data()(i, j) = i + j;
      g.data()(i, j) = 2 * i + j;
      b.data()(i, j) = i + 2 * j;
      ir.data()(i, j) = 100 + i;
    }
  // Single band, both with and without the intermediate copy
  for(bool copy_first : {false, true}) {
    std::string fn =
        std::string("test_out/gdal_save1_") + (copy_first ? "c" : "n") + ".tif";
    GdalRasterImage::save(fn, "GTiff", r, GDT_Int16, "", copy_first);
    GdalRasterImage in(fn);
    BOOST_CHECK_EQUAL(in.raster_data_type(), GDT_Int16);
    BOOST_CHECK_EQUAL(in(11, 15), 26);
    BOOST_CHECK_EQUAL(in(3, 4), 7);
    std::vector<std::shared_ptr<RasterImage>> all =
        GdalRasterImage::read_all_bands(fn);
    BOOST_CHECK_EQUAL(static_cast<int>(all.size()), 1);
  }
  // Three band with fill value
  for(bool copy_first : {false, true}) {
    std::string fn =
        std::string("test_out/gdal_save3_") + (copy_first ? "c" : "n") + ".tif";
    GdalRasterImage::save(fn, "GTiff", r, g, b, GDT_Byte, "", copy_first, 255);
    std::vector<std::shared_ptr<RasterImage>> all =
        GdalRasterImage::read_all_bands(fn);
    BOOST_REQUIRE_EQUAL(static_cast<int>(all.size()), 3);
    BOOST_CHECK_EQUAL((*all[0])(5, 6), 11);
    BOOST_CHECK_EQUAL((*all[1])(5, 6), 16);
    BOOST_CHECK_EQUAL((*all[2])(5, 6), 17);
    GdalRasterImage b2(fn, 2);
    BOOST_CHECK_EQUAL(b2.gdal_data_base().no_data_value(), 255);
  }
  // Save with map info and RPC carried over from the first image
  {
    RpcFixture f;
    MapInfo mi(std::make_shared<GeodeticConverter>(), 44.5, 36.25, 44.6, 36.15,
               16, 12);
    GdalRasterImage src("test_out/gdal_save_src.tif", "GTiff", mi, 1,
                        GdalRasterImage::Byte);
    src.set_rpc(f.rpc);
    for(int i = 0; i < 12; ++i)
      for(int j = 0; j < 16; ++j)
        src.write(i, j, i * 10 + j);
    src.flush(); // block reads (used by save) only see flushed data
    GdalRasterImage::save("test_out/gdal_save_mi.tif", "GTiff", src);
    GdalRasterImage in("test_out/gdal_save_mi.tif");
    BOOST_CHECK(in.has_map_info());
    BOOST_CHECK(in.has_rpc());
    BOOST_CHECK_CLOSE(in.map_info().ulc_x(), 44.5, 1e-8);
    BOOST_CHECK_EQUAL(in(11, 15), 125);
    GdalRasterImage::save("test_out/gdal_save_mi2.tif", "GTiff", src, GDT_Byte,
                          "", true);
    GdalRasterImage in2("test_out/gdal_save_mi2.tif");
    BOOST_CHECK(in2.has_map_info());
    BOOST_CHECK(in2.has_rpc());
  }
  // Erdas variants
  GdalRasterImage::save_to_erdas("test_out/gdal_erdas_rgbir.img", r, g, b, ir);
  GdalRasterImage e4("test_out/gdal_erdas_rgbir.img", 4);
  BOOST_CHECK_EQUAL(e4(3, 3), 103);
  BOOST_CHECK_EQUAL(gdal_driver_name("test_out/gdal_erdas_rgbir.img"), "HFA");
  std::vector<std::shared_ptr<RasterImage>> vec;
  vec.push_back(std::shared_ptr<RasterImage>(new MemoryRasterImage(r)));
  vec.push_back(std::shared_ptr<RasterImage>(new MemoryRasterImage(g)));
  GdalRasterImage::save_to_erdas("test_out/gdal_erdas_vec.img", vec);
  GdalRasterImage ev("test_out/gdal_erdas_vec.img", 2);
  BOOST_CHECK_EQUAL(ev(11, 15), 37);
  // Empty vector is a no-op
  std::vector<std::shared_ptr<RasterImage>> empty;
  GdalRasterImage::save_to_erdas("test_out/gdal_erdas_empty.img", empty);
  std::vector<const RasterImage*> empty2;
  GdalRasterImage::save("test_out/gdal_save_empty.tif", "GTiff", empty2);
  std::ifstream chk("test_out/gdal_save_empty.tif");
  BOOST_CHECK(!chk.good());
  // Multi band input
  std::vector<std::shared_ptr<RasterImage>> bands = vec;
  RasterImageMultiBandVariable mb(bands);
  GdalRasterImage::save_to_erdas("test_out/gdal_erdas_mb.img", mb);
  GdalRasterImage em("test_out/gdal_erdas_mb.img", 2);
  BOOST_CHECK_EQUAL(em(2, 2), 6);
  // Bad driver
  BOOST_CHECK_THROW(GdalRasterImage::save("test_out/x.tif", "NoSuchDriver", r),
                    Exception);
  BOOST_CHECK_THROW(GdalRasterImage::save("test_out/x.tif", "NoSuchDriver", r,
                                          GDT_Byte, "", true),
                    Exception);
}

// A block read (read, read_double, copy) sees tiles that have been written
// but not flushed, and a block write is seen by single pixel reads of tiles
// already in the cache (and isn't overwritten when they are flushed).
BOOST_AUTO_TEST_CASE(block_read_after_unflushed_write)
{
  GdalRasterImage img("test_out/gdal_coherence.tif", "GTiff", 12, 16, 1,
                      GdalRasterImage::Byte);
  img.write(3, 4, 99);
  BOOST_CHECK_EQUAL(img(3, 4), 99);
  BOOST_CHECK_EQUAL(img.read(0, 0, 12, 16)(3, 4), 99);
  // Pixel write (cached, not flushed), then a block write over it and its
  // neighbor
  img.write(5, 6, 10);
  blitz::Array<int, 2> blk(2, 3);
  blk = 20;
  img.write(5, 5, blk);
  BOOST_CHECK_EQUAL(img(5, 6), 20);
  BOOST_CHECK_EQUAL(img(5, 5), 20);
  BOOST_CHECK_EQUAL(img(3, 4), 99);
  img.flush();
  BOOST_CHECK_EQUAL(img.read(5, 5, 2, 3)(0, 1), 20);
  BOOST_CHECK_EQUAL(img.read(3, 4, 1, 1)(0, 0), 99);
}

// The same on a compressed, tiled file with several GDAL blocks and small
// geocal tiles, so pixel writes reach GDAL's block cache through evictions
// and area reads and writes mix with them. Area reads and writes don't
// flush GDAL's cache (only our changed tiles), so this checks that GDAL's
// cache is enough to keep them consistent, and that the file gets it all.
BOOST_AUTO_TEST_CASE(block_read_after_unflushed_write_compressed)
{
  const std::string fname = "test_out/gdal_coherence_deflate.tif";
  auto expect = [](int I, int J) { return (I * 7 + J * 3) % 200; };
  blitz::Array<int, 2> blk(10, 12);
  blk = 222;
  {
    GdalRasterImage img(fname, "GTiff", 64, 64, 1, GdalRasterImage::Byte,
                        "TILED=YES COMPRESS=DEFLATE BLOCKXSIZE=16 "
                        "BLOCKYSIZE=16",
                        2, 8, 8);
    for(int i = 0; i < 64; ++i)
      for(int j = 0; j < 64; ++j)
        img.write(i, j, expect(i, j));
    // Area read across GDAL blocks, while some geocal tiles are unwritten.
    blitz::Array<int, 2> a = img.read(10, 20, 30, 30);
    for(int i = 0; i < 30; ++i)
      for(int j = 0; j < 30; ++j)
        BOOST_CHECK_EQUAL(a(i, j), expect(10 + i, 20 + j));
    // Area write over cached tiles, then pixel and area reads.
    img.write(30, 30, blk);
    BOOST_CHECK_EQUAL(img(35, 35), 222);
    BOOST_CHECK_EQUAL(img(29, 30), expect(29, 30));
    BOOST_CHECK_EQUAL(img.read(28, 28, 14, 16)(2, 2), 222);
    BOOST_CHECK_EQUAL(img.read(28, 28, 14, 16)(1, 2), expect(29, 30));
  }
  GdalRasterImage in(fname);
  for(int i = 0; i < 64; ++i)
    for(int j = 0; j < 64; ++j) {
      const bool in_blk = (i >= 30 && i < 40 && j >= 30 && j < 42);
      BOOST_CHECK_EQUAL(in(i, j), in_blk ? 222 : expect(i, j));
    }
}

// A Geodetic360 map crossing the dateline written to a file reads back as a
// map that still covers both sides (it used to read back as a Geodetic map
// with x past 180, so points east of the dateline were outside it)
BOOST_AUTO_TEST_CASE(geodetic360_map_round_trip)
{
  MapInfo mi(std::make_shared<Geodetic360Converter>(), 170, 20, 190, 10, 20,
             10);
  {
    GdalRasterImage out("test_out/gdal_g360.tif", "GTiff", mi, 1,
                        GdalRasterImage::Byte);
  }
  GdalRasterImage in("test_out/gdal_g360.tif");
  BOOST_CHECK(in.map_info().is_geodetic_360());
  ImageCoordinate ic = in.coordinate(Geodetic(15, -175));
  BOOST_CHECK_CLOSE(ic.sample, 14.5, 1e-6);
  BOOST_CHECK_CLOSE(ic.line, 4.5, 1e-6);
}

// Writing to a file opened read only throws at the write (it used to throw
// from the destructor's flush, which aborts)
BOOST_AUTO_TEST_CASE(write_read_only)
{
  {
    GdalRasterImage out("test_out/gdal_readonly.tif", "GTiff", 4, 5, 1,
                        GdalRasterImage::Byte);
    out.write(1, 1, 3);
  }
  {
    GdalRasterImage in("test_out/gdal_readonly.tif");
    BOOST_CHECK(!in.update());
    BOOST_CHECK_THROW(in.write(1, 2, 5), Exception);
    blitz::Array<int, 2> blk(2, 2);
    blk = 7;
    BOOST_CHECK_THROW(in.write(0, 0, blk), Exception);
    BOOST_CHECK_EQUAL(in(1, 1), 3);
  }
  GdalRasterImage in2("test_out/gdal_readonly.tif");
  BOOST_CHECK_EQUAL(in2(1, 2), 0);
  in2.close();
  BOOST_CHECK_THROW(in2.write(1, 2, 5), Exception);
}

BOOST_FIXTURE_TEST_CASE(print_and_serialize_files, RpcFixture)
{
  write_map_info_file("test_out/gdal_mapinfo.tif");
  {
    GdalRasterImage out("test_out/gdal_rpc_rt.tif", "GTiff", 10, 11, 1,
                        GdalRasterImage::Byte);
    out.set_rpc(rpc);
  }
  write_three_band_file("test_out/gdal_3band.tif");
  GdalRasterImage in("test_out/gdal_mapinfo.tif");
  std::string s = in.print_to_string();
  BOOST_CHECK(s.contains("GDAL Raster Image:"));
  BOOST_CHECK(s.contains("Number line:   20"));
  BOOST_CHECK(s.contains("Map Info:"));
  BOOST_CHECK(s.contains("RPC:           None"));
  GdalRasterImage in2("test_out/gdal_rpc_rt.tif");
  s = in2.print_to_string();
  BOOST_CHECK(s.contains("Map Info:      None"));
  BOOST_CHECK(s.contains("RPC:           \n"));
  if(!have_serialize_supported())
    return;
  // Serialization of a file in the output directory with data and
  // map info
  std::shared_ptr<RasterImage> img(
      new GdalRasterImage("test_out/gdal_mapinfo.tif"));
  std::shared_ptr<RasterImage> imgr =
      serialize_read_string<RasterImage>(serialize_write_string(img));
  BOOST_CHECK_EQUAL(imgr->number_line(), 20);
  BOOST_CHECK(imgr->has_map_info());
  BOOST_CHECK_CLOSE(imgr->map_info().ulc_y(), 36.25, 1e-8);
  BOOST_CHECK_EQUAL(imgr->read_double(5, 7, 1, 1)(0, 0), 5 * 0.5 + 7);
  // Band number is kept
  std::shared_ptr<RasterImage> img2(
      new GdalRasterImage("test_out/gdal_3band.tif", 2));
  std::shared_ptr<RasterImage> img2r =
      serialize_read_string<RasterImage>(serialize_write_string(img2));
  BOOST_CHECK_EQUAL((*img2r)(3, 4), -304);
}

BOOST_AUTO_TEST_CASE(reader)
{
  // RasterImage::reader gives the image's values (unchecked_read_double
  // and unchecked_interpolate), for a read only open (shared tiles,
  // read through the thread's tiles), an update open and an image with
  // the default reader. Small tiles, so the reads cross tiles.
  {
    GdalRasterImage out("test_out/gdal_reader.tif", "GTiff", 40, 50, 1,
                        GdalRasterImage::Int16, "", 4, 8, 16);
    for(int i = 0; i < 40; ++i)
      for(int j = 0; j < 50; ++j)
        out.write(i, j, (i * i + 3 * j) % 97);
  }
  GdalRasterImage ro("test_out/gdal_reader.tif", 1, 4, false, 8, 16);
  GdalRasterImage up("test_out/gdal_reader.tif", 1, 4, true, 8, 16);
  MemoryRasterImage mem(ro);
  for(const RasterImage* img : {static_cast<const RasterImage*>(&ro),
                                static_cast<const RasterImage*>(&up),
                                static_cast<const RasterImage*>(&mem)}) {
    auto rd = img->reader();
    int nbad = 0;
    for(int i = 0; i < 39; ++i)
      for(int j = 0; j < 49; ++j) {
        if(rd->unchecked_read_double(i, j) != img->unchecked_read_double(i, j))
          ++nbad;
        if(rd->unchecked_interpolate(i + 0.3, j + 0.6) !=
           img->unchecked_interpolate(i + 0.3, j + 0.6))
          ++nbad;
      }
    BOOST_CHECK_EQUAL(nbad, 0);
  }
}

BOOST_AUTO_TEST_CASE(tile_size_arguments)
{
  GdalRasterImage out("test_out/gdal_tile.tif", "GTiff", 64, 96, 1,
                      GdalRasterImage::Byte, "", 4, 8, 16);
  BOOST_CHECK_EQUAL(out.number_tile_line(), 8);
  BOOST_CHECK_EQUAL(out.number_tile_sample(), 16);
}

BOOST_AUTO_TEST_CASE(copy_missing_band)
{
  // Bug hunt finding 56: a band the source doesn't have was a
  // segmentation fault, after writing the copy.
  GdalRasterImage src(test_data_dir() + "cib_sample.img");
  std::filesystem::create_directories("test_out");
  std::filesystem::remove("test_out/copy_missing_band.tif");
  BOOST_CHECK_THROW(GdalRasterImage("test_out/copy_missing_band.tif", "GTiff",
                                    src, "", false, 5),
                    Exception);
  BOOST_CHECK_THROW(GdalRasterImage("test_out/copy_missing_band.tif", "GTiff",
                                    src, "", false, 0),
                    Exception);
  BOOST_CHECK(!std::filesystem::exists("test_out/copy_missing_band.tif"));
  GdalRasterImage c("test_out/copy_missing_band.tif", "GTiff", src, "", false,
                    1);
  BOOST_CHECK_EQUAL(c.read(10, 10), src.read(10, 10));
}

BOOST_AUTO_TEST_SUITE_END()
