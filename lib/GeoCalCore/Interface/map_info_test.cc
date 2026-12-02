#include "unit_test_support.h"
#include "geodetic.h"
#include <limits>
#include "map_info.h"
#include <atomic>
#include <cmath>
#include <latch>
#include <thread>
#include <vector>

using namespace GeoCal;
using namespace blitz;

BOOST_FIXTURE_TEST_SUITE(map_info, GlobalFixture)

BOOST_AUTO_TEST_CASE(basic)
{
  double ulc_x = 50;
  double ulc_y = 60;
  double x_pixel_res = 0.25;
  double y_pixel_res = -0.50;
  int number_x_pixel = 100;
  int number_y_pixel = 200;
  MapInfo mi(std::shared_ptr<CoordinateConverter>(new GeodeticConverter), ulc_x,
             ulc_y, ulc_x + x_pixel_res * number_x_pixel,
             ulc_y + y_pixel_res * number_y_pixel, number_x_pixel,
             number_y_pixel);
  BOOST_CHECK_CLOSE(mi.lrc_x(), ulc_x + x_pixel_res * number_x_pixel, 1e-4);
  BOOST_CHECK_CLOSE(mi.lrc_y(), ulc_y + y_pixel_res * number_y_pixel, 1e-4);
  BOOST_CHECK_EQUAL(mi.number_x_pixel(), number_x_pixel);
  BOOST_CHECK_EQUAL(mi.number_y_pixel(), number_y_pixel);
  BOOST_CHECK_CLOSE(mi.ulc_x(), ulc_x, 1e-4);
  BOOST_CHECK_CLOSE(mi.ulc_y(), ulc_y, 1e-4);
  BOOST_CHECK_CLOSE(mi.resolution_meter(), 55302.0924, 1e-4);
  BOOST_CHECK_CLOSE(mi.resolution_x(), 27430.5112, 1e-4);
  BOOST_CHECK_CLOSE(mi.resolution_y(), 55302.0924, 1e-4);
  Geodetic ptexpect(ulc_y, ulc_x, 0);
  std::shared_ptr<GroundCoordinate> pt(
      mi.coordinate_converter().convert_from_coordinate(ulc_x, ulc_y));
  BOOST_CHECK(distance(ptexpect, *pt) < 1e-4);
  pt = mi.ground_coordinate(-0.5, -0.5);
  BOOST_CHECK(distance(ptexpect, *pt) < 1e-4);
  Geodetic ptexpect2(mi.lrc_y(), mi.lrc_x(), 0);
  pt = mi.ground_coordinate(number_x_pixel - 1 + 0.5, number_y_pixel - 1 + 0.5);
  BOOST_CHECK(distance(ptexpect2, *pt) < 1e-4);
  double xi, yi;
  mi.coordinate(ptexpect2, xi, yi);
  BOOST_CHECK_CLOSE(xi, number_x_pixel - 1 + 0.5, 1e-4);
  BOOST_CHECK_CLOSE(yi, number_y_pixel - 1 + 0.5, 1e-4);
  Geodetic p3(ulc_y + y_pixel_res / 2, ulc_x + x_pixel_res / 2, 0);
  mi.coordinate(p3, xi, yi);
  BOOST_CHECK(fabs(xi - 0) < 1e-4);
  BOOST_CHECK(fabs(yi - 0) < 1e-4);
  MapInfo sub = mi.subset(10, 20, 30, 40);
  BOOST_CHECK_CLOSE(sub.lrc_x(), ulc_x + x_pixel_res * 40, 1e-4);
  BOOST_CHECK_CLOSE(sub.lrc_y(), ulc_y + y_pixel_res * 60, 1e-4);
  BOOST_CHECK_EQUAL(sub.number_x_pixel(), 30);
  BOOST_CHECK_EQUAL(sub.number_y_pixel(), 40);
  BOOST_CHECK_CLOSE(sub.ulc_x(), ulc_x + 10 * x_pixel_res, 1e-4);
  BOOST_CHECK_CLOSE(sub.ulc_y(), ulc_y + 20 * y_pixel_res, 1e-4);
  std::vector<std::shared_ptr<GroundCoordinate>> gp;
  gp.push_back(mi.ground_coordinate(10.1, 20.1));
  gp.push_back(mi.ground_coordinate(10 + 28.9, 20 + 38.9));
  MapInfo sub2 = mi.cover(gp);
  BOOST_CHECK_CLOSE(sub2.lrc_x(), ulc_x + x_pixel_res * 40, 1e-4);
  BOOST_CHECK_CLOSE(sub2.lrc_y(), ulc_y + y_pixel_res * 60, 1e-4);
  BOOST_CHECK_EQUAL(sub2.number_x_pixel(), 30);
  BOOST_CHECK_EQUAL(sub2.number_y_pixel(), 40);
  BOOST_CHECK_CLOSE(sub2.ulc_x(), ulc_x + 10 * x_pixel_res, 1e-4);
  BOOST_CHECK_CLOSE(sub2.ulc_y(), ulc_y + 20 * y_pixel_res, 1e-4);
  MapInfo mi2(std::shared_ptr<CoordinateConverter>(new GeodeticConverter),
              ulc_x + 10 * x_pixel_res, ulc_y - 20 * y_pixel_res,
              ulc_x + x_pixel_res * (number_x_pixel + 20),
              ulc_y + y_pixel_res * (number_y_pixel - 10), number_x_pixel + 10,
              number_y_pixel + 10);
  MapInfo mi3 = mi.intersection(mi2);
  BOOST_CHECK_EQUAL(mi3.number_x_pixel(), 90);
  BOOST_CHECK_EQUAL(mi3.number_y_pixel(), 190);
  BOOST_CHECK_CLOSE(mi3.ulc_x(), ulc_x + 10 * x_pixel_res, 1e-4);
  BOOST_CHECK_CLOSE(mi3.ulc_y(), ulc_y, 1e-4);
  MapInfo mi4(std::shared_ptr<CoordinateConverter>(new GeodeticConverter),
              ulc_x + 300 * x_pixel_res, ulc_y + 300 * y_pixel_res,
              ulc_x + 400 * x_pixel_res, ulc_y + 600 * y_pixel_res,
              number_x_pixel, number_y_pixel);
  MapInfo mi5 = mi4.intersection(mi);
  BOOST_CHECK_EQUAL(mi5.number_x_pixel(), 0);
  BOOST_CHECK_EQUAL(mi5.number_y_pixel(), 0);

  MapInfo mi6 = mi.scale(2, 5);
  BOOST_CHECK_CLOSE(mi6.lrc_x(), ulc_x + x_pixel_res * number_x_pixel, 1e-4);
  BOOST_CHECK_CLOSE(mi6.lrc_y(), ulc_y + y_pixel_res * number_y_pixel, 1e-4);
  BOOST_CHECK_EQUAL(mi6.number_x_pixel(), number_x_pixel / 2);
  BOOST_CHECK_EQUAL(mi6.number_y_pixel(), number_y_pixel / 5);
  BOOST_CHECK_CLOSE(mi6.ulc_x(), ulc_x, 1e-4);
  BOOST_CHECK_CLOSE(mi6.ulc_y(), ulc_y, 1e-4);
}

BOOST_AUTO_TEST_CASE(rotated)
{
  // Note we can compare these values to GDAL, by writing out a file
  // and using the gdaltransform program to convert. Note that our
  // ImageCoordinate convention and GDAL's are different. The point
  // (0,0) in GDAL is the ULC, or (-0.5,-0.5) in ImageCoordinate.
  double ulc_x = 50;
  double ulc_y = 60;
  Array<double, 1> param(6);
  param = 50, 0.02, 0.01, 60, -0.01, 0.02;
  int number_x_pixel = 100;
  int number_y_pixel = 200;
  MapInfo mi(std::shared_ptr<CoordinateConverter>(new GeodeticConverter), param,
             number_x_pixel, number_y_pixel);
  BOOST_CHECK_EQUAL(mi.number_x_pixel(), number_x_pixel);
  BOOST_CHECK_EQUAL(mi.number_y_pixel(), number_y_pixel);
  BOOST_CHECK_CLOSE(mi.ulc_x(), ulc_x, 1e-8);
  BOOST_CHECK_CLOSE(mi.ulc_y(), ulc_y, 1e-8);
  BOOST_CHECK_CLOSE(
      mi.lrc_x(), ulc_x + number_x_pixel * 0.02 + 0.01 * number_y_pixel, 1e-8);
  BOOST_CHECK_CLOSE(
      mi.lrc_y(), ulc_y - 0.01 * number_x_pixel + 0.02 * number_y_pixel, 1e-8);
  double xindex = 10, yindex = 15;
  double x, y;
  mi.index_to_coordinate(xindex, yindex, x, y);
  BOOST_CHECK_CLOSE(x, 50.365, 1e-4);
  BOOST_CHECK_CLOSE(y, 60.205, 1e-4);
  double xindex2, yindex2;
  mi.coordinate_to_index(x, y, xindex2, yindex2);
  BOOST_CHECK_CLOSE(xindex2, xindex, 1e-4);
  BOOST_CHECK_CLOSE(yindex2, yindex, 1e-4);
  MapInfo mi2 = mi.subset(20, 30, 50, 60);
  BOOST_CHECK_EQUAL(mi2.number_x_pixel(), 50);
  BOOST_CHECK_EQUAL(mi2.number_y_pixel(), 60);
  mi.coordinate(*mi2.ground_coordinate(5.5, 6.25), xindex, yindex);
  BOOST_CHECK_CLOSE(xindex, 20 + 5.5, 1e-4);
  BOOST_CHECK_CLOSE(yindex, 30 + 6.25, 1e-4);
  mi2.coordinate(*mi.ground_coordinate(25.5, 36.25), xindex, yindex);
  BOOST_CHECK_CLOSE(xindex, 5.5, 1e-4);
  BOOST_CHECK_CLOSE(yindex, 6.25, 1e-4);
  MapInfo mi3 = mi.scale(2, 5);
  mi.coordinate(*mi3.ground_coordinate(5.5, 6.25), xindex, yindex);
  BOOST_CHECK_CLOSE(xindex, (5.5 + 0.5) * 2 - 0.5, 1e-8);
  BOOST_CHECK_CLOSE(yindex, (6.25 + 0.5) * 5 - 0.5, 1e-8);
  BOOST_CHECK_EQUAL(mi3.number_x_pixel(), 100 / 2);
  BOOST_CHECK_EQUAL(mi3.number_y_pixel(), 200 / 5);
  mi3.coordinate(*mi.ground_coordinate(5.5, 6.25), xindex, yindex);
  BOOST_CHECK_CLOSE(xindex, (5.5 + 0.5) / 2 - 0.5, 1e-8);
  BOOST_CHECK_CLOSE(yindex, (6.25 + 0.5) / 5 - 0.5, 1e-8);
}

BOOST_AUTO_TEST_CASE(rotated_change_coordinate_patch)
{
  // Test handling of going from -180 to 180 longitude to 0 to 360.
  double ulc_x = -50;
  double ulc_y = 60;
  Array<double, 1> param(6);
  param = -50, 0.02, 0.01, 60, -0.01, 0.02;
  int number_x_pixel = 100;
  int number_y_pixel = 200;
  MapInfo mi(std::shared_ptr<CoordinateConverter>(new GeodeticConverter), param,
             number_x_pixel, number_y_pixel);
  BOOST_CHECK_EQUAL(mi.number_x_pixel(), number_x_pixel);
  BOOST_CHECK_EQUAL(mi.number_y_pixel(), number_y_pixel);
  BOOST_CHECK_CLOSE(mi.ulc_x(), ulc_x, 1e-8);
  BOOST_CHECK_CLOSE(mi.ulc_y(), ulc_y, 1e-8);
  BOOST_CHECK_CLOSE(
      mi.lrc_x(), ulc_x + number_x_pixel * 0.02 + 0.01 * number_y_pixel, 1e-8);
  BOOST_CHECK_CLOSE(
      mi.lrc_y(), ulc_y - 0.01 * number_x_pixel + 0.02 * number_y_pixel, 1e-8);
  double xindex = 10, yindex = 15;
  double x, y;
  mi.index_to_coordinate(xindex, yindex, x, y);
  BOOST_CHECK_CLOSE(x, -49.635, 1e-4);
  BOOST_CHECK_CLOSE(y, 60.205, 1e-4);
  double xindex2, yindex2;
  mi.coordinate_to_index(x, y, xindex2, yindex2);
  BOOST_CHECK_CLOSE(xindex2, xindex, 1e-4);
  BOOST_CHECK_CLOSE(yindex2, yindex, 1e-4);
  mi.change_to_geodetic360();
  BOOST_CHECK_EQUAL(mi.number_x_pixel(), number_x_pixel);
  BOOST_CHECK_EQUAL(mi.number_y_pixel(), number_y_pixel);
  BOOST_CHECK_CLOSE(mi.ulc_x(), ulc_x + 360, 1e-8);
  BOOST_CHECK_CLOSE(mi.ulc_y(), ulc_y, 1e-8);
  BOOST_CHECK_CLOSE(
      mi.lrc_x(), ulc_x + 360 + +number_x_pixel * 0.02 + 0.01 * number_y_pixel,
      1e-8);
  BOOST_CHECK_CLOSE(
      mi.lrc_y(), ulc_y - 0.01 * number_x_pixel + 0.02 * number_y_pixel, 1e-8);
  mi.index_to_coordinate(xindex, yindex, x, y);
  BOOST_CHECK_CLOSE(x, -49.635 + 360, 1e-4);
  BOOST_CHECK_CLOSE(y, 60.205, 1e-4);
  mi.coordinate_to_index(x, y, xindex2, yindex2);
  BOOST_CHECK_CLOSE(xindex2, xindex, 1e-4);
  BOOST_CHECK_CLOSE(yindex2, yindex, 1e-4);
  mi.change_to_geodetic();
  BOOST_CHECK_EQUAL(mi.number_x_pixel(), number_x_pixel);
  BOOST_CHECK_EQUAL(mi.number_y_pixel(), number_y_pixel);
  BOOST_CHECK_CLOSE(mi.ulc_x(), ulc_x, 1e-8);
  BOOST_CHECK_CLOSE(mi.ulc_y(), ulc_y, 1e-8);
  BOOST_CHECK_CLOSE(
      mi.lrc_x(), ulc_x + +number_x_pixel * 0.02 + 0.01 * number_y_pixel, 1e-8);
  BOOST_CHECK_CLOSE(
      mi.lrc_y(), ulc_y - 0.01 * number_x_pixel + 0.02 * number_y_pixel, 1e-8);
  mi.index_to_coordinate(xindex, yindex, x, y);
  BOOST_CHECK_CLOSE(x, -49.635, 1e-4);
  BOOST_CHECK_CLOSE(y, 60.205, 1e-4);
  mi.coordinate_to_index(x, y, xindex2, yindex2);
  BOOST_CHECK_CLOSE(xindex2, xindex, 1e-4);
  BOOST_CHECK_CLOSE(yindex2, yindex, 1e-4);
}

BOOST_AUTO_TEST_CASE(empty_and_param)
{
  std::shared_ptr<CoordinateConverter> conv(new GeodeticConverter);
  // Empty map
  MapInfo e(conv, 10, 20, 11, 21, 0, 5);
  BOOST_CHECK_EQUAL(e.number_x_pixel(), 0);
  BOOST_CHECK_EQUAL(e.number_y_pixel(), 0);
  BOOST_CHECK_EQUAL(e.ulc_x(), 10);
  BOOST_CHECK_EQUAL(e.ulc_y(), 20);
  // Negative sizes are errors
  BOOST_CHECK_THROW(MapInfo(conv, 10, 20, 11, 21, -1, 5), Exception);
  // Parameter constructor
  Array<double, 1> p(6);
  p = 10, 0.5, 0, 20, 0, -0.25;
  MapInfo m(conv, p, 40, 80);
  BOOST_CHECK_EQUAL(m.number_x_pixel(), 40);
  BOOST_CHECK_EQUAL(m.number_y_pixel(), 80);
  BOOST_CHECK_CLOSE(m.ulc_x(), 10, 1e-8);
  BOOST_CHECK_CLOSE(m.lrc_x(), 30, 1e-8);
  BOOST_CHECK_CLOSE(m.lrc_y(), 0, 1e-8);
  // Zero in one dimension makes the whole thing empty
  MapInfo m0(conv, p, 0, 80);
  BOOST_CHECK_EQUAL(m0.number_x_pixel(), 0);
  BOOST_CHECK_EQUAL(m0.number_y_pixel(), 0);
  Array<double, 1> pbad(5);
  pbad = 1, 2, 3, 4, 5;
  BOOST_CHECK_THROW(MapInfo(conv, pbad, 10, 10), Exception);
  BOOST_CHECK_THROW(MapInfo(conv, p, -1, 10), Exception);
  // Longitude out of -180 to 180 is brought back by the constructor
  Array<double, 1> p2(6);
  p2 = 190, 0.5, 0, 20, 0, -0.25;
  MapInfo m2(conv, p2, 10, 10);
  BOOST_CHECK_CLOSE(m2.ulc_x(), -170, 1e-8);
  MapInfo m3(conv, 200, 20, 210, 10, 10, 10);
  BOOST_CHECK_CLOSE(m3.ulc_x(), -160, 1e-8);
}

BOOST_AUTO_TEST_CASE(assignment)
{
  // Assignment is a deep copy, like the copy constructor, and works into
  // a default constructed MapInfo (an empty param).
  std::shared_ptr<CoordinateConverter> conv(new GeodeticConverter);
  MapInfo m(conv, 10, 20, 11, 21, 4, 5);
  MapInfo m2;
  m2 = m;
  BOOST_CHECK_EQUAL(m2.number_x_pixel(), 4);
  BOOST_CHECK_EQUAL(m2.number_y_pixel(), 5);
  BOOST_CHECK_CLOSE(m2.ulc_x(), 10, 1e-8);
  BOOST_CHECK_CLOSE(m2.lrc_y(), 21, 1e-8);
  // Changing the copy leaves the original alone
  MapInfo m3(conv, 30, 40, 31, 41, 4, 5);
  m2 = m3;
  BOOST_CHECK_CLOSE(m2.ulc_x(), 30, 1e-8);
  BOOST_CHECK_CLOSE(m.ulc_x(), 10, 1e-8);
}

BOOST_AUTO_TEST_CASE(change_geodetic360)
{
  std::shared_ptr<CoordinateConverter> conv(new GeodeticConverter);
  MapInfo m(conv, -170, 20, -160, 10, 10, 10);
  BOOST_CHECK(!m.is_geodetic_360());
  m.change_to_geodetic();
  BOOST_CHECK(!m.is_geodetic_360());
  BOOST_CHECK_CLOSE(m.ulc_x(), -170, 1e-8);
  m.change_to_geodetic360();
  BOOST_CHECK(m.is_geodetic_360());
  BOOST_CHECK_CLOSE(m.ulc_x(), 190, 1e-8);
  BOOST_CHECK_CLOSE(m.lrc_x(), 200, 1e-8);
  // Same ground location in either representation
  std::shared_ptr<GroundCoordinate> g = m.ground_coordinate(2, 3);
  BOOST_CHECK(distance(*g, Geodetic(20 - 3.5, -170 + 2.5, 0)) < 1e-4);
  // No-op if already there
  m.change_to_geodetic360();
  BOOST_CHECK_CLOSE(m.ulc_x(), 190, 1e-8);
  m.change_to_geodetic();
  BOOST_CHECK(!m.is_geodetic_360());
  BOOST_CHECK_CLOSE(m.ulc_x(), -170, 1e-8);
  // Positive longitude is unchanged by going to Geodetic360
  MapInfo m2(conv, 10, 20, 20, 10, 10, 10);
  m2.change_to_geodetic360();
  BOOST_CHECK_CLOSE(m2.ulc_x(), 10, 1e-8);
  m2.change_to_geodetic();
  BOOST_CHECK_CLOSE(m2.ulc_x(), 10, 1e-8);
  // Other coordinate systems can't be changed
  std::shared_ptr<CoordinateConverter> rconv(new GeodeticRadianConverter);
  MapInfo mr(rconv, 0.1, 0.2, 0.2, 0.1, 10, 10);
  BOOST_CHECK_THROW(mr.change_to_geodetic360(), Exception);
  BOOST_CHECK_THROW(mr.change_to_geodetic(), Exception);
  // A Geodetic map that crosses the dateline (as read from a file written
  // with a Geodetic360 map) becomes Geodetic360, so points east of the
  // dateline are in the map
  MapInfo mc(conv, 170, 20, 190, 10, 20, 10);
  BOOST_CHECK(mc.is_geodetic_360());
  BOOST_CHECK_CLOSE(mc.ulc_x(), 170, 1e-8);
  double x, y;
  mc.coordinate(Geodetic(15, -175), x, y);
  BOOST_CHECK_CLOSE(x, 14.5, 1e-8);
  BOOST_CHECK_CLOSE(y, 4.5, 1e-8);
  // One that starts past 180 is shifted, and stays Geodetic
  MapInfo ms(conv, 190, 20, 200, 10, 10, 10);
  BOOST_CHECK(!ms.is_geodetic_360());
  BOOST_CHECK_CLOSE(ms.ulc_x(), -170, 1e-8);
}

BOOST_AUTO_TEST_CASE(subset_and_scale)
{
  std::shared_ptr<CoordinateConverter> conv(new GeodeticConverter);
  MapInfo m(conv, 50, 60, 60, 40, 100, 200);
  // Pixel is 0.1 degree in x, -0.1 in y
  MapInfo s1 = m.subset(10, 20, 30, 40);
  BOOST_CHECK_EQUAL(s1.number_x_pixel(), 30);
  BOOST_CHECK_EQUAL(s1.number_y_pixel(), 40);
  BOOST_CHECK_CLOSE(s1.ulc_x(), 51, 1e-8);
  BOOST_CHECK_CLOSE(s1.ulc_y(), 58, 1e-8);
  BOOST_CHECK_CLOSE(s1.lrc_x(), 54, 1e-8);
  BOOST_CHECK_CLOSE(s1.lrc_y(), 54, 1e-8);
  // Double version, a fractional offset
  MapInfo s2 = m.subset(10.5, 20.5, 30, 40);
  BOOST_CHECK_CLOSE(s2.ulc_x(), 51.05, 1e-8);
  BOOST_CHECK_CLOSE(s2.ulc_y(), 57.95, 1e-8);
  // Outside the map is fine
  MapInfo s3 = m.subset(-10.0, -10.0, 5, 5);
  BOOST_CHECK_CLOSE(s3.ulc_x(), 49, 1e-8);
  BOOST_CHECK_CLOSE(s3.ulc_y(), 61, 1e-8);
  // Scale
  MapInfo sc = m.scale(2.0, 4.0);
  BOOST_CHECK_EQUAL(sc.number_x_pixel(), 50);
  BOOST_CHECK_EQUAL(sc.number_y_pixel(), 50);
  BOOST_CHECK_CLOSE(sc.ulc_x(), 50, 1e-8);
  BOOST_CHECK_CLOSE(sc.ulc_y(), 60, 1e-8);
  BOOST_CHECK_CLOSE(sc.lrc_x(), 60, 1e-8);
  BOOST_CHECK_CLOSE(sc.lrc_y(), 40, 1e-8);
  // Trims when not an even multiple
  MapInfo sc2 = m.scale(3.0, 3.0);
  BOOST_CHECK_EQUAL(sc2.number_x_pixel(), 33);
  BOOST_CHECK_EQUAL(sc2.number_y_pixel(), 66);
  BOOST_CHECK_CLOSE(sc2.lrc_x(), 50 + 33 * 0.3, 1e-8);
}

BOOST_AUTO_TEST_CASE(scale_errors)
{
  MapInfo m(std::make_shared<GeodeticConverter>(), 50, 60, 60, 40, 100, 200);
  // A scale of 0 used to give a map with INT_MIN pixels.
  BOOST_CHECK_THROW(m.scale(0, 1), Exception);
  BOOST_CHECK_THROW(m.scale(1, 0), Exception);
  BOOST_CHECK_THROW(m.scale(-1, 1), Exception);
  BOOST_CHECK_THROW(m.scale(std::numeric_limits<double>::quiet_NaN(), 1),
                    Exception);
  BOOST_CHECK_EQUAL(m.scale(0.5, 2).number_x_pixel(), 200);
}

BOOST_AUTO_TEST_CASE(cover_errors)
{
  std::shared_ptr<CoordinateConverter> conv(new GeodeticConverter);
  MapInfo m(conv, 50, 60, 60, 40, 100, 200);
  std::vector<std::shared_ptr<GroundCoordinate>> pt;
  pt.push_back(std::shared_ptr<GroundCoordinate>(new Geodetic(50, 52)));
  BOOST_CHECK_THROW(m.cover(pt, 0), Exception);
  pt.push_back(std::shared_ptr<GroundCoordinate>(new Geodetic(45, 55)));
  MapInfo c = m.cover(pt, 0);
  // Covers both points on pixel boundaries of m
  double x, y;
  c.coordinate(*pt[0], x, y);
  BOOST_CHECK(x >= -0.5 && x <= c.number_x_pixel() - 0.5);
  BOOST_CHECK(y >= -0.5 && y <= c.number_y_pixel() - 0.5);
  c.coordinate(*pt[1], x, y);
  BOOST_CHECK(x >= -0.5 && x <= c.number_x_pixel() - 0.5);
  BOOST_CHECK(y >= -0.5 && y <= c.number_y_pixel() - 0.5);
}

BOOST_AUTO_TEST_CASE(serialization)
{
  if(!have_serialize_supported())
    return;
  double ulc_x = 50;
  double ulc_y = 60;
  double x_pixel_res = 0.25;
  double y_pixel_res = -0.50;
  int number_x_pixel = 100;
  int number_y_pixel = 200;
  std::shared_ptr<MapInfo> mi(new MapInfo(
      std::shared_ptr<CoordinateConverter>(new GeodeticConverter), ulc_x, ulc_y,
      ulc_x + x_pixel_res * number_x_pixel,
      ulc_y + y_pixel_res * number_y_pixel, number_x_pixel, number_y_pixel));
  std::string d = serialize_write_string(mi);
  if(false)
    std::cerr << d;
  std::shared_ptr<MapInfo> mir = serialize_read_string<MapInfo>(d);
  BOOST_CHECK_CLOSE(mir->lrc_x(), ulc_x + x_pixel_res * number_x_pixel, 1e-4);
  BOOST_CHECK_CLOSE(mir->lrc_y(), ulc_y + y_pixel_res * number_y_pixel, 1e-4);
  BOOST_CHECK_EQUAL(mir->number_x_pixel(), number_x_pixel);
  BOOST_CHECK_EQUAL(mir->number_y_pixel(), number_y_pixel);
  BOOST_CHECK_CLOSE(mir->ulc_x(), ulc_x, 1e-4);
  BOOST_CHECK_CLOSE(mir->ulc_y(), ulc_y, 1e-4);
  BOOST_CHECK_CLOSE(mir->resolution_meter(), 55302.0924, 1e-4);
}

BOOST_AUTO_TEST_CASE(default_transform)
{
  // Phase 10 finding 13: the default MapInfo's transform was
  // uninitialized memory.
  MapInfo m;
  BOOST_CHECK(blitz::all(m.transform() == 0.0));
}

BOOST_AUTO_TEST_CASE(threads)
{
  // Several threads sharing one MapInfo, before anything has computed
  // the resolution. The threads count what is wrong and we check here
  // (Boost.Test isn't thread safe).
  const MapInfo mi(std::make_shared<GeodeticConverter>(), 50, 60, 75, -40, 100,
                   200);
  // Copies through a function, since the copy constructor is under test.
  auto copy = [](const MapInfo& M) { return MapInfo(M); };
  const MapInfo mi_expect = copy(mi);
  const double rx = mi_expect.resolution_x();
  const double ry = mi_expect.resolution_y();
  const std::size_t nthread = 4;
  std::atomic<int> nbad{0};
  // Start together, so the first calls overlap.
  std::latch start(static_cast<std::ptrdiff_t>(nthread));
  ThreadErrors errs;
  std::vector<std::thread> workers;
  workers.reserve(nthread);
  for(std::size_t t = 0; t < nthread; ++t)
    workers.emplace_back(errs.wrap([&] {
      start.arrive_and_wait();
      for(int i = 0; i < 100; ++i) {
        // A copy made while the others compute the resolution.
        const MapInfo mi2 = copy(mi);
        if(mi.resolution_x() != rx || mi.resolution_y() != ry ||
           mi.resolution_meter() != std::max(rx, ry) ||
           mi2.resolution_x() != rx)
          ++nbad;
      }
    }));
  for(auto& w : workers)
    w.join();
  errs.rethrow();
  BOOST_CHECK_EQUAL(nbad.load(), 0);
}

BOOST_AUTO_TEST_CASE(intersection_union_other_pixel_size)
{
  // Phase 11 finding 58: the other map's area is from the outer corners
  // of its corner pixels, also when its pixels are another size.
  auto conv = std::make_shared<GeodeticConverter>();
  MapInfo a(conv, -118.0, 35.0, -117.0, 34.0, 100, 100);
  MapInfo b(conv, -118.0, 35.0, -117.0, 34.0, 50, 50);
  for(const MapInfo& r : {a.intersection(b), a.map_union(b)}) {
    BOOST_CHECK_EQUAL(r.number_x_pixel(), 100);
    BOOST_CHECK_EQUAL(r.number_y_pixel(), 100);
    BOOST_CHECK_CLOSE(r.ulc_x(), -118.0, 1e-8);
    BOOST_CHECK_CLOSE(r.ulc_y(), 35.0, 1e-8);
  }
  // A map of half the area, at twice the pixel size
  MapInfo c(conv, -117.5, 35.0, -117.0, 34.5, 25, 25);
  MapInfo i = a.intersection(c);
  BOOST_CHECK_EQUAL(i.number_x_pixel(), 50);
  BOOST_CHECK_EQUAL(i.number_y_pixel(), 50);
  BOOST_CHECK_CLOSE(i.ulc_x(), -117.5, 1e-8);
}

BOOST_AUTO_TEST_CASE(change_to_geodetic360_across_zero)
{
  // Phase 11 finding 101 (decision D7c): a map across longitude 0 can't
  // be labelled 0 to 360.
  auto conv = std::make_shared<GeodeticConverter>();
  MapInfo m(conv, -10.0, 10.0, 10.0, 0.0, 20, 10);
  BOOST_CHECK_THROW(m.change_to_geodetic360(), Exception);
  MapInfo m2(conv, -20.0, 10.0, -10.0, 0.0, 20, 10);
  m2.change_to_geodetic360();
  BOOST_CHECK_CLOSE(m2.ulc_x(), 340.0, 1e-8);
  MapInfo m3(conv, 0.0, 10.0, 10.0, 0.0, 20, 10);
  m3.change_to_geodetic360();
  BOOST_CHECK_SMALL(m3.ulc_x(), 1e-8);
}

BOOST_AUTO_TEST_CASE(subset_past_date_line)
{
  // P16 S23: a subset of a Geodetic map that starts past 180 kept the
  // label past 180, so points east of the date line (-175) were far
  // outside it
  MapInfo mi(std::make_shared<GeodeticConverter>(), 170, 10, 180, 0, 100, 100);
  MapInfo sub = mi.subset(110, 0, 20, 20);
  BOOST_CHECK_CLOSE(sub.ulc_x(), -179.0, 1e-10);
  double x, y;
  sub.coordinate(Geodetic(5, -178.95), x, y);
  BOOST_CHECK_SMALL(x, 1e-6);
  // A subset crossing 180 is left alone (the DEM tiles extend one pixel
  // past 180)
  MapInfo sub2 = mi.subset(0, 0, 101, 100);
  BOOST_CHECK_CLOSE(sub2.ulc_x(), 170.0, 1e-10);
  BOOST_CHECK_CLOSE(sub2.lrc_x(), 180.1, 1e-10);
  MapInfo sub3 = mi.subset(105.0, 0.0, 20, 20);
  BOOST_CHECK_CLOSE(sub3.ulc_x(), -179.5, 1e-10);
}

BOOST_AUTO_TEST_SUITE_END()
