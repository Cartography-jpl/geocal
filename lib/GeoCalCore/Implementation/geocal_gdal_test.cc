#include "unit_test_support.h"
#include "geocal_gdal.h"
#include "rpc_fixture.h"
#include "ogr_coordinate.h"
#include "planet_coordinate.h"
#include "gdal_raster_image.h"
#include <memory>
#include <array>
using namespace GeoCal;

BOOST_FIXTURE_TEST_SUITE(geocal_gdal, RpcFixture)

BOOST_AUTO_TEST_CASE(geocal_gdal_test)
{
  std::string fname = test_data_dir() + "cib_sample.img";
  std::string fname2 = test_data_dir() + "rpc.ntf";
  BOOST_CHECK(gdal_has_map_info(fname));
  // Prior to GDAL 1.11, this had mapinfo. The new version of GDAL
  // doesn't create a map, but rather has 4 GCPs for the 4
  // corners. This is actually more correct, but it is
  // different. Right now, I don't think this causes problem
  // anywhere. But we'll leave this commented out to make it clear
  // that this behavior has been changed.
  // BOOST_CHECK(gdal_has_map_info(fname2));
  Gdal<GByte> g(fname);
  BOOST_CHECK(g.size()[0] == 200);
  BOOST_CHECK(g.size()[1] == 100);
  BOOST_CHECK(g.tile_size()[0] == 64);
  BOOST_CHECK(g.tile_size()[1] == 64);
  MapInfo m = g.map_info();
  BOOST_CHECK_CLOSE(m.ulc_x(), 44.7999133, 1e-6);
  BOOST_CHECK_CLOSE(m.ulc_y(), 35.9000278, 1e-6);
  BOOST_CHECK_CLOSE(m.lrc_x(), 44.8056936, 1e-6);
  BOOST_CHECK_CLOSE(m.lrc_y(), 35.8907685, 1e-6);
  BOOST_CHECK(m.number_x_pixel() == g.size()[1]);
  BOOST_CHECK(m.number_y_pixel() == g.size()[0]);
  GDALDriver* driver = static_cast<GDALDriver*>(GDALGetDriverByName("hfa"));
  BOOST_REQUIRE(driver != nullptr);
  std::shared_ptr<GDALDataset> gd = gdal_dataset_ptr(
      driver->Create("test_out/cib_sample.img", 30, 20, 1, GDT_Int16, nullptr));
  std::shared_ptr<Gdal<GInt16>> g2 = std::make_shared<Gdal<GInt16>>(gd);
  MapInfo m2(std::shared_ptr<CoordinateConverter>(new GeodeticConverter), 10,
             60, 40, 20, 30, 20);
  g2->map_info(m2);
  gd.reset();
  BOOST_CHECK(g2->size()[0] == 20);
  BOOST_CHECK(g2->size()[1] == 30);
  GInt16 val = 0;
  for(int i = 0; i < g2->size()[0]; ++i)
    for(int j = 0; j < g2->size()[1]; ++j, ++val)
      (*g2)(i, j) = val;
  g2.reset();
  Gdal<GInt16> g3("test_out/cib_sample.img");
  BOOST_CHECK(g3.size()[0] == 20);
  BOOST_CHECK(g3.size()[1] == 30);
  val = 0;
  for(int i = 0; i < g3.size()[0]; ++i)
    for(int j = 0; j < g3.size()[1]; ++j, ++val)
      BOOST_CHECK(g3(i, j) == val);
  BOOST_CHECK_CLOSE(g3.map_info().ulc_x(), 10.0, 1e-6);
  BOOST_CHECK_CLOSE(g3.map_info().ulc_y(), 60.0, 1e-6);
  BOOST_CHECK_CLOSE(g3.map_info().lrc_x(), 40.0, 1e-6);
  BOOST_CHECK_CLOSE(g3.map_info().lrc_y(), 20.0, 1e-6);
  BOOST_CHECK(g3.map_info().number_x_pixel() == g3.size()[1]);
  BOOST_CHECK(g3.map_info().number_y_pixel() == g3.size()[0]);
  BOOST_CHECK(gdal_band_type(fname) == GDT_Byte);

  Gdal<GUInt16> qbird(fname2);
  BOOST_CHECK_EQUAL(qbird.metadata<int>("LINE_OFF", "Rpc"),
                    static_cast<int>(rpc.line_offset));
  BOOST_CHECK_CLOSE(qbird.metadata<double>("LONG_OFF", "Rpc"),
                    rpc.longitude_offset, 1e-4);
  BOOST_CHECK_EQUAL(qbird.metadata<std::string>("LINE_OFF", "Rpc"), "2881");
  std::array<double, 20> t =
      qbird.metadata<std::array<double, 20>>("LINE_NUM_COEFF", "Rpc");
  for(std::size_t i = 0; i < 20; ++i)
    BOOST_CHECK_CLOSE(rpc.line_numerator[i], t[i], 1e-4);

  Rpc rpc2 = qbird.rpc();
  BOOST_CHECK_CLOSE(rpc.height_offset, rpc2.height_offset, 1e-4);
  BOOST_CHECK_CLOSE(rpc.height_scale, rpc2.height_scale, 1e-4);
  BOOST_CHECK_CLOSE(rpc.latitude_offset, rpc2.latitude_offset, 1e-4);
  BOOST_CHECK_CLOSE(rpc.latitude_scale, rpc2.latitude_scale, 1e-4);
  BOOST_CHECK_CLOSE(rpc.longitude_offset, rpc2.longitude_offset, 1e-4);
  BOOST_CHECK_CLOSE(rpc.longitude_scale, rpc2.longitude_scale, 1e-4);
  BOOST_CHECK_CLOSE(rpc.line_offset, rpc2.line_offset, 1e-4);
  BOOST_CHECK_CLOSE(rpc.line_scale, rpc2.line_scale, 1e-4);
  BOOST_CHECK_CLOSE(rpc.sample_offset, rpc2.sample_offset, 1e-4);
  BOOST_CHECK_CLOSE(rpc.sample_scale, rpc2.sample_scale, 1e-4);
  for(std::size_t i = 0; i < 20; ++i) {
    BOOST_CHECK_CLOSE(rpc.line_denominator[i], rpc2.line_denominator[i], 1e-4);
    BOOST_CHECK_CLOSE(rpc.line_numerator[i], rpc2.line_numerator[i], 1e-4);
    // Special case for rpc2 being zero, there is a small rounding
    // done that we want to avoid failing because of.
    if(fabs(rpc.sample_denominator[i]) > 1e-8 &&
       fabs(rpc2.sample_denominator[i]) > 1e-8)
      BOOST_CHECK_CLOSE(rpc.sample_denominator[i], rpc2.sample_denominator[i],
                        1e-4);
    BOOST_CHECK_CLOSE(rpc.sample_numerator[i], rpc2.sample_numerator[i], 1e-4);
  }
}

BOOST_AUTO_TEST_CASE(rpc_error_terms_round_trip)
{
  // error_bias and error_random are written with the RPC and should
  // come back.
  Rpc r(rpc);
  r.error_bias = 1.5;
  r.error_random = 0.25;
  {
    GdalRasterImage out("test_out/geocal_gdal_err.tif", "GTiff", 10, 11, 1,
                        GdalRasterImage::Byte);
    out.set_rpc(r);
  }
  Rpc r2 = gdal_rpc("test_out/geocal_gdal_err.tif");
  BOOST_CHECK_CLOSE(r2.error_bias, 1.5, 1e-6);
  BOOST_CHECK_CLOSE(r2.error_random, 0.25, 1e-6);
}

// The RPC offsets and scales are written at full precision. They used to be
// written with only 4 digits after the decimal point, so a scale like
// 0.0123456 degrees lost precision (0.4%), which is many pixels for a large
// image.
BOOST_AUTO_TEST_CASE(rpc_small_scale_precision)
{
  Rpc r(rpc);
  r.latitude_scale = 0.0123456;
  {
    GdalRasterImage out("test_out/geocal_gdal_prec.tif", "GTiff", 10, 11, 1,
                        GdalRasterImage::Byte);
    out.set_rpc(r);
  }
  Rpc r2 = gdal_rpc("test_out/geocal_gdal_prec.tif");
  BOOST_CHECK_EQUAL(r2.latitude_scale, 0.0123456);
  BOOST_CHECK_EQUAL(r2.line_offset, r.line_offset);
  BOOST_CHECK_EQUAL(r2.longitude_offset, r.longitude_offset);
}

BOOST_AUTO_TEST_CASE(gdal_rpc_failures)
{
  // No RPC in file
  GdalRasterImage out("test_out/geocal_gdal_norpc.tif", "GTiff", 10, 11, 1,
                      GdalRasterImage::Byte);
  BOOST_CHECK(!gdal_has_rpc(*out.data_set()));
  BOOST_CHECK_THROW(gdal_rpc(*out.data_set()), MetadataMissing);
  // Unrecognized NITF_CETAG
  out.set_rpc(rpc);
  out.set_metadata("NITF_CETAG", "RPC00Z");
  BOOST_CHECK_THROW(gdal_rpc(*out.data_set()), Exception);
  out.set_metadata("NITF_CETAG", "RPC00A");
  BOOST_CHECK(gdal_rpc(*out.data_set()).rpc_type == Rpc::RPC_A);
  // Gdal style RPC_* metadata in the default domain is also understood
  GdalRasterImage g2("test_out/geocal_gdal_gd.tif", "GTiff", 10, 11, 1,
                     GdalRasterImage::Byte);
  g2.set_metadata("RPC_HEIGHT_OFF", "1017");
  g2.set_metadata("RPC_HEIGHT_SCALE", "634");
  g2.set_metadata("RPC_LAT_OFF", "35.8606");
  g2.set_metadata("RPC_LAT_SCALE", "0.0209");
  g2.set_metadata("RPC_LONG_OFF", "44.9534");
  g2.set_metadata("RPC_LONG_SCALE", "0.1239");
  g2.set_metadata("RPC_LINE_OFF", "2881");
  g2.set_metadata("RPC_LINE_SCALE", "2921");
  g2.set_metadata("RPC_SAMP_OFF", "13763");
  g2.set_metadata("RPC_SAMP_SCALE", "14238");
  auto arr = [](const std::array<double, 20>& a) {
    std::ostringstream os;
    os.precision(16);
    for(double v : a)
      os << v << " ";
    return os.str();
  };
  g2.set_metadata("RPC_LINE_NUM_COEFF", arr(rpc.line_numerator));
  g2.set_metadata("RPC_LINE_DEN_COEFF", arr(rpc.line_denominator));
  g2.set_metadata("RPC_SAMP_NUM_COEFF", arr(rpc.sample_numerator));
  g2.set_metadata("RPC_SAMP_DEN_COEFF", arr(rpc.sample_denominator));
  BOOST_CHECK(gdal_has_rpc(*g2.data_set()));
  Rpc r = gdal_rpc(*g2.data_set());
  BOOST_CHECK(r.rpc_type == Rpc::RPC_B);
  ImageCoordinate ic = r.image_coordinate(gp);
  BOOST_CHECK_SMALL(ic.line - rpc.image_coordinate(gp).line, 1e-6);
  BOOST_CHECK_SMALL(ic.sample - rpc.image_coordinate(gp).sample, 1e-6);
}

BOOST_AUTO_TEST_CASE(map_info_coordinate_systems)
{
  // Geodetic with 0 to 360 longitude is written as WGS84
  {
    MapInfo mi(std::make_shared<Geodetic360Converter>(), 190.0, 10.0, 200.0,
               0.0, 20, 10);
    GdalRasterImage out("test_out/geocal_gdal_g360.tif", "GTiff", mi, 1,
                        GdalRasterImage::Byte);
    BOOST_CHECK(out.has_map_info());
  }
  GdalRasterImage g360("test_out/geocal_gdal_g360.tif");
  BOOST_CHECK(g360.has_map_info());
  // Read back as an ordinary Geodetic map, 190 E is -170
  BOOST_CHECK_CLOSE(g360.map_info().ulc_x(), -170.0, 1e-8);
  // Planetocentric Mars map info: the coordinate system written has
  // the Mars radius.
  {
    MapInfo mi(std::make_shared<PlanetocentricConverter>(499), 10.0, 20.0, 20.0,
               10.0, 10, 10);
    GdalRasterImage mem("", "MEM", 10, 10, 1, GdalRasterImage::Byte);
    gdal_map_info(*mem.data_set(), mi);
    std::string wkt = mem.data_set()->GetProjectionRef();
    // Bug hunt finding 121: the projection is written (it was lost,
    // the flattening was passed where SetGeogCS takes the inverse).
    BOOST_CHECK(wkt.find("GCS_MARS") != std::string::npos);
    OGRSpatialReference sr(wkt.c_str());
    BOOST_CHECK_CLOSE(sr.GetSemiMajor(), PlanetConstant::a(499), 1e-8);
    BOOST_CHECK_CLOSE(sr.GetInvFlattening(),
                      PlanetConstant::inverse_flattening(499), 1e-6);
    std::array<double, 6> gt{};
    mem.data_set()->GetGeoTransform(gt.data());
    BOOST_CHECK_EQUAL(gt[0], 10.0);
    BOOST_CHECK_EQUAL(gt[3], 20.0);
  }
  // Coordinate converter that is not supported
  MapInfo mi_ok(std::make_shared<GeodeticConverter>(), 0, 1, 1, 0, 4, 4);
  {
    GdalRasterImage out2("test_out/geocal_gdal_cc.tif", "GTiff", 4, 4, 1,
                         GdalRasterImage::Byte);
    gdal_map_info(*out2.data_set(), mi_ok);
    BOOST_CHECK(out2.gdal_data_base().has_map_info());
    // Point MapInfo sets the metadata
    MapInfo mi_pt(std::make_shared<GeodeticConverter>(), 0, 1, 1, 0, 4, 4,
                  true);
    gdal_map_info(*out2.data_set(), mi_pt);
    BOOST_CHECK_EQUAL(out2.metadata<std::string>("AREA_OR_POINT"), "Point");
    BOOST_CHECK(out2.gdal_data_base().map_info().is_point());
  }
  // File names and print
  GdalRasterImage in("test_out/geocal_gdal_cc.tif");
  Gdal<GByte> g("test_out/geocal_gdal_cc.tif");
  BOOST_CHECK_EQUAL(g.file_names()[0], "test_out/geocal_gdal_cc.tif");
  BOOST_CHECK(g.print_to_string().contains("geocal_gdal_cc.tif"));
  BOOST_CHECK_EQUAL(g.linear_unit_name().empty(), false);
  // Wrong template type for the file
  BOOST_CHECK_THROW(Gdal<GInt16>("test_out/geocal_gdal_cc.tif"), Exception);
  BOOST_CHECK_THROW(Gdal<GByte>("test_out/geocal_gdal_cc.tif", 2), Exception);
  BOOST_CHECK_THROW(Gdal<GByte>("test_out/geocal_gdal_nonexistent.tif"),
                    Exception);
  // Tiled Gdal read and write in different tile layouts
  {
    Gdal<GInt16> w("test_out/geocal_gdal_tiles.tif", "GTiff", 40, 50, 1,
                   "TILED=YES BLOCKXSIZE=16 BLOCKYSIZE=16");
    BOOST_CHECK_EQUAL(w.tile_size()[0], 16);
    BOOST_CHECK_EQUAL(w.tile_size()[1], 16);
    for(int i = 0; i < 40; ++i)
      for(int j = 0; j < 50; ++j)
        w(i, j) = static_cast<short>(i * 50 + j);
    w.flush();
  }
  Gdal<GInt16> r("test_out/geocal_gdal_tiles.tif", 1, 2, false, 8, 32);
  BOOST_CHECK_EQUAL(r.tile_size()[0], 8);
  BOOST_CHECK_EQUAL(r.tile_size()[1], 32);
  for(int i = 0; i < 40; i += 3)
    for(int j = 0; j < 50; j += 7)
      BOOST_CHECK_EQUAL(r(i, j), i * 50 + j);
}

BOOST_AUTO_TEST_CASE(openex_options)
{
  std::string fname = test_data_dir() + "cib_sample.img";
  std::shared_ptr<GDALDataset> d = gdal_openex(fname);
  BOOST_CHECK_EQUAL(d->GetRasterXSize(), 100);
  d = gdal_openex(fname, false, "HFA GTiff");
  BOOST_CHECK_EQUAL(d->GetRasterYSize(), 200);
  BOOST_CHECK_THROW(gdal_openex(fname, false, "GTiff PNG"), Exception);
  BOOST_CHECK_THROW(gdal_openex("test_out/does_not_exist.img"), Exception);
  // Open options that the driver doesn't know about are ignored by GDAL
  d = gdal_openex(fname, false, "", "FOO=BAR");
  BOOST_CHECK(d);
}

BOOST_AUTO_TEST_CASE(create_options_and_erdas)
{
  // Create with several options. Short options exercised the old pointer
  // lifetime bug in parsing.
  std::shared_ptr<GDALDataset> d = gdal_create_dataset(
      "test_out/geocal_gdal_opts.tif", "GTiff", 64, 80, 1, GDT_Byte,
      "TILED=YES BLOCKXSIZE=32 BLOCKYSIZE=16 COMPRESS=DEFLATE");
  int bx, by;
  d->GetRasterBand(1)->GetBlockSize(&bx, &by);
  BOOST_CHECK_EQUAL(bx, 32);
  BOOST_CHECK_EQUAL(by, 16);
  d.reset();
  BOOST_CHECK_EQUAL(
      std::string(gdal_openex("test_out/geocal_gdal_opts.tif")
                      ->GetMetadataItem("COMPRESSION", "IMAGE_STRUCTURE")),
      "DEFLATE");
  BOOST_CHECK_THROW(
      gdal_create_dataset("test_out/x.tif", "NoDriver", 4, 4, 1, GDT_Byte, ""),
      Exception);
  // Copy with options and to erdas
  GdalRasterImage src(test_data_dir() + "cib_sample.img");
  std::shared_ptr<GDALDataset> c =
      gdal_create_copy("test_out/geocal_gdal_copy.tif", "GTiff",
                       *src.data_set(), "COMPRESS=LZW", true);
  BOOST_CHECK_EQUAL(c->GetRasterXSize(), 100);
  c.reset();
  BOOST_CHECK_EQUAL(
      std::string(gdal_openex("test_out/geocal_gdal_copy.tif")
                      ->GetMetadataItem("COMPRESSION", "IMAGE_STRUCTURE")),
      "LZW");
  BOOST_CHECK_THROW(
      gdal_create_copy("test_out/x.tif", "NoDriver", *src.data_set(), ""),
      Exception);
  std::shared_ptr<GDALDataset> e =
      gdal_create_erdas("test_out/geocal_gdal_erdas.img", *src.data_set());
  BOOST_CHECK_EQUAL(std::string(GDALGetDriverShortName(e->GetDriver())), "HFA");
  e.reset();
  GdalRasterImage er("test_out/geocal_gdal_erdas.img");
  BOOST_CHECK_EQUAL(er(10, 20), src(10, 20));
  BOOST_CHECK(er.has_map_info());
  BOOST_CHECK_CLOSE(er.map_info().ulc_x(), src.map_info().ulc_x(), 1e-8);
}

BOOST_AUTO_TEST_CASE(lunar_test)
{
  // Work through a lunar case. Depends on data we only have on rifle,
  // so don't normally run.
  return;
  std::string fname =
      "/home/smyth/Local/TempMoon/NAC_PHO_E010N0230_M117338434L1M_map0.2";
  if(false) {
    // This is now in the default set we initialize in ogr_coordinate.cc
    std::string wkt = "GEOGCS[\"Moon 2000\",\
        DATUM[\"D_Moon_2000\",				\
            SPHEROID[\"Moon_2000_IAU_IAG\",1737400,0]],\
        PRIMEM[\"Reference meridian 0\",0],\
        UNIT[\"Decimal_Degree\",0.0174532925199433]]";
    OgrWrapper::add_spatial_reference("moon", 301, wkt);
  }
  BOOST_CHECK(gdal_has_map_info(fname));
  Gdal<GInt16> f(fname);
  std::cerr << f.map_info() << "\n";
}

BOOST_AUTO_TEST_SUITE_END()
