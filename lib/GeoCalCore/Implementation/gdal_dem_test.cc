#include "unit_test_support.h"
#include "gdal_dem.h"
#include "gdal_datum.h"
#include "gdal_raster_image.h"
#include "ecr.h"
#include <filesystem>
#include <memory>
#include <array>
#include <cmath>
#include <limits>
#include <vector>
#include <utility>
using namespace GeoCal;

BOOST_FIXTURE_TEST_SUITE(gdal_dem, GlobalFixture)

BOOST_AUTO_TEST_CASE(gdal_dem_test)
{
  std::string fname = test_data_dir() + "cib_sample.img";
  GdalDem d(fname, std::shared_ptr<Datum>(new SimpleDatum(10)));
  Geodetic g1(35.895, 44.800, 100);
  BOOST_CHECK_CLOSE(d.height_datum(g1), 69.6, 1e-4);
  BOOST_CHECK_CLOSE(d.height_reference_surface(g1), 69.6 + 10.0, 1e-4);
}

BOOST_AUTO_TEST_CASE(gdal_dem_scale)
{
  // This DEM has the data in US survey foot instead of meter. This
  // test checks to make sure we handle this conversion correctly.
  //
  // This DEM is actually relative to North American Datum 1983, which
  // has a datum of NADV 88. GDAL web site supplies this as the file
  // g2012a_conus.gtx. However this is a bit big for including as a
  // unit test input. So we fake this as having no datum. Since we are
  // just testing the handling of the scaling, this doesn't affect the
  // actual test.

  std::string fname = test_data_dir() + "dem_foot.tif";
  GdalDem d(fname, std::shared_ptr<Datum>(new SimpleDatum(10)));
  Geodetic g1(34, -117.9);
  BOOST_CHECK_CLOSE(d.height_datum(g1), 133.502667, 1e-4);
  BOOST_CHECK_CLOSE(d.height_reference_surface(g1), 133.502667 + 10.0, 1e-4);
}

// Height is a plane in lat/lon, so bilinear interpolation reproduces it.
namespace {
double plane(double lat, double lon)
{
  return 100 + 1000 * (lon - 44.0) + 500 * (lat - 35.0);
}

void make_plane_dem(const std::string& fname, int dt, bool with_map)
{
  MapInfo mi(std::make_shared<GeodeticConverter>(), 44.0, 35.5, 44.5, 35.0, 50,
             50);
  std::shared_ptr<GdalRasterImage> img;
  if(with_map)
    img = std::make_shared<GdalRasterImage>(fname, "GTiff", mi, 1, dt);
  else
    img = std::make_shared<GdalRasterImage>(fname, "GTiff", 50, 50, 1, dt);
  for(int i = 0; i < 50; ++i)
    for(int j = 0; j < 50; ++j) {
      // pixel centers
      double lat = 35.5 - (i + 0.5) * 0.01;
      double lon = 44.0 + (j + 0.5) * 0.01;
      img->write(i, j, plane(lat, lon));
    }
}
} // namespace

BOOST_AUTO_TEST_CASE(synthetic_dem_types)
{
  auto types =
      std::to_array<int>({GdalRasterImage::Float32, GdalRasterImage::Float64});
  for(int dt : types) {
    std::string fname = "test_out/gdal_dem_plane" + std::to_string(dt) + ".tif";
    make_plane_dem(fname, dt, true);
    GdalDem d(fname, std::make_shared<SimpleDatum>(5));
    for(double lat : {35.1, 35.2345, 35.4})
      for(double lon : {44.1, 44.3333, 44.4}) {
        Geodetic g(lat, lon, 0);
        BOOST_CHECK_SMALL(d.height_datum(g) - plane(lat, lon), 1e-3);
        BOOST_CHECK_SMALL(d.height_reference_surface(g) - (plane(lat, lon) + 5),
                          1e-3);
      }
    BOOST_CHECK_EQUAL(d.band_id(), 1);
    BOOST_CHECK_EQUAL(d.file_name(), fname);
    BOOST_CHECK_EQUAL(d.map_info().number_x_pixel(), 50);
    BOOST_CHECK(d.print_to_string().contains("GDAL Dem:"));
    // Outside the DEM, no error: height is 0 above the datum
    Geodetic gout(10, 10, 0);
    BOOST_CHECK_SMALL(d.height_reference_surface(gout), 1e-8);
  }
}

BOOST_AUTO_TEST_CASE(outside_dem)
{
  make_plane_dem("test_out/gdal_dem_plane_o.tif", GdalRasterImage::Float32,
                 true);
  GdalDem d("test_out/gdal_dem_plane_o.tif", std::make_shared<NoDatum>(), 1,
            true);
  BOOST_CHECK_SMALL(d.height_datum(Geodetic(35.2, 44.2, 0)) - plane(35.2, 44.2),
                    1e-3);
  BOOST_CHECK_THROW(d.height_datum(Geodetic(10, 10, 0)), Exception);
  BOOST_CHECK_THROW(d.height_datum(Geodetic(35.2, 45.2, 0)), Exception);
}

BOOST_AUTO_TEST_CASE(integer_dem_and_failures)
{
  make_plane_dem("test_out/gdal_dem_int16.tif", GdalRasterImage::Int16, true);
  GdalDem d("test_out/gdal_dem_int16.tif");
  // Integer data is rounded to whole meters before interpolation
  BOOST_CHECK_SMALL(
      d.height_datum(Geodetic(35.25, 44.25, 0)) - plane(35.25, 44.25), 1.0);
  // Fails: file without map info, missing file, bad band
  make_plane_dem("test_out/gdal_dem_nomap.tif", GdalRasterImage::Float32,
                 false);
  BOOST_CHECK_THROW(GdalDem("test_out/gdal_dem_nomap.tif"), Exception);
  BOOST_CHECK_THROW(GdalDem("test_out/gdal_dem_missing.tif"), Exception);
  BOOST_CHECK_THROW(
      GdalDem("test_out/gdal_dem_int16.tif", std::make_shared<NoDatum>(), 2),
      Exception);
}

BOOST_AUTO_TEST_CASE(synthetic_serialization)
{
  if(!have_serialize_supported())
    return;
  make_plane_dem("test_out/gdal_dem_plane_s.tif", GdalRasterImage::Float32,
                 true);
  std::shared_ptr<Dem> dem(new GdalDem("test_out/gdal_dem_plane_s.tif",
                                       std::make_shared<SimpleDatum>(3), 1,
                                       true, 2));
  std::shared_ptr<GdalDem> demr =
      serialize_read_string<GdalDem>(serialize_write_string(dem));
  Geodetic g(35.3, 44.2, 0);
  BOOST_CHECK_SMALL(demr->height_reference_surface(g) - (plane(35.3, 44.2) + 3),
                    1e-3);
  BOOST_CHECK(demr->outside_dem_is_error());
  // A copy through a string holds the absolute path (ArchivePath).
  std::string abs_name =
      (std::filesystem::current_path() / "test_out/gdal_dem_plane_s.tif")
          .string();
  BOOST_CHECK_EQUAL(demr->file_name(), abs_name);
  BOOST_CHECK_EQUAL(demr->resolved_file_name(), abs_name);
  BOOST_CHECK_THROW(demr->height_datum(Geodetic(10, 10, 0)), Exception);
}

BOOST_AUTO_TEST_CASE(serialization)
{
  if(!have_serialize_supported())
    return;

  std::string fname = test_data_dir() + "cib_sample.img";
  std::shared_ptr<Dem> dem(
      new GdalDem(fname, std::shared_ptr<Datum>(new SimpleDatum(10))));
  std::string d = serialize_write_string(dem);
  if(false)
    std::cerr << d;
  std::shared_ptr<GdalDem> demr = serialize_read_string<GdalDem>(d);
  Geodetic g1(35.895, 44.800, 100);
  BOOST_CHECK_CLOSE(demr->height_reference_surface(g1), 69.6 + 10.0, 1e-4);
}

BOOST_AUTO_TEST_CASE(intersect_over_no_data)
{
  // A ray passing over a no data hole in the DEM, landing beyond it. While
  // intersect searches, a no data pixel counts as height 0 even with
  // outside_dem_is_error true; only the final point must be in good data.
  // So the hole doesn't change the result.
  const double fill = -9999;
  make_plane_dem("test_out/gdal_dem_plane_nohole.tif", GdalRasterImage::Float32,
                 true);
  {
    make_plane_dem("test_out/gdal_dem_plane_hole.tif", GdalRasterImage::Float32,
                   true);
    GdalRasterImage img("test_out/gdal_dem_plane_hole.tif", 1, 4, true);
    img.set_fill_value(fill);
    // Pixels around latitude 35.25, longitude 44.05 to 44.15.
    for(int i = 20; i < 30; ++i)
      for(int j = 5; j < 15; ++j)
        img.write(i, j, fill);
  }
  GdalDem dhole("test_out/gdal_dem_plane_hole.tif", std::make_shared<NoDatum>(),
                1, true);
  GdalDem d("test_out/gdal_dem_plane_nohole.tif", std::make_shared<NoDatum>(),
            1, true);
  BOOST_CHECK_THROW(dhole.height_datum(Geodetic(35.25, 44.1, 0)), Exception);
  Ecr start(Geodetic(35.25, 43.9, 6000));
  Ecr target(Geodetic(35.25, 44.25, plane(35.25, 44.25)));
  CartesianFixedLookVector lv(start, target);
  std::shared_ptr<CartesianFixed> res = d.intersect(start, lv, 1.0, 2000);
  BOOST_CHECK(distance(*res, target) < 5.0);
  std::shared_ptr<CartesianFixed> reshole;
  BOOST_CHECK_NO_THROW(reshole = dhole.intersect(start, lv, 1.0, 2000));
  if(reshole)
    BOOST_CHECK(distance(*res, *reshole) < 1e-6);
}

BOOST_AUTO_TEST_CASE(nan_no_data)
{
  // Bug hunt finding 125: a NaN no data value (the usual one of a
  // Float32 DEM) is recognized: 0 m, or an error with Outside_dem_is_error.
  {
    make_plane_dem("test_out/gdal_dem_plane_nan.tif", GdalRasterImage::Float32,
                   true);
    GdalRasterImage img("test_out/gdal_dem_plane_nan.tif", 1, 4, true);
    img.set_fill_value(std::numeric_limits<double>::quiet_NaN());
    img.write(25, 25, std::numeric_limits<double>::quiet_NaN());
  }
  GdalDem d("test_out/gdal_dem_plane_nan.tif", std::make_shared<NoDatum>());
  BOOST_CHECK_EQUAL(d.elevation(25, 25), 0.0);
  BOOST_CHECK_SMALL(d.elevation(25, 24) - plane(35.5 - 25.5 * 0.01, 44.245),
                    1e-3);
  BOOST_CHECK(!std::isnan(d.height_datum(Geodetic(35.245, 44.25, 0))));
  GdalDem derr("test_out/gdal_dem_plane_nan.tif", std::make_shared<NoDatum>(),
               1, true);
  BOOST_CHECK_THROW(derr.elevation(25, 25), Exception);
}

// Bug hunt finding 177 (decision 177): the height scale comes from the
// Height_scale argument, else the band's unit type, else the vertical
// CRS, else the projection's linear unit.
namespace {
// A 10 x 10 GTiff holding 100.0 everywhere, in the given CRS (anything
// OGRSpatialReference::SetFromUserInput takes), with the band unit type
// Unit (none if empty).
void make_unit_dem(const std::string& Fname, const std::string& Crs,
                   const std::string& Unit)
{
  GDALDriver* drv = GetGDALDriverManager()->GetDriverByName("GTiff");
  auto ds = gdal_dataset_ptr(
      drv->Create(Fname.c_str(), 10, 10, 1, GDT_Float32, nullptr));
  OGRSpatialReference srs;
  BOOST_REQUIRE(srs.SetFromUserInput(Crs.c_str()) == OGRERR_NONE);
  ds->SetSpatialRef(&srs);
  if(srs.IsGeographic()) {
    std::array<double, 6> gt = {{-117.0, 0.001, 0, 34.0, 0, -0.001}};
    ds->SetGeoTransform(gt.data());
  } else {
    std::array<double, 6> gt = {{6400000.0, 100.0, 0, 1900000.0, 0, -100.0}};
    if(srs.GetLinearUnits() == 1.0) {
      gt[0] = 400000.0;
      gt[3] = 3800000.0;
    }
    ds->SetGeoTransform(gt.data());
  }
  GDALRasterBand* b = ds->GetRasterBand(1);
  std::vector<float> v(100, 100.0f);
  BOOST_REQUIRE(b->RasterIO(GF_Write, 0, 0, 10, 10, v.data(), 10, 10,
                            GDT_Float32, 0, 0) == CE_None);
  if(!Unit.empty())
    b->SetUnitType(Unit.c_str());
  gdal_close_dataset(ds);
}
} // namespace

BOOST_AUTO_TEST_CASE(height_scale_sources)
{
  const double us_ft = 1200.0 / 3937.0;
  struct Case {
    std::string crs;
    std::string unit;
    double scale;
  };
  // EPSG:2229 is a California state plane in US survey feet, 32611 UTM
  // zone 11N, 4326 geographic.
  auto cases = std::to_array<Case>({
      {.crs = "EPSG:2229", .unit = "m", .scale = 1.0},
      {.crs = "EPSG:2229", .unit = "metre", .scale = 1.0},
      {.crs = "EPSG:2229", .unit = "Meters", .scale = 1.0},
      {.crs = "EPSG:2229", .unit = "ft", .scale = 0.3048},
      {.crs = "EPSG:32611", .unit = "foot", .scale = 0.3048},
      {.crs = "EPSG:32611", .unit = "US survey foot", .scale = us_ft},
      {.crs = "EPSG:32611", .unit = "ftUS", .scale = us_ft},
      {.crs = "EPSG:4326", .unit = "ft", .scale = 0.3048},
      // No unit: the projection's linear unit, as before
      {.crs = "EPSG:2229", .unit = "", .scale = us_ft},
      {.crs = "EPSG:32611", .unit = "", .scale = 1.0},
      {.crs = "EPSG:4326", .unit = "", .scale = 1.0},
  });
  int i = 0;
  for(const auto& c : cases) {
    std::string fname = "test_out/gdal_dem_unit" + std::to_string(i++) + ".tif";
    make_unit_dem(fname, c.crs, c.unit);
    GdalDem d(fname, std::make_shared<NoDatum>());
    BOOST_TEST_CONTEXT(c.crs << " unit \"" << c.unit << "\"")
    {
      BOOST_CHECK_CLOSE(d.height_scale(), c.scale, 1e-12);
      BOOST_CHECK_CLOSE(d.elevation(5, 5), 100.0 * c.scale, 1e-12);
      BOOST_CHECK(!d.height_scale_argument());
    }
  }
}

BOOST_AUTO_TEST_CASE(height_scale_vertical_crs)
{
  // A compound CRS: California state plane (US survey feet) with
  // NAVD88 heights in metres (5703), UTM with NAVD88 heights in US
  // survey feet (6360). GTiff gives the band the vertical CRS's unit;
  // a VRT of it with the band unit cleared keeps the CRS and no band
  // unit, so the vertical CRS is used on its own. (Not ENVI: GDAL 3.13
  // reads its "units=Feet" map info as international feet for both
  // units.)
  const double us_ft = 1200.0 / 3937.0;
  int i = 0;
  for(const auto& [crs, scale] :
      {std::pair<std::string, double>{"EPSG:2229+5703", 1.0},
       std::pair<std::string, double>{"EPSG:32611+6360", us_ft}}) {
    std::string tif = "test_out/gdal_dem_vert" + std::to_string(i) + ".tif";
    std::string vrt = "test_out/gdal_dem_vert" + std::to_string(i++) + ".vrt";
    make_unit_dem(tif, crs, "");
    {
      auto src = gdal_dataset_ptr(
          static_cast<GDALDataset*>(GDALOpen(tif.c_str(), GA_ReadOnly)));
      GDALDriver* drv = GetGDALDriverManager()->GetDriverByName("VRT");
      auto ds = gdal_dataset_ptr(drv->CreateCopy(vrt.c_str(), src.get(), FALSE,
                                                 nullptr, nullptr, nullptr));
      BOOST_REQUIRE(ds);
      ds->GetRasterBand(1)->SetUnitType("");
      gdal_close_dataset(ds);
    }
    for(const std::string& fname : {tif, vrt}) {
      GdalRasterImage img(fname);
      BOOST_TEST_CONTEXT(crs << " " << fname)
      {
        if(fname == vrt)
          BOOST_CHECK_EQUAL(img.gdal_data_base().unit_type(), "");
        BOOST_REQUIRE(img.gdal_data_base().vertical_linear_unit_scale());
        BOOST_CHECK_CLOSE(
            img.gdal_data_base().vertical_linear_unit_scale().value_or(-1),
            scale, 1e-12);
        GdalDem d(fname, std::make_shared<NoDatum>());
        BOOST_CHECK_CLOSE(d.height_scale(), scale, 1e-12);
        BOOST_CHECK_CLOSE(d.elevation(5, 5), 100.0 * scale, 1e-12);
      }
    }
  }
  // No vertical CRS
  make_unit_dem("test_out/gdal_dem_novert.tif", "EPSG:2229", "");
  GdalRasterImage img("test_out/gdal_dem_novert.tif");
  BOOST_CHECK(!img.gdal_data_base().vertical_linear_unit_scale());
}

BOOST_AUTO_TEST_CASE(height_scale_argument_and_errors)
{
  // The argument wins over the band unit (a mislabelled file)
  make_unit_dem("test_out/gdal_dem_arg.tif", "EPSG:2229", "m");
  GdalDem d("test_out/gdal_dem_arg.tif", std::make_shared<NoDatum>(), 1, false,
            4, -1, -1, 0.3048);
  BOOST_CHECK_CLOSE(d.height_scale(), 0.3048, 1e-12);
  BOOST_CHECK_CLOSE(d.elevation(5, 5), 30.48, 1e-12);
  BOOST_REQUIRE(d.height_scale_argument());
  BOOST_CHECK_EQUAL(d.height_scale_argument().value_or(-1), 0.3048);
  BOOST_CHECK(d.print_to_string().contains("(Height_scale argument)"));
  // A unit that isn't a length we know is an error, unless the argument
  // is given
  make_unit_dem("test_out/gdal_dem_badunit.tif", "EPSG:32611", "furlong");
  try {
    GdalDem dbad("test_out/gdal_dem_badunit.tif");
    BOOST_FAIL("Should have thrown");
  } catch(const Exception& e) {
    std::string msg = e.what();
    BOOST_CHECK(msg.contains("furlong"));
    BOOST_CHECK(msg.contains("gdal_dem_badunit.tif"));
    BOOST_CHECK(msg.contains("Height_scale"));
  }
  GdalDem dok("test_out/gdal_dem_badunit.tif", std::make_shared<NoDatum>(), 1,
              false, 4, -1, -1, 201.168);
  BOOST_CHECK_CLOSE(dok.elevation(5, 5), 20116.8, 1e-12);
}

BOOST_AUTO_TEST_CASE(length_unit_names)
{
  BOOST_CHECK_EQUAL(gdal_length_unit_scale("m").value_or(-1), 1.0);
  BOOST_CHECK_EQUAL(gdal_length_unit_scale(" METRE ").value_or(-1), 1.0);
  BOOST_CHECK_EQUAL(gdal_length_unit_scale("Foot (International)").value_or(-1),
                    0.3048);
  BOOST_CHECK_EQUAL(gdal_length_unit_scale("Foot_US").value_or(-1),
                    1200.0 / 3937.0);
  BOOST_CHECK_EQUAL(gdal_length_unit_scale("us-ft").value_or(-1),
                    1200.0 / 3937.0);
  BOOST_CHECK(!gdal_length_unit_scale(""));
  BOOST_CHECK(!gdal_length_unit_scale("km"));
  BOOST_CHECK(!gdal_length_unit_scale("degree"));
}

BOOST_AUTO_TEST_CASE(height_scale_serialization)
{
  if(!have_serialize_supported())
    return;
  make_unit_dem("test_out/gdal_dem_ser.tif", "EPSG:2229", "m");
  std::shared_ptr<Dem> darg = std::make_shared<GdalDem>(
      "test_out/gdal_dem_ser.tif", std::make_shared<NoDatum>(), 1, false, 4, -1,
      -1, 0.5);
  auto dr = serialize_read_string<GdalDem>(serialize_write_string(darg));
  BOOST_CHECK_EQUAL(dr->height_scale(), 0.5);
  BOOST_REQUIRE(dr->height_scale_argument());
  BOOST_CHECK_EQUAL(dr->height_scale_argument().value_or(-1), 0.5);
  std::shared_ptr<Dem> dnone = std::make_shared<GdalDem>(
      "test_out/gdal_dem_ser.tif", std::make_shared<NoDatum>());
  std::string s = serialize_write_string(dnone);
  dr = serialize_read_string<GdalDem>(s);
  BOOST_CHECK_EQUAL(dr->height_scale(), 1.0);
  BOOST_CHECK(!dr->height_scale_argument());
  // A version 0 archive (before the Height_scale argument) loads as "not
  // given": the scale comes from the file.
  std::string sarg = serialize_write_string(darg);
  const std::string v1 =
      "class_name=\"GeoCal::GdalDem\" tracking_level=\"1\" version=\"1\"";
  size_t p = sarg.find(v1);
  BOOST_REQUIRE(p != std::string::npos);
  sarg.replace(
      p, v1.size(),
      "class_name=\"GeoCal::GdalDem\" tracking_level=\"1\" version=\"0\"");
  size_t p1 = sarg.find("<height_scale_argument");
  size_t p2 = sarg.find("</height_scale_argument>");
  BOOST_REQUIRE(p1 != std::string::npos && p2 != std::string::npos);
  sarg.erase(p1, p2 + std::string("</height_scale_argument>").size() - p1);
  auto d0 = serialize_read_string<GdalDem>(sarg);
  BOOST_CHECK(!d0->height_scale_argument());
  BOOST_CHECK_EQUAL(d0->height_scale(), 1.0);
  BOOST_CHECK_CLOSE(d0->elevation(5, 5), 100.0, 1e-12);
}

BOOST_AUTO_TEST_SUITE_END()
