#include "unit_test_support.h"
#include "geocal_gdal.h"
#include "rpc_fixture.h"
#include "ogr_coordinate.h"
#include "gdal_raster_image.h"
#include "gdal_multi_band.h"
#include "nitf_support.h"
#include <sstream>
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
  Gdal<GByte> g(fname.c_str());
  BOOST_CHECK(g.size()[0] ==200);
  BOOST_CHECK(g.size()[1] ==100);
  BOOST_CHECK(g.tile_size()[0] ==64);
  BOOST_CHECK(g.tile_size()[1] ==64);
  MapInfo m = g.map_info();
  BOOST_CHECK_CLOSE(m.ulc_x(), 44.7999133, 1e-6);
  BOOST_CHECK_CLOSE(m.ulc_y(), 35.9000278, 1e-6);
  BOOST_CHECK_CLOSE(m.lrc_x(), 44.8056936, 1e-6);
  BOOST_CHECK_CLOSE(m.lrc_y(), 35.8907685, 1e-6);
  BOOST_CHECK(m.number_x_pixel() == g.size()[1]);
  BOOST_CHECK(m.number_y_pixel() == g.size()[0]);
  GDALDriver* driver = (GDALDriver*) GDALGetDriverByName("hfa");
  BOOST_REQUIRE(driver != 0);
  boost::shared_ptr<GDALDataset> gd( 
    driver->Create("test_out/cib_sample.img",
		   30, 20, 1, GDT_Int16, 0));
  boost::shared_ptr<Gdal<GInt16> > g2(new Gdal<GInt16>(gd));
  MapInfo m2(boost::shared_ptr<CoordinateConverter>(new GeodeticConverter),
	     10, 60, 40, 20, 30, 20);
  g2->map_info(m2);
  gd.reset();
  BOOST_CHECK(g2->size()[0] ==20);
  BOOST_CHECK(g2->size()[1] ==30);
  GInt16 val = 0;
  for(int i = 0; i < g2->size()[0]; ++i)
    for(int j = 0; j < g2->size()[1]; ++j, ++val)
      (*g2)(i, j) = val;
  g2.reset();
  Gdal<GInt16> g3("test_out/cib_sample.img");
  BOOST_CHECK(g3.size()[0] ==20);
  BOOST_CHECK(g3.size()[1] ==30);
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
  BOOST_CHECK(gdal_band_type(fname) ==GDT_Byte);
  
  Gdal<GUInt16> qbird(fname2);
  BOOST_CHECK_EQUAL(qbird.metadata<int>("LINE_OFF", "Rpc"),
		    (int) rpc.line_offset);
  BOOST_CHECK_CLOSE(qbird.metadata<double>("LONG_OFF", "Rpc"),
		    rpc.longitude_offset, 1e-4);
  BOOST_CHECK_EQUAL(qbird.metadata<std::string>("LINE_OFF", "Rpc"), "2881");
  boost::array<double, 20> t = 
    qbird.metadata<boost::array<double, 20> >("LINE_NUM_COEFF", "Rpc");
  for(int i = 0; i < 20; ++i)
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
  for(int i = 0; i < 20; ++i) {
    BOOST_CHECK_CLOSE(rpc.line_denominator[i], rpc2.line_denominator[i], 
		      1e-4);
    BOOST_CHECK_CLOSE(rpc.line_numerator[i], rpc2.line_numerator[i], 
		      1e-4);
    // Special case for rpc2 being zero, there is a small rounding
    // done that we want to avoid failing because of.
    if(fabs(rpc.sample_denominator[i]) > 1e-8 &&
       fabs(rpc2.sample_denominator[i]) > 1e-8)
      BOOST_CHECK_CLOSE(rpc.sample_denominator[i], rpc2.sample_denominator[i], 
			1e-4);
    BOOST_CHECK_CLOSE(rpc.sample_numerator[i], rpc2.sample_numerator[i], 
		      1e-4);
  }
}

BOOST_AUTO_TEST_CASE(lunar_test)
{
  // Work through a lunar case. Depends on data we only have on rifle,
  // so don't normally run.
  return;
  std::string fname = "/home/smyth/Local/TempMoon/NAC_PHO_E010N0230_M117338434L1M_map0.2";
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
  Gdal<GInt16> f(fname.c_str());
  std::cerr << f.map_info() << "\n";
}

BOOST_AUTO_TEST_CASE(rpc_error_terms_round_trip)
{
  // error_random was never read back from the GDAL metadata (the check
  // looked for ERR_BAND). Backport of the develop_2_0 fix.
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

BOOST_AUTO_TEST_CASE(openex_options)
{
  // gdal_openex with no allowed drivers passed an empty (non-null) list,
  // which means no driver is allowed, so it failed to open.
  std::string fname = test_data_dir() + "cib_sample.img";
  boost::shared_ptr<GDALDataset> d = gdal_openex(fname);
  BOOST_CHECK_EQUAL(d->GetRasterXSize(), 100);
  d = gdal_openex(fname, false, "HFA GTiff");
  BOOST_CHECK_EQUAL(d->GetRasterYSize(), 200);
  BOOST_CHECK_THROW(gdal_openex(fname, false, "GTiff PNG"), Exception);
  BOOST_CHECK_THROW(gdal_openex("test_out/does_not_exist.img"), Exception);
}

BOOST_AUTO_TEST_CASE(quaternion_to_nitf_2d)
{
  // The 2D version of quaternion_to_nitf indexed rows instead of columns.
  blitz::Array<double, 2> q2(3, 4);
  for(int i = 0; i < 3; ++i)
    for(int j = 0; j < 4; ++j)
      q2(i, j) = 0.1 * (i + 1) * (j + 1);
  blitz::Array<double, 2> n2 = quaternion_to_nitf(q2);
  for(int i = 0; i < 3; ++i) {
    blitz::Array<double, 1> row(q2(i, blitz::Range::all()).copy());
    blitz::Array<double, 1> expect = quaternion_to_nitf(row);
    for(int j = 0; j < 4; ++j)
      BOOST_CHECK_CLOSE(n2(i, j), expect(j), 1e-12);
  }
}

BOOST_AUTO_TEST_CASE(gdal_multi_band_print_new_file)
{
  // Printing a GdalMultiBand for a file we created (no file names
  // recorded) indexed an empty vector.
  GdalMultiBand mb("test_out/gdal_mb_print.tif", "GTiff", 5, 6, 2,
		   GdalRasterImage::Byte);
  std::ostringstream os;
  os << mb;
  BOOST_CHECK(os.str().find("GdalMultiBand") != std::string::npos);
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

BOOST_AUTO_TEST_SUITE_END()
