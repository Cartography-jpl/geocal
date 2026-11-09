#include "unit_test_support.h"
#include "apply_mask.h"
#include "memory_raster_image.h"
#include <sstream>

using namespace GeoCal;

BOOST_FIXTURE_TEST_SUITE(apply_mask, GlobalFixture)

BOOST_AUTO_TEST_CASE(basic)
{
  boost::shared_ptr<RasterImage> data(new MemoryRasterImage(7, 9));
  boost::shared_ptr<RasterImage> mask(new MemoryRasterImage(7, 9));
  for(int i = 0; i < 7; ++i)
    for(int j = 0; j < 9; ++j) {
      data->write(i, j, 100 + i * 9 + j);
      // Mask is "good" (0) except where i + j is a multiple of 3
      mask->write(i, j, (i + j) % 3 == 0 ? 1 : 0);
    }
  ApplyMask am(data, mask);
  BOOST_CHECK_EQUAL(am.number_line(), 7);
  BOOST_CHECK_EQUAL(am.number_sample(), 9);
  BOOST_CHECK_EQUAL(am.good_value(), 0);
  BOOST_CHECK(am.raw_data() == data);
  BOOST_CHECK(am.mask() == mask);
  blitz::Array<double, 2> r = am.read_double(0, 0, 7, 9);
  for(int i = 0; i < 7; ++i)
    for(int j = 0; j < 9; ++j) {
      if((i + j) % 3 == 0)
        BOOST_CHECK_SMALL(r(i, j), 1e-12);
      else
        BOOST_CHECK_CLOSE(r(i, j), 100.0 + i * 9 + j, 1e-8);
    }
  // Sub-region read gives the same values
  blitz::Array<double, 2> r2 = am.read_double(2, 3, 3, 4);
  for(int i = 0; i < 3; ++i)
    for(int j = 0; j < 4; ++j)
      BOOST_CHECK_CLOSE(r2(i, j), r(i + 2, j + 3) == 0 ? 0.0 : r(i + 2, j + 3),
                        1e-8);
  std::ostringstream os;
  os << am;
  BOOST_CHECK(os.str().find("ApplyMask") != std::string::npos);
  BOOST_CHECK(os.str().find("good value: 0") != std::string::npos);
}

BOOST_AUTO_TEST_CASE(other_good_value)
{
  // With Good_value of 1, the data passes where the mask is 1.
  boost::shared_ptr<RasterImage> data(new MemoryRasterImage(3, 3, 5));
  boost::shared_ptr<RasterImage> mask(new MemoryRasterImage(3, 3, 0));
  mask->write(1, 1, 1);
  ApplyMask am(data, mask, 1);
  BOOST_CHECK_EQUAL(am.good_value(), 1);
  blitz::Array<double, 2> r = am.read_double(0, 0, 3, 3);
  for(int i = 0; i < 3; ++i)
    for(int j = 0; j < 3; ++j)
      BOOST_CHECK_SMALL(r(i, j) - (i == 1 && j == 1 ? 5.0 : 0.0), 1e-12);
}

BOOST_AUTO_TEST_CASE(size_mismatch)
{
  boost::shared_ptr<RasterImage> data(new MemoryRasterImage(3, 3, 5));
  boost::shared_ptr<RasterImage> mask1(new MemoryRasterImage(4, 3, 0));
  boost::shared_ptr<RasterImage> mask2(new MemoryRasterImage(3, 4, 0));
  BOOST_CHECK_THROW(ApplyMask(data, mask1), Exception);
  BOOST_CHECK_THROW(ApplyMask(data, mask2), Exception);
}

BOOST_AUTO_TEST_SUITE_END()
