#include "geocal_build_config.h"
#include "unit_test_support.h"
#include "igc_simulated.h"
#include "vicar_lite_file.h"
#include "gdal_raster_image.h"
#include "rpc_image_ground_connection.h"
#include "ipi_image_ground_connection.h"
#include "memory_raster_image.h"
#include "simple_dem.h"
#include "geodetic.h"
#include <memory>
#include <sstream>
#ifdef HAVE_VICAR_RTL
#include "vicar_raster_image.h"
#endif

using namespace GeoCal;

BOOST_FIXTURE_TEST_SUITE(igc_simulated, GlobalFixture)
BOOST_AUTO_TEST_CASE(full_res)
{
  std::shared_ptr<Dem> dem(
      new VicarLiteDem(stereo_test_data_dir() + "nevada_elv_aoi.img", true));
  std::shared_ptr<RasterImage> img(
      new VicarLiteRasterImage(stereo_test_data_dir() + "10MAY21-1.img"));
  std::shared_ptr<ImageGroundConnection> igc(
      new RpcImageGroundConnection(img->rpc(), dem, img));
  std::shared_ptr<RasterImage> simg(
      new GdalRasterImage(stereo_test_data_dir() + "10MAY21-1_projected.tif"));
  IgcSimulated igc_sim(igc, simg);

  // Manually inspected output as ok. For testing, just check a single
  // value. If this fails, you may want to enable writing out the full
  // output and seeing what is going on.
  BOOST_CHECK_CLOSE(igc_sim.read_double(473, 1000, 5, 5)(0, 0),
                    378.45949734573293, 1e-2);
  // Optionally write this out for manual inspection
  if(false) {
#ifdef HAVE_VICAR_RTL
    VicarRasterImage out("full_res.img", "HALF", igc_sim.number_line(),
                         igc_sim.number_sample());
    copy(igc_sim, out);
#endif
  }
}

namespace {
// Value that varies linearly with longitude and latitude, so that bilinear
// interpolation of it should be exact. MemoryRasterImage stores integers, so
// scale it up to make the rounding negligible.
double linear_value(const GroundCoordinate& Gc)
{
  Geodetic g(Gc);
  return 1e4 * (1000.0 + 10.0 * g.longitude() - 7.0 * g.latitude());
}

struct SyntheticIgcSim {
  SyntheticIgcSim()
  {
    // Offset of 100 * 60 seconds gets us off the dateline
    Time tmin = Time::parse_time("2003-01-01T11:00:00Z") + 100 * 60;
    Time tmax = tmin + (1000 - 1) * 40.8e-3;
    std::shared_ptr<Orbit> orb(new KeplerOrbit);
    std::shared_ptr<Camera> cam(new SimpleCamera(
        -58 * Constant::deg_to_rad, -2.7 * Constant::deg_to_rad, 0, 123.8e-3,
        18e-6, 21e-6, 1, 10));
    std::shared_ptr<TimeTable> tt(new ConstantSpacingTimeTable(tmin, tmax));
    std::shared_ptr<Ipi> ipi(new Ipi(orb, cam, 0, tmin, tmax, tt));
    std::shared_ptr<Dem> dem(new SimpleDem());
    std::shared_ptr<RasterImage> img(new MemoryRasterImage(1000, 10, 0));
    igc = std::make_shared<IpiImageGroundConnection>(ipi, dem, img);
    // Map projected image covering the igc footprint, at about the igc
    // resolution.
    MapInfo mi(std::shared_ptr<CoordinateConverter>(new GeodeticConverter), 50,
               60, 75, -40, 100, 200);
    double scl = igc->resolution_meter() / mi.resolution_meter();
    MapInfo mi2 = igc->cover(mi.scale(scl, scl));
    gimg = std::make_shared<MemoryRasterImage>(mi2);
    for(int i = 0; i < gimg->number_line(); ++i)
      for(int j = 0; j < gimg->number_sample(); ++j)
        gimg->write(i, j,
                    static_cast<int>(
                        round(linear_value(*gimg->ground_coordinate(i, j)))));
  }
  std::shared_ptr<ImageGroundConnection> igc;
  std::shared_ptr<MemoryRasterImage> gimg;
};
}

BOOST_AUTO_TEST_CASE(synthetic_values)
{
  SyntheticIgcSim t;
  IgcSimulated sim(t.igc, t.gimg, 1);
  BOOST_CHECK_EQUAL(sim.number_line(), 1000);
  BOOST_CHECK_EQUAL(sim.number_sample(), 10);
  BOOST_CHECK_EQUAL(sim.avg_factor(), 1);
  BOOST_CHECK(sim.read_into_memory());
  BOOST_CHECK_CLOSE(sim.fill_value(), 0.0, 1e-8);
  BOOST_CHECK(sim.igc() == t.igc);
  BOOST_CHECK(sim.map_projected_image() == t.gimg);
  // Without averaging, the simulated value is the map projected value at the
  // ground location of the pixel. The data is linear, so interpolation is
  // exact (up to the accuracy of the ground location, which is cm).
  for(int l : {5, 300, 777})
    for(int smp : {0, 4, 9}) {
      double expect =
          linear_value(*t.igc->ground_coordinate(ImageCoordinate(l, smp)));
      BOOST_CHECK_SMALL(sim.unchecked_read_double(l, smp) - expect, 1.0);
    }
}

BOOST_AUTO_TEST_CASE(options)
{
  SyntheticIgcSim t;
  // Not reading into memory and with tiles gives same answer
  IgcSimulated sim(t.igc, t.gimg, 1, false, 100, 5);
  IgcSimulated sim2(t.igc, t.gimg, 1, true);
  BOOST_CHECK(!sim.read_into_memory());
  BOOST_CHECK_EQUAL(sim.number_tile_line(), 100);
  BOOST_CHECK_EQUAL(sim.number_tile_sample(), 5);
  for(int l : {2, 450, 999})
    for(int smp : {1, 8})
      BOOST_CHECK_CLOSE(sim.unchecked_read_double(l, smp),
                        sim2.unchecked_read_double(l, smp), 1e-8);
  // Averaging by a factor of 2: still near the unaveraged value, because the
  // data is linear (the shift is less than a map pixel of gradient).
  IgcSimulated sim3(t.igc, t.gimg, 2);
  BOOST_CHECK_EQUAL(sim3.avg_factor(), 2);
  BOOST_CHECK_SMALL(sim3.unchecked_read_double(500, 5) -
                        sim2.unchecked_read_double(500, 5),
                    5000.0);
  // Default averaging factor is computed from resolutions, >= 0
  IgcSimulated sim4(t.igc, t.gimg);
  BOOST_CHECK(sim4.avg_factor() >= 0);
  std::ostringstream os;
  os << sim;
  BOOST_CHECK(os.str().contains("IgcSimulated"));
  BOOST_CHECK(os.str().contains("Read into memory: false"));
}

// Pixel reads follow a change of the connection (finding 124)
BOOST_AUTO_TEST_CASE(follows_igc_change)
{
  SyntheticIgcSim t;
  IgcSimulated sim(t.igc, t.gimg, 1);
  double before = sim.unchecked_read_double(300, 4);
  t.igc->dem(std::make_shared<SimpleDem>(5000));
  double after = sim.unchecked_read_double(300, 4);
  BOOST_CHECK(std::abs(after - before) > 1e-3);
  BOOST_CHECK_CLOSE(after, sim.read_double(300, 4, 1, 1)(0, 0), 1e-10);
  BOOST_CHECK_CLOSE(
      after, IgcSimulated(t.igc, t.gimg, 1).unchecked_read_double(300, 4),
      1e-10);
}

BOOST_AUTO_TEST_CASE(fill_value_outside)
{
  SyntheticIgcSim t;
  // A map projected image that doesn't cover the igc footprint
  MapInfo far(std::shared_ptr<CoordinateConverter>(new GeodeticConverter), -10,
              10, -9, 9, 10, 10);
  std::shared_ptr<RasterImage> gfar(new MemoryRasterImage(far));
  IgcSimulated sim(t.igc, gfar, 1, true, -1, -1, -99.0);
  BOOST_CHECK_CLOSE(sim.fill_value(), -99.0, 1e-8);
  BOOST_CHECK_CLOSE(sim.unchecked_read_double(10, 3), -99.0, 1e-8);
  BOOST_CHECK_CLOSE(sim.unchecked_read_double(900, 0), -99.0, 1e-8);
}

BOOST_AUTO_TEST_SUITE_END()
