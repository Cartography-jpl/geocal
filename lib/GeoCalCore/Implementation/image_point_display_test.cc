#include "unit_test_support.h"
#include "image_point_display.h"
#include "coordinate_converter.h"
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
	     ulc_x, ulc_y, 
	     ulc_x + x_pixel_res * number_x_pixel, 
	     ulc_y + y_pixel_res * number_y_pixel, 
	     number_x_pixel, number_y_pixel);
  GDALDriver* driver = (GDALDriver*) GDALGetDriverByName("hfa");
  if(driver) {			// Skip test if we are on a system
				// with ERDAS support in GDAL
    boost::shared_ptr<GDALDataset> gd(
	    driver->Create(fname.c_str(), mi.number_x_pixel(),
  	    mi.number_y_pixel(), 1, GDT_Byte, 0));
    ImagePointDisplay id(gd);
    id.set_map_info(mi);
    for(int i = 1; i <= 16; ++i)
      id.image_point(ImageCoordinate(10 * i, 50), i);
  }
}

namespace {
int count_nonzero(const RasterImage& Img)
{
  int cnt = 0;
  for(int i = 0; i < Img.number_line(); ++i)
    for(int j = 0; j < Img.number_sample(); ++j)
      if(Img(i, j) != 0)
        ++cnt;
  return cnt;
}
}

BOOST_AUTO_TEST_CASE(first_column)
{
  // The first column (sample 0) is a valid pixel, so it should be drawn
  // (image_point skipped it).
  ImagePointDisplay id("", "MEM", 30, 40, GDT_Byte);
  id.image_point(ImageCoordinate(10, 0), 6);
  // Vertical arm, rows 8 to 12 in column 0, horizontal arm columns 0 to 2
  BOOST_CHECK_EQUAL(count_nonzero(id), 5 + 3 - 1);
  for(int i = 8; i <= 12; ++i)
    BOOST_CHECK_EQUAL(id(i, 0), 6);
  for(int j = 0; j <= 2; ++j)
    BOOST_CHECK_EQUAL(id(10, j), 6);
  // A point in column 1 has its horizontal arm reaching column 0
  ImagePointDisplay id2("", "MEM", 30, 40, GDT_Byte);
  id2.image_point(ImageCoordinate(10, 1), 6);
  BOOST_CHECK_EQUAL(id2(10, 0), 6);
  BOOST_CHECK_EQUAL(count_nonzero(id2), 5 + 4 - 1);
}

// A new file gets the color table (blue to red steps for color index 1 to
// 10 etc.). The constructors that create a file call initialize(); before,
// nothing called it.
BOOST_AUTO_TEST_CASE(color_table)
{
  ImagePointDisplay id("", "MEM", 30, 40, GDT_Byte);
  const GDALColorTable* ct = id.raster_band().GetColorTable();
  BOOST_REQUIRE(ct != 0);
  BOOST_CHECK_EQUAL(ct->GetColorEntry(0)->c4, 0);
  BOOST_CHECK_EQUAL(ct->GetColorEntry(1)->c3, 255);
  BOOST_CHECK_EQUAL(ct->GetColorEntry(10)->c1, 255);
  BOOST_CHECK_EQUAL(ct->GetColorEntry(10)->c3, 0);
  BOOST_CHECK_EQUAL(count_nonzero(id), 0);
  MapInfo mi(boost::make_shared<GeodeticConverter>(), 50, 60, 60, 50, 10, 10);
  ImagePointDisplay id2("", "MEM", mi, GDT_Byte);
  BOOST_REQUIRE(id2.raster_band().GetColorTable() != 0);
  BOOST_CHECK_EQUAL(id2.raster_band().GetColorTable()->GetColorEntry(1)->c3,
                    255);
}

BOOST_AUTO_TEST_SUITE_END()
