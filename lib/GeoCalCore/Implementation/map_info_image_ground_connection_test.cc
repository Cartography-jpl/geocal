#include "unit_test_support.h"
#include "map_info_image_ground_connection.h"
#include "memory_raster_image.h"
#include "raster_image_multi_band_variable.h"
#include "simple_dem.h"
#include "geodetic.h"
#include "coordinate_converter.h"
#include "constant.h"
#include <memory>
#include <sstream>

using namespace GeoCal;

class MapInfoIgcFixture : public GlobalFixture {
public:
  MapInfoIgcFixture()
  {
    // 100 x 200 pixel map, 0.01 degree per pixel, upper left at lon 10, lat 50
    std::shared_ptr<CoordinateConverter> conv(new GeodeticConverter());
    mi = std::make_shared<MapInfo>(conv, 10, 50, 12, 49, 200, 100);
    img = std::make_shared<MemoryRasterImage>(*mi);
    dem = std::make_shared<SimpleDem>(0);
  }
  std::shared_ptr<MapInfo> mi;
  std::shared_ptr<MemoryRasterImage> img;
  std::shared_ptr<Dem> dem;
};

BOOST_FIXTURE_TEST_SUITE(map_info_image_ground_connection, MapInfoIgcFixture)

BOOST_AUTO_TEST_CASE(ground_and_image_coordinate)
{
  MapInfoImageGroundConnection igc(img, dem);
  BOOST_CHECK_EQUAL(igc.number_line(), 100);
  BOOST_CHECK_EQUAL(igc.number_sample(), 200);
  // The map corner (longitude 10, latitude 50) is the upper left corner of
  // pixel (0, 0). Image coordinates are pixel centers, so (0, 0) is half a
  // pixel in.
  Geodetic g0(*igc.ground_coordinate_dem(ImageCoordinate(0, 0), *dem));
  BOOST_CHECK_SMALL(g0.longitude() - 10.005, 1e-9);
  BOOST_CHECK_SMALL(g0.latitude() - 49.995, 1e-9);
  // 40 lines down, 60 samples right: 0.4 degree south, 0.6 degree east
  Geodetic g1(*igc.ground_coordinate_dem(ImageCoordinate(40, 60), *dem));
  BOOST_CHECK_SMALL(g1.longitude() - 10.605, 1e-9);
  BOOST_CHECK_SMALL(g1.latitude() - 49.595, 1e-9);
  // Through the Dem path with the igc dem, same thing
  Geodetic g2(*igc.ground_coordinate(ImageCoordinate(40, 60)));
  BOOST_CHECK_SMALL(distance(g1, g2), 1e-6);
  // Fractional pixel
  Geodetic g3(*igc.ground_coordinate_dem(ImageCoordinate(10.5, 20.25), *dem));
  BOOST_CHECK_SMALL(g3.longitude() - 10.2075, 1e-9);
  BOOST_CHECK_SMALL(g3.latitude() - 49.89, 1e-9);
  // Round trip
  ImageCoordinate ic = igc.image_coordinate(g1);
  BOOST_CHECK_SMALL(ic.line - 40, 1e-6);
  BOOST_CHECK_SMALL(ic.sample - 60, 1e-6);
  ic = igc.image_coordinate(g3);
  BOOST_CHECK_SMALL(ic.line - 10.5, 1e-6);
  BOOST_CHECK_SMALL(ic.sample - 20.25, 1e-6);
  // Points outside the map are still given coordinates, outside of the image
  ic = igc.image_coordinate(Geodetic(51, 9));
  BOOST_CHECK(ic.line < 0 && ic.sample < 0);
  // There isn't a look vector or position for a map
  CartesianFixedLookVector lv;
  std::shared_ptr<CartesianFixed> p;
  BOOST_CHECK_THROW(igc.cf_look_vector(ImageCoordinate(1, 1), lv, p),
                    Exception);
  BOOST_CHECK_THROW(igc.cf_look_vector_pos(ImageCoordinate(1, 1)), Exception);
}

BOOST_AUTO_TEST_CASE(jacobian)
{
  MapInfoImageGroundConnection igc(img, dem);
  Geodetic g(49.7, 10.5);
  std::shared_ptr<CartesianFixed> cf = g.convert_to_cf();
  blitz::Array<double, 2> jac = igc.image_coordinate_jac_cf(*cf);
  BOOST_CHECK_EQUAL(jac.rows(), 2);
  BOOST_CHECK_EQUAL(jac.cols(), 3);
  // Independent check: Jacobian by finite differences with a different
  // step size than the class used (it uses 10 m).
  ImageCoordinate ic0 = igc.image_coordinate(*cf);
  const double eps = 1.0;
  for(int i = 0; i < 3; ++i) {
    std::shared_ptr<CartesianFixed> c2 = cf->convert_to_cf();
    c2->position[static_cast<std::size_t>(i)] += eps;
    ImageCoordinate ic1 = igc.image_coordinate(*c2);
    BOOST_CHECK_SMALL(jac(0, i) - (ic1.line - ic0.line) / eps, 1e-4);
    BOOST_CHECK_SMALL(jac(1, i) - (ic1.sample - ic0.sample) / eps, 1e-4);
  }
  // Hand calculation: moving 1 meter north (about 1 / 111e3 degree) moves
  // line up by 100 * 1 / 111e3 (negative, since line goes south). So the
  // magnitude of the line derivative over the whole vector is
  // 1 / (0.01 * 111.2e3) = 9e-4 line per meter.
  double lmag = sqrt(jac(0, 0) * jac(0, 0) + jac(0, 1) * jac(0, 1) +
                     jac(0, 2) * jac(0, 2));
  BOOST_CHECK_CLOSE(lmag, 1 / (0.01 * 111.2e3), 1.0);
  // Longitude direction: 1 / (0.01 * 111.2e3 * cos(lat))
  double smag = sqrt(jac(1, 0) * jac(1, 0) + jac(1, 1) * jac(1, 1) +
                     jac(1, 2) * jac(1, 2));
  BOOST_CHECK_CLOSE(
      smag, 1 / (0.01 * 111.2e3 * cos(49.7 * Constant::deg_to_rad)), 1.0);
}

BOOST_AUTO_TEST_CASE(multi_band_constructors)
{
  std::shared_ptr<RasterImageMultiBandVariable> mb =
      std::make_shared<RasterImageMultiBandVariable>();
  mb->add_raster_image(img);
  std::shared_ptr<MemoryRasterImage> img2 =
      std::make_shared<MemoryRasterImage>(*mi);
  mb->add_raster_image(img2);
  MapInfoImageGroundConnection igc_mb(mb, dem, "Multi");
  BOOST_CHECK(!igc_mb.image());
  BOOST_CHECK(igc_mb.image_multi_band() == mb);
  BOOST_CHECK_EQUAL(igc_mb.title(), "Multi");
  Geodetic g(*igc_mb.ground_coordinate_dem(ImageCoordinate(40, 60), *dem));
  BOOST_CHECK_SMALL(g.longitude() - 10.605, 1e-9);
  BOOST_CHECK_SMALL(g.latitude() - 49.595, 1e-9);
  ImageCoordinate ic = igc_mb.image_coordinate(g);
  BOOST_CHECK_SMALL(ic.line - 40, 1e-6);
  BOOST_CHECK_SMALL(ic.sample - 60, 1e-6);
  std::ostringstream os;
  os << igc_mb;
  BOOST_CHECK(os.str().contains("MapInfoImageGroundConnection"));
  BOOST_CHECK(os.str().contains("RasterImageMultiBand"));
  // Both image and multiband
  MapInfoImageGroundConnection igc_both(img, mb, dem);
  BOOST_CHECK(igc_both.image() == img);
  BOOST_CHECK(igc_both.image_multi_band() == mb);
  std::ostringstream os2;
  os2 << igc_both;
  BOOST_CHECK(os2.str().contains("RasterImage:"));
  BOOST_CHECK_EQUAL(igc_both.title(), "Image");
}

BOOST_AUTO_TEST_SUITE_END()
