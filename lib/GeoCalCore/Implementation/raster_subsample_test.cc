#include "unit_test_support.h"
#include <sstream>
#include "raster_subsample.h"
#include "memory_raster_image.h"
#include "vicar_lite_file.h"
#include "rpc.h"
#include "geodetic.h"

using namespace GeoCal;

BOOST_FIXTURE_TEST_SUITE(raster_subsample, GlobalFixture)

BOOST_AUTO_TEST_CASE(basic_test)
{
  boost::shared_ptr<RasterImage> data(new MemoryRasterImage(11, 10));
  int val = 0;
  for(int i = 0; i < data->number_line(); ++i)
    for(int j = 0; j < data->number_sample(); ++j, ++val)
      data->write(i, j, val);
  RasterSubSample ra(data, 2, 3);
  BOOST_CHECK_EQUAL(ra.number_line(), 5);
  BOOST_CHECK_EQUAL(ra.number_sample(), 3);
  BOOST_CHECK_EQUAL(ra.high_resolution_image().number_line(), 11);
  BOOST_CHECK_EQUAL(ra.high_resolution_image_ptr()->number_line(), 11);
  BOOST_CHECK_EQUAL(ra.number_line_per_pixel(), 2);
  BOOST_CHECK_EQUAL(ra.number_sample_per_pixel(), 3);
  BOOST_CHECK_EQUAL(ra(1, 2), (*data)(1 * 2, 2 * 3));
  boost::multi_array<int, 2> rarr = ra.read_array(1, 1, 1, 2);
  BOOST_CHECK_EQUAL(rarr[0][1], (*data)(1 * 2, 2 * 3));
}

BOOST_AUTO_TEST_CASE(map_projected_averaged_test)
{
  double ulc_x = 50;
  double ulc_y = 60;
  double x_pixel_res = 0.25;
  double y_pixel_res = -0.50;
  int number_x_pixel = 10;
  int number_y_pixel = 11;
  MapInfo mi(boost::shared_ptr<CoordinateConverter>(new GeodeticConverter),
             ulc_x, ulc_y, ulc_x + x_pixel_res * number_x_pixel,
             ulc_y + y_pixel_res * number_y_pixel, number_x_pixel,
             number_y_pixel);
  boost::shared_ptr<RasterImage> data(new MemoryRasterImage(mi));
  int val = 0;
  for(int i = 0; i < data->number_line(); ++i)
    for(int j = 0; j < data->number_sample(); ++j, ++val)
      data->write(i, j, val);
  RasterSubSample ra(data, 2, 3);
  BOOST_CHECK_EQUAL(ra.map_info().number_x_pixel(), 3);
  BOOST_CHECK_EQUAL(ra.map_info().number_y_pixel(), 5);
  // Pixel (i, j) is the high resolution pixel (2 i, 3 j), so the map info
  // is shifted by a pixel in x and half a pixel in y from the averaged one.
  BOOST_CHECK_CLOSE(ra.map_info().ulc_x(), ulc_x - x_pixel_res, 1e-4);
  BOOST_CHECK_CLOSE(ra.map_info().ulc_y(), ulc_y - 0.5 * y_pixel_res, 1e-4);
  BOOST_CHECK_CLOSE(ra.map_info().lrc_x(),
                    ulc_x - x_pixel_res + 3 * x_pixel_res * 3, 1e-4);
  BOOST_CHECK_CLOSE(ra.map_info().lrc_y(),
                    ulc_y - 0.5 * y_pixel_res + 5 * y_pixel_res * 2, 1e-4);
  for(int i = 0; i < 5; ++i)
    for(int j = 0; j < 3; ++j) {
      double x, y, xhr, yhr;
      ra.map_info().index_to_coordinate(j, i, x, y);
      mi.index_to_coordinate(3 * j, 2 * i, xhr, yhr);
      BOOST_CHECK_CLOSE(x, xhr, 1e-8);
      BOOST_CHECK_CLOSE(y, yhr, 1e-8);
    }
  BOOST_CHECK_EQUAL(ra.number_line(), 5);
  BOOST_CHECK_EQUAL(ra.number_sample(), 3);
  BOOST_CHECK_EQUAL(ra.high_resolution_image().number_line(), 11);
  BOOST_CHECK_EQUAL(ra.high_resolution_image_ptr()->number_line(), 11);
  BOOST_CHECK_EQUAL(ra.number_line_per_pixel(), 2);
  BOOST_CHECK_EQUAL(ra.number_sample_per_pixel(), 3);
  BOOST_CHECK_EQUAL(ra(1, 2), (*data)(1 * 2, 2 * 3));
  boost::multi_array<int, 2> rarr = ra.read_array(1, 1, 1, 2);
  BOOST_CHECK_EQUAL(rarr[0][1], (*data)(1 * 2, 2 * 3));
}

BOOST_AUTO_TEST_CASE(rpc_subsample_coordinate)
{
  boost::shared_ptr<RasterImage> img(
      new VicarLiteRasterImage(stereo_test_data_dir() + "10MAY21-1.img"));
  RasterSubSample ra(img, 2, 3);
  const Rpc& r = img->rpc();
  Geodetic g(r.latitude_offset + 0.3 * r.latitude_scale,
             r.longitude_offset - 0.2 * r.longitude_scale, r.height_offset);
  ImageCoordinate ic = r.image_coordinate(g);
  ImageCoordinate ica = ra.rpc().image_coordinate(g);
  BOOST_CHECK_SMALL(ica.line - ic.line / 2, 1e-3);
  BOOST_CHECK_SMALL(ica.sample - ic.sample / 3, 1e-3);
}

BOOST_AUTO_TEST_CASE(read_write_and_failures)
{
  boost::shared_ptr<RasterImage> data(new MemoryRasterImage(11, 10));
  for(int i = 0; i < data->number_line(); ++i)
    for(int j = 0; j < data->number_sample(); ++j)
      data->write(i, j, i * 100 + j);
  RasterSubSample ra(data, 2, 3);
  // Every pixel is the high resolution pixel at (2 i, 3 j), no averaging
  blitz::Array<int, 2> r = ra.read(0, 0, 5, 3);
  blitz::Array<double, 2> rd = ra.read_double(0, 0, 5, 3);
  for(int i = 0; i < 5; ++i)
    for(int j = 0; j < 3; ++j) {
      BOOST_CHECK_EQUAL(r(i, j), 2 * i * 100 + 3 * j);
      BOOST_CHECK_CLOSE(rd(i, j), 2 * i * 100 + 3 * j, 1e-8);
    }
  // Read past the end fails
  BOOST_CHECK_THROW(ra.read(0, 0, 6, 3), Exception);
  BOOST_CHECK_THROW(ra.read(0, 0, 5, 4), Exception);
  BOOST_CHECK_THROW(ra.read(-1, 0, 1, 1), Exception);
  // Writing isn't supported
  BOOST_CHECK_THROW(ra.write(0, 0, 5), Exception);
  BOOST_CHECK_THROW(ra.write(0, 0, 5.5), Exception);
  // Bad factors give an exception (rather than a divide by zero)
  BOOST_CHECK_THROW(RasterSubSample(data, 0, 3), Exception);
  BOOST_CHECK_THROW(RasterSubSample(data, 2, 0), Exception);
  std::ostringstream os;
  os << ra;
  BOOST_CHECK(os.str().contains("Number sample per pixel: 3"));
  BOOST_CHECK_EQUAL(ra.copy_needs_double(), data->copy_needs_double());
}

BOOST_AUTO_TEST_SUITE_END()
