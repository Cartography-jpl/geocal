#include "unit_test_support.h"
#include <sstream>
#include "smooth_image.h"
#include "memory_raster_image.h"
#include "sub_raster_image.h"

using namespace GeoCal;
using namespace blitz;

BOOST_FIXTURE_TEST_SUITE(smooth_image, GlobalFixture)

BOOST_AUTO_TEST_CASE(basic)
{
  boost::shared_ptr<RasterImage> data(new MemoryRasterImage(11, 10));
  int val = 0;
  for(int i = 0; i < data->number_line(); ++i)
    for(int j = 0; j < data->number_sample(); ++j, ++val)
      data->write(i, j, val);
  boost::shared_ptr<RasterImage> ra(new SmoothImage(data));
  BOOST_CHECK_EQUAL(ra->number_line(), 11 - 6);
  BOOST_CHECK_EQUAL(ra->number_sample(), 10 - 6);
  for(int i = 0; i < ra->number_line(); ++i)
    for(int j = 0; j < ra->number_sample(); ++j) {
      double res = 0;
      for(int i1 = 0; i1 < 7; ++i1)
        for(int i2 = 0; i2 < 7; ++i2)
          res += (*data)(i1 + i, i2 + j);
      res /= 49;
      BOOST_CHECK_EQUAL((*ra)(i, j), (int)res);
    }
  Array<double, 2> rav =
      ra->read_double(0, 0, ra->number_line(), ra->number_sample());
  for(int i = 0; i < ra->number_line(); ++i)
    for(int j = 0; j < ra->number_sample(); ++j) {
      double res = 0;
      for(int i1 = 0; i1 < 7; ++i1)
        for(int i2 = 0; i2 < 7; ++i2)
          res += (*data)(i1 + i, i2 + j);
      res /= 49;
      BOOST_CHECK_CLOSE(rav(i, j), res, 1e-8);
    }
  for(int i = 0; i < ra->number_line(); ++i)
    for(int j = 0; j < ra->number_sample(); ++j) {
      double res = 0;
      for(int i1 = 0; i1 < 7; ++i1)
        for(int i2 = 0; i2 < 7; ++i2)
          res += (*data)(i1 + i, i2 + j);
      res /= 49;
      Array<double, 2> t = ra->read_double(i, j, 1, 1);
      BOOST_CHECK_CLOSE(t(0, 0), res, 1e-8);
    }
}

BOOST_AUTO_TEST_CASE(no_smoothing)
{
  // Number half size 0 is no smoothing. It used to fall through to the 3x3
  // smoothing.
  boost::shared_ptr<RasterImage> data(new MemoryRasterImage(5, 6));
  int val = 0;
  for(int i = 0; i < data->number_line(); ++i)
    for(int j = 0; j < data->number_sample(); ++j, ++val)
      data->write(i, j, val * val);
  boost::shared_ptr<RasterImage> ra(new SmoothImage(data, 0));
  BOOST_CHECK_EQUAL(ra->number_line(), 5);
  BOOST_CHECK_EQUAL(ra->number_sample(), 6);
  for(int i = 0; i < ra->number_line(); ++i)
    for(int j = 0; j < ra->number_sample(); ++j)
      BOOST_CHECK_EQUAL((*ra)(i, j), (*data)(i, j));
}

BOOST_AUTO_TEST_CASE(accessors_and_print)
{
  boost::shared_ptr<RasterImage> data(new MemoryRasterImage(20, 21, 4));
  data->write(10, 10, 53);
  SmoothImage s(data, 2);
  BOOST_CHECK_EQUAL(s.number_half_size(), 2);
  BOOST_CHECK(s.raw_data_ptr() == data);
  BOOST_CHECK_EQUAL(s.number_line(), 20 - 4);
  BOOST_CHECK_EQUAL(s.number_sample(), 21 - 4);
  // The single bright pixel is spread over the 5 x 5 box: (4 * 24 + 53) / 25.
  // The output pixel (i, j) is centered at (i + 2, j + 2) in the input.
  double expect = (4.0 * 24 + 53) / 25;
  BOOST_CHECK_CLOSE(s.read_double(8, 8, 1, 1)(0, 0), expect, 1e-8);
  BOOST_CHECK_CLOSE(s.read_double(6, 8, 1, 1)(0, 0), expect, 1e-8);
  BOOST_CHECK_CLOSE(s.read_double(5, 8, 1, 1)(0, 0), 4.0, 1e-8);
  std::ostringstream os;
  os << s;
  BOOST_CHECK(os.str().find("Number half size: 2") != std::string::npos);
}

BOOST_AUTO_TEST_SUITE_END()
