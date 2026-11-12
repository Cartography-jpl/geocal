#include "unit_test_support.h"
#include "geotiff_file.h"
#include "gdal_raster_image.h"
#include <iostream>
#include <boost/make_shared.hpp>

using namespace GeoCal;

BOOST_FIXTURE_TEST_SUITE(geotiff_file, GlobalFixture)

BOOST_AUTO_TEST_CASE(basic)
{
  std::string fname = test_data_dir() + "usgs_dem/n44w069_10m.tif";
  GeotiffFile f(fname, "r");
  BOOST_CHECK_EQUAL(f.file_name(), fname);
  BOOST_CHECK_EQUAL(f.mode(), "r");
  blitz::Array<double, 1> t =
      f.get_tiftag<blitz::Array<double, 1>>(GeotiffFile::TIFFTAG_GEOPIXELSCALE);
  blitz::Array<double, 1> texpect(3);
  texpect = 9.25926e-05, 9.25926e-05, 0.0;
  BOOST_CHECK_MATRIX_CLOSE_TOL(t, texpect, 1e-4);
}

BOOST_AUTO_TEST_CASE(write_file)
{
  std::string fname = "test_out/geotiff_write_file_test.tif";
  boost::shared_ptr<GeotiffFile> f =
      boost::make_shared<GeotiffFile>(fname, "w");
  BOOST_CHECK_EQUAL(f->file_name(), fname);
  BOOST_CHECK_EQUAL(f->mode(), "w");
  f->write_1x1_file();
  f.reset();
  f = boost::make_shared<GeotiffFile>(fname, "r");
  BOOST_CHECK_EQUAL(f->file_name(), fname);
  BOOST_CHECK_EQUAL(f->mode(), "r");
  BOOST_CHECK(f->has_tiftag(GeotiffFile::TIFFTAG_IMAGEWIDTH));
  BOOST_CHECK_EQUAL(f->get_tiftag<int>(GeotiffFile::TIFFTAG_IMAGEWIDTH), 1);
  BOOST_CHECK(f->has_tiftag(GeotiffFile::TIFFTAG_IMAGELENGTH));
  BOOST_CHECK_EQUAL(f->get_tiftag<int>(GeotiffFile::TIFFTAG_IMAGELENGTH), 1);
}

BOOST_AUTO_TEST_CASE(keys_round_trip)
{
  std::string fname = "test_out/geotiff_keys.tif";
  {
    GeotiffFile f(fname, "w");
    f.write_1x1_file();
    blitz::Array<double, 1> ps(3);
    ps = 0.5, 0.25, 0.0;
    f.set_tiftag(GeotiffFile::TIFFTAG_GEOPIXELSCALE, ps);
    blitz::Array<double, 1> tp(6);
    tp = 0, 0, 0, 100.0, 200.0, 0.0;
    f.set_tiftag(GeotiffFile::TIFFTAG_GEOTIEPOINTS, tp);
    f.set_key(GeotiffFile::GTModelTypeGeoKey,
              static_cast<GeotiffFile::geocode_t>(1));
    f.set_key(GeotiffFile::ProjectedCSTypeGeoKey,
              static_cast<GeotiffFile::geocode_t>(32612));
    f.set_key(GeotiffFile::ProjFalseEastingGeoKey, 1234.5);
    f.set_key(GeotiffFile::PCSCitationGeoKey, std::string("My citation"));
    f.write_key();
  }
  GeotiffFile r(fname, "r");
  BOOST_CHECK(r.has_key(GeotiffFile::ProjectedCSTypeGeoKey));
  BOOST_CHECK(!r.has_key(GeotiffFile::VerticalUnitsGeoKey));
  BOOST_CHECK_EQUAL(
      r.get_key<GeotiffFile::geocode_t>(GeotiffFile::ProjectedCSTypeGeoKey),
      32612);
  BOOST_CHECK_EQUAL(
      r.get_key<GeotiffFile::geocode_t>(GeotiffFile::GTModelTypeGeoKey), 1);
  BOOST_CHECK_CLOSE(r.get_key<double>(GeotiffFile::ProjFalseEastingGeoKey),
                    1234.5, 1e-10);
  BOOST_CHECK_EQUAL(r.get_key<std::string>(GeotiffFile::PCSCitationGeoKey),
                    "My citation");
  blitz::Array<double, 1> sc =
      r.get_tiftag<blitz::Array<double, 1>>(GeotiffFile::TIFFTAG_GEOPIXELSCALE);
  BOOST_CHECK_EQUAL(sc.rows(), 3);
  BOOST_CHECK_EQUAL(sc(1), 0.25);
  blitz::Array<double, 1> tpr =
      r.get_tiftag<blitz::Array<double, 1>>(GeotiffFile::TIFFTAG_GEOTIEPOINTS);
  BOOST_CHECK_EQUAL(tpr.rows(), 6);
  BOOST_CHECK_EQUAL(tpr(3), 100.0);
  BOOST_CHECK(!r.has_tiftag(GeotiffFile::TIFFTAG_GEOTRANSMATRIX));
  using arr1 = blitz::Array<double, 1>;
  BOOST_CHECK_THROW(r.get_tiftag<arr1>(GeotiffFile::TIFFTAG_GEOTRANSMATRIX),
                    Exception);
  BOOST_CHECK(r.print_to_string().contains(fname));
  // The result is a valid GeoTIFF for GDAL
  GdalRasterImage g(fname);
  BOOST_CHECK(g.has_map_info());
  BOOST_CHECK_CLOSE(g.map_info().ulc_x(), 100.0, 1e-8);
  BOOST_CHECK_CLOSE(g.map_info().ulc_y(), 200.0, 1e-8);
}

BOOST_AUTO_TEST_CASE(key_metadata)
{
  BOOST_CHECK_EQUAL(GeotiffFile::key_name(GeotiffFile::ProjectedCSTypeGeoKey),
                    "ProjectedCSTypeGeoKey");
  BOOST_CHECK_EQUAL(
      GeotiffFile::key_name_uppercase(GeotiffFile::ProjectedCSTypeGeoKey),
      "PROJECTEDCSTYPEGEOKEY");
  BOOST_CHECK_EQUAL(GeotiffFile::value_name(GeotiffFile::GTModelTypeGeoKey, 2),
                    "ModelTypeGeographic");
  BOOST_CHECK_EQUAL(GeotiffFile::key_type(GeotiffFile::PCSCitationGeoKey),
                    GeotiffFile::TYPE_ASCII);
  BOOST_CHECK_EQUAL(GeotiffFile::key_type(GeotiffFile::ProjFalseEastingGeoKey),
                    GeotiffFile::TYPE_DOUBLE);
  BOOST_CHECK_EQUAL(GeotiffFile::key_type(GeotiffFile::GTModelTypeGeoKey),
                    GeotiffFile::TYPE_SHORT);
  BOOST_CHECK_THROW(
      GeotiffFile::key_type(static_cast<GeotiffFile::geokey_t>(9999)),
      Exception);
  // Every key in the type lists has the matching type
  for(auto k : GeotiffFile::geotiff_tag_ascii())
    BOOST_CHECK_EQUAL(GeotiffFile::key_type(k), GeotiffFile::TYPE_ASCII);
  for(auto k : GeotiffFile::geotiff_tag_double())
    BOOST_CHECK_EQUAL(GeotiffFile::key_type(k), GeotiffFile::TYPE_DOUBLE);
  for(auto k : GeotiffFile::geotiff_tag_short())
    BOOST_CHECK_EQUAL(GeotiffFile::key_type(k), GeotiffFile::TYPE_SHORT);
  BOOST_CHECK(GeotiffFile::geotiff_tag_ascii().size() == 4);
}

BOOST_AUTO_TEST_CASE(failures)
{
  BOOST_CHECK_THROW(GeotiffFile("test_out/no_such_geotiff.tif", "r"),
                    Exception);
  BOOST_CHECK_THROW(GeotiffFile("test_out/no_such_dir/x.tif", "w"), Exception);
  GeotiffFile f(test_data_dir() + "usgs_dem/n44w069_10m.tif", "r");
  BOOST_CHECK_THROW(
      f.get_key<GeotiffFile::geocode_t>(GeotiffFile::VerticalUnitsGeoKey),
      Exception);
}

BOOST_AUTO_TEST_CASE(serialization)
{
  if(!have_serialize_supported())
    return;
  const std::string fname = test_data_dir() + "usgs_dem/n44w069_10m.tif";
  boost::shared_ptr<GeotiffFile> f(new GeotiffFile(fname, "r"));
  std::string d = serialize_write_string(f);
  if(false)
    // Can dump to screen, if we want to see the text
    std::cerr << d;
  boost::shared_ptr<GeotiffFile> fr = serialize_read_string<GeotiffFile>(d);
  BOOST_CHECK_EQUAL(fr->file_name(), fname);
  BOOST_CHECK_EQUAL(fr->mode(), "r");
}

BOOST_AUTO_TEST_SUITE_END()
