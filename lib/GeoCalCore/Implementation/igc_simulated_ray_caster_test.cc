#include <memory>
#include "unit_test_support.h"
#include "igc_simulated_ray_caster.h"
#include "ipi_image_ground_connection.h"
#include "geodetic.h"
#include "simple_dem.h"
#include "memory_raster_image.h"
#include "gdal_raster_image.h"

using namespace GeoCal;

class IgcSimulatedRayCasterFixture : public GlobalFixture {
public:
  IgcSimulatedRayCasterFixture()
  {
    // The 100 * 60 is to get us off the dateline. MapInfo cover
    // function has a bug where it doesn't handle the date line
    // correctly. We need to fix that, but this unit test shouldn't
    // wait on that.
    Time tmin = Time::parse_time("2003-01-01T11:00:00Z") + 100 * 60;
    Time tmax = tmin + (10000 - 1) * 40.8e-3;
    std::shared_ptr<Orbit> orb(new KeplerOrbit);
    // Have camera only 10 samples, just so unit test runs faster
    std::shared_ptr<Camera> cam(new SimpleCamera(
        -58 * Constant::deg_to_rad, -2.7 * Constant::deg_to_rad, 0, 123.8e-3,
        18e-6, 21e-6, 1, 10));
    std::shared_ptr<TimeTable> tt(new ConstantSpacingTimeTable(tmin, tmax));
    int band = 0;
    std::shared_ptr<Ipi> ipi(new Ipi(orb, cam, band, tmin, tmax, tt));
    std::shared_ptr<Dem> dem(new SimpleDem());
    std::shared_ptr<MemoryRasterImage> img =
        std::make_shared<MemoryRasterImage>(100, cam->number_sample(0));

    int val = 0;
    for(int i = 0; i < img->number_line(); ++i)
      for(int j = 0; j < img->number_sample(); ++j, ++val)
        img->write(i, j, val);
    igc = std::make_shared<IpiImageGroundConnection>(ipi, dem, img);
    double ulc_x = 50;
    double ulc_y = 60;
    double x_pixel_res = 0.25;
    double y_pixel_res = -0.50;
    int number_x_pixel = 100;
    int number_y_pixel = 200;
    MapInfo mi(std::shared_ptr<CoordinateConverter>(new GeodeticConverter),
               ulc_x, ulc_y, ulc_x + x_pixel_res * number_x_pixel,
               ulc_y + y_pixel_res * number_y_pixel, number_x_pixel,
               number_y_pixel);
    double scl = igc->resolution_meter() / mi.resolution_meter();
    MapInfo mi2 = mi.scale(scl, scl);
    MapInfo mi3 = igc->cover(mi2);
    gimg = std::make_shared<MemoryRasterImage>(mi3);
    val = 0;
    for(int i = 0; i < gimg->number_line(); ++i)
      for(int j = 0; j < gimg->number_sample(); ++j, ++val)
        gimg->write(i, j, val);
  }
  std::shared_ptr<ImageGroundConnection> igc;
  std::shared_ptr<MemoryRasterImage> gimg;
};

BOOST_FIXTURE_TEST_SUITE(igc_simulated_ray_caster, IgcSimulatedRayCasterFixture)

BOOST_AUTO_TEST_CASE(basic_test)
{
  IgcSimulatedRayCaster rcast(igc, gimg);
  blitz::Array<double, 2> r = rcast.read_double(10, 0, 10, 10);
  // Not really any easy test here, we just check that we can create
  // the object and then successfully use it to generate results.
}

BOOST_AUTO_TEST_CASE(radiance_matches_ground)
{
  // The map projected image has value (line * ncol + sample), so it is
  // linear in map pixel. The simulated radiance for an igc pixel should be
  // the value of the map image at the ground location of that pixel,
  // good to a fraction of a map pixel.
  IgcSimulatedRayCaster rcast(igc, gimg, 1, -1, 10e3, 20, 5, -999.0);
  BOOST_CHECK_EQUAL(rcast.number_line(), igc->number_line());
  BOOST_CHECK_EQUAL(rcast.number_sample(), igc->number_sample());
  BOOST_CHECK_EQUAL(rcast.number_tile_line(), 20);
  BOOST_CHECK_EQUAL(rcast.number_tile_sample(), 5);
  BOOST_CHECK_EQUAL(rcast.number_integration_step(), 1);
  BOOST_CHECK_EQUAL(rcast.fill_value(), -999.0);
  BOOST_CHECK_EQUAL(rcast.max_height(), 10e3);
  BOOST_CHECK(rcast.igc() == igc);
  BOOST_CHECK(rcast.map_projected_image() == gimg);
  // Default raycast resolution is the resolution of the map image
  BOOST_CHECK_CLOSE(rcast.raycast_resolution(),
                    gimg->map_info().resolution_meter(), 1e-8);
  int ncol = gimg->number_sample();
  blitz::Array<double, 2> r = rcast.read_double(30, 0, 12, 10);
  int ncheck = 0;
  for(int i = 0; i < 12; ++i)
    for(int j = 0; j < 10; ++j) {
      std::shared_ptr<GroundCoordinate> gc =
          igc->ground_coordinate(ImageCoordinate(30 + i + 0.5, j + 0.5));
      ImageCoordinate ic = gimg->coordinate(*gc);
      if(ic.line < 2 || ic.line > gimg->number_line() - 3 || ic.sample < 2 ||
         ic.sample > ncol - 3)
        continue;
      ++ncheck;
      double expect = ic.line * ncol + ic.sample;
      // Within a pixel in sample, and a pixel in line
      BOOST_CHECK_SMALL(r(i, j) - expect, 1.0 * ncol + 1.0);
    }
  BOOST_CHECK(ncheck > 50);
  // The tile size doesn't change the answer
  IgcSimulatedRayCaster rcast2(igc, gimg, 1, -1, 10e3, -1, -1, -999.0);
  BOOST_CHECK_EQUAL(rcast2.number_tile_line(), rcast2.number_line());
  BOOST_CHECK_EQUAL(rcast2.number_tile_sample(), rcast2.number_sample());
  blitz::Array<double, 2> r2 = rcast2.read_double(30, 0, 12, 10);
  BOOST_CHECK(blitz::max(blitz::abs(r - r2)) < 1e-6);
  // Explicit raycast resolution is kept
  IgcSimulatedRayCaster rcast3(igc, gimg, 2, 123.0);
  BOOST_CHECK_CLOSE(rcast3.raycast_resolution(), 123.0, 1e-8);
  BOOST_CHECK_EQUAL(rcast3.number_integration_step(), 2);
  // Print contains the parameters
  std::string s = rcast.print_to_string();
  BOOST_CHECK(s.contains("IgcSimulatedRayCaster"));
  BOOST_CHECK(s.contains("Fill value:"));
}

BOOST_AUTO_TEST_CASE(fill_value_outside_image)
{
  // A map projected image that doesn't cover the igc area gives the fill
  // value everywhere.
  MapInfo mi(std::shared_ptr<CoordinateConverter>(new GeodeticConverter), -100,
             10, -90, 0, 20, 20);
  std::shared_ptr<RasterImage> far_img(new MemoryRasterImage(mi));
  IgcSimulatedRayCaster rcast(igc, far_img, 1, -1, 10e3, -1, -1, -42.0);
  blitz::Array<double, 2> r = rcast.read_double(10, 0, 5, 10);
  BOOST_CHECK(blitz::all(r == -42.0));
}

BOOST_AUTO_TEST_CASE(serialization)
{
  if(!have_serialize_supported())
    return;

  // Can't use the img from the fixture, because it can't be
  // serialized. So just grab a random test image so we have
  // this present.
  std::string fname = test_data_dir() + "cib_sample.img";
  std::shared_ptr<RasterImage> img2(new GdalRasterImage(fname));
  std::shared_ptr<IgcSimulatedRayCaster> rcast =
      std::make_shared<IgcSimulatedRayCaster>(igc, img2);
  std::string d = serialize_write_string(rcast);
  if(false)
    std::cerr << d;
  std::shared_ptr<IgcSimulatedRayCaster> rcastd =
      serialize_read_string<IgcSimulatedRayCaster>(d);
  // The loaded object observes its connection (finding 124). Small
  // tiles, so a pixel read doesn't ray cast the whole image.
  auto rcast2 =
      std::make_shared<IgcSimulatedRayCaster>(igc, img2, 1, -1, 10e3, 20, 10);
  std::shared_ptr<IgcSimulatedRayCaster> rcast2d =
      serialize_read_string<IgcSimulatedRayCaster>(
          serialize_write_string(rcast2));
  rcast2d->unchecked_read_double(10, 5);
  rcast2d->igc()->dem(std::make_shared<SimpleDem>(3000));
  BOOST_CHECK_CLOSE(rcast2d->unchecked_read_double(10, 5),
                    rcast2d->read_double(10, 5, 1, 1)(0, 0), 1e-4);
}

// Pixel reads follow a change of the connection (finding 124)
BOOST_AUTO_TEST_CASE(follows_igc_change)
{
  // Small tiles, so a pixel read doesn't ray cast the whole image
  IgcSimulatedRayCaster rcast(igc, gimg, 1, -1, 10e3, 20, 10);
  double before = rcast.unchecked_read_double(10, 5);
  igc->dem(std::make_shared<SimpleDem>(3000));
  double after = rcast.unchecked_read_double(10, 5);
  BOOST_CHECK(std::abs(after - before) > 1e-3);
  // The ray caster's start differs between a tile and a single pixel
  // area, which changes the result slightly
  BOOST_CHECK_CLOSE(after, rcast.read_double(10, 5, 1, 1)(0, 0), 1e-4);
  BOOST_CHECK_CLOSE(after,
                    IgcSimulatedRayCaster(igc, gimg, 1, -1, 10e3, 20, 10)
                        .unchecked_read_double(10, 5),
                    1e-10);
}

BOOST_AUTO_TEST_SUITE_END()
