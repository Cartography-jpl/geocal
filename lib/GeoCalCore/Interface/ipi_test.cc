#include "unit_test_support.h"
#include "ecr.h"
#include "quaternion_camera.h"
#include "ipi.h"
#include "eci.h"
#include "geocal_time.h"
#include "geodetic.h"
#include "wgs84_constant.h"
#include "refraction_msp.h"
#include "velocity_aberration_exact.h"
#include "orbit_offset_correction.h"
#include "simple_dem.h"
#include "geocal_root.h"
#include "geocal_thread_pool.h"
#include <algorithm>
#include <atomic>
#include <vector>
#include <cmath>
#include <memory>
using namespace GeoCal;
using namespace blitz;

namespace {
//-----------------------------------------------------------------------
/// Puts the ThreadPool's thread count back when it goes out of scope,
/// even if a check throws.
//-----------------------------------------------------------------------

class RestoreNumberThread {
public:
  explicit RestoreNumberThread(ThreadPool& Tp)
    : tp(Tp), nthread(Tp.number_thread())
  {
  }
  RestoreNumberThread(const RestoreNumberThread&) = delete;
  RestoreNumberThread& operator=(const RestoreNumberThread&) = delete;
  ~RestoreNumberThread() { tp.number_thread(nthread); }
private:
  ThreadPool& tp;
  int nthread;
};
} // namespace

BOOST_FIXTURE_TEST_SUITE(ipi, GlobalFixture)

BOOST_AUTO_TEST_CASE(basic_test)
{
  Time tmin = Time::parse_time("2003-01-01T11:00:00Z");
  Time tmax = tmin + 2000 * 40.8e-3;
  std::shared_ptr<Orbit> orb(new KeplerOrbit);
  std::shared_ptr<Camera> cam(new SimpleCamera);
  std::shared_ptr<TimeTable> tt(new ConstantSpacingTimeTable(tmin, tmax));
  int band = 0;
  Ipi ipi(orb, cam, band, tmin, tmax, tt);

  Time texpect = tmin + 1000 * 40.8e-3;
  FrameCoordinate fc(0, 30);
  CartesianInertialLookVector lv =
      orb->ci_look_vector(texpect, cam->sc_look_vector(fc, band));
  std::shared_ptr<CartesianFixed> pt =
      orb->position_ci(texpect)
          ->reference_surface_intersect_approximate(lv)
          ->convert_to_cf(texpect);
  Time tres;
  FrameCoordinate fres;
  bool success;
  ipi.time(*pt, tres, fres, success);
  BOOST_CHECK(success);
  BOOST_CHECK(fabs(tres - texpect) < 1.0 / 16 * 40.8e-3);
  BOOST_CHECK(fabs(fres.line - fc.line) < 1.0 / 16);
  BOOST_CHECK(fabs(fres.sample - fc.sample) < 1.0 / 16);
  ImageCoordinate ic;
  ImageCoordinate ic_expect = tt->image_coordinate(texpect, fc);
  ipi.image_coordinate(*pt, ic, success);
  BOOST_CHECK(success);
  BOOST_CHECK_EQUAL(ic, ic_expect);

  fc.sample = -30;
  lv = orb->ci_look_vector(texpect, cam->sc_look_vector(fc, band));
  pt = orb->position_ci(texpect)
           ->reference_surface_intersect_approximate(lv)
           ->convert_to_cf(texpect);
  ipi.time(*pt, tres, fres, success);
  BOOST_CHECK(success);
  BOOST_CHECK(fabs(tres - texpect) < 1.0 / 16 * 40.8e-3);
  BOOST_CHECK(fabs(fres.line - fc.line) < 1.0 / 16);
  BOOST_CHECK(fabs(fres.sample - fc.sample) < 1.0 / 16);
  ipi.image_coordinate(*pt, ic, success);
  BOOST_CHECK(!success);
  ipi.image_coordinate_extended(*pt, ic, success);
  ic_expect = tt->image_coordinate(texpect, fc);
  BOOST_CHECK(success);
  BOOST_CHECK_EQUAL(ic, ic_expect);
}

BOOST_AUTO_TEST_CASE(refraction_test)
{
  Time tmin = Time::parse_time("2003-01-01T11:00:00Z");
  Time tmax = tmin + 2000 * 40.8e-3;
  std::shared_ptr<Orbit> orb(new KeplerOrbit);
  std::shared_ptr<Camera> cam(new SimpleCamera);
  std::shared_ptr<TimeTable> tt(new ConstantSpacingTimeTable(tmin, tmax));
  std::shared_ptr<Refraction> ref = std::make_shared<RefractionMsp>();
  std::shared_ptr<VelocityAberration> vabb =
      std::make_shared<VelocityAberrationExact>();
  int band = 0;
  Ipi ipi(orb, cam, band, tmin, tmax, tt, ref, vabb);

  Time texpect = tmin + 1000 * 40.8e-3;
  FrameCoordinate fc(0, 30);
  auto od = orb->orbit_data(texpect);
  auto pt =
      od->reference_surface_intersect_approximate(*cam, fc, band, 0, ref, vabb);
  Time tres;
  FrameCoordinate fres;
  bool success;
  ipi.time(*pt, tres, fres, success);
  BOOST_CHECK(success);
  BOOST_CHECK(fabs(tres - texpect) < 1.0 / 16 * 40.8e-3);
  BOOST_CHECK(fabs(fres.line - fc.line) < 1.0 / 16);
  BOOST_CHECK(fabs(fres.sample - fc.sample) < 1.0 / 16);
  ImageCoordinate ic;
  ImageCoordinate ic_expect = tt->image_coordinate(texpect, fc);
  ipi.image_coordinate(*pt, ic, success);
  BOOST_CHECK(success);
  BOOST_CHECK_EQUAL(ic, ic_expect);

  fc.sample = -30;
  pt =
      od->reference_surface_intersect_approximate(*cam, fc, band, 0, ref, vabb);
  ipi.time(*pt, tres, fres, success);
  BOOST_CHECK(success);
  BOOST_CHECK(fabs(tres - texpect) < 1.0 / 16 * 40.8e-3);
  BOOST_CHECK(fabs(fres.line - fc.line) < 1.0 / 16);
  BOOST_CHECK(fabs(fres.sample - fc.sample) < 1.0 / 16);
  ipi.image_coordinate(*pt, ic, success);
  BOOST_CHECK(!success);
  ipi.image_coordinate_extended(*pt, ic, success);
  ic_expect = tt->image_coordinate(texpect, fc);
  BOOST_CHECK(success);
  BOOST_CHECK_EQUAL(ic, ic_expect);
}

BOOST_AUTO_TEST_CASE(jac_test)
{
  Time tmin = Time::parse_time("2003-01-01T11:00:00Z");
  Time tmax = tmin + 2000 * 40.8e-3;
  std::shared_ptr<Orbit> orb(new KeplerOrbit);
  SimpleCamera cam1;
  std::shared_ptr<QuaternionCamera> cam(new QuaternionCamera(
      quat_rot_z(cam1.epsilon()) * quat_rot_y(cam1.beta()) *
          quat_rot_x(cam1.delta()),
      cam1.number_line(0), cam1.number_sample(0), cam1.line_pitch() / 1e-3,
      cam1.sample_pitch() / 1e-3, cam1.focal_length() / 1e-3,
      FrameCoordinate(cam1.number_line(0) / 2.0, cam1.number_sample(0) / 2.0)));
  std::shared_ptr<TimeTable> tt(new ConstantSpacingTimeTable(tmin, tmax));
  int band = 0;
  Ipi ipi(orb, cam, band, tmin, tmax, tt);

  Time texpect = tmin + 1000 * 40.8e-3;
  FrameCoordinate fc(0, 30);
  CartesianInertialLookVector lv =
      orb->ci_look_vector(texpect, cam->sc_look_vector(fc, band));
  std::shared_ptr<CartesianFixed> pt =
      orb->position_ci(texpect)
          ->reference_surface_intersect_approximate(lv)
          ->convert_to_cf(texpect);
  Time tres;
  FrameCoordinate fres;
  bool success;
  ipi.time(*pt, tres, fres, success);
  BOOST_CHECK(success);
  BOOST_CHECK(fabs(tres - texpect) < 1.0 / 16 * 40.8e-3);
  BOOST_CHECK(fabs(fres.line - fc.line) < 1.0 / 16);
  BOOST_CHECK(fabs(fres.sample - fc.sample) < 1.0 / 16);
  ImageCoordinate ic;
  ImageCoordinate ic_expect = tt->image_coordinate(texpect, fc);
  ipi.image_coordinate(*pt, ic, success);
  BOOST_CHECK(success);
  BOOST_CHECK_EQUAL(ic, ic_expect);

  // Now test time_with_derivative.
  cam->fit_epsilon(true);
  cam->fit_beta(true);
  cam->fit_delta(true);
  cam->fit_line_pitch(false);
  cam->fit_sample_pitch(false);
  cam->fit_focal_length(false);
  cam->fit_principal_point_line(false);
  cam->fit_principal_point_sample(false);
  cam->add_identity_gradient();

  TimeWithDerivative tres_wd;
  FrameCoordinateWithDerivative fres_wd;
  ipi.time_with_derivative(*pt, tres_wd, fres_wd, success);
  BOOST_CHECK(success);
  BOOST_CHECK(fabs(tres_wd.value() - texpect) < 1.0 / 16 * 40.8e-3);
  BOOST_CHECK(fabs(fres_wd.line.value() - fc.line) < 1.0 / 16);
  BOOST_CHECK(fabs(fres_wd.sample.value() - fc.sample) < 1.0 / 16);
  ImageCoordinateWithDerivative ic_wd;
  ipi.image_coordinate_with_derivative(*pt, ic_wd, success);
  BOOST_CHECK(success);
  BOOST_CHECK_EQUAL(ic_wd.value(), ic_expect);
  Array<double, 2> jac_calc(3, 3);
  Array<double, 2> jac_calc2(2, 3);
  jac_calc(0, Range::all()) = tres_wd.gradient();
  jac_calc(1, Range::all()) = fres_wd.line.gradient();
  jac_calc(2, Range::all()) = fres_wd.sample.gradient();
  jac_calc2(0, Range::all()) = ic_wd.line.gradient();
  jac_calc2(1, Range::all()) = ic_wd.sample.gradient();
  Array<double, 2> jac_fd(3, 3);
  Array<double, 2> jac_fd2(2, 3);
  Array<double, 1> eps(3);
  eps = 1e-3;
  Array<double, 1> p0 = cam->parameter();
  for(int i = 0; i < 3; ++i) {
    Array<double, 1> p(p0.copy());
    p(i) += eps(i);
    cam->parameter(p);
    Time tres2;
    FrameCoordinate fres2;
    ipi.time(*pt, tres2, fres2, success);
    jac_fd(0, i) = (tres2 - tres) / eps(i);
    jac_fd(1, i) = (fres2.line - fres.line) / eps(i);
    jac_fd(2, i) = (fres2.sample - fres.sample) / eps(i);
    ImageCoordinate ic2;
    ipi.image_coordinate(*pt, ic2, success);
    jac_fd2(0, i) = (ic2.line - ic.line) / eps(i);
    jac_fd2(1, i) = (ic2.sample - ic.sample) / eps(i);
  }
  // Fairly large disagreement, but results seem to be about 1% of
  // finite difference, which is acceptable.
  BOOST_CHECK_MATRIX_CLOSE_TOL(jac_calc(0, Range::all()),
                               jac_fd(0, Range::all()), 3);
  BOOST_CHECK_MATRIX_CLOSE_TOL(jac_calc(2, Range::all()),
                               jac_fd(2, Range::all()), 80);
  BOOST_CHECK_MATRIX_CLOSE_TOL(jac_calc2, jac_fd2, 100);
}

BOOST_AUTO_TEST_CASE(threads)
{
  // A geometry with one solution in the whole time range (a pushbroom
  // camera on a Kepler orbit, points inside the camera), so the
  // previous time only moves the answer within the time tolerance.
  Time tmin = Time::parse_time("2003-01-01T11:00:00Z");
  const double line_time = 40.8e-3;
  Time tmax = tmin + 2000 * line_time;
  std::shared_ptr<Orbit> orb(new KeplerOrbit);
  std::shared_ptr<Camera> cam(new SimpleCamera);
  std::shared_ptr<TimeTable> tt(new ConstantSpacingTimeTable(tmin, tmax));
  const int band = 0;
  std::vector<std::shared_ptr<CartesianFixed>> pts;
  for(int line = 50; line < 2000; line += 75)
    for(double smp : {10.0, 500.0, 1000.0, 1490.0}) {
      Time t = tmin + line * line_time;
      CartesianInertialLookVector lv = orb->ci_look_vector(
          t, cam->sc_look_vector(FrameCoordinate(0, smp), band));
      pts.push_back(orb->position_ci(t)
                        ->reference_surface_intersect_approximate(lv)
                        ->convert_to_cf(t));
    }
  const int npt = static_cast<int>(pts.size());
  auto idx = [](int I) { return static_cast<std::size_t>(I); };
  // The serial answers.
  Ipi ipi_serial(orb, cam, band, tmin, tmax, tt);
  std::vector<ImageCoordinate> ic_serial(idx(npt));
  for(int i = 0; i < npt; ++i) {
    bool success;
    ipi_serial.image_coordinate(*pts[idx(i)], ic_serial[idx(i)], success);
    BOOST_REQUIRE(success);
  }
  // One Ipi shared by the ThreadPool workers, twice with the same
  // division into tasks. Each run is the same, exactly (each task
  // starts without a previous time, whichever worker runs it), and
  // agrees with the serial answers to within the time tolerance (1e-6
  // seconds, in lines; a sample is about as sensitive). The threads
  // count what is wrong and we check here (Boost.Test isn't thread
  // safe).
  const double tol = 10 * 1e-6 / line_time;
  Ipi ipi(orb, cam, band, tmin, tmax, tt);
  ThreadPool& tp = ThreadPool::thread_pool();
  const RestoreNumberThread restore(tp);
  tp.number_thread(4);
  std::vector<std::vector<ImageCoordinate>> ic_par(
      2, std::vector<ImageCoordinate>(idx(npt)));
  std::atomic<int> nbad{0};
  for(auto& res : ic_par)
    parallel_row_blocks(npt, 7, [&](int, int Start, int End) {
      for(int i = Start; i < End; ++i) {
        bool success;
        ipi.image_coordinate(*pts[idx(i)], res[idx(i)], success);
        if(!success ||
           std::abs(res[idx(i)].line - ic_serial[idx(i)].line) > tol ||
           std::abs(res[idx(i)].sample - ic_serial[idx(i)].sample) > tol)
          ++nbad;
      }
    });
  BOOST_CHECK_EQUAL(nbad.load(), 0);
  for(int i = 0; i < npt; ++i) {
    BOOST_CHECK_EQUAL(ic_par[0][idx(i)].line, ic_par[1][idx(i)].line);
    BOOST_CHECK_EQUAL(ic_par[0][idx(i)].sample, ic_par[1][idx(i)].sample);
  }
}

BOOST_AUTO_TEST_CASE(task_starts_fresh)
{
  // One worker runs two tasks in turn. The second asks for a point
  // close to the first one's, so with the first task's previous time it
  // would search a different local window. It must give exactly the
  // answer of a new Ipi, as if no task ran before it. (The threads
  // test also catches this, but only when the workers happen to pair
  // the tasks differently in its two runs.)
  Time tmin = Time::parse_time("2003-01-01T11:00:00Z");
  const double line_time = 40.8e-3;
  Time tmax = tmin + 2000 * line_time;
  std::shared_ptr<Orbit> orb(new KeplerOrbit);
  std::shared_ptr<Camera> cam(new SimpleCamera);
  std::shared_ptr<TimeTable> tt(new ConstantSpacingTimeTable(tmin, tmax));
  const int band = 0;
  auto point = [&](double Line) {
    Time t = tmin + Line * line_time;
    CartesianInertialLookVector lv = orb->ci_look_vector(
        t, cam->sc_look_vector(FrameCoordinate(0, 500), band));
    return orb->position_ci(t)
        ->reference_surface_intersect_approximate(lv)
        ->convert_to_cf(t);
  };
  // Points where starting from the first one's time changes the
  // second answer's bits (by about 3e-5 lines), found by trying.
  std::shared_ptr<CartesianFixed> pt_a = point(200);
  std::shared_ptr<CartesianFixed> pt_b = point(203.3);
  ImageCoordinate ic_fresh;
  bool success;
  Ipi(orb, cam, band, tmin, tmax, tt)
      .image_coordinate(*pt_b, ic_fresh, success);
  BOOST_REQUIRE(success);
  // The answer with the first point's previous time is different, so
  // the check below can tell.
  Ipi ipi_serial(orb, cam, band, tmin, tmax, tt);
  ImageCoordinate ic;
  ipi_serial.image_coordinate(*pt_a, ic, success);
  ipi_serial.image_coordinate(*pt_b, ic, success);
  BOOST_REQUIRE(success);
  BOOST_CHECK(ic.line != ic_fresh.line || ic.sample != ic_fresh.sample);

  Ipi ipi(orb, cam, band, tmin, tmax, tt);
  ThreadPool& tp = ThreadPool::thread_pool();
  const RestoreNumberThread restore(tp);
  tp.number_thread(1);
  std::vector<ImageCoordinate> res(2);
  std::vector<int> ok(2, 0);
  auto task = [&](int I) {
    const CartesianFixed& p = (I == 0 ? *pt_a : *pt_b);
    bool s;
    ipi.image_coordinate(p, res[static_cast<std::size_t>(I)], s);
    ok[static_cast<std::size_t>(I)] = s ? 1 : 0;
  };
  tp.add_task(task, 0);
  tp.add_task(task, 1);
  tp.wait_tasks_finish();
  BOOST_CHECK(ok[0] == 1 && ok[1] == 1);
  BOOST_CHECK_EQUAL(res[1].line, ic_fresh.line);
  BOOST_CHECK_EQUAL(res[1].sample, ic_fresh.sample);
}

BOOST_AUTO_TEST_SUITE_END()

namespace {
// Camera, orbit and time table used by several tests
class IpiFixture : public GlobalFixture {
public:
  IpiFixture()
  {
    t0 = Time::parse_time("2003-01-01T11:00:00Z");
    dt = 40.8e-3;
    orb = std::make_shared<KeplerOrbit>();
    SimpleCamera cam1;
    qcam = std::make_shared<QuaternionCamera>(
        quat_rot_z(cam1.epsilon()) * quat_rot_y(cam1.beta()) *
            quat_rot_x(cam1.delta()),
        cam1.number_line(0), cam1.number_sample(0), cam1.line_pitch() / 1e-3,
        cam1.sample_pitch() / 1e-3, cam1.focal_length() / 1e-3,
        FrameCoordinate(cam1.number_line(0) / 2.0,
                        cam1.number_sample(0) / 2.0));
    // Time table covers only the middle half of the time range Ipi
    // searches.
    tt = std::make_shared<ConstantSpacingTimeTable>(t0 + 500 * dt,
                                                    t0 + 1500 * dt, dt);
  }
  // Ground point seen by the camera at a given time and frame coordinate
  std::shared_ptr<CartesianFixed> ground_point(const Time& T,
                                               const FrameCoordinate& Fc) const
  {
    CartesianInertialLookVector lv =
        orb->ci_look_vector(T, qcam->sc_look_vector(Fc, 0));
    return orb->position_ci(T)
        ->reference_surface_intersect_approximate(lv)
        ->convert_to_cf(T);
  }
  Time t0;
  double dt;
  std::shared_ptr<Orbit> orb;
  std::shared_ptr<QuaternionCamera> qcam;
  std::shared_ptr<TimeTable> tt;
};
}

BOOST_FIXTURE_TEST_SUITE(ipi_more, IpiFixture)

BOOST_AUTO_TEST_CASE(accessors_and_print)
{
  Ipi ipi(orb, qcam, 0, t0, t0 + 2000 * dt, tt);
  BOOST_CHECK(ipi.orbit() == orb);
  BOOST_CHECK(ipi.orbit_ptr() == orb);
  BOOST_CHECK(ipi.camera() == qcam);
  BOOST_CHECK(ipi.camera_ptr() == qcam);
  BOOST_CHECK(ipi.time_table() == tt);
  BOOST_CHECK(ipi.time_table_ptr() == tt);
  BOOST_CHECK(!ipi.refraction());
  BOOST_CHECK(!ipi.velocity_aberration());
  BOOST_CHECK_EQUAL(ipi.band(), 0);
  BOOST_CHECK(fabs(ipi.min_time() - t0) < 1e-9);
  BOOST_CHECK(fabs(ipi.max_time() - (t0 + 2000 * dt)) < 1e-9);
  // Default values
  BOOST_CHECK_CLOSE(ipi.local_time_window_size(), 5.0, 1e-8);
  BOOST_CHECK_CLOSE(ipi.root_min_separation(), 30.0, 1e-8);
  BOOST_CHECK_CLOSE(ipi.time_tolerance(), 1e-6, 1e-8);
  BOOST_CHECK_CLOSE(ipi.max_frame_extend(), 1000.0, 1e-8);
  // The default time table isn't a framelet, so no adjustment
  BOOST_CHECK(!ipi.time_acquisition_adjustment());
  ipi.time_acquisition_adjustment(true);
  BOOST_CHECK(ipi.time_acquisition_adjustment());
  ipi.time_acquisition_adjustment(false);
  // Setters
  std::shared_ptr<Orbit> orb2(new KeplerOrbit);
  ipi.orbit(orb2);
  BOOST_CHECK(ipi.orbit() == orb2);
  std::shared_ptr<Camera> cam2(new SimpleCamera);
  ipi.camera(cam2);
  BOOST_CHECK(ipi.camera() == cam2);
  std::shared_ptr<TimeTable> tt2(new ConstantSpacingTimeTable(t0, t0 + 10));
  ipi.time_table(tt2);
  BOOST_CHECK(ipi.time_table() == tt2);
  std::shared_ptr<Refraction> ref = std::make_shared<RefractionMsp>();
  ipi.refraction(ref);
  BOOST_CHECK(ipi.refraction() == ref);
  std::shared_ptr<VelocityAberration> vabb =
      std::make_shared<VelocityAberrationExact>();
  ipi.velocity_aberration(vabb);
  BOOST_CHECK(ipi.velocity_aberration() == vabb);
  ipi.band(0);
  // print, with and without time table and refraction
  std::ostringstream os;
  os << ipi;
  BOOST_CHECK(os.str().contains("Refraction:\n"));
  BOOST_CHECK(os.str().contains("Time Table:\n"));
  Ipi ipi2(orb, qcam, 0, t0, t0 + 2000 * dt);
  std::ostringstream os2;
  os2 << ipi2;
  BOOST_CHECK(os2.str().contains("Time Table: None"));
  BOOST_CHECK(os2.str().contains("Refraction: None"));
  BOOST_CHECK(os2.str().contains("Band: 0"));
}

BOOST_AUTO_TEST_CASE(resolution_and_footprint)
{
  Ipi ipi(orb, qcam, 0, t0, t0 + 2000 * dt, tt);
  // Resolution is that of the orbit data at the middle of the time range
  double r = ipi.resolution_meter();
  Time tmid = t0 + 1000 * dt;
  BOOST_CHECK_CLOSE(r, orb->orbit_data(tmid)->resolution_meter(*qcam, 0), 1e-6);
  // The camera has pixels of about 21e-6 / 0.1238 = 1.7e-4 radians
  // seen from 700 km, which has a ground resolution of about 120 m at
  // nadir, larger for an off nadir camera
  BOOST_CHECK(r > 100 && r < 2000);
  SimpleDem dem(0.0);
  std::vector<std::shared_ptr<GroundCoordinate>> fp = ipi.footprint(dem);
  // First and last line of footprint, each with the same number of points
  BOOST_CHECK(fp.size() >= 4);
  BOOST_CHECK_EQUAL(fp.size() % 2, 0u);
  // All of the points are on the reference surface
  for(auto& g : fp)
    BOOST_CHECK_SMALL(g->height_reference_surface(), 1e-3);
  // The footprint extends along track by about 2000 lines * resolution
  double maxd = 0;
  for(auto& g1 : fp)
    for(auto& g2 : fp)
      maxd = std::max(maxd, distance(*g1, *g2));
  BOOST_CHECK(maxd > 1000 * r);
}

BOOST_AUTO_TEST_CASE(extended_outside_time_table)
{
  Ipi ipi(orb, qcam, 0, t0, t0 + 2000 * dt, tt);
  FrameCoordinate fc(0, 30);
  // Seen 200 lines before the first line of the time table
  Time tbefore = t0 + 300 * dt;
  std::shared_ptr<CartesianFixed> pt = ground_point(tbefore, fc);
  ImageCoordinate ic;
  bool success;
  ipi.image_coordinate(*pt, ic, success);
  BOOST_CHECK(!success);
  ipi.image_coordinate_extended(*pt, ic, success);
  BOOST_CHECK(success);
  BOOST_CHECK_SMALL(ic.line - (-200.0), 0.1);
  BOOST_CHECK_SMALL(ic.sample - 30.0, 0.1);
  // Seen 200 lines after the end of the time table, which has 1000 lines
  Time tafter = t0 + 1700 * dt;
  pt = ground_point(tafter, fc);
  ipi.image_coordinate(*pt, ic, success);
  BOOST_CHECK(!success);
  ipi.image_coordinate_extended(*pt, ic, success);
  BOOST_CHECK(success);
  BOOST_CHECK_SMALL(ic.line - 1200.0, 0.1);
  BOOST_CHECK_SMALL(ic.sample - 30.0, 0.1);
  // Inside the time table, extended is the same as the normal call
  Time tin = t0 + 1000 * dt;
  pt = ground_point(tin, fc);
  ImageCoordinate ic2;
  ipi.image_coordinate(*pt, ic, success);
  BOOST_CHECK(success);
  BOOST_CHECK_SMALL(ic.line - 500.0, 0.1);
  ipi.image_coordinate_extended(*pt, ic2, success);
  BOOST_CHECK(success);
  BOOST_CHECK(ic == ic2);
  // A point way off the side of the camera is not found, so failure.
  // (This was the ground point of sample 5000, whose look vector misses
  // the Earth: a point of NaN, which Ipi doesn't find either. Phase 10
  // finding 9 made that an exception, so use a real point 20 degrees to
  // the side.)
  Geodetic g(*ground_point(tin, fc));
  double lon = g.longitude() > 0 ? g.longitude() - 20 : g.longitude() + 20;
  Ecr far_point(Geodetic(g.latitude(), lon, 0));
  ipi.image_coordinate_extended(far_point, ic, success);
  BOOST_CHECK(!success);
}

BOOST_AUTO_TEST_CASE(derivative_variants)
{
  Ipi ipi(orb, qcam, 0, t0, t0 + 2000 * dt, tt);
  qcam->fit_epsilon(true);
  qcam->fit_beta(true);
  qcam->fit_delta(true);
  qcam->fit_line_pitch(false);
  qcam->fit_sample_pitch(false);
  qcam->fit_focal_length(false);
  qcam->fit_principal_point_line(false);
  qcam->fit_principal_point_sample(false);
  qcam->add_identity_gradient();
  FrameCoordinate fc(0, 30);
  bool success;
  // All four combinations of in and out of the time table, and
  // extended and not
  struct Case {
    double nline; // Line seen at, in time table lines (line 0 at line 500)
    bool inside;
  };
  for(Case c :
      {Case{.nline = 300, .inside = false}, Case{.nline = 1000, .inside = true},
       Case{.nline = 1700, .inside = false}}) {
    Time t = t0 + c.nline * dt;
    std::shared_ptr<CartesianFixed> pt = ground_point(t, fc);
    ImageCoordinate ic;
    ImageCoordinateWithDerivative icd;
    // Value agrees with the non-derivative version
    ipi.image_coordinate_extended(*pt, ic, success);
    BOOST_CHECK(success);
    ipi.image_coordinate_with_derivative_extended(*pt, icd, success);
    BOOST_CHECK(success);
    BOOST_CHECK_SMALL(icd.line.value() - ic.line, 1e-3);
    BOOST_CHECK_SMALL(icd.sample.value() - ic.sample, 1e-3);
    BOOST_CHECK_EQUAL(icd.line.gradient().rows(), 3);
    // Overload with ground point derivative
    std::array<AutoDerivative<double>, 3> pd;
    for(std::size_t i = 0; i < 3; ++i)
      pd[i] = pt->position[i];
    ImageCoordinateWithDerivative icd2;
    ipi.image_coordinate_with_derivative_extended(*pt, pd, icd2, success);
    BOOST_CHECK(success);
    BOOST_CHECK_SMALL(icd2.line.value() - ic.line, 1e-3);
    BOOST_CHECK_SMALL(icd2.sample.value() - ic.sample, 1e-3);
    // Non-extended versions only succeed inside the time table
    ImageCoordinateWithDerivative icd3, icd4;
    ipi.image_coordinate_with_derivative(*pt, icd3, success);
    BOOST_CHECK_EQUAL(success, c.inside);
    ipi.image_coordinate_with_derivative(*pt, pd, icd4, success);
    BOOST_CHECK_EQUAL(success, c.inside);
    if(c.inside) {
      BOOST_CHECK_SMALL(icd3.line.value() - ic.line, 1e-3);
      BOOST_CHECK_SMALL(icd4.sample.value() - ic.sample, 1e-3);
    }
    // time_with_derivative overload agrees with time
    Time tres;
    FrameCoordinate fres;
    ipi.time(*pt, tres, fres, success);
    BOOST_CHECK(success);
    TimeWithDerivative tresd;
    FrameCoordinateWithDerivative fresd;
    ipi.time_with_derivative(*pt, pd, tresd, fresd, success);
    BOOST_CHECK(success);
    BOOST_CHECK_SMALL(tresd.value() - tres, 1e-5);
    BOOST_CHECK_SMALL(fresd.line.value() - fres.line, 1e-3);
  }
  // Failure when the point is off the side of the camera
  fc.sample = -30;
  std::shared_ptr<CartesianFixed> pt = ground_point(t0 + 1000 * dt, fc);
  ImageCoordinateWithDerivative icd;
  std::array<AutoDerivative<double>, 3> pd;
  for(std::size_t i = 0; i < 3; ++i)
    pd[i] = pt->position[i];
  ipi.image_coordinate_with_derivative(*pt, icd, success);
  BOOST_CHECK(!success);
  ipi.image_coordinate_with_derivative(*pt, pd, icd, success);
  BOOST_CHECK(!success);
  ipi.image_coordinate_with_derivative_extended(*pt, icd, success);
  BOOST_CHECK(success);
}

// Derivative with respect to the ground point (this used to be ignored).
BOOST_AUTO_TEST_CASE(ground_point_derivative)
{
  Ipi ipi(orb, qcam, 0, t0, t0 + 2000 * dt, tt);
  std::shared_ptr<CartesianFixed> pt =
      ground_point(t0 + 1000 * dt, FrameCoordinate(0, 30));
  std::array<AutoDerivative<double>, 3> pd;
  for(int i = 0; i < 3; ++i)
    pd[static_cast<std::size_t>(i)] =
        AutoDerivative<double>(pt->position[static_cast<std::size_t>(i)], i, 3);
  ImageCoordinateWithDerivative icd;
  bool success;
  ipi.image_coordinate_with_derivative(*pt, pd, icd, success);
  BOOST_REQUIRE(success);
  BOOST_REQUIRE_EQUAL(icd.line.number_variable(), 3);
  ImageCoordinate ic0;
  ipi.image_coordinate(*pt, ic0, success);
  const double eps = 10.0;
  double maxd = 0;
  for(std::size_t i = 0; i < 3; ++i) {
    std::array<double, 3> p = pt->position;
    p[i] += eps;
    ImageCoordinate ic;
    ipi.image_coordinate(*pt->create(p), ic, success);
    BOOST_REQUIRE(success);
    double dl = (ic.line - ic0.line) / eps;
    double ds = (ic.sample - ic0.sample) / eps;
    BOOST_CHECK_SMALL(icd.line.gradient()(static_cast<int>(i)) - dl, 2e-3);
    BOOST_CHECK_SMALL(icd.sample.gradient()(static_cast<int>(i)) - ds, 2e-3);
    maxd = std::max({maxd, fabs(dl), fabs(ds)});
  }
  // Not testing a function that is accidentally flat
  BOOST_CHECK(maxd > 1e-3);
}

// time_with_derivative rejects a solution off the side of the camera by
// more than max_frame_extend, as time does (it used to accept it).
BOOST_AUTO_TEST_CASE(time_with_derivative_max_frame_extend)
{
  Ipi ipi(orb, qcam, 0, t0, t0 + 2000 * dt, tt);
  std::shared_ptr<CartesianFixed> pt = ground_point(
      t0 + 1000 * dt, FrameCoordinate(0, -ipi.max_frame_extend() - 500));
  Time tres;
  FrameCoordinate fres;
  bool success;
  ipi.time(*pt, tres, fres, success);
  BOOST_CHECK(!success);
  TimeWithDerivative tresd;
  FrameCoordinateWithDerivative fresd;
  ipi.time_with_derivative(*pt, tresd, fresd, success);
  BOOST_CHECK(!success);
}

BOOST_AUTO_TEST_CASE(derivative_vs_central_difference)
{
  // Use a tight time tolerance so the finite difference is clean
  Ipi ipi(orb, qcam, 0, t0, t0 + 2000 * dt, tt, std::shared_ptr<Refraction>(),
          std::shared_ptr<VelocityAberration>(), 5.0, 30.0, 1e-10);
  qcam->fit_epsilon(true);
  qcam->fit_beta(true);
  qcam->fit_delta(true);
  qcam->fit_line_pitch(false);
  qcam->fit_sample_pitch(false);
  qcam->fit_focal_length(false);
  qcam->fit_principal_point_line(false);
  qcam->fit_principal_point_sample(false);
  qcam->add_identity_gradient();
  FrameCoordinate fc(0, 30);
  std::shared_ptr<CartesianFixed> pt = ground_point(t0 + 1000 * dt, fc);
  bool success;
  ImageCoordinateWithDerivative icd;
  ipi.image_coordinate_with_derivative(*pt, icd, success);
  BOOST_CHECK(success);
  Array<double, 1> p0 = qcam->parameter_subset().copy();
  BOOST_CHECK_EQUAL(p0.rows(), 3);
  BOOST_CHECK_EQUAL(icd.line.gradient().rows(), 3);
  const double step = 1e-4;
  Array<double, 1> dl(3), ds(3);
  for(int i = 0; i < 3; ++i) {
    Array<double, 1> pp(p0.copy());
    Array<double, 1> pm(p0.copy());
    pp(i) += step;
    pm(i) -= step;
    ImageCoordinate icp, icm;
    qcam->parameter_subset(pp);
    ipi.image_coordinate(*pt, icp, success);
    BOOST_CHECK(success);
    qcam->parameter_subset(pm);
    ipi.image_coordinate(*pt, icm, success);
    BOOST_CHECK(success);
    dl(i) = (icp.line - icm.line) / (2 * step);
    ds(i) = (icp.sample - icm.sample) / (2 * step);
  }
  qcam->parameter_subset(p0);
  // The derivative of the root is calculated using a finite difference
  // for dline/dtime (see Ipi::time_with_derivative), so it agrees with the
  // finite difference to about 0.2% for line and 3% of the largest
  // sample derivative. So this is a check for gross errors, not precision.
  double lscale = max(abs(dl));
  double sscale = max(abs(ds));
  BOOST_CHECK(lscale > 100);
  BOOST_CHECK(sscale > 100);
  for(int i = 0; i < 3; ++i) {
    BOOST_CHECK_SMALL(icd.line.gradient()(i) - dl(i), 0.01 * lscale);
    BOOST_CHECK_SMALL(icd.sample.gradient()(i) - ds(i), 0.03 * sscale);
  }
}

BOOST_AUTO_TEST_SUITE_END()
