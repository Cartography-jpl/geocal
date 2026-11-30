#include "unit_test_support.h"
#include "geodetic.h"
#include <sstream>
#include "magnify_replicate.h"
#include "memory_raster_image.h"
#include "sub_raster_image.h"

using namespace GeoCal;
using namespace blitz;

BOOST_FIXTURE_TEST_SUITE(magnify_replicate, GlobalFixture)

BOOST_AUTO_TEST_CASE(basic)
{
  std::shared_ptr<RasterImage> data(new MemoryRasterImage(11, 10));
  int val = 0;
  for(int i = 0; i < data->number_line(); ++i)
    for(int j = 0; j < data->number_sample(); ++j, ++val)
      data->write(i, j, val);
  std::shared_ptr<RasterImage> ra(new MagnifyReplicate(data, 2));
  BOOST_CHECK_EQUAL(ra->number_line(), 22);
  BOOST_CHECK_EQUAL(ra->number_sample(), 20);
  for(int i = 0; i < ra->number_line(); ++i)
    for(int j = 0; j < ra->number_sample(); ++j)
      BOOST_CHECK_EQUAL((*ra)(i, j), (*data)(i / 2, j / 2));
  Array<double, 2> rav =
      ra->read_double(0, 0, ra->number_line(), ra->number_sample());
  for(int i = 0; i < ra->number_line(); ++i)
    for(int j = 0; j < ra->number_sample(); ++j)
      BOOST_CHECK_CLOSE(rav(i, j), (*data)(i / 2, j / 2), 1e-8);
  for(int i = 0; i < ra->number_line(); ++i)
    for(int j = 0; j < ra->number_sample(); ++j) {
      Array<double, 2> t = ra->read_double(i, j, 1, 1);
      BOOST_CHECK_CLOSE(t(0, 0), (*data)(i / 2, j / 2), 1e-8);
    }

  SubRasterImage rasub(ra, 5, 6, 10, 8);
  BOOST_CHECK_EQUAL(rasub.number_line(), 10);
  BOOST_CHECK_EQUAL(rasub.number_sample(), 8);
  for(int i = 0; i < rasub.number_line(); ++i)
    for(int j = 0; j < rasub.number_sample(); ++j) {
      BOOST_CHECK_EQUAL(rasub(i, j), (*data)((i + 5) / 2, (j + 6) / 2));
    }
  Array<double, 2> rasubv =
      rasub.read_double(0, 0, rasub.number_line(), rasub.number_sample());
  for(int i = 0; i < rasub.number_line(); ++i)
    for(int j = 0; j < rasub.number_sample(); ++j) {
      BOOST_CHECK_CLOSE(rasubv(i, j), (*data)((i + 5) / 2, (j + 6) / 2), 1e-8);
    }
  for(int i = 0; i < rasub.number_line(); ++i)
    for(int j = 0; j < rasub.number_sample(); ++j) {
      Array<double, 2> t = rasub.read_double(i, j, 1, 1);
      BOOST_CHECK_CLOSE(t(0, 0), (*data)((i + 5) / 2, (j + 6) / 2), 1e-8);
    }
}

BOOST_AUTO_TEST_CASE(accessors_and_print)
{
  std::shared_ptr<RasterImage> data(new MemoryRasterImage(4, 5, 3));
  MagnifyReplicate m(data, 3);
  BOOST_CHECK_EQUAL(m.magfactor(), 3);
  BOOST_CHECK(m.raw_data_ptr() == data);
  BOOST_CHECK_EQUAL(m.number_line(), 12);
  BOOST_CHECK_EQUAL(m.number_sample(), 15);
  std::ostringstream os;
  os << m;
  BOOST_CHECK(os.str().contains("magfactor: 3"));
}

BOOST_AUTO_TEST_CASE(map_info)
{
  // Phase 11 finding 119: the input's map isn't changed, and pixel k is
  // centred at raw (k + 0.5) / m - 0.5.
  MapInfo mi(std::make_shared<GeodeticConverter>(), 10.0, 20.0, 10.013, 19.989,
             13, 11);
  auto raw = std::make_shared<MemoryRasterImage>(mi);
  blitz::Array<double, 1> t0 = mi.transform().copy();
  for(int m : {2, 4}) {
    MagnifyReplicate img(raw, m);
    BOOST_CHECK(blitz::all(raw->map_info().transform() == t0));
    double x, y;
    mi.coordinate(*img.map_info().ground_coordinate(0, 0), x, y);
    BOOST_CHECK_CLOSE(x, 0.5 / m - 0.5, 1e-6);
    BOOST_CHECK_CLOSE(y, 0.5 / m - 0.5, 1e-6);
  }
}

BOOST_AUTO_TEST_SUITE_END()
