#include "unit_test_support.h"
#include <sstream>
#include "context_sqrt_decode_image.h"
#include "memory_raster_image.h"
using namespace GeoCal;

BOOST_FIXTURE_TEST_SUITE(context_sqrt_decode_image, GlobalFixture)
BOOST_AUTO_TEST_CASE(basic)
{
  boost::shared_ptr<RasterImage> rawimg =
      boost::make_shared<MemoryRasterImage>(10, 20);
  int val = 0;
  for(int i = 0; i < rawimg->number_line(); ++i)
    for(int j = 0; j < rawimg->number_sample(); ++j)
      rawimg->write(i, j, val++);
  ContextSqrtDecodeImage img(rawimg);
  BOOST_CHECK_EQUAL(img.number_line(), rawimg->number_line());
  BOOST_CHECK_EQUAL(img.number_sample(), rawimg->number_sample());
  BOOST_CHECK_EQUAL(rawimg->read(5, 6), 106);
  BOOST_CHECK_EQUAL(img.read(5, 6), 778);
}

BOOST_AUTO_TEST_CASE(serialize)
{
  if(!have_serialize_supported())
    return;
  boost::shared_ptr<RasterImage> rawimg =
      boost::make_shared<MemoryRasterImage>(10, 20);
  int val = 0;
  for(int i = 0; i < rawimg->number_line(); ++i)
    for(int j = 0; j < rawimg->number_sample(); ++j)
      rawimg->write(i, j, val++);
  boost::shared_ptr<ContextSqrtDecodeImage> img =
      boost::make_shared<ContextSqrtDecodeImage>(rawimg);
  std::string d = serialize_write_string(img);
  if(false)
    std::cerr << d;
  boost::shared_ptr<ContextSqrtDecodeImage> imgr =
      serialize_read_string<ContextSqrtDecodeImage>(d);
  BOOST_CHECK_EQUAL(imgr->number_line(), rawimg->number_line());
  BOOST_CHECK_EQUAL(imgr->number_sample(), rawimg->number_sample());
  BOOST_CHECK_EQUAL(rawimg->read(5, 6), 106);
  BOOST_CHECK_EQUAL(imgr->read(5, 6), 778);
}

BOOST_AUTO_TEST_CASE(table_properties_and_range)
{
  // The decode table is the inverse of an 8 bit square root compression of
  // a 12 bit value: strictly increasing, from 1 to 4080 (not 4095).
  boost::shared_ptr<RasterImage> rawimg =
      boost::make_shared<MemoryRasterImage>(1, 256);
  for(int j = 0; j < 256; ++j)
    rawimg->write(0, j, j);
  ContextSqrtDecodeImage img(rawimg);
  blitz::Array<double, 2> d = img.read_double(0, 0, 1, 256);
  BOOST_CHECK_CLOSE(d(0, 0), 1.0, 1e-8);
  BOOST_CHECK_CLOSE(d(0, 255), 4080.0, 1e-8);
  for(int j = 1; j < 256; ++j)
    BOOST_CHECK(d(0, j) > d(0, j - 1));
  BOOST_CHECK(img.raw_data() == rawimg);
  std::ostringstream os;
  os << img;
  BOOST_CHECK(os.str().find("ContextSqrtDecodeImage") != std::string::npos);
  // Data outside of 0-255 is an error
  boost::shared_ptr<RasterImage> bad =
      boost::make_shared<MemoryRasterImage>(2, 3, 10);
  bad->write(1, 2, 256);
  ContextSqrtDecodeImage img_bad(bad);
  BOOST_CHECK_THROW(img_bad.read(0, 0, 2, 3), Exception);
  boost::shared_ptr<RasterImage> bad2 =
      boost::make_shared<MemoryRasterImage>(2, 3, 10);
  bad2->write(0, 0, -1);
  ContextSqrtDecodeImage img_bad2(bad2);
  BOOST_CHECK_THROW(img_bad2.read(0, 0, 2, 3), Exception);
}

BOOST_AUTO_TEST_SUITE_END()
