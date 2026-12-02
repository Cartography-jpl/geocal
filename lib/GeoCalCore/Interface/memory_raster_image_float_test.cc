#include "unit_test_support.h"
#include "memory_raster_image_float.h"
#include "coordinate_converter.h"
#include <memory>
#include <sstream>
#include <array>

using namespace GeoCal;

BOOST_FIXTURE_TEST_SUITE(memory_raster_image_float, GlobalFixture)

BOOST_AUTO_TEST_CASE(basic)
{
  MemoryRasterImageFloat im(4, 6, 1.5);
  BOOST_CHECK_EQUAL(im.number_line(), 4);
  BOOST_CHECK_EQUAL(im.number_sample(), 6);
  BOOST_CHECK_CLOSE(im.unchecked_read_double(2, 3), 1.5, 1e-10);
  // Integer read truncates
  BOOST_CHECK_EQUAL(im(2, 3), 1);
  static_cast<RasterImage&>(im).write(1, 2, 3.75);
  BOOST_CHECK_CLOSE(im.unchecked_read_double(1, 2), 3.75, 1e-10);
  BOOST_CHECK_EQUAL(im(1, 2), 3);
  static_cast<RasterImage&>(im).write(0, 0, 7);
  BOOST_CHECK_CLOSE(im.unchecked_read_double(0, 0), 7.0, 1e-10);
  // Direct data access
  BOOST_CHECK_CLOSE(im.data()(1, 2), 3.75, 1e-10);
  im.data()(3, 5) = -2.25;
  const MemoryRasterImageFloat& cim = im;
  BOOST_CHECK_CLOSE(cim.data()(3, 5), -2.25, 1e-10);
  BOOST_CHECK_CLOSE(cim.unchecked_read_double(3, 5), -2.25, 1e-10);
  std::ostringstream os;
  os << im;
  BOOST_CHECK(os.str().contains("4 x 6"));
}

BOOST_AUTO_TEST_CASE(map_info_constructor)
{
  MapInfo mi(std::shared_ptr<CoordinateConverter>(new GeodeticConverter), 50,
             60, 52.5, 56, 10, 8);
  MemoryRasterImageFloat im(mi);
  BOOST_CHECK_EQUAL(im.number_line(), 8);
  BOOST_CHECK_EQUAL(im.number_sample(), 10);
  BOOST_CHECK(im.has_map_info());
}

BOOST_AUTO_TEST_CASE(array_read_write)
{
  MemoryRasterImageFloat im(5, 7, 0.0);
  blitz::Array<double, 2> d(2, 3);
  d = 0.5, 1.5, 2.5, 3.5, 4.5, 5.5;
  im.write(1, 2, d);
  blitz::Array<double, 2> r = im.read_double(1, 2, 2, 3);
  BOOST_CHECK(blitz::all(blitz::abs(r - d) < 1e-12));
  BOOST_CHECK_CLOSE(im.unchecked_read_double(0, 2), 0.0, 1e-10);
  BOOST_CHECK_CLOSE(im.unchecked_read_double(3, 2), 0.0, 1e-10);
  blitz::Array<int, 2> ia(2, 2);
  ia = 1, 2, 3, 4;
  im.write(3, 5, ia);
  BOOST_CHECK_CLOSE(im.unchecked_read_double(3, 5), 1.0, 1e-10);
  BOOST_CHECK_CLOSE(im.unchecked_read_double(4, 6), 4.0, 1e-10);
  // read_ptr truncates
  std::array<int, 2> buf{};
  im.read_ptr(1, 2, 1, 2, buf.data());
  BOOST_CHECK_EQUAL(buf[0], 0);
  BOOST_CHECK_EQUAL(buf[1], 1);
}

BOOST_AUTO_TEST_CASE(range_errors)
{
  MemoryRasterImageFloat im(5, 7, 0.0);
  BOOST_CHECK_THROW(im.read_double(-1, 0, 2, 2), Exception);
  BOOST_CHECK_THROW(im.read_double(0, -1, 2, 2), Exception);
  BOOST_CHECK_THROW(im.read_double(4, 0, 2, 2), Exception);
  BOOST_CHECK_THROW(im.read_double(0, 6, 2, 2), Exception);
  BOOST_CHECK_NO_THROW(im.read_double(3, 5, 2, 2));
  blitz::Array<double, 2> d(2, 2);
  d = 1.0;
  blitz::Array<int, 2> ia(2, 2);
  ia = 1;
  BOOST_CHECK_THROW(im.write(-1, 0, d), Exception);
  BOOST_CHECK_THROW(im.write(0, 6, d), Exception);
  BOOST_CHECK_THROW(im.write(4, 0, d), Exception);
  BOOST_CHECK_THROW(im.write(-1, 0, ia), Exception);
  BOOST_CHECK_THROW(im.write(0, 6, ia), Exception);
  BOOST_CHECK_THROW(im.write(4, 0, ia), Exception);
  std::array<int, 4> buf{};
  BOOST_CHECK_THROW(im.read_ptr(4, 0, 2, 2, buf.data()), Exception);
}

BOOST_AUTO_TEST_CASE(serialization)
{
  if(!have_serialize_supported())
    return;
  std::shared_ptr<MemoryRasterImageFloat> im =
      std::make_shared<MemoryRasterImageFloat>(3, 4, 0.0);
  im->unchecked_write(1, 2, 2.75);
  std::string d = serialize_write_string(im);
  std::shared_ptr<MemoryRasterImageFloat> r =
      serialize_read_string<MemoryRasterImageFloat>(d);
  BOOST_CHECK_EQUAL(r->number_line(), 3);
  BOOST_CHECK_EQUAL(r->number_sample(), 4);
  BOOST_CHECK_CLOSE(r->unchecked_read_double(1, 2), 2.75, 1e-10);
  BOOST_CHECK_CLOSE(r->unchecked_read_double(0, 0), 0.0, 1e-10);
}

BOOST_AUTO_TEST_CASE(sized_constructor_is_zero)
{
  // P16 E5: the (int, int) constructor left the data uninitialized. Free a
  // block of nonzero values of the same size first, so the allocator would
  // likely hand it back.
  {
    blitz::Array<double, 2> junk(300, 200);
    junk = -1.5e10;
  }
  MemoryRasterImageFloat m(300, 200);
  BOOST_CHECK_EQUAL(blitz::count(m.data() != 0.0), 0);
}

BOOST_AUTO_TEST_SUITE_END()
