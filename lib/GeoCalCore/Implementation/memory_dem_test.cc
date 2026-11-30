#include "unit_test_support.h"
#include "geodetic.h"
#include "memory_dem.h"
#ifdef DO_SPARSE
#include <gmm/gmm.h>
#endif

using namespace GeoCal;

BOOST_FIXTURE_TEST_SUITE(memory_dem, GlobalFixture)

BOOST_AUTO_TEST_CASE(basic_test)
{
  double ulc_x = 50;
  double ulc_y = 60;
  double x_pixel_res = 0.25;
  double y_pixel_res = -0.50;
  int number_x_pixel = 100;
  int number_y_pixel = 300;
  MapInfo mi(std::shared_ptr<CoordinateConverter>(new GeodeticConverter), ulc_x,
             ulc_y, ulc_x + x_pixel_res * number_x_pixel,
             ulc_y + y_pixel_res * number_y_pixel, number_x_pixel,
             number_y_pixel);
  MemoryDem d(std::shared_ptr<Datum>(new SimpleDatum()), mi);
  // A new MemoryDem is all zero.
  BOOST_CHECK_EQUAL(blitz::max(blitz::abs(d.elevation_data)), 0.0);
  double v = 0;
  for(double* i = d.elevation_data.data();
      i != d.elevation_data.data() + d.elevation_data.size(); ++i, ++v)
    *i = v;
  BOOST_CHECK_CLOSE(d.elevation(10, 20), d.elevation_data(10, 20), 1e-4);
  std::shared_ptr<GroundCoordinate> gc = mi.ground_coordinate(20, 10);
  BOOST_CHECK_CLOSE(d.height_reference_surface(*gc), d.elevation_data(10, 20),
                    1e-4);
#ifdef DO_SPARSE
  gmm::wsvector<double> j(100 * 200 + 10);
  gc = mi.ground_coordinate(20.7, 10.2);
  d.jacobian(*gc, j, 10);
  double h0 = d.height_reference_surface(*gc);
  for(gmm::wsvector<double>::const_iterator i = j.begin(); i != j.end(); ++i) {
    int ind = (*i).first - 10;
    d.elevation_data.data()[ind] += 1;
    double h1 = d.height_reference_surface(*gc);
    BOOST_CHECK_CLOSE(h1 - h0, (*i).second, 1e-4);
    d.elevation_data.data()[ind] -= 1;
  }
#endif
}

BOOST_AUTO_TEST_CASE(print_test)
{
  MapInfo mi(std::shared_ptr<CoordinateConverter>(new GeodeticConverter), 50,
             60, 60, 50, 10, 10);
  MemoryDem d(std::shared_ptr<Datum>(new SimpleDatum()), mi);
  std::string s = d.print_to_string();
  BOOST_CHECK(s.contains("Memory DEM"));
  BOOST_CHECK(s.contains("Outside Dem is error"));
}

BOOST_AUTO_TEST_CASE(edges)
{
  // Phase 11 findings 95 and 96, decision D2: every centre has a height
  // and a gradient, the two edges are handled the same, and the aspect
  // is interpolated across north.
  const int nx = 12, ny = 10;
  MapInfo mi(std::make_shared<GeodeticConverter>(), 10.0, 20.0, 10.012, 19.99,
             nx, ny);
  MemoryDem d(std::make_shared<SimpleDatum>(), mi, true);
  for(int y = 0; y < ny; ++y)
    for(int x = 0; x < nx; ++x)
      d.elevation_data(y, x) = 10.0 * x + 7.0 * y;
  for(int y : {0, ny - 1})
    for(int x : {0, nx - 1})
      BOOST_CHECK_SMALL(
          d.height_reference_surface(*mi.ground_coordinate(x, y)) -
              (10.0 * x + 7.0 * y),
          1e-8);
  // The outer half pixel is the edge value
  BOOST_CHECK_CLOSE(
      d.height_reference_surface(*mi.ground_coordinate(nx - 0.6, 4)),
      10.0 * (nx - 1) + 28.0, 1e-8);
  BOOST_CHECK_CLOSE(d.height_reference_surface(*mi.ground_coordinate(-0.4, 4)),
                    28.0, 1e-8);
  BOOST_CHECK_THROW(d.height_reference_surface(*mi.ground_coordinate(nx, 4)),
                    Exception);
  double gx, gy, gx0, gy0, gx1, gy1;
  d.gradient(5, 5, gx, gy);
  d.gradient(5, nx - 2, gx1, gy1);
  BOOST_CHECK_CLOSE(gx1, gx, 1e-6);
  d.gradient(5, 0, gx0, gy0);
  d.gradient(5, nx - 1, gx1, gy1);
  BOOST_CHECK_CLOSE(gx1, gx0, 1e-6);
  d.gradient(0, 5, gx0, gy0);
  d.gradient(ny - 1, 5, gx1, gy1);
  BOOST_CHECK_CLOSE(gy1, gy0, 1e-6);
  // A ridge falling to the north, crest at x = 5.5
  for(int y = 0; y < ny; ++y)
    for(int x = 0; x < nx; ++x)
      d.elevation_data(y, x) = -100.0 * std::abs(x - 5.5) + 9.0 * y;
  double slope, aspect;
  d.slope_and_aspect(*mi.ground_coordinate(5.5, 5.0), slope, aspect);
  BOOST_CHECK(std::min(aspect, 360 - aspect) < 1.0);
  // and at the last centre
  d.slope_and_aspect(*mi.ground_coordinate(nx - 1, ny - 1), slope, aspect);
  BOOST_CHECK(std::isfinite(slope) && std::isfinite(aspect));
}

BOOST_AUTO_TEST_SUITE_END()
