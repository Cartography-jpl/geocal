#include "unit_test_support.h"
#include "igc_ray_caster.h"
#include "ipi_image_ground_connection.h"
#include "eci.h"
#include "geocal_time.h"
#include "geodetic.h"
#include "wgs84_constant.h"
#include "simple_dem.h"
#include "memory_raster_image.h"
#include "constant_raster_image.h"
#include <sstream>

using namespace GeoCal;

BOOST_FIXTURE_TEST_SUITE(igc_ray_caster, GlobalFixture)
BOOST_AUTO_TEST_CASE(aftward_camera)
{
  Time tmin = Time::parse_time("2003-01-01T11:00:00Z");
  Time tmax = tmin + (10000 - 1) * 40.8e-3;
  std::shared_ptr<Orbit> orb(new KeplerOrbit);
  // Have camera only 10 samples, just so unit test runs faster
  std::shared_ptr<Camera> cam(new SimpleCamera(-58 * Constant::deg_to_rad,
                                               -2.7 * Constant::deg_to_rad, 0,
                                               123.8e-3, 18e-6, 21e-6, 1, 10));
  std::shared_ptr<TimeTable> tt(new ConstantSpacingTimeTable(tmin, tmax));
  int band = 0;
  std::shared_ptr<Ipi> ipi(new Ipi(orb, cam, band, tmin, tmax, tt));
  std::shared_ptr<Dem> dem(new SimpleDem());
  std::shared_ptr<RasterImage> img(
      new MemoryRasterImage(100, cam->number_sample(0)));
  std::shared_ptr<ImageGroundConnection> igc(
      new IpiImageGroundConnection(ipi, dem, img));
  IgcRayCaster rcast(igc);
  BOOST_CHECK(rcast.start_position() == 0);
  BOOST_CHECK(!rcast.last_position());
  BOOST_CHECK(rcast.number_position() == 10000);
  blitz::Array<double, 6> r = rcast.next_position();
  BOOST_CHECK(rcast.current_position() == 10000 - 1);
  r.reference(rcast.next_position());
  BOOST_CHECK(rcast.current_position() == 10000 - 2);
}

BOOST_AUTO_TEST_CASE(serialize)
{
  if(!have_serialize_supported())
    return;
  Time tmin = Time::parse_time("2003-01-01T11:00:00Z");
  Time tmax = tmin + (10000 - 1) * 40.8e-3;
  std::shared_ptr<Orbit> orb(new KeplerOrbit);
  // Have camera only 10 samples, just so unit test runs faster
  std::shared_ptr<Camera> cam(new SimpleCamera(-58 * Constant::deg_to_rad,
                                               -2.7 * Constant::deg_to_rad, 0,
                                               123.8e-3, 18e-6, 21e-6, 1, 10));
  std::shared_ptr<TimeTable> tt(new ConstantSpacingTimeTable(tmin, tmax));
  int band = 0;
  std::shared_ptr<Ipi> ipi(new Ipi(orb, cam, band, tmin, tmax, tt));
  std::shared_ptr<Dem> dem(new SimpleDem());
  // Use ConstantRasterImage rather than RasterImage here because
  // otherwise we get a valgrind error about using uninitialized memory.
  std::shared_ptr<RasterImage> img(
      new ConstantRasterImage(100, cam->number_sample(0), 10));
  std::shared_ptr<ImageGroundConnection> igc(
      new IpiImageGroundConnection(ipi, dem, img));
  std::shared_ptr<RayCaster> rcast(new IgcRayCaster(igc));
  std::string d = serialize_write_string(rcast);
  if(false)
    std::cerr << d;
  std::shared_ptr<IgcRayCaster> rcastr = serialize_read_string<IgcRayCaster>(d);
  BOOST_CHECK(rcastr->start_position() == 0);
  BOOST_CHECK(!rcastr->last_position());
  BOOST_CHECK(rcastr->number_position() == 10000);
  blitz::Array<double, 6> r = rcastr->next_position();
  BOOST_CHECK(rcastr->current_position() == 10000 - 1);
  r.reference(rcastr->next_position());
  BOOST_CHECK(rcastr->current_position() == 10000 - 2);
}

namespace {
std::shared_ptr<ImageGroundConnection> small_igc(double Pointing)
{
  Time tmin = Time::parse_time("2003-01-01T11:00:00Z");
  Time tmax = tmin + (1000 - 1) * 40.8e-3;
  std::shared_ptr<Orbit> orb(new KeplerOrbit);
  std::shared_ptr<Camera> cam(new SimpleCamera(Pointing * Constant::deg_to_rad,
                                               -2.7 * Constant::deg_to_rad, 0,
                                               123.8e-3, 18e-6, 21e-6, 1, 10));
  std::shared_ptr<TimeTable> tt(new ConstantSpacingTimeTable(tmin, tmax));
  std::shared_ptr<Ipi> ipi(new Ipi(orb, cam, 0, tmin, tmax, tt));
  std::shared_ptr<Dem> dem(new SimpleDem());
  std::shared_ptr<RasterImage> img(new ConstantRasterImage(100, 10, 10));
  return std::shared_ptr<ImageGroundConnection>(
      new IpiImageGroundConnection(ipi, dem, img));
}
}

BOOST_AUTO_TEST_CASE(compare_with_igc)
{
  // With 1 subpixel the ray cast result is the ground location of the pixel
  // center, which the Igc gives directly.
  for(double pointing : {58.0, -58.0}) {
    std::shared_ptr<ImageGroundConnection> igc = small_igc(pointing);
    IgcRayCaster rcast(igc, 1, 100, 20, 1, 30, 10e3, 2, 6, true);
    BOOST_CHECK_EQUAL(rcast.start_position(), 100);
    BOOST_CHECK_EQUAL(rcast.number_position(), 20);
    BOOST_CHECK_EQUAL(rcast.start_sample(), 2);
    BOOST_CHECK_EQUAL(rcast.number_sample(), 6);
    BOOST_CHECK_EQUAL(rcast.number_line_framelet(), 1);
    BOOST_CHECK_EQUAL(rcast.number_integration_step(), 1);
    BOOST_CHECK(rcast.include_path_distance());
    rcast.number_sub_line(1);
    rcast.number_sub_sample(1);
    BOOST_CHECK_EQUAL(rcast.number_sub_line(), 1);
    BOOST_CHECK_EQUAL(rcast.number_sub_sample(), 1);
    BOOST_CHECK_EQUAL(rcast.shape(0), 1);
    BOOST_CHECK_EQUAL(rcast.shape(1), 6);
    BOOST_CHECK_EQUAL(rcast.shape(2), 1);
    BOOST_CHECK_EQUAL(rcast.shape(3), 1);
    BOOST_CHECK_EQUAL(rcast.shape(4), 1);
    BOOST_CHECK_EQUAL(rcast.shape(5), 4);
    // volatile: with a constant 6, gcc inlines shape() and warns that the
    // extent(6) after the (throwing) range check is out of bounds.
    volatile int bad_rank = 6;
    BOOST_CHECK_THROW(rcast.shape(bad_rank), Exception);
    int count = 0;
    while(!rcast.last_position()) {
      blitz::Array<double, 6> r = rcast.next_position();
      int ln = rcast.current_position();
      ++count;
      BOOST_CHECK(ln >= 100 && ln < 120);
      for(int j = 0; j < 6; ++j) {
        ImageCoordinate ic(ln, j + 2);
        Ecr expect(*igc->ground_coordinate(ic));
        Ecr got(r(0, j, 0, 0, 0, 0), r(0, j, 0, 0, 0, 1), r(0, j, 0, 0, 0, 2));
        BOOST_CHECK_SMALL(GeoCal::distance(expect, got), 1.0);
        // Path distance is from the camera position to the ground point
        std::shared_ptr<CartesianFixed> pos = igc->cf_look_vector_pos(ic);
        BOOST_CHECK_CLOSE(r(0, j, 0, 0, 0, 3), GeoCal::distance(*pos, got),
                          1e-4);
      }
    }
    // Every position is visited exactly once
    BOOST_CHECK_EQUAL(count, 20);
    BOOST_CHECK_THROW(rcast.next_position(), Exception);
  }
}

BOOST_AUTO_TEST_CASE(subpixels_and_integration_steps)
{
  std::shared_ptr<ImageGroundConnection> igc = small_igc(58.0);
  IgcRayCaster rcast(igc, 1, 100, 5, 2, 30, 10e3);
  BOOST_CHECK(!rcast.include_path_distance());
  rcast.number_sub_line(3);
  rcast.number_sub_sample(2);
  rcast.number_integration_step(2);
  rcast.include_path_distance(false);
  BOOST_CHECK_EQUAL(rcast.number_integration_step(), 2);
  BOOST_CHECK_EQUAL(rcast.shape(2), 3);
  BOOST_CHECK_EQUAL(rcast.shape(3), 2);
  BOOST_CHECK_EQUAL(rcast.shape(4), 2);
  BOOST_CHECK_EQUAL(rcast.shape(5), 3);
  blitz::Array<double, 6> r = rcast.next_position();
  BOOST_CHECK_EQUAL(r.extent(2), 3);
  // All the subpixel points of one pixel are close to each other (the
  // footprint is hundreds of meters) and lie on the surface.
  Ecr p0(r(0, 4, 0, 0, 0, 0), r(0, 4, 0, 0, 0, 1), r(0, 4, 0, 0, 0, 2));
  for(int i2 = 0; i2 < 3; ++i2)
    for(int i3 = 0; i3 < 2; ++i3) {
      Ecr p(r(0, 4, i2, i3, 0, 0), r(0, 4, i2, i3, 0, 1),
            r(0, 4, i2, i3, 0, 2));
      BOOST_CHECK_SMALL(Geodetic(p).height_reference_surface(), 1e-2);
      BOOST_CHECK(GeoCal::distance(p, p0) < 2000.0);
    }
}

BOOST_AUTO_TEST_CASE(setters_keep_framelet)
{
  // The setters used to resize the cache to one line, so with a framelet
  // of more than one line only the first line of each framelet was cast.
  std::shared_ptr<ImageGroundConnection> igc = small_igc(58.0);
  IgcRayCaster rcast(igc, 2, 100, 6, 2, 30, 10e3);
  rcast.number_sub_line(3);
  rcast.number_sub_sample(2);
  rcast.number_integration_step(3);
  rcast.include_path_distance(true);
  BOOST_CHECK_EQUAL(rcast.shape(0), 2);
  BOOST_CHECK_EQUAL(rcast.shape(2), 3);
  BOOST_CHECK_EQUAL(rcast.shape(3), 2);
  BOOST_CHECK_EQUAL(rcast.shape(4), 3);
  BOOST_CHECK_EQUAL(rcast.shape(5), 4);
  blitz::Array<double, 6> r = rcast.next_position();
  BOOST_CHECK_EQUAL(r.extent(0), 2);
  // The second line of the framelet is cast too: on the surface, and a
  // pixel away from the first line, not left at zero.
  Ecr p0(r(0, 4, 0, 0, 0, 0), r(0, 4, 0, 0, 0, 1), r(0, 4, 0, 0, 0, 2));
  Ecr p1(r(1, 4, 0, 0, 0, 0), r(1, 4, 0, 0, 0, 1), r(1, 4, 0, 0, 0, 2));
  BOOST_CHECK_SMALL(Geodetic(p1).height_reference_surface(), 1e-2);
  BOOST_CHECK(GeoCal::distance(p0, p1) > 0.0);
  BOOST_CHECK(GeoCal::distance(p0, p1) < 5000.0);
}

// A setter between positions resizes the cache the next position starts
// from: that position starts from the surface again, not from the
// resized array (part of finding 66)
BOOST_AUTO_TEST_CASE(setter_between_positions)
{
  std::shared_ptr<ImageGroundConnection> igc = small_igc(58.0);
  IgcRayCaster rcast(igc, 1, 100, 5, 2, 30, 10e3);
  rcast.next_position();
  rcast.number_sub_line(3);
  blitz::Array<double, 6> r = rcast.next_position();
  for(int i1 = 0; i1 < r.extent(1); ++i1)
    for(int i2 = 0; i2 < 3; ++i2) {
      Ecr p(r(0, i1, i2, 0, 0, 0), r(0, i1, i2, 0, 0, 1),
            r(0, i1, i2, 0, 0, 2));
      BOOST_CHECK_SMALL(Geodetic(p).height_reference_surface(), 1e-2);
    }
}

BOOST_AUTO_TEST_CASE(failure_and_print)
{
  std::shared_ptr<ImageGroundConnection> igc = small_igc(58.0);
  // Start line and number of lines need to be multiples of the framelet size
  BOOST_CHECK_THROW(IgcRayCaster(igc, 10, 5, 20), Exception);
  BOOST_CHECK_THROW(IgcRayCaster(igc, 10, 0, 25), Exception);
  IgcRayCaster rcast(igc, 10, 100, 20);
  BOOST_CHECK_EQUAL(rcast.number_line_framelet(), 10);
  BOOST_CHECK_EQUAL(rcast.shape(0), 10);
  std::ostringstream os;
  os << rcast;
  BOOST_CHECK(os.str().contains("IgcRayCaster"));
}

BOOST_AUTO_TEST_CASE(forward_camera)
{
  Time tmin = Time::parse_time("2003-01-01T11:00:00Z");
  Time tmax = tmin + (10000 - 1) * 40.8e-3;
  std::shared_ptr<Orbit> orb(new KeplerOrbit);
  // Have camera only 10 samples, just so unit test runs faster
  std::shared_ptr<Camera> cam(new SimpleCamera(58 * Constant::deg_to_rad,
                                               -2.7 * Constant::deg_to_rad, 0,
                                               123.8e-3, 18e-6, 21e-6, 1, 10));
  std::shared_ptr<TimeTable> tt(new ConstantSpacingTimeTable(tmin, tmax));
  int band = 0;
  std::shared_ptr<Ipi> ipi(new Ipi(orb, cam, band, tmin, tmax, tt));
  std::shared_ptr<Dem> dem(new SimpleDem());
  std::shared_ptr<RasterImage> img(
      new MemoryRasterImage(100, cam->number_sample(0)));
  std::shared_ptr<ImageGroundConnection> igc(
      new IpiImageGroundConnection(ipi, dem, img));
  IgcRayCaster rcast(igc);
  BOOST_CHECK(rcast.start_position() == 0);
  BOOST_CHECK(!rcast.last_position());
  BOOST_CHECK(rcast.number_position() == 10000);
  blitz::Array<double, 6> r = rcast.next_position();
  BOOST_CHECK(rcast.current_position() == 0);
  r.reference(rcast.next_position());
  BOOST_CHECK(rcast.current_position() == 1);
}

BOOST_AUTO_TEST_SUITE_END()
