#include "unit_test_support.h"
#include "dem_to_raster.h"
#include "simple_dem.h"
#include "geodetic.h"
#include "map_info.h"
#include <sstream>

using namespace GeoCal;

BOOST_FIXTURE_TEST_SUITE(dem_to_raster, GlobalFixture)

BOOST_AUTO_TEST_CASE(constant_dem)
{
  boost::shared_ptr<Dem> dem(new SimpleDem(123.0));
  MapInfo mi(boost::shared_ptr<CoordinateConverter>(new GeodeticConverter), 10,
             20, 12, 18, 8, 6);
  DemToRaster r(dem, mi);
  BOOST_CHECK_EQUAL(r.number_line(), 6);
  BOOST_CHECK_EQUAL(r.number_sample(), 8);
  BOOST_CHECK(r.has_map_info());
  blitz::Array<double, 2> v = r.read_double(0, 0, 6, 8);
  for(int i = 0; i < 6; ++i)
    for(int j = 0; j < 8; ++j)
      BOOST_CHECK_CLOSE(v(i, j), 123.0, 1e-8);
  std::ostringstream os;
  os << r;
  BOOST_CHECK(os.str().find("DemToRaster") != std::string::npos);
}

namespace {
// Dem with height varying linearly with latitude and longitude
class LinearDem : public Dem {
public:
  double height_reference_surface(const GroundCoordinate& Gp) const override
  {
    Geodetic g(Gp);
    return 100.0 + 3.0 * g.latitude() - 2.0 * g.longitude();
  }
  boost::shared_ptr<GroundCoordinate>
  surface_point(const GroundCoordinate& Gp) const override
  {
    Geodetic g(Gp);
    return boost::shared_ptr<GroundCoordinate>(new Geodetic(
        g.latitude(), g.longitude(), height_reference_surface(Gp)));
  }
  double distance_to_surface(const GroundCoordinate& Gp) const override
  {
    return Geodetic(Gp).height_reference_surface() -
           height_reference_surface(Gp);
  }
  void height_range(const GroundCoordinate& Ulc, const GroundCoordinate& Lrc,
                    double& Min_h, double& Max_h,
                    [[maybe_unused]] double H_pad = 10.0) const override
  {
    double h1 = height_reference_surface(Ulc);
    double h2 = height_reference_surface(Lrc);
    Min_h = std::min(h1, h2);
    Max_h = std::max(h1, h2);
  }
  void print(std::ostream& Os) const override { Os << "LinearDem"; }
};
}

BOOST_AUTO_TEST_CASE(varying_dem)
{
  // Each pixel is the height of the Dem at that pixel's ground location, which
  // we check independently using the lat/lon of the pixel.
  boost::shared_ptr<Dem> dem(new LinearDem);
  MapInfo mi(boost::shared_ptr<CoordinateConverter>(new GeodeticConverter), 10,
             20, 12, 18, 8, 6);
  DemToRaster r(dem, mi);
  blitz::Array<double, 2> v = r.read_double(1, 2, 4, 5);
  for(int i = 0; i < 4; ++i)
    for(int j = 0; j < 5; ++j) {
      Geodetic g(*r.ground_coordinate(i + 1, j + 2));
      BOOST_CHECK_CLOSE(v(i, j),
                        100.0 + 3.0 * g.latitude() - 2.0 * g.longitude(), 1e-8);
    }
  // Moving along sample (longitude increases, 0.25 deg per pixel) lowers
  // the height by 0.5 m per pixel; along line (latitude decreases, 1/3 deg per
  // pixel) lowers it by 1 m per pixel.
  BOOST_CHECK_CLOSE(v(0, 1) - v(0, 0), -0.5, 1e-6);
  BOOST_CHECK_CLOSE(v(1, 0) - v(0, 0), -1.0, 1e-6);
}

BOOST_AUTO_TEST_CASE(serialization)
{
  if(!have_serialize_supported())
    return;
  boost::shared_ptr<Dem> dem(new SimpleDem(77.0));
  MapInfo mi(boost::shared_ptr<CoordinateConverter>(new GeodeticConverter), 10,
             20, 12, 18, 8, 6);
  boost::shared_ptr<RasterImage> r(new DemToRaster(dem, mi));
  std::string d = serialize_write_string(r);
  boost::shared_ptr<RasterImage> rr = serialize_read_string<RasterImage>(d);
  BOOST_CHECK_EQUAL(rr->number_line(), 6);
  BOOST_CHECK_CLOSE(rr->read_double(2, 3, 1, 1)(0, 0), 77.0, 1e-8);
}

BOOST_AUTO_TEST_SUITE_END()
