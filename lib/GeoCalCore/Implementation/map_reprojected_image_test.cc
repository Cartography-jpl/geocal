#include "unit_test_support.h"
#include "map_reprojected_image.h"
#include "memory_raster_image.h"
#include "raster_averaged.h"
#include "constant.h"

using namespace GeoCal;

BOOST_FIXTURE_TEST_SUITE(map_reprojected, GlobalFixture)

BOOST_AUTO_TEST_CASE(basic_test)
{
  double ulc_x = 50;
  double ulc_y = 60;
  double x_pixel_res = 0.25;
  double y_pixel_res = -0.50;
  int number_x_pixel = 10;
  int number_y_pixel = 11;
  MapInfo mi(std::shared_ptr<CoordinateConverter>(new GeodeticConverter), ulc_x,
             ulc_y, ulc_x + x_pixel_res * number_x_pixel,
             ulc_y + y_pixel_res * number_y_pixel, number_x_pixel,
             number_y_pixel);
  std::shared_ptr<RasterImage> data(new MemoryRasterImage(mi));
  int val = 0;
  for(int i = 0; i < data->number_line(); ++i)
    for(int j = 0; j < data->number_sample(); ++j, ++val)
      data->write(i, j, val);
  MapInfo mi2(std::shared_ptr<CoordinateConverter>(new GeodeticConverter),
              ulc_x + x_pixel_res * 1.8, ulc_y + y_pixel_res * 1.8,
              ulc_x + x_pixel_res * 1.8 * number_x_pixel,
              ulc_y + y_pixel_res * 1.8 * number_y_pixel, number_x_pixel - 1,
              number_y_pixel - 1);
  MapReprojectedImage mri(data, mi2);
  BOOST_CHECK_EQUAL(mri(9, 8), 0);
  BOOST_CHECK_EQUAL(mri(2, 3), 65);
  blitz::Array<int, 2> rb = mri.read(0, 0, 5, 6);
  for(int i = 0; i < 5; ++i)
    for(int j = 0; j < 6; ++j)
      BOOST_CHECK_EQUAL(mri(i, j), rb(i, j));
}

BOOST_AUTO_TEST_CASE(averaging_and_outside)
{
  MapInfo mi(std::shared_ptr<CoordinateConverter>(new GeodeticConverter), 50,
             60, 60, 38, 40, 44);
  std::shared_ptr<RasterImage> data(new MemoryRasterImage(mi));
  for(int i = 0; i < data->number_line(); ++i)
    for(int j = 0; j < data->number_sample(); ++j)
      data->write(i, j, 100);
  // Target has much bigger pixels than the source and partly
  // covers it: the source is averaged down first (the constant image stays
  // constant), and where the target is outside the source we get 0.
  MapInfo mi2(std::shared_ptr<CoordinateConverter>(new GeodeticConverter), 55,
              60, 65, 49, 5, 6);
  MapReprojectedImage mri(data, mi2);
  BOOST_CHECK_EQUAL(mri.number_line(), 6);
  BOOST_CHECK_EQUAL(mri.number_sample(), 5);
  BOOST_CHECK_CLOSE(mri.read_double(1, 1, 1, 1)(0, 0), 100.0, 1e-6);
  BOOST_CHECK_SMALL(mri.read_double(5, 4, 1, 1)(0, 0), 1e-12);
  // Explicit averaging factors also work, and the constant image is
  // unchanged
  MapReprojectedImage mri2(data, mi2, 2, 3);
  BOOST_CHECK_CLOSE(mri2.read_double(0, 0, 1, 1)(0, 0), 100.0, 1e-6);
}

BOOST_AUTO_TEST_CASE(rotated_map_averaging)
{
  // Finding 179: the averaging came from one diagonal step, so a map
  // rotated against the input averaged many pixels (1/0 at 45 degrees).
  // It now comes from the scale of the map transform.
  int n = 200;
  MapInfo mi(std::make_shared<GeodeticConverter>(), 10.0, 11.0, 10.2, 10.8, n,
             n);
  std::shared_ptr<RasterImage> data = std::make_shared<MemoryRasterImage>(mi);
  blitz::Array<double, 1> p = mi.transform();
  double cx, cy;
  mi.index_to_coordinate(n / 2.0, n / 2.0, cx, cy);
  for(double deg : {0.0, 20.0, 45.0, 60.0, 90.0})
    for(int scale : {1, 3}) {
      double a = deg * Constant::deg_to_rad;
      double m00 = scale * (cos(a) * p(1) - sin(a) * p(4));
      double m01 = scale * (cos(a) * p(2) - sin(a) * p(5));
      double m10 = scale * (sin(a) * p(1) + cos(a) * p(4));
      double m11 = scale * (sin(a) * p(2) + cos(a) * p(5));
      blitz::Array<double, 1> pr(6);
      pr = cx - (m00 + m01) * (n / 2.0 + 0.5) / scale, m00, m01,
      cy - (m10 + m11) * (n / 2.0 + 0.5) / scale, m10, m11;
      MapInfo mir(std::make_shared<GeodeticConverter>(), pr, n / scale,
                  n / scale);
      MapReprojectedImage r(data, mir);
      if(scale == 1)
        BOOST_CHECK(r.raw_image_ptr() == data);
      else {
        auto ra = std::dynamic_pointer_cast<RasterAveraged>(r.raw_image_ptr());
        BOOST_REQUIRE(ra);
        BOOST_CHECK_EQUAL(ra->number_line_per_pixel(), 3);
        BOOST_CHECK_EQUAL(ra->number_sample_per_pixel(), 3);
      }
    }
}

BOOST_AUTO_TEST_SUITE_END()
