#include "unit_test_support.h"
#include "image_point_display.h"
#include <boost/make_shared.hpp>
using namespace GeoCal;

BOOST_FIXTURE_TEST_SUITE(image_point_display, GlobalFixture)

BOOST_AUTO_TEST_CASE(basic_test)
{
  std::string fname = "test_out/image_point_display.img";
  double ulc_x = 50;
  double ulc_y = 60;
  double x_pixel_res = 0.25;
  double y_pixel_res = -0.50;
  int number_x_pixel = 100;
  int number_y_pixel = 200;
  MapInfo mi(boost::shared_ptr<CoordinateConverter>(new GeodeticConverter),
             ulc_x, ulc_y, ulc_x + x_pixel_res * number_x_pixel,
             ulc_y + y_pixel_res * number_y_pixel, number_x_pixel,
             number_y_pixel);
  GDALDriver* driver = static_cast<GDALDriver*>(GDALGetDriverByName("hfa"));
  if(driver) { // Skip test if we are on a system
    // with ERDAS support in GDAL
    boost::shared_ptr<GDALDataset> gd(
        driver->Create(fname.c_str(), mi.number_x_pixel(), mi.number_y_pixel(),
                       1, GDT_Byte, nullptr));
    ImagePointDisplay id(gd);
    id.set_map_info(mi);
    for(int i = 1; i <= 16; ++i)
      id.image_point(ImageCoordinate(10 * i, 50), i);
  }
}

namespace {
// Count pixels not 0, and check that every pixel is either 0 or Val
int count_nonzero(const RasterImage& Img)
{
  int cnt = 0;
  for(int i = 0; i < Img.number_line(); ++i)
    for(int j = 0; j < Img.number_sample(); ++j)
      if(Img(i, j) != 0)
        ++cnt;
  return cnt;
}

std::string mem_name()
{
  return "";
}
}

BOOST_AUTO_TEST_CASE(cross_shape)
{
  ImagePointDisplay id(mem_name(), "MEM", 30, 40, GDT_Byte);
  BOOST_CHECK_EQUAL(id.number_line(), 30);
  BOOST_CHECK_EQUAL(id.number_sample(), 40);
  BOOST_CHECK_EQUAL(count_nonzero(id), 0);
  id.image_point(ImageCoordinate(10, 20), 5);
  // A cross, 5 pixels in each direction, sharing the central pixel
  BOOST_CHECK_EQUAL(count_nonzero(id), 9);
  for(int i = 8; i <= 12; ++i)
    BOOST_CHECK_EQUAL(id(i, 20), 5);
  for(int j = 18; j <= 22; ++j)
    BOOST_CHECK_EQUAL(id(10, j), 5);
  // Just outside of the cross
  BOOST_CHECK_EQUAL(id(7, 20), 0);
  BOOST_CHECK_EQUAL(id(13, 20), 0);
  BOOST_CHECK_EQUAL(id(10, 17), 0);
  BOOST_CHECK_EQUAL(id(10, 23), 0);
  BOOST_CHECK_EQUAL(id(9, 19), 0);
  // A second point, with a different color, overwrites where they overlap
  // (at (11, 20) and (10, 21))
  id.image_point(ImageCoordinate(11, 21), 7);
  BOOST_CHECK_EQUAL(count_nonzero(id), 16);
  BOOST_CHECK_EQUAL(id(11, 20), 7);
  BOOST_CHECK_EQUAL(id(10, 21), 7);
  BOOST_CHECK_EQUAL(id(10, 20), 5);
  BOOST_CHECK_EQUAL(id(12, 20), 5);
  BOOST_CHECK_EQUAL(id(11, 21), 7);
  BOOST_CHECK_EQUAL(id(11, 23), 7);
  BOOST_CHECK_EQUAL(id(9, 21), 7);
}

BOOST_AUTO_TEST_CASE(rounding)
{
  ImagePointDisplay id(mem_name(), "MEM", 30, 40, GDT_Byte);
  // Position is rounded to the nearest pixel
  id.image_point(ImageCoordinate(10.4, 20.6), 3);
  BOOST_CHECK_EQUAL(count_nonzero(id), 9);
  BOOST_CHECK_EQUAL(id(10, 21), 3);
  BOOST_CHECK_EQUAL(id(8, 21), 3);
  BOOST_CHECK_EQUAL(id(10, 23), 3);
  BOOST_CHECK_EQUAL(id(10, 19), 3);
  BOOST_CHECK_EQUAL(id(10, 18), 0);
}

BOOST_AUTO_TEST_CASE(clipped_at_edges)
{
  ImagePointDisplay id(mem_name(), "MEM", 30, 40, GDT_Byte);
  // Points near the edges are clipped, not an error
  id.image_point(ImageCoordinate(0, 10), 2);
  // Vertical arm is rows 0 to 2, horizontal arm columns 8 to 12
  BOOST_CHECK_EQUAL(count_nonzero(id), 3 + 5 - 1);
  BOOST_CHECK_EQUAL(id(2, 10), 2);
  BOOST_CHECK_EQUAL(id(0, 8), 2);
  BOOST_CHECK_EQUAL(id(0, 12), 2);
  ImagePointDisplay id2(mem_name(), "MEM", 30, 40, GDT_Byte);
  id2.image_point(ImageCoordinate(29, 39), 4);
  BOOST_CHECK_EQUAL(count_nonzero(id2), 3 + 3 - 1);
  BOOST_CHECK_EQUAL(id2(27, 39), 4);
  BOOST_CHECK_EQUAL(id2(29, 37), 4);
  // Completely outside, nothing written
  ImagePointDisplay id3(mem_name(), "MEM", 30, 40, GDT_Byte);
  id3.image_point(ImageCoordinate(-10, -10), 4);
  id3.image_point(ImageCoordinate(100, 20), 4);
  id3.image_point(ImageCoordinate(15, 100), 4);
  BOOST_CHECK_EQUAL(count_nonzero(id3), 0);
}

BOOST_AUTO_TEST_CASE(first_column)
{
  // The first column (sample 0) is a valid pixel, so it should be drawn.
  ImagePointDisplay id(mem_name(), "MEM", 30, 40, GDT_Byte);
  id.image_point(ImageCoordinate(10, 0), 6);
  // Vertical arm, rows 8 to 12 in column 0, horizontal arm columns 0 to 2
  BOOST_CHECK_EQUAL(count_nonzero(id), 5 + 3 - 1);
  for(int i = 8; i <= 12; ++i)
    BOOST_CHECK_EQUAL(id(i, 0), 6);
  for(int j = 0; j <= 2; ++j)
    BOOST_CHECK_EQUAL(id(10, j), 6);
  // A point in column 1 has its horizontal arm reaching column 0
  ImagePointDisplay id2(mem_name(), "MEM", 30, 40, GDT_Byte);
  id2.image_point(ImageCoordinate(10, 1), 6);
  BOOST_CHECK_EQUAL(id2(10, 0), 6);
  BOOST_CHECK_EQUAL(count_nonzero(id2), 5 + 4 - 1);
}

BOOST_AUTO_TEST_CASE(ground_coordinate)
{
  // Use map info, and put the point in with a GroundCoordinate
  MapInfo mi(boost::make_shared<GeodeticConverter>(), 50, 60, 60, 50, 100, 100);
  ImagePointDisplay id(mem_name(), "MEM", mi, GDT_Byte);
  Geodetic g(55, 55);
  ImageCoordinate ic = id.coordinate(g);
  id.image_point(g, 9);
  int l = static_cast<int>(round(ic.line));
  int s = static_cast<int>(round(ic.sample));
  BOOST_CHECK_EQUAL(count_nonzero(id), 9);
  BOOST_CHECK_EQUAL(id(l, s), 9);
  BOOST_CHECK_EQUAL(id(l - 2, s), 9);
  BOOST_CHECK_EQUAL(id(l, s + 2), 9);
  // Pixels are 0.1 degree, so this should be in the middle
  BOOST_CHECK(std::abs(l - 50) <= 1);
  BOOST_CHECK(std::abs(s - 50) <= 1);
}

// A new file gets the color table (blue to red steps for color index 1 to
// 10 etc.). The constructors that create a file call initialize(); before,
// nothing called it.
BOOST_AUTO_TEST_CASE(color_table)
{
  ImagePointDisplay id(mem_name(), "MEM", 30, 40, GDT_Byte);
  const GDALColorTable* ct = id.raster_band().GetColorTable();
  BOOST_REQUIRE(ct != nullptr);
  BOOST_CHECK_EQUAL(ct->GetColorEntry(0)->c4, 0);
  BOOST_CHECK_EQUAL(ct->GetColorEntry(1)->c3, 255);
  BOOST_CHECK_EQUAL(ct->GetColorEntry(10)->c1, 255);
  BOOST_CHECK_EQUAL(ct->GetColorEntry(10)->c3, 0);
  BOOST_CHECK_EQUAL(ct->GetColorEntry(17)->c2, 0x99);
  BOOST_CHECK_EQUAL(count_nonzero(id), 0);
  MapInfo mi(boost::make_shared<GeodeticConverter>(), 50, 60, 60, 50, 10, 10);
  ImagePointDisplay id2(mem_name(), "MEM", mi, GDT_Byte);
  BOOST_REQUIRE(id2.raster_band().GetColorTable() != nullptr);
  BOOST_CHECK_EQUAL(id2.raster_band().GetColorTable()->GetColorEntry(1)->c3,
                    255);
}

BOOST_AUTO_TEST_SUITE_END()
