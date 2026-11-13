#include "unit_test_support.h"
#include "worldview2_cloudmask.h"
#include "memory_raster_image.h"
#include "raster_image_multi_band_variable.h"
using namespace GeoCal;

BOOST_FIXTURE_TEST_SUITE(worldview2_cloudmask, GlobalFixture)

// 7 x 9 image, averaged by 2: the averaged data only covers the first 6 x 8
// pixels, the rest is clear even though the data is bright. Reads that
// start on the last line or sample of the averaged data used to return
// clear there.
BOOST_AUTO_TEST_CASE(odd_size)
{
  RasterImageMultiBandVariable mb;
  for(int b = 0; b < 8; ++b)
    mb.add_raster_image(boost::make_shared<MemoryRasterImage>(7, 9, 100));
  WorldView2CloudMask m(mb, 2, 50.0, 0.1);
  BOOST_CHECK_EQUAL(m.number_line(), 7);
  BOOST_CHECK_EQUAL(m.number_sample(), 9);
  blitz::Array<int, 2> r = m.read(5, 0, 2, 9);
  blitz::Array<int, 2> r2 = m.read(0, 7, 7, 2);
  for(int j = 0; j < 9; ++j) {
    BOOST_CHECK_EQUAL(r(0, j), (j < 8 ? WorldView2CloudMask::CLOUDY
                                      : WorldView2CloudMask::CLEAR));
    BOOST_CHECK_EQUAL(r(1, j), WorldView2CloudMask::CLEAR);
  }
  for(int i = 0; i < 7; ++i) {
    BOOST_CHECK_EQUAL(r2(i, 0), (i < 6 ? WorldView2CloudMask::CLOUDY
                                       : WorldView2CloudMask::CLEAR));
    BOOST_CHECK_EQUAL(r2(i, 1), WorldView2CloudMask::CLEAR);
  }
}

BOOST_AUTO_TEST_SUITE_END()
