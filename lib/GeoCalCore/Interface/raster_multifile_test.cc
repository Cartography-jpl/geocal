#include "unit_test_support.h"
#include "raster_multifile.h"
#include "memory_raster_image.h"
#include "coordinate_converter.h"
#include <memory>
#include <sstream>
#include <array>

using namespace GeoCal;

// 8x8 image made of 4 tiles of 4x4, in a 2x2 grid. Tile ids are
// 1 (upper left), 2 (upper right), 3 (lower left); the lower right
// tile is missing. Pixel value is 1000 * id + 10 * line + sample, where
// line and sample are relative to the tile.
class TestMultifile : public RasterMultifile {
public:
  explicit TestMultifile(bool No_coverage_is_error = true, int Fill = -1,
                         int Number_tile = 4)
    : RasterMultifile(
          MapInfo(std::shared_ptr<CoordinateConverter>(new GeodeticConverter),
                  10, 20, 18, 12, 8, 8),
          Number_tile, No_coverage_is_error, Fill)
  {
  }
protected:
  RasterMultifileTile get_file(int Line, int Sample) const override
  {
    int tl = Line / 4, ts = Sample / 4;
    if(tl == 1 && ts == 1)
      return RasterMultifileTile();
    int id = 1 + ts + 2 * tl;
    std::shared_ptr<MemoryRasterImage> t =
        std::make_shared<MemoryRasterImage>(4, 4, 0);
    for(int i = 0; i < 4; ++i)
      for(int j = 0; j < 4; ++j)
        t->write(i, j, 1000 * id + 10 * i + j);
    return RasterMultifileTile(t, tl * 4, ts * 4);
  }
};

BOOST_FIXTURE_TEST_SUITE(raster_multifile, GlobalFixture)

BOOST_AUTO_TEST_CASE(tile_in_tile)
{
  std::shared_ptr<RasterImage> t(new MemoryRasterImage(4, 4, 5));
  RasterMultifileTile mt(t, 8, 12);
  BOOST_CHECK(mt.in_tile(8, 12));
  BOOST_CHECK(mt.in_tile(11, 15));
  BOOST_CHECK(!mt.in_tile(7, 12));
  BOOST_CHECK(!mt.in_tile(8, 11));
  BOOST_CHECK(!mt.in_tile(12, 12));
  BOOST_CHECK(!mt.in_tile(8, 16));
  BOOST_CHECK_EQUAL(mt.unchecked_read(9, 13), 5);
  mt.unchecked_write(9, 13, 77);
  BOOST_CHECK_EQUAL(mt.unchecked_read(9, 13), 77);
  mt.unchecked_write(9, 13, 2.0);
  BOOST_CHECK_CLOSE(mt.unchecked_read_double(9, 13), 2.0, 1e-10);
  // Empty tile contains nothing
  RasterMultifileTile e;
  BOOST_CHECK(!e.in_tile(0, 0));
  BOOST_CHECK(!e.data);
}

BOOST_AUTO_TEST_CASE(read)
{
  TestMultifile mf;
  BOOST_CHECK_EQUAL(mf.number_line(), 8);
  BOOST_CHECK_EQUAL(mf.number_sample(), 8);
  BOOST_CHECK_EQUAL(mf.number_tile(), 4);
  BOOST_CHECK(mf.no_coverage_is_error());
  BOOST_CHECK_EQUAL(mf.number_file_read(), 0);
  BOOST_CHECK_EQUAL(mf(0, 0), 1000);
  BOOST_CHECK_EQUAL(mf(1, 2), 1012);
  BOOST_CHECK_EQUAL(mf(0, 5), 2001);
  BOOST_CHECK_EQUAL(mf(6, 3), 3023);
  BOOST_CHECK_CLOSE(mf.unchecked_read_double(6, 3), 3023.0, 1e-10);
  BOOST_CHECK_EQUAL(mf.number_file_read(), 3);
  // Already cached, no more reads
  BOOST_CHECK_EQUAL(mf(3, 3), 1033);
  BOOST_CHECK_EQUAL(mf.number_file_read(), 3);
  mf.reset_number_file_read();
  BOOST_CHECK_EQUAL(mf.number_file_read(), 0);
  std::ostringstream os;
  os << mf;
  BOOST_CHECK(os.str().contains("RasterMultifile 8 x 8"));
}

BOOST_AUTO_TEST_CASE(read_ptr)
{
  TestMultifile mf;
  // Within a single tile
  std::array<int, 6> buf{};
  mf.read_ptr(1, 1, 2, 3, buf.data());
  BOOST_CHECK_EQUAL(buf[0], 1011);
  BOOST_CHECK_EQUAL(buf[2], 1013);
  BOOST_CHECK_EQUAL(buf[3], 1021);
  BOOST_CHECK_EQUAL(buf[5], 1023);
  // Crossing tile boundaries, falls back to pixel by pixel
  std::array<int, 8> buf2{};
  mf.read_ptr(2, 2, 4, 2, buf2.data());
  std::array<int, 8> expect = {1022, 1023, 1032, 1033, 3002, 3003, 3012, 3013};
  for(std::size_t i = 0; i < 8; ++i)
    BOOST_CHECK_EQUAL(buf2[i], expect[i]);
  mf.read_ptr(1, 2, 1, 4, buf2.data());
  BOOST_CHECK_EQUAL(buf2[0], 1012);
  BOOST_CHECK_EQUAL(buf2[1], 1013);
  BOOST_CHECK_EQUAL(buf2[2], 2010);
  BOOST_CHECK_EQUAL(buf2[3], 2011);
  // Tile eviction: fewer cached tiles than files used
  TestMultifile mf2(true, -1, 1);
  BOOST_CHECK_EQUAL(mf2(0, 0), 1000);
  BOOST_CHECK_EQUAL(mf2(0, 4), 2000);
  BOOST_CHECK_EQUAL(mf2(0, 0), 1000);
  BOOST_CHECK_EQUAL(mf2.number_file_read(), 3);
}

BOOST_AUTO_TEST_CASE(write)
{
  TestMultifile mf;
  static_cast<RasterImage&>(mf).write(5, 1, 42);
  BOOST_CHECK_EQUAL(mf(5, 1), 42);
  static_cast<RasterImage&>(mf).write(5, 1, 4.0);
  BOOST_CHECK_CLOSE(mf.unchecked_read_double(5, 1), 4.0, 1e-10);
  // Write to a location with no file is an error
  BOOST_CHECK_THROW(static_cast<RasterImage&>(mf).write(6, 6, 1), NoCoverage);
  BOOST_CHECK_THROW(static_cast<RasterImage&>(mf).write(6, 6, 1.0), NoCoverage);
}

BOOST_AUTO_TEST_CASE(no_coverage)
{
  TestMultifile mf;
  BOOST_CHECK_THROW(mf(5, 5), NoCoverage);
  BOOST_CHECK_THROW(mf.unchecked_read_double(5, 5), NoCoverage);
  // Out of range is a different error
  BOOST_CHECK_THROW(mf(8, 0), Exception);
  BOOST_CHECK_THROW(mf(0, -1), Exception);
  // Not an error: return fill value
  TestMultifile mf2(false, -999);
  BOOST_CHECK(!mf2.no_coverage_is_error());
  BOOST_CHECK_EQUAL(mf2.no_coverage_fill_value(), -999);
  BOOST_CHECK_EQUAL(mf2(5, 5), -999);
  BOOST_CHECK_CLOSE(mf2.unchecked_read_double(7, 7), -999.0, 1e-10);
  BOOST_CHECK_EQUAL(mf2(1, 1), 1011);
}

BOOST_AUTO_TEST_SUITE_END()
