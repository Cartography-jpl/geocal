#include "unit_test_support.h"
#include "worldview2_cloudmask.h"
#include "memory_raster_image.h"
#include "raster_image_multi_band_variable.h"
#include <boost/make_shared.hpp>
using namespace GeoCal;

namespace {
// Fill a 2x2 block (block row Br, block column Bc) of an image with the
// four values V (row major).
void fill_block(MemoryRasterImage& Img, int Br, int Bc,
                const std::vector<double>& V)
{
  for(int i = 0; i < 2; ++i)
    for(int j = 0; j < 2; ++j)
      Img.write(Br * 2 + i, Bc * 2 + j,
                static_cast<int>(V[static_cast<std::size_t>(i) * 2 +
                                   static_cast<std::size_t>(j)]));
}

std::vector<double> all(double V)
{
  return std::vector<double>(4, V);
}

// 8 band image of 8 x 8 pixels, where the 2x2 blocks give a 4 x 4 grid of
// cases. The cloud mask only uses bands 1 and 8, the other bands are
// filled with large values that would give clouds if they were used.
// Values are integers (MemoryRasterImage is integer).
struct Case {
  std::vector<double> b1, b8;
  int expect;
};

std::vector<Case> cases()
{
  const int CL = WorldView2CloudMask::CLEAR;
  const int SH = WorldView2CloudMask::SHADOW;
  const int CD = WorldView2CloudMask::CLOUDY;
  // Row major, 4 x 4 blocks
  return {// Bright coastal blue is cloudy, whatever band 8 is
          {.b1 = all(100), .b8 = all(5), .expect = CD},
          // Band 8 is only a little brighter than band 1, shadow:
          // (b8 - b1) / b1 = (21 - 20) / 20 = 0.05 < 0.1
          {.b1 = all(20), .b8 = all(21), .expect = SH},
          // Not cloud, and band 8 is a lot brighter, clear
          {.b1 = all(10), .b8 = all(30), .expect = CL},
          // No data at all (zero) is clear, not a shadow
          {.b1 = all(0), .b8 = all(0), .expect = CL},
          // Zero pixels ignored in averaging: average is 80 not 20
          {.b1 = {0, 80, 0, 0}, .b8 = all(0), .expect = CD},
          {.b1 = {60, 0, 0, 0}, .b8 = all(0), .expect = CD},
          // Average of 40, 40, 40, 50 is 42.5, below the cloud threshold,
          // and band 8 equal to band 1 gives a ratio of 0
          {.b1 = {40, 40, 40, 50}, .b8 = {40, 40, 40, 50}, .expect = SH},
          // Exactly the cloud threshold is not cloud (need to be greater)
          {.b1 = all(50), .b8 = all(100), .expect = CL},
          // Exactly the shadow threshold (11 - 10) / 10 = 0.1 is not shadow
          {.b1 = all(10), .b8 = all(11), .expect = CL},
          // Band 8 is averaged also, average here is 10, so ratio 0, shadow
          {.b1 = all(10), .b8 = {8, 12, 10, 10}, .expect = SH},
          // Band 8 darker than band 1, ratio is negative, shadow
          {.b1 = all(20), .b8 = all(5), .expect = SH},
          // Just above the cloud threshold
          {.b1 = all(51), .b8 = all(100), .expect = CD},
          // Rest are clear
          {.b1 = all(20), .b8 = all(40), .expect = CL},
          {.b1 = all(20), .b8 = all(40), .expect = CL},
          {.b1 = all(20), .b8 = all(40), .expect = CL},
          {.b1 = all(20), .b8 = all(40), .expect = CL}};
}
}

BOOST_FIXTURE_TEST_SUITE(worldview2_cloudmask, GlobalFixture)

BOOST_AUTO_TEST_CASE(basic_test)
{
  std::vector<Case> cs = cases();
  // Cloud threshold 50, shadow threshold 0.1
  RasterImageMultiBandVariable mb;
  std::vector<boost::shared_ptr<MemoryRasterImage>> band;
  for(int b = 0; b < 8; ++b) {
    band.push_back(boost::make_shared<MemoryRasterImage>(8, 8, 1000));
    mb.add_raster_image(band.back());
  }
  for(int k = 0; k < 16; ++k) {
    fill_block(*band[0], k / 4, k % 4, cs[static_cast<std::size_t>(k)].b1);
    fill_block(*band[7], k / 4, k % 4, cs[static_cast<std::size_t>(k)].b8);
  }
  WorldView2CloudMask m(mb, 2, 50.0, 0.1);
  BOOST_CHECK_EQUAL(m.number_line(), 8);
  BOOST_CHECK_EQUAL(m.number_sample(), 8);
  for(int k = 0; k < 16; ++k)
    for(int i = 0; i < 2; ++i)
      for(int j = 0; j < 2; ++j)
        BOOST_CHECK_MESSAGE(
            m(2 * (k / 4) + i, 2 * (k % 4) + j) ==
                cs[static_cast<std::size_t>(k)].expect,
            "Block " << k / 4 << ", " << k % 4 << " pixel " << i << ", " << j
                     << " got " << m(2 * (k / 4) + i, 2 * (k % 4) + j)
                     << " expected " << cs[static_cast<std::size_t>(k)].expect);
  // Reading in a different way (a sub region) gives the same results
  blitz::Array<int, 2> sub = m.read(3, 1, 4, 5);
  for(int i = 0; i < 4; ++i)
    for(int j = 0; j < 5; ++j) {
      int l = 3 + i, s = 1 + j;
      BOOST_CHECK_EQUAL(
          sub(i, j), cs[static_cast<std::size_t>((l / 2) * 4 + s / 2)].expect);
    }
}

BOOST_AUTO_TEST_CASE(odd_size)
{
  // 7 x 9 image, averaged data only covers the first 6 x 8 pixels, the rest
  // is clear even though the data is bright.
  RasterImageMultiBandVariable mb;
  for(int b = 0; b < 8; ++b)
    mb.add_raster_image(boost::make_shared<MemoryRasterImage>(7, 9, 100));
  WorldView2CloudMask m(mb, 2, 50.0, 0.1);
  BOOST_CHECK_EQUAL(m.number_line(), 7);
  BOOST_CHECK_EQUAL(m.number_sample(), 9);
  for(int i = 0; i < 7; ++i)
    for(int j = 0; j < 9; ++j)
      BOOST_CHECK_EQUAL(m(i, j), (i < 6 && j < 8 ? WorldView2CloudMask::CLOUDY
                                                 : WorldView2CloudMask::CLEAR));
  // Reads that start on the last line or sample of the averaged data (it
  // used to return clear there)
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

BOOST_AUTO_TEST_CASE(min_cloud_size)
{
  // With a larger minimum size, a single bright pixel of 4 by 4 is averaged
  // down and isn't cloud, but all bright pixels are.
  RasterImageMultiBandVariable mb;
  auto b1 = boost::make_shared<MemoryRasterImage>(8, 8, 10);
  b1->write(1, 1, 400);
  for(int b = 0; b < 8; ++b)
    mb.add_raster_image(
        b == 0 ? b1 : boost::make_shared<MemoryRasterImage>(8, 8, 100));
  // Average of the first 4x4 block is (15 * 10 + 400) / 16 = 34.4
  WorldView2CloudMask m4(mb, 4, 30.0, 0.1);
  BOOST_CHECK_EQUAL(m4(0, 0), WorldView2CloudMask::CLOUDY);
  BOOST_CHECK_EQUAL(m4(3, 3), WorldView2CloudMask::CLOUDY);
  // The average of 2x2 block is (3 * 10 + 400) / 4 = 107, with 2x2 only
  // that block is cloudy.
  WorldView2CloudMask m2(mb, 2, 30.0, 0.1);
  BOOST_CHECK_EQUAL(m2(1, 1), WorldView2CloudMask::CLOUDY);
  BOOST_CHECK_EQUAL(m2(2, 2), WorldView2CloudMask::CLEAR);
  // and the 34.4 average of the 4x4 block is below a threshold of 40
  WorldView2CloudMask m4b(mb, 4, 40.0, 0.1);
  BOOST_CHECK_EQUAL(m4b(0, 0), WorldView2CloudMask::CLEAR);
}

BOOST_AUTO_TEST_CASE(bad_arguments)
{
  // Needs 8 bands
  RasterImageMultiBandVariable mb;
  for(int b = 0; b < 7; ++b)
    mb.add_raster_image(boost::make_shared<MemoryRasterImage>(8, 8, 1));
  BOOST_CHECK_THROW(WorldView2CloudMask(mb, 2, 50.0, 0.1), Exception);
  RasterImageMultiBandVariable mb8;
  for(int b = 0; b < 8; ++b)
    mb8.add_raster_image(boost::make_shared<MemoryRasterImage>(8, 8, 1));
  BOOST_CHECK_THROW(WorldView2CloudMask(mb8, 0, 50.0, 0.1), Exception);
}

BOOST_AUTO_TEST_CASE(serialization)
{
  if(!have_serialize_supported())
    return;
  RasterImageMultiBandVariable mb;
  auto b1 = boost::make_shared<MemoryRasterImage>(8, 8, 10);
  b1->write(1, 1, 400);
  for(int b = 0; b < 8; ++b)
    mb.add_raster_image(
        b == 0 ? b1 : boost::make_shared<MemoryRasterImage>(8, 8, 100));
  boost::shared_ptr<RasterImage> m(new WorldView2CloudMask(mb, 2, 30.0, 0.1));
  std::string d = serialize_write_string(m);
  boost::shared_ptr<RasterImage> mr = serialize_read_string<RasterImage>(d);
  BOOST_CHECK_EQUAL(mr->number_line(), 8);
  BOOST_CHECK_EQUAL(mr->number_sample(), 8);
  for(int i = 0; i < 8; ++i)
    for(int j = 0; j < 8; ++j)
      BOOST_CHECK_EQUAL((*mr)(i, j), (*m)(i, j));
  BOOST_CHECK_EQUAL((*mr)(1, 1), WorldView2CloudMask::CLOUDY);
  BOOST_CHECK_EQUAL((*mr)(2, 2), WorldView2CloudMask::CLEAR);
}

BOOST_AUTO_TEST_SUITE_END()
