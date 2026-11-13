#include "unit_test_support.h"
#include "dem_to_raster.h"
#include "simple_dem.h"
#include "geodetic.h"
#include "map_info.h"

using namespace GeoCal;

namespace {
// Dem with height varying linearly with latitude and longitude
// (from develop_2_0's dem_to_raster_test.cc).
class LinearDem : public Dem {
public:
  virtual ~LinearDem() {}
  virtual double height_reference_surface(const GroundCoordinate& Gp) const
  {
    Geodetic g(Gp);
    return 100.0 + 3.0 * g.latitude() - 2.0 * g.longitude();
  }
  virtual boost::shared_ptr<GroundCoordinate>
  surface_point(const GroundCoordinate& Gp) const
  {
    Geodetic g(Gp);
    return boost::shared_ptr<GroundCoordinate>(new Geodetic(
        g.latitude(), g.longitude(), height_reference_surface(Gp)));
  }
  virtual double distance_to_surface(const GroundCoordinate& Gp) const
  {
    return Geodetic(Gp).height_reference_surface() -
           height_reference_surface(Gp);
  }
  virtual void height_range(const GroundCoordinate& Ulc,
			    const GroundCoordinate& Lrc,
			    double& Min_h, double& Max_h,
			    double H_pad = 10.0) const
  {
    double h1 = height_reference_surface(Ulc);
    double h2 = height_reference_surface(Lrc);
    Min_h = std::min(h1, h2);
    Max_h = std::max(h1, h2);
  }
  virtual void print(std::ostream& Os) const { Os << "LinearDem"; }
};
}

BOOST_FIXTURE_TEST_SUITE(dem_to_raster, GlobalFixture)

BOOST_AUTO_TEST_CASE(varying_dem)
{
  // Each pixel is the height of the Dem at that pixel's ground location.
  // DemToRaster used to return the first tile's heights for every tile
  // (backport of the develop_2_0 fix).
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
  BOOST_CHECK_CLOSE(v(0, 1) - v(0, 0), -0.5, 1e-6);
  BOOST_CHECK_CLOSE(v(1, 0) - v(0, 0), -1.0, 1e-6);
}

BOOST_AUTO_TEST_SUITE_END()
