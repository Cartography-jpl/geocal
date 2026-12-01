#include "unit_test_support.h"
#include "ipi_image_ground_connection.h"
#include "eci.h"
#include "geocal_time.h"
#include "geodetic.h"
#include "wgs84_constant.h"
#include "simple_dem.h"
#include "memory_raster_image.h"
#include "rsm_base.h"
#include "planet_coordinate.h"
#include "quaternion_camera.h"
#include <cmath>
#include <memory>
#include <sstream>
#include <array>
#include <atomic>
#include <latch>
#include <thread>
#include <vector>

using namespace GeoCal;

BOOST_FIXTURE_TEST_SUITE(ipi_image_ground_connection, GlobalFixture)

BOOST_AUTO_TEST_CASE(basic_test)
{
  Time tmin = Time::parse_time("2003-01-01T11:00:00Z");
  Time tmax = tmin + 1000 * 40.8e-3;
  std::shared_ptr<Orbit> orb(new KeplerOrbit);
  std::shared_ptr<Camera> cam(new SimpleCamera);
  std::shared_ptr<TimeTable> tt(new ConstantSpacingTimeTable(tmin, tmax));
  int band = 0;
  std::shared_ptr<Ipi> ipi(new Ipi(orb, cam, band, tmin, tmax, tt));
  std::shared_ptr<Dem> dem(new SimpleDem());
  std::shared_ptr<RasterImage> img(
      new MemoryRasterImage(100, cam->number_sample(0)));
  IpiImageGroundConnection igc(ipi, dem, img);

  ImageCoordinate ic(999, 30);
  std::shared_ptr<GroundCoordinate> gc = igc.ground_coordinate(ic);
  ImageCoordinate ic2 = igc.image_coordinate(*gc);
  BOOST_CHECK(fabs(ic2.line - ic.line) < 1.0 / 16);
  BOOST_CHECK(fabs(ic2.sample - ic.sample) < 1.0 / 16);
  std::shared_ptr<GroundCoordinate> gc2 =
      igc.ground_coordinate_approx_height(ic, 100);
  ImageCoordinate ic3 = igc.image_coordinate(*gc2);
  BOOST_CHECK(fabs(ic3.line - ic.line) < 1.0 / 16);
  BOOST_CHECK(fabs(ic3.sample - ic.sample) < 1.0 / 16);
  BOOST_CHECK_CLOSE(gc2->height_reference_surface(), 100.0, 1e-2);
  double line_res, samp_res;
  igc.footprint_resolution(0, 0, line_res, samp_res);
  BOOST_CHECK_CLOSE(line_res, 707.97523894017218, 1e-2);
  BOOST_CHECK_CLOSE(samp_res, 275.9268228817025, 1e-2);
}

BOOST_AUTO_TEST_CASE(pushframe_test)
{
  Time tmin = Time::parse_time("2003-01-01T11:00:00Z");
  Time tmax = tmin + 1000 * 40.8e-3;
  std::shared_ptr<Orbit> orb(new KeplerOrbit);
  int nline_framelet = 10;
  std::shared_ptr<Camera> cam = std::make_shared<SimpleCamera>(
      0, 0, 0, 123.8e-3, 18e-6, 21e-6, nline_framelet, 1500);
  std::shared_ptr<TimeTable> tt =
      std::make_shared<ConstantSpacingFrameletTimeTable>(tmin, tmax,
                                                         nline_framelet, 0.17);
  int band = 0;
  std::shared_ptr<Ipi> ipi(new Ipi(orb, cam, band, tmin, tmax, tt));
  std::shared_ptr<Dem> dem(new SimpleDem());
  std::shared_ptr<RasterImage> img(
      new MemoryRasterImage(100, cam->number_sample(0)));
  auto igc = std::make_shared<IpiImageGroundConnection>(ipi, dem, img);

  ImageCoordinate ic(999, 30);
  std::shared_ptr<GroundCoordinate> gc = igc->ground_coordinate(ic);
  ImageCoordinate ic2 = igc->image_coordinate(*gc);
  BOOST_CHECK(fabs(ic2.line - ic.line) < 1.0 / 16);
  BOOST_CHECK(fabs(ic2.sample - ic.sample) < 1.0 / 16);
  std::shared_ptr<GroundCoordinate> gc2 =
      igc->ground_coordinate_approx_height(ic, 100);
  ImageCoordinate ic3 = igc->image_coordinate(*gc2);
  BOOST_CHECK(fabs(ic3.line - ic.line) < 1.0 / 16);
  BOOST_CHECK(fabs(ic3.sample - ic.sample) < 1.0 / 16);
  BOOST_CHECK_CLOSE(gc2->height_reference_surface(), 100.0, 1e-2);
}

// Fixture-like helper for the tests below: Kepler orbit, 1 line QuaternionCamera
// so that we have camera parameters, constant spacing time table.
namespace {
struct IpiIgcSetup {
  IpiIgcSetup()
  {
    tmin = Time::parse_time("2003-01-01T11:00:00Z");
    tmax = tmin + 1000 * 40.8e-3;
    orb = std::make_shared<KeplerOrbit>();
    cam = std::make_shared<QuaternionCamera>(
        boost::math::quaternion<double>(1, 0, 0, 0), 1, 1000, 0.01, 0.01, 100.0,
        FrameCoordinate(0, 499.5));
    tt = std::make_shared<ConstantSpacingTimeTable>(tmin, tmax);
    ipi = std::make_shared<Ipi>(orb, cam, 0, tmin, tmax, tt);
    dem = std::make_shared<SimpleDem>();
    img = std::make_shared<MemoryRasterImage>(1000, 1000);
    igc = std::make_shared<IpiImageGroundConnection>(ipi, dem, img, "Test", 30,
                                                     9000);
  }
  Time tmin, tmax;
  std::shared_ptr<Orbit> orb;
  std::shared_ptr<QuaternionCamera> cam;
  std::shared_ptr<TimeTable> tt;
  std::shared_ptr<Ipi> ipi;
  std::shared_ptr<Dem> dem;
  std::shared_ptr<RasterImage> img;
  std::shared_ptr<IpiImageGroundConnection> igc;
};
}

BOOST_AUTO_TEST_CASE(accessors_and_print)
{
  IpiIgcSetup t;
  BOOST_CHECK(t.igc->has_time());
  BOOST_CHECK_EQUAL(t.igc->number_line(), t.tt->max_line() + 1);
  BOOST_CHECK_EQUAL(t.igc->number_sample(), 1000);
  BOOST_CHECK_CLOSE(t.igc->resolution(), 30.0, 1e-8);
  BOOST_CHECK_CLOSE(t.igc->maximum_height(), 9000.0, 1e-8);
  BOOST_CHECK(t.igc->ipi() == t.ipi);
  BOOST_CHECK(t.igc->ipi_ptr() == t.ipi);
  BOOST_CHECK(!t.igc->refraction());
  BOOST_CHECK(!t.igc->velocity_aberration());
  // Pixel time: 40.8 ms per line
  BOOST_CHECK(fabs(t.igc->pixel_time(ImageCoordinate(10, 5)) -
                   (t.tmin + 10 * 40.8e-3)) < 1e-6);
  std::ostringstream os;
  os << *t.igc;
  BOOST_CHECK(os.str().contains("IpiImageGroundConnection"));
}

BOOST_AUTO_TEST_CASE(cf_look_vector)
{
  IpiIgcSetup t;
  ImageCoordinate ic(100, 700);
  CartesianFixedLookVector lv;
  std::shared_ptr<CartesianFixed> p;
  t.igc->cf_look_vector(ic, lv, p);
  Time tm = t.tmin + 100 * 40.8e-3;
  std::shared_ptr<OrbitData> od = t.orb->orbit_data(tm);
  BOOST_CHECK(GeoCal::distance(*p, *od->position_cf()) < 1e-3);
  CartesianFixedLookVector lv2 =
      od->cf_look_vector(t.cam->sc_look_vector(FrameCoordinate(0, 700), 0));
  for(std::size_t i = 0; i < 3; ++i)
    BOOST_CHECK_CLOSE(lv.look_vector[i], lv2.look_vector[i], 1e-5);
  // The ground point is where the ray hits the surface.
  std::shared_ptr<GroundCoordinate> gc = t.igc->ground_coordinate(ic);
  BOOST_CHECK_SMALL(gc->height_reference_surface(), 1e-2);
}

BOOST_AUTO_TEST_CASE(cf_look_vector_arr)
{
  IpiIgcSetup t;
  int lstart = 10, sstart = 20, nline = 3, nsamp = 4, nsl = 2, nss = 3;
  blitz::Array<double, 7> a =
      t.igc->cf_look_vector_arr(lstart, sstart, nline, nsamp, nsl, nss, 1);
  BOOST_CHECK_EQUAL(a.extent(0), nline);
  BOOST_CHECK_EQUAL(a.extent(1), nsamp);
  // Second call with the same subpixel counts uses the cache, give the same
  // answer; a call with different counts rebuilds it.
  blitz::Array<double, 7> a2 =
      t.igc->cf_look_vector_arr(lstart, sstart, nline, nsamp, nsl, nss, 1);
  BOOST_CHECK_MATRIX_CLOSE(a, a2);
  blitz::Array<double, 7> a3 =
      t.igc->cf_look_vector_arr(lstart, sstart, 1, 1, 1, 1, 1);
  // Check one point against a direct calculation. With 1 subpixel the
  // point is the center of the pixel, which is the plain pixel coordinate.
  CartesianFixedLookVector lv;
  std::shared_ptr<CartesianFixed> p;
  t.igc->cf_look_vector(ImageCoordinate(lstart, sstart), lv, p);
  for(int k = 0; k < 3; ++k) {
    BOOST_CHECK_CLOSE(a3(0, 0, 0, 0, 0, 0, k),
                      p->position[static_cast<std::size_t>(k)], 1e-8);
    BOOST_CHECK_CLOSE(a3(0, 0, 0, 0, 0, 1, k),
                      lv.look_vector[static_cast<std::size_t>(k)], 1e-6);
  }
}

BOOST_AUTO_TEST_CASE(camera_change_clears_cache)
{
  // A camera change must clear the look vector cache, so the next
  // cf_look_vector_arr uses the new camera.
  IpiIgcSetup t;
  const int lstart = 10, sstart = 20;
  blitz::Array<double, 7> a =
      t.igc->cf_look_vector_arr(lstart, sstart, 1, 1, 1, 1, 1);
  t.cam->focal_length(t.cam->focal_length() * 1.1);
  blitz::Array<double, 7> a2 =
      t.igc->cf_look_vector_arr(lstart, sstart, 1, 1, 1, 1, 1);
  CartesianFixedLookVector lv;
  std::shared_ptr<CartesianFixed> p;
  t.igc->cf_look_vector(ImageCoordinate(lstart, sstart), lv, p);
  BOOST_CHECK(std::abs(a(0, 0, 0, 0, 0, 1, 0) - a2(0, 0, 0, 0, 0, 1, 0)) >
              1e-6 * std::abs(a(0, 0, 0, 0, 0, 1, 0)));
  for(int k = 0; k < 3; ++k)
    BOOST_CHECK_CLOSE(a2(0, 0, 0, 0, 0, 1, k),
                      lv.look_vector[static_cast<std::size_t>(k)], 1e-6);
}

// Replacing the Ipi's camera clears the cache and observes the new
// camera instead of the old one, also after a serialization round trip
// (finding 142)
BOOST_AUTO_TEST_CASE(camera_replaced)
{
  IpiIgcSetup t;
  const int lstart = 10, sstart = 20;
  auto check = [&](const IpiImageGroundConnection& Igc) {
    blitz::Array<double, 7> a =
        Igc.cf_look_vector_arr(lstart, sstart, 1, 1, 1, 1, 1);
    CartesianFixedLookVector lv;
    std::shared_ptr<CartesianFixed> p;
    Igc.cf_look_vector(ImageCoordinate(lstart, sstart), lv, p);
    for(int k = 0; k < 3; ++k)
      BOOST_CHECK_CLOSE(a(0, 0, 0, 0, 0, 1, k),
                        lv.look_vector[static_cast<std::size_t>(k)], 1e-6);
  };
  std::vector<std::shared_ptr<IpiImageGroundConnection>> igcs{t.igc};
  if(have_serialize_supported())
    igcs.push_back(serialize_read_string<IpiImageGroundConnection>(
        serialize_write_string(t.igc)));
  for(const auto& igc : igcs) {
    auto old_cam =
        std::dynamic_pointer_cast<QuaternionCamera>(igc->ipi()->camera());
    check(*igc); // Fills the cache
    auto cam2 = std::make_shared<QuaternionCamera>(
        boost::math::quaternion<double>(1, 0, 0, 0), 1, 1000, 0.01, 0.01, 50.0,
        FrameCoordinate(0, 499.5));
    igc->ipi_ptr()->camera(cam2);
    check(*igc);
    cam2->focal_length(25.0);
    check(*igc);
    // The old camera no longer clears our cache
    old_cam->focal_length(10.0);
    check(*igc);
    // A band change doesn't use the other band's cache
    igc->ipi_ptr()->band(0);
    check(*igc);
  }
}

// The connection's observers are told of a change of the DEM, the Ipi
// (its setters), the Ipi's camera and orbit, following a camera or orbit
// the Ipi replaces, also after a serialization round trip (finding 124)
BOOST_AUTO_TEST_CASE(setters_notify)
{
  IpiIgcSetup t;
  std::vector<std::shared_ptr<IpiImageGroundConnection>> igcs{t.igc};
  if(have_serialize_supported())
    igcs.push_back(serialize_read_string<IpiImageGroundConnection>(
        serialize_write_string(t.igc)));
  for(const auto& igc : igcs) {
    CountObserver<ImageGroundConnection> c;
    igc->add_observer(c);
    int n = 0;
    igc->dem(std::make_shared<SimpleDem>(10.0));
    BOOST_CHECK_EQUAL(c.count, ++n);
    igc->image(std::make_shared<MemoryRasterImage>(1000, 1000));
    BOOST_CHECK_EQUAL(c.count, ++n);
    igc->refraction(std::shared_ptr<Refraction>());
    BOOST_CHECK_EQUAL(c.count, ++n);
    igc->velocity_aberration(std::shared_ptr<VelocityAberration>());
    BOOST_CHECK_EQUAL(c.count, ++n);
    igc->ipi_ptr()->band(0);
    BOOST_CHECK_EQUAL(c.count, ++n);
    auto cam =
        std::dynamic_pointer_cast<QuaternionCamera>(igc->ipi()->camera());
    cam->focal_length(90.0);
    BOOST_CHECK(c.count > n);
    n = c.count;
    auto orb = std::dynamic_pointer_cast<KeplerOrbit>(igc->ipi()->orbit());
    BOOST_REQUIRE(orb);
    orb->inclination(orb->inclination() + 1e-3);
    BOOST_CHECK_EQUAL(c.count, ++n);
    // A replaced camera and orbit: the new ones are observed, the old
    // ones aren't
    auto cam2 = std::make_shared<QuaternionCamera>(
        boost::math::quaternion<double>(1, 0, 0, 0), 1, 1000, 0.01, 0.01, 50.0,
        FrameCoordinate(0, 499.5));
    igc->ipi_ptr()->camera(cam2);
    BOOST_CHECK_EQUAL(c.count, ++n);
    auto orb2 = std::make_shared<KeplerOrbit>();
    igc->ipi_ptr()->orbit(orb2);
    BOOST_CHECK_EQUAL(c.count, ++n);
    cam->focal_length(80.0);
    orb->inclination(orb->inclination() + 1e-3);
    BOOST_CHECK_EQUAL(c.count, n);
    cam2->focal_length(25.0);
    BOOST_CHECK(c.count > n);
    n = c.count;
    orb2->inclination(orb2->inclination() + 1e-3);
    BOOST_CHECK_EQUAL(c.count, ++n);
  }
}

BOOST_AUTO_TEST_CASE(threads)
{
  // Several threads sharing one IpiImageGroundConnection, calling
  // cf_look_vector_arr with different subpixel counts at the same time
  // (so the shared look vector cache is replaced while other threads
  // use the one before), and
  // ground_coordinate. The answers must equal those of a connection
  // used by one thread, exactly. The threads count what is wrong and we
  // check here (Boost.Test isn't thread safe).
  IpiIgcSetup t, t_serial;
  struct Case {
    int lstart, sstart, nsl, nss;
  };
  const std::vector<Case> cases{
      {.lstart = 10, .sstart = 20, .nsl = 1, .nss = 1},
      {.lstart = 200, .sstart = 500, .nsl = 2, .nss = 3},
      {.lstart = 50, .sstart = 900, .nsl = 3, .nss = 2},
      {.lstart = 700, .sstart = 0, .nsl = 2, .nss = 2},
      {.lstart = 400, .sstart = 300, .nsl = 1, .nss = 4}};
  auto arr = [](const IpiImageGroundConnection& Igc, const Case& C) {
    return Igc.cf_look_vector_arr(C.lstart, C.sstart, 3, 4, C.nsl, C.nss, 2);
  };
  auto gc = [](const IpiImageGroundConnection& Igc, const Case& C) {
    return Igc.ground_coordinate(ImageCoordinate(C.lstart, C.sstart))
        ->convert_to_cf()
        ->position;
  };
  std::vector<blitz::Array<double, 7>> expect_arr;
  std::vector<std::array<double, 3>> expect_gc;
  expect_arr.reserve(cases.size());
  expect_gc.reserve(cases.size());
  for(const auto& c : cases) {
    expect_arr.push_back(arr(*t_serial.igc, c));
    expect_gc.push_back(gc(*t_serial.igc, c));
  }
  const std::size_t nthread = 4, niter = 20;
  std::atomic<int> nbad{0};
  // Start together, so the first calls overlap.
  std::latch start(static_cast<std::ptrdiff_t>(nthread));
  ThreadErrors errs;
  std::vector<std::thread> workers;
  workers.reserve(nthread);
  for(std::size_t th = 0; th < nthread; ++th)
    workers.emplace_back(errs.wrap([&, th] {
      start.arrive_and_wait();
      for(std::size_t i = 0; i < niter; ++i) {
        // Each thread goes through the cases in a different order.
        std::size_t ci = (i + th) % cases.size();
        if(!blitz::all(arr(*t.igc, cases[ci]) == expect_arr[ci]))
          ++nbad;
        if(gc(*t.igc, cases[ci]) != expect_gc[ci])
          ++nbad;
      }
    }));
  for(auto& w : workers)
    w.join();
  errs.rethrow();
  BOOST_CHECK_EQUAL(nbad.load(), 0);
}

namespace {
// A SimpleCamera that counts its sc_look_vector calls.
class CountingCamera : public SimpleCamera {
public:
  using SimpleCamera::sc_look_vector;
  ScLookVector sc_look_vector(const FrameCoordinate& F, int Band) const override
  {
    ++count;
    return SimpleCamera::sc_look_vector(F, Band);
  }
  mutable std::atomic<int> count{0};
};
}

BOOST_AUTO_TEST_CASE(cache_shared_between_threads)
{
  // The look vector cache is made once and shared: a second thread asking
  // for the same subpixel counts makes no new camera calls.
  Time tmin = Time::parse_time("2003-01-01T11:00:00Z");
  Time tmax = tmin + 1000 * 40.8e-3;
  auto cam = std::make_shared<CountingCamera>();
  auto tt = std::make_shared<ConstantSpacingTimeTable>(tmin, tmax);
  auto ipi = std::make_shared<Ipi>(std::make_shared<KeplerOrbit>(), cam, 0,
                                   tmin, tmax, tt);
  IpiImageGroundConnection igc(
      ipi, std::make_shared<SimpleDem>(),
      std::make_shared<MemoryRasterImage>(100, cam->number_sample(0)));
  const int count0 = cam->count.load();
  blitz::Array<double, 7> a = igc.cf_look_vector_arr(10, 20, 2, 3, 2, 3, 1);
  const int nmade = cam->count.load();
  BOOST_CHECK_EQUAL(nmade - count0,
                    cam->number_line(0) * cam->number_sample(0) * 2 * 3);
  blitz::Array<double, 7> a2;
  ThreadErrors errs;
  std::thread th(errs.wrap(
      [&] { a2.reference(igc.cf_look_vector_arr(10, 20, 2, 3, 2, 3, 1)); }));
  th.join();
  errs.rethrow();
  BOOST_CHECK_EQUAL(cam->count.load(), nmade);
  BOOST_CHECK(blitz::all(a == a2));
}

BOOST_AUTO_TEST_CASE(outside_time_range)
{
  IpiIgcSetup t;
  // Image coordinate beyond the end of the time table is after the orbit end
  // for the ground calculation.
  std::shared_ptr<TimeTable> tt2(new ConstantSpacingTimeTable(
      t.tmin - 10.0, t.tmax + 10000.0 * 40.8e-3, 40.8e-3));
  std::shared_ptr<Orbit> korb(new KeplerOrbit(t.tmin, t.tmax));
  std::shared_ptr<Ipi> ipi2(new Ipi(korb, t.cam, 0, t.tmin, t.tmax, tt2));
  IpiImageGroundConnection igc2(ipi2, t.dem, t.img);
  BOOST_CHECK_THROW(igc2.ground_coordinate(ImageCoordinate(5000, 100)),
                    ImageGroundConnectionFailed);
  BOOST_CHECK_THROW(
      igc2.ground_coordinate_approx_height(ImageCoordinate(5000, 100), 10),
      ImageGroundConnectionFailed);
  BOOST_CHECK_THROW(igc2.ground_coordinate(ImageCoordinate(-1, 100)),
                    ImageGroundConnectionFailed);
  // Ground point not seen by the camera/time range fails
  Geodetic far(-80, 100, 0);
  BOOST_CHECK_THROW(t.igc->image_coordinate(far), ImageGroundConnectionFailed);
  ImageCoordinate res;
  bool success = true;
  t.igc->image_coordinate_with_status(far, res, success);
  BOOST_CHECK(!success);
  success = true;
  t.igc->image_coordinate_extended(far, res, success);
  BOOST_CHECK(!success);
  BOOST_CHECK_THROW(t.igc->image_coordinate_jac_parm(far),
                    ImageGroundConnectionFailed);
}

BOOST_AUTO_TEST_CASE(collinearity_residual)
{
  IpiIgcSetup t;
  ImageCoordinate ic(100, 700);
  std::shared_ptr<GroundCoordinate> gc = t.igc->ground_coordinate(ic);
  blitz::Array<double, 1> r = t.igc->collinearity_residual(*gc, ic);
  BOOST_CHECK_SMALL(r(0), 1e-3);
  BOOST_CHECK_SMALL(r(1), 1e-3);
  r = t.igc->collinearity_residual(*gc, ImageCoordinate(100, 705));
  BOOST_CHECK_SMALL(r(0), 1e-3);
  BOOST_CHECK_CLOSE(r(1), -5.0, 1e-2);
}

BOOST_AUTO_TEST_CASE(jacobians)
{
  IpiIgcSetup t;
  t.cam->fit_line_pitch(false);
  t.cam->fit_sample_pitch(false);
  t.cam->fit_principal_point_line(false);
  t.cam->fit_principal_point_sample(false);
  t.cam->fit_epsilon(true);
  t.cam->fit_beta(true);
  t.cam->fit_delta(true);
  t.cam->fit_focal_length(true);
  t.cam->add_identity_gradient();
  ImageCoordinate ic(100, 700);
  std::shared_ptr<GroundCoordinate> gc = t.igc->ground_coordinate(ic);
  blitz::Array<double, 1> p0(t.cam->parameter_subset());
  int np = p0.rows();
  BOOST_REQUIRE_EQUAL(np, 4);
  // Step sizes for each camera parameter (angles in radians, focal length mm)
  // The image coordinate comes from an iterative solve for the time, so the
  // steps can't be tiny or we only measure the solver noise.
  auto eps = std::to_array<double>({1e-4, 1e-4, 1e-4, 0.1});

  // Jacobian of the image coordinate with respect to parameters
  blitz::Array<double, 2> jac = t.igc->image_coordinate_jac_parm(*gc);
  BOOST_REQUIRE_EQUAL(jac.rows(), 2);
  BOOST_REQUIRE_EQUAL(jac.cols(), np);
  ImageCoordinate ic0 = t.igc->image_coordinate(*gc);
  for(int i = 0; i < np; ++i) {
    blitz::Array<double, 1> p(p0.copy());
    p(i) += eps[static_cast<std::size_t>(i)];
    t.cam->parameter_subset(p);
    ImageCoordinate icp = t.igc->image_coordinate(*gc);
    p(i) -= 2 * eps[static_cast<std::size_t>(i)];
    t.cam->parameter_subset(p);
    ImageCoordinate icm = t.igc->image_coordinate(*gc);
    t.cam->parameter_subset(p0);
    double fdl = (icp.line - icm.line) / (2 * eps[static_cast<std::size_t>(i)]);
    double fds =
        (icp.sample - icm.sample) / (2 * eps[static_cast<std::size_t>(i)]);
    double scale = std::max(fabs(jac(0, i)), fabs(jac(1, i)));
    BOOST_CHECK_SMALL(jac(0, i) - fdl, 1e-2 * scale + 0.05);
    // For the first two (rotations about axes along and across the line
    // direction) the sample derivative is small and disagrees with the finite
    // difference by about 10%, see the expected failure test below. Allow
    // for it here so the rest of the Jacobian is still checked.
    double stol = (i < 2 ? 0.15 : 1e-2) * scale + 0.05;
    BOOST_CHECK_SMALL(jac(1, i) - fds, stol);
  }

  // Setting parameters drops the gradient, so restore it.
  t.cam->add_identity_gradient();
  // Jacobian of the collinearity residual. Parameter columns, then x,y,z
  blitz::Array<double, 2> cjac = t.igc->collinearity_residual_jacobian(*gc, ic);
  BOOST_REQUIRE_EQUAL(cjac.cols(), np + 3);
  blitz::Array<double, 1> r0 = t.igc->collinearity_residual(*gc, ic);
  for(int i = 0; i < np; ++i) {
    blitz::Array<double, 1> p(p0.copy());
    p(i) += eps[static_cast<std::size_t>(i)];
    t.cam->parameter_subset(p);
    blitz::Array<double, 1> rp = t.igc->collinearity_residual(*gc, ic);
    p(i) -= 2 * eps[static_cast<std::size_t>(i)];
    t.cam->parameter_subset(p);
    blitz::Array<double, 1> rm = t.igc->collinearity_residual(*gc, ic);
    t.cam->parameter_subset(p0);
    double scale = std::max(fabs(cjac(0, i)), fabs(cjac(1, i)));
    for(int j = 0; j < 2; ++j)
      BOOST_CHECK_SMALL(cjac(j, i) - (rp(j) - rm(j)) /
                                         (2 * eps[static_cast<std::size_t>(i)]),
                        1e-3 * scale + 1e-4);
  }
  std::shared_ptr<CartesianFixed> cf = gc->convert_to_cf();
  for(int i = 0; i < 3; ++i) {
    std::array<double, 3> pp = cf->position, pm = cf->position;
    double h = 1.0;
    pp[static_cast<std::size_t>(i)] += h;
    pm[static_cast<std::size_t>(i)] -= h;
    blitz::Array<double, 1> rp =
        t.igc->collinearity_residual(Ecr(pp[0], pp[1], pp[2]), ic);
    blitz::Array<double, 1> rm =
        t.igc->collinearity_residual(Ecr(pm[0], pm[1], pm[2]), ic);
    double scale = std::max(fabs(cjac(0, np + i)), fabs(cjac(1, np + i)));
    for(int j = 0; j < 2; ++j)
      BOOST_CHECK_SMALL(cjac(j, np + i) - (rp(j) - rm(j)) / (2 * h),
                        1e-3 * scale + 1e-8);
  }
}

// The derivative of the sample with respect to the pointing angles about the
// line direction axes includes the effect of the time shift on the sample
// through the Earth's rotation. It used to be about 10% off (509 vs 457 per
// radian for beta): the conversion between CartesianInertial and
// CartesianFixed gave the rotation no time derivative.
BOOST_AUTO_TEST_CASE(jacobian_sample_time_coupling)
{
  IpiIgcSetup t;
  t.cam->fit_line_pitch(false);
  t.cam->fit_sample_pitch(false);
  t.cam->fit_principal_point_line(false);
  t.cam->fit_principal_point_sample(false);
  t.cam->fit_epsilon(true);
  t.cam->fit_beta(true);
  t.cam->fit_delta(false);
  t.cam->fit_focal_length(false);
  t.cam->add_identity_gradient();
  std::shared_ptr<GroundCoordinate> gc =
      t.igc->ground_coordinate(ImageCoordinate(100, 700));
  blitz::Array<double, 2> jac = t.igc->image_coordinate_jac_parm(*gc);
  blitz::Array<double, 1> p0(t.cam->parameter_subset());
  BOOST_REQUIRE_EQUAL(p0.rows(), 2);
  for(int i = 0; i < 2; ++i) {
    blitz::Array<double, 1> p(p0.copy());
    double eps = 1e-4;
    p(i) += eps;
    t.cam->parameter_subset(p);
    ImageCoordinate icp = t.igc->image_coordinate(*gc);
    p(i) -= 2 * eps;
    t.cam->parameter_subset(p);
    ImageCoordinate icm = t.igc->image_coordinate(*gc);
    t.cam->parameter_subset(p0);
    double fds = (icp.sample - icm.sample) / (2 * eps);
    BOOST_CHECK_SMALL(jac(1, i) - fds, 1e-2 * fabs(fds));
  }
}

BOOST_AUTO_TEST_CASE(timing_test)
{
  // Don't normally run, this depends on specific test data that isn't
  // available other than on pistol
  return;
  // This has been slow to run. Put this is a unit test so we can look
  // at this with valgrind and try to speed up.
  std::shared_ptr<IpiImageGroundConnection> igc =
      serialize_read<IpiImageGroundConnection>(
          "/home/smyth/Local/MarsRsm/ctx1_igc.xml");
  //const int nline = 100;
  const int nline = 500;
  blitz::Array<double, 4> t = RsmBase::generate_data(
      *igc, PlanetocentricConverter(PlanetConstant::MARS_NAIF_CODE), -19.55,
      -19.02, 23.148, 23.202, 0, 1000, nline, 100, 20);
}

BOOST_AUTO_TEST_SUITE_END()
