#include "unit_test_support.h"
#include "geocal_rpc.h"
#include "rpc_fixture.h"
#include "simple_dem.h"
#include "argus_camera.h"
#include "orbit_data_image_ground_connection.h"
#include "memory_raster_image.h"
#include "ecr.h"
#include "srtm_dem.h"
#include "vicar_lite_file.h"
#include "dem_map_info_offset.h"
#include "memory_dem.h"
#include "image_mask_image.h"
#include "planet_coordinate.h"
#include "geodetic.h"
#include "rpc_image_ground_connection.h"
#include "constant_raster_image.h"
#include "rational_fit.h"
#include <memory>
#include <array>
using namespace GeoCal;

BOOST_FIXTURE_TEST_SUITE(rpc, RpcFixture)
BOOST_AUTO_TEST_CASE(generate_rpc_test)
{
  std::shared_ptr<Camera> c(new ArgusCamera(0, 10, 0));
  Time t = Time::time_pgs(100);
  // We directly set up the OrbitData. This allows us to run this test
  // on systems without SPICE or the SDP toolkit, since orb.orbit_data
  // requires conversion from ECI to ECR. This just comes from the
  // commands:
  //   KeplerOrbit orb(t, t + 100.0);
  //   std::shared_ptr<OrbitData> od = orb.orbit_data(t + 50.0);
  const std::shared_ptr<CartesianFixed> pos(
      new Ecr(6340038.96377099, -3153209.32145001, -371293.463374568));
  std::array<double, 3> vel = {{-7414.2, 1101.67, -7485.97}};
  boost::math::quaternion<double> qt(0.167454, 0.528917, -0.440527, -0.705791);
  std::shared_ptr<OrbitData> od(
      new QuaternionOrbitData(t + 50.0, pos, vel, qt));
  std::shared_ptr<CartesianFixed> t1 =
      od->reference_surface_intersect_approximate(*c, FrameCoordinate(0, 0));
  std::shared_ptr<CartesianFixed> t2 =
      od->reference_surface_intersect_approximate(
          *c, FrameCoordinate(c->number_line(0), c->number_sample(0)));
  std::shared_ptr<Dem> d(new SimpleDem());
  std::shared_ptr<RasterImage> img(
      new MemoryRasterImage(c->number_line(0), c->number_sample(0)));
  OrbitDataImageGroundConnection igc(od, c, d, img);
  Rpc local_rpc = Rpc::generate_rpc(igc, -100, 100);
  double maxln_diff = 0.0, maxsmp_diff = 0.0;
  double lat0 = std::min(t1->latitude(), t2->latitude());
  double lon0 = std::min(t1->longitude(), t2->longitude());
  for(int i = 0; lat0 + i * 0.01 < std::max(t1->latitude(), t2->latitude());
      ++i)
    for(int j = 0; lon0 + j * 0.01 < std::max(t1->longitude(), t2->longitude());
        ++j)
      for(int height = -100; height < 100; height += 10) {
        double lat = lat0 + i * 0.01;
        double lon = lon0 + j * 0.01;
        ImageCoordinate ic1 =
            local_rpc.image_coordinate(Geodetic(lat, lon, height));
        FrameCoordinate ic2 =
            od->frame_coordinate(Geodetic(lat, lon, height), *c);
        double ln_diff = fabs(ic1.line - ic2.line);
        double smp_diff = fabs(ic1.sample - ic2.sample);
        maxln_diff = std::max(ln_diff, maxln_diff);
        maxsmp_diff = std::max(smp_diff, maxsmp_diff);
      }
  BOOST_CHECK(maxln_diff < 1e-3);
  BOOST_CHECK(maxsmp_diff < 1e-3);
}

BOOST_AUTO_TEST_CASE(basic_test)
{
  BOOST_CHECK(!rpc.print_to_string().empty());
  // String too long to check, so
  // just make sure call returns
  // something.

  ImageCoordinate ic_expect(1000, 1000);
  BOOST_CHECK_EQUAL(rpc.image_coordinate(gp), ic_expect);
  blitz::Array<double, 2> ic_jac = rpc.image_coordinate_jac(
      gp.latitude(), gp.longitude(), gp.height_reference_surface());
  ImageCoordinate ic2;
  double eps = 1e-3;
  ic2 = rpc.image_coordinate(gp.latitude() + eps, gp.longitude(),
                             gp.height_reference_surface());
  BOOST_CHECK_CLOSE(ic_jac(0, 0), (ic2.line - ic_expect.line) / eps, 1.0);
  BOOST_CHECK_CLOSE(ic_jac(1, 0), (ic2.sample - ic_expect.sample) / eps, 4.0);
  ic2 = rpc.image_coordinate(gp.latitude(), gp.longitude() + eps,
                             gp.height_reference_surface());
  BOOST_CHECK_CLOSE(ic_jac(0, 1), (ic2.line - ic_expect.line) / eps, 1.5);
  BOOST_CHECK_CLOSE(ic_jac(1, 1), (ic2.sample - ic_expect.sample) / eps, 1.0);
  ic2 = rpc.image_coordinate(gp.latitude(), gp.longitude(),
                             gp.height_reference_surface() + 10);
  BOOST_CHECK_CLOSE(ic_jac(0, 2), (ic2.line - ic_expect.line) / 10, 1.0);
  BOOST_CHECK_CLOSE(ic_jac(1, 2), (ic2.sample - ic_expect.sample) / 10, 1.0);
  blitz::Array<double, 1> lat(1), lon(1), height(1);
  lat = 35.8750924856;
  lon = 44.8388258608;
  height = 1017;
  blitz::Array<double, 2> r = rpc.image_coordinate(lat, lon, height);
  BOOST_CHECK_CLOSE(r(0, 0), ic_expect.line, 1e-4);
  BOOST_CHECK_CLOSE(r(1, 0), ic_expect.sample, 2e-3);
  std::shared_ptr<GroundCoordinate> gcalc =
      rpc.ground_coordinate(ic_expect, 1017);
  BOOST_CHECK(distance(*gcalc, gp) < 0.1);
  SimpleDem dem(1017);
  std::shared_ptr<GroundCoordinate> gcalc2 =
      rpc.ground_coordinate(ic_expect, dem);
  BOOST_CHECK(distance(*gcalc2, gp) < 0.1);

  //-----------------------------------------------------------------------
  // Test fit function.
  //-----------------------------------------------------------------------

  std::vector<std::shared_ptr<GroundCoordinate>> gc;
  std::vector<ImageCoordinate> ic;
  std::vector<double> line_sigma;
  std::vector<double> sample_sigma;
  for(int i = 0; i < 20; ++i)
    for(int j = 0; j < 20; ++j) {
      double lat_f = 35.8399968 + i * (35.8819 - 35.8399968) / 20;
      double lon_f = 44.8264539 + j * (45.0770183 - 44.8264539) / 20;
      double height_f = 1017 + (lon_f - 45.0770183) * 1000;
      gc.push_back(std::shared_ptr<GroundCoordinate>(
          new Geodetic(lat_f, lon_f, height_f)));
      ic.push_back(rpc.image_coordinate(*gc.back()));
      line_sigma.push_back(0.1);
      sample_sigma.push_back(0.1);
    }
  Rpc rpc2(rpc);
  for(std::size_t i = 0; i < 3; ++i) {
    rpc2.line_numerator[i] = 0;
    rpc2.fit_line_numerator[i] = true;
    rpc2.sample_numerator[i] = 0;
    rpc2.fit_sample_numerator[i] = true;
  }
  std::set<int> blunder;
  rpc2.fit(gc, ic, line_sigma, sample_sigma, blunder);
  for(std::size_t i = 0; i < 3; ++i) {
    BOOST_CHECK_CLOSE(rpc2.line_numerator[i], rpc.line_numerator[i], 0.1);
    BOOST_CHECK_CLOSE(rpc2.sample_numerator[i], rpc.sample_numerator[i], 0.1);
  }
  eps = 1e-4;
  blitz::Array<double, 2> jac = rpc2.image_coordinate_jac_parm(gp);
  ImageCoordinate ic0 = rpc2.image_coordinate(gp);
  for(int i = 0; i < 3; ++i) {
    rpc2.line_numerator[static_cast<std::size_t>(i)] += eps;
    rpc2.sample_numerator[static_cast<std::size_t>(i)] += eps;
    ImageCoordinate ic2_p = rpc2.image_coordinate(gp);
    BOOST_CHECK_CLOSE((ic2_p.line - ic0.line) / eps, jac(0, i), 1e-2);
    BOOST_CHECK_CLOSE((ic2_p.sample - ic0.sample) / eps, jac(1, 3 + i), 1e-2);
    rpc2.line_numerator[static_cast<std::size_t>(i)] -= eps;
    rpc2.sample_numerator[static_cast<std::size_t>(i)] -= eps;
  }

  //-----------------------------------------------------------------------
  // Test fit_all function.
  //-----------------------------------------------------------------------

  std::vector<double> line, sample, latitude, longitude, h2;
  for(int i = 0; i < 20; ++i)
    for(int j = 0; j < 20; ++j) {
      double lat_f = 35.8399968 + i * (35.8819 - 35.8399968) / 20;
      double lon_f = 44.8264539 + j * (45.0770183 - 44.8264539) / 20;
      for(int h = 0; h < 2000; h += 100) {
        latitude.push_back(lat_f);
        longitude.push_back(lon_f);
        h2.push_back(h);
        ImageCoordinate ic_h = rpc.image_coordinate(Geodetic(lat_f, lon_f, h));
        line.push_back(ic_h.line);
        sample.push_back(ic_h.sample);
      }
    }
  Rpc rpc3(rpc);
  for(int i = 0; i < 20; ++i) {
    rpc3.line_numerator[static_cast<std::size_t>(i)] = 0;
    rpc3.sample_numerator[static_cast<std::size_t>(i)] = 0;
    if(i > 1) {
      rpc3.line_denominator[static_cast<std::size_t>(i)] = 0;
      rpc3.sample_denominator[static_cast<std::size_t>(i)] = 0;
    }
  }
  rpc3.fit_all(line, sample, latitude, longitude, h2);
  // The fit regularizes the denominator (decision D5), so the coefficients
  // aren't recovered exactly (the smallest, about 1e-8, are a few percent
  // off; they were within 0.2%), but the RPC is, to well within the
  // regularization's tolerance (0.01 pixel), between the fit points too.
  for(int i = 0; i < 11; ++i)
    for(int j = 0; j < 12; ++j)
      for(double h : {50.0, 1017.0, 1890.0}) {
        double lat_f = 35.841 + 0.0037 * i;
        double lon_f = 44.83 + 0.0213 * j;
        ImageCoordinate ic_true =
            rpc.image_coordinate(Geodetic(lat_f, lon_f, h));
        ImageCoordinate ic_fit =
            rpc3.image_coordinate(Geodetic(lat_f, lon_f, h));
        BOOST_CHECK_SMALL(ic_fit.line - ic_true.line, 0.01);
        BOOST_CHECK_SMALL(ic_fit.sample - ic_true.sample, 0.01);
      }
  for(std::size_t i = 0; i < 20; ++i) {
    BOOST_CHECK_SMALL(rpc3.line_numerator[i] - rpc.line_numerator[i], 1e-3);
    BOOST_CHECK_SMALL(rpc3.sample_numerator[i] - rpc.sample_numerator[i], 1e-3);
    BOOST_CHECK_SMALL(rpc3.line_denominator[i] - rpc.line_denominator[i], 1e-3);
    BOOST_CHECK_SMALL(rpc3.sample_denominator[i] - rpc.sample_denominator[i],
                      1e-3);
  }

  //-----------------------------------------------------------------------
  /// Test A type.
  //-----------------------------------------------------------------------

  Rpc rpc4 = rpc.rpc_type_a();
  r = rpc4.image_coordinate(lat, lon, height);
  BOOST_CHECK_CLOSE(r(0, 0), ic_expect.line, 1e-4);
  BOOST_CHECK_CLOSE(r(1, 0), ic_expect.sample, 2e-3);
  Rpc rpc5 = rpc4.rpc_type_b();
  for(std::size_t i = 0; i < 20; ++i) {
    BOOST_CHECK_CLOSE(rpc5.line_numerator[i], rpc.line_numerator[i], 1e-3);
    BOOST_CHECK_CLOSE(rpc5.sample_numerator[i], rpc.sample_numerator[i], 1e-4);
    BOOST_CHECK_CLOSE(rpc5.line_denominator[i], rpc.line_denominator[i], 1e-4);
    BOOST_CHECK_CLOSE(rpc5.sample_denominator[i], rpc.sample_denominator[i],
                      1e-3);
  }
}

BOOST_AUTO_TEST_CASE(inverse_fails)
{
  return; // Don't normally run this, it depends on data we don't
          // normally have

  // This was an inverse test case that failed to calculate
  // ground_coordinate. Extract this out so we can look at this in
  // more detail and see what it is going on here.

  Rpc local_rpc;
  local_rpc.error_bias = 0;
  local_rpc.error_random = 0;
  local_rpc.rpc_type = Rpc::RPC_B;
  local_rpc.line_offset = 23669;
  local_rpc.line_scale = 23670;
  local_rpc.sample_offset = 17589;
  local_rpc.sample_scale = 17590;
  local_rpc.longitude_offset = -117.887;
  ;
  local_rpc.longitude_scale = 0.1149;
  local_rpc.latitude_offset = 34.1027;
  local_rpc.latitude_scale = 0.1458;
  local_rpc.height_offset = 705;
  local_rpc.height_scale = 656;
  std::array<double, 20> t1 = {
      {-0.00838895,  0.0922011,    -1.11169,     -0.0195271,  0.000288563,
       4.28151e-05,  -0.000172025, -0.000233032, 0.00767244,  -3.24008e-06,
       -2.31889e-07, -1.52355e-06, -2.10979e-05, -2.0696e-06, 2.20435e-05,
       4.27367e-05,  2.49598e-05,  2.81582e-07,  2.75618e-06, 4.41884e-07}};
  local_rpc.line_numerator = t1;
  std::array<double, 20> t2 = {{1,
                                0.00111794,
                                -0.000852869,
                                -0.000359327,
                                -2.47099e-05,
                                8.88349e-07,
                                4.48492e-06,
                                -9.51672e-06,
                                7.1117e-05,
                                -2.2577e-05,
                                -6.84602e-07,
                                -9.23611e-08,
                                -1.9514e-05,
                                -4.87803e-08,
                                1.52217e-06,
                                7.75716e-05,
                                -6.56811e-08,
                                3.98379e-08,
                                4.15723e-06,
                                1.45924e-08}};
  local_rpc.line_denominator = t2;
  std::array<double, 20> t3 = {
      {0.00983618,   1.02525,      -0.0031443,   0.0187995,    -0.00309236,
       0.000475726,  -0.000251547, -0.00792802,  2.17018e-05,  4.9027e-06,
       1.53072e-06,  2.79616e-05,  -8.35535e-05, -1.97936e-05, 8.50012e-05,
       -2.63949e-05, -2.02596e-07, -7.59024e-06, -1.04969e-06, -3.69081e-07}};
  local_rpc.sample_numerator = t3;
  std::array<double, 20> t4 = {{1,
                                -0.00195409,
                                0.00320623,
                                -0.000673322,
                                -5.13971e-05,
                                4.2353e-06,
                                3.27826e-06,
                                6.80956e-06,
                                6.86083e-05,
                                -1.99026e-05,
                                -2.03299e-07,
                                -4.49819e-08,
                                -9.30909e-07,
                                -1.02235e-07,
                                1.24731e-06,
                                2.11734e-07,
                                -1.23425e-07,
                                -5.28526e-08,
                                3.22005e-07,
                                2.41005e-08}};
  local_rpc.sample_denominator = t4;
  SrtmDem dem;
  SimpleDem dem2;
  ImageCoordinate ic(12300.07480763955, 11274.740393180751);
  std::shared_ptr<GroundCoordinate> g2 = local_rpc.ground_coordinate(ic, dem2);
  std::shared_ptr<GroundCoordinate> g = local_rpc.ground_coordinate(ic, dem);
}

BOOST_AUTO_TEST_CASE(inverse_fails2)
{
  return; // Don't normally run this, since it depends on data that
          // we normally don't have.

  // Another inverse that fails. This depends on test data that we
  // don't normally have available, so this will not normally be run.
  // But have this in place so we can investigate what is going on
  // here.

  VicarLiteRasterImage f("/home/smyth/Local/ShivaEndToEnd/syria1/pre_pan.img");
  Rpc local_rpc = f.rpc();
  std::shared_ptr<DemMapInfo> dem1(
      new VicarLiteDem("/raid10/sba_gold/syria1/syria1_dem.hlf"));
  DemMapInfoOffset dem(dem1, 20.5801);
  ImageCoordinate ic(8862, 14383);
  std::shared_ptr<GroundCoordinate> g = local_rpc.ground_coordinate(ic, dem);
  ImageCoordinate ic2 = local_rpc.image_coordinate(*g);
  BOOST_CHECK_CLOSE(ic.line, ic2.line, 1e-4);
  BOOST_CHECK_CLOSE(ic.sample, ic2.sample, 1e-4);
}

// Grid of ground points covering the area of the fixture RPC, with a
// height that varies with position.
namespace {
void rpc_test_points(const Rpc& R,
                     std::vector<std::shared_ptr<GroundCoordinate>>& gc,
                     std::vector<ImageCoordinate>& ic, int n = 7)
{
  for(int i = 0; i < n; ++i)
    for(int j = 0; j < n; ++j)
      for(int k = 0; k < 5; ++k) {
        double lat = 35.8399968 + (35.8819 - 35.8399968) * i / (n - 1);
        double lon = 44.8264539 + (45.0770183 - 44.8264539) * j / (n - 1);
        double height = 1017 + 300 * (k - 2);
        gc.emplace_back(std::make_shared<Geodetic>(lat, lon, height));
        ic.push_back(R.image_coordinate(*gc.back()));
      }
}
} // namespace

BOOST_AUTO_TEST_CASE(fit_recovers_known_rpc)
{
  std::vector<std::shared_ptr<GroundCoordinate>> gc;
  std::vector<ImageCoordinate> ic;
  rpc_test_points(rpc, gc, ic);
  std::vector<double> sig(gc.size(), 0.1);
  // Perturb all the numerator coefficients, fit everything. Given
  // the exact denominator this is a linear problem, so we recover the
  // original coefficients.
  Rpc r2(rpc);
  for(int i = 0; i < 20; ++i) {
    r2.line_numerator[static_cast<std::size_t>(i)] +=
        1e-3 * (i + 1) * (i % 2 ? 1 : -1);
    r2.sample_numerator[static_cast<std::size_t>(i)] -=
        1e-3 * (i + 1) * (i % 3 ? 1 : -1);
    r2.fit_line_numerator[static_cast<std::size_t>(i)] = true;
    r2.fit_sample_numerator[static_cast<std::size_t>(i)] = true;
  }
  std::set<int> blunder;
  r2.fit(gc, ic, sig, sig, blunder, 3, 0.8, false);
  BOOST_CHECK(blunder.empty());
  for(size_t i = 0; i < gc.size(); ++i) {
    ImageCoordinate icr = r2.image_coordinate(*gc[i]);
    BOOST_CHECK_SMALL(icr.line - ic[i].line, 1e-3);
    BOOST_CHECK_SMALL(icr.sample - ic[i].sample, 1e-3);
  }
  // Points that weren't used in the fit (the coefficients themselves are
  // strongly correlated so we compare the resulting image coordinates)
  for(double lat : {35.85, 35.87})
    for(double lon : {44.9, 45.0}) {
      Geodetic g(lat, lon, 1000 + 40 * (lon - 44.9));
      ImageCoordinate i1 = rpc.image_coordinate(g);
      ImageCoordinate i2 = r2.image_coordinate(g);
      BOOST_CHECK_SMALL(i1.line - i2.line, 0.05);
      BOOST_CHECK_SMALL(i1.sample - i2.sample, 0.05);
    }
  // Only the parameters flagged are changed
  Rpc r3(rpc);
  for(int i = 0; i < 20; ++i) {
    r3.fit_line_numerator[static_cast<std::size_t>(i)] = (i == 0);
    r3.fit_sample_numerator[static_cast<std::size_t>(i)] = (i == 0 || i == 3);
  }
  r3.line_numerator[0] += 0.002;
  r3.sample_numerator[0] -= 0.003;
  r3.sample_numerator[3] += 0.001;
  r3.line_numerator[1] += 0.001; // Not flagged, so stays wrong
  r3.fit(gc, ic, sig, sig, blunder, 3, 0.8, false);
  BOOST_CHECK_EQUAL(r3.line_numerator[1], rpc.line_numerator[1] + 0.001);
  BOOST_CHECK(fabs(r3.line_numerator[0] - rpc.line_numerator[0]) < 2e-3);
  BOOST_CHECK(fabs(r3.line_numerator[0] - rpc.line_numerator[0]) > 1e-6);
  // Only line parameters flagged: the sample part of the Jacobian is
  // empty (an empty Range used to abort in a Blitz debug build).
  Rpc r4(rpc);
  for(int i = 0; i < 20; ++i) {
    r4.fit_line_numerator[static_cast<std::size_t>(i)] = (i == 0);
    r4.fit_sample_numerator[static_cast<std::size_t>(i)] = false;
  }
  blitz::Array<double, 2> jac = r4.image_coordinate_jac_parm(*gc[0]);
  BOOST_CHECK_EQUAL(jac.rows(), 2);
  BOOST_CHECK_EQUAL(jac.cols(), 1);
  BOOST_CHECK(jac(0, 0) != 0);
}

BOOST_AUTO_TEST_CASE(fit_blunder_detection)
{
  std::vector<std::shared_ptr<GroundCoordinate>> gc;
  std::vector<ImageCoordinate> ic;
  rpc_test_points(rpc, gc, ic);
  std::vector<double> sig(gc.size(), 0.1);
  // Small deterministic "noise" plus 2 gross errors.
  for(size_t i = 0; i < ic.size(); ++i) {
    ic[i].line += 0.05 * sin(1.3 * static_cast<double>(i));
    ic[i].sample += 0.05 * cos(2.1 * static_cast<double>(i));
  }
  std::set<int> truth = {7, 150};
  for(int b : truth) {
    ic[static_cast<std::size_t>(b)].line += 30;
    ic[static_cast<std::size_t>(b)].sample -= 25;
  }
  for(double chisq_thresh : {0.8, 1.0}) {
    Rpc r2(rpc);
    for(std::size_t i = 0; i < 20; ++i) {
      r2.fit_line_numerator[i] = true;
      r2.fit_sample_numerator[i] = true;
    }
    std::set<int> blunder;
    r2.fit(gc, ic, sig, sig, blunder, 3, chisq_thresh, true);
    for(int b : truth)
      BOOST_CHECK_MESSAGE(blunder.count(b) == 1,
                          "Blunder " << b << " not found, thresh "
                                     << chisq_thresh);
    // The blunders are removed, so the fit is close to the truth for
    // the other points
    double maxd = 0;
    for(size_t i = 0; i < gc.size(); ++i)
      if(!truth.contains(static_cast<int>(i))) {
        ImageCoordinate icr = r2.image_coordinate(*gc[i]);
        maxd = std::max(maxd, fabs(icr.line - ic[i].line));
        maxd = std::max(maxd, fabs(icr.sample - ic[i].sample));
      }
    BOOST_CHECK(maxd < 0.3);
  }
  // Without blunder detection the blunders spoil the solution
  Rpc r4(rpc);
  for(std::size_t i = 0; i < 20; ++i) {
    r4.fit_line_numerator[i] = true;
    r4.fit_sample_numerator[i] = true;
  }
  std::set<int> blunder;
  r4.fit(gc, ic, sig, sig, blunder, 3, 0.8, false);
  BOOST_CHECK(blunder.empty());
  double maxd4 = 0;
  for(size_t i = 0; i < gc.size(); ++i)
    if(!truth.contains(static_cast<int>(i))) {
      ImageCoordinate icr = r4.image_coordinate(*gc[i]);
      maxd4 = std::max(maxd4, fabs(icr.line - ic[i].line));
      maxd4 = std::max(maxd4, fabs(icr.sample - ic[i].sample));
    }
  BOOST_CHECK(maxd4 > 0.3);
}

BOOST_AUTO_TEST_CASE(fit_failures)
{
  std::vector<std::shared_ptr<GroundCoordinate>> gc;
  std::vector<ImageCoordinate> ic;
  rpc_test_points(rpc, gc, ic, 2);
  std::vector<double> sig(gc.size(), 0.1);
  std::vector<double> sig_short(gc.size() - 1, 0.1);
  std::set<int> blunder;
  Rpc r(rpc);
  r.fit_line_numerator[0] = true;
  r.fit_sample_numerator[0] = true;
  BOOST_CHECK_THROW(r.fit(gc, ic, sig_short, sig, blunder), Exception);
  BOOST_CHECK_THROW(r.fit(gc, ic, sig, sig_short, blunder), Exception);
  std::vector<ImageCoordinate> ic_short(ic.begin(), ic.end() - 1);
  BOOST_CHECK_THROW(r.fit(gc, ic_short, sig, sig, blunder), Exception);
  // Nothing flagged to fit
  Rpc r2(rpc);
  for(std::size_t i = 0; i < 20; ++i) {
    r2.fit_line_numerator[i] = false;
    r2.fit_sample_numerator[i] = false;
  }
  BOOST_CHECK_THROW(r2.fit(gc, ic, sig, sig, blunder), Exception);
  r2.fit_line_numerator[0] = true;
  BOOST_CHECK_THROW(r2.fit(gc, ic, sig, sig, blunder), Exception);
  BOOST_CHECK_THROW(r2.fit_coarse(gc, ic_short), Exception);
  // fit_all with mismatched sizes
  std::vector<double> a(5, 0.0), b(4, 0.0);
  BOOST_CHECK_THROW(r2.fit_all(a, a, a, a, b), Exception);
  BOOST_CHECK_THROW(r2.fit_all(b, a, a, a, a), Exception);
}

BOOST_AUTO_TEST_CASE(fit_coarse_test)
{
  std::vector<std::shared_ptr<GroundCoordinate>> gc;
  std::vector<ImageCoordinate> ic;
  rpc_test_points(rpc, gc, ic, 3);
  Rpc r2(rpc);
  r2.line_offset += 12.5;
  r2.sample_offset -= 7.25;
  r2.fit_coarse(gc, ic);
  BOOST_CHECK_CLOSE(r2.line_offset, rpc.line_offset, 1e-8);
  BOOST_CHECK_CLOSE(r2.sample_offset, rpc.sample_offset, 1e-8);
  // The scale and polynomial are not modified
  BOOST_CHECK_EQUAL(r2.line_scale, rpc.line_scale);
  BOOST_CHECK_EQUAL(r2.line_numerator[3], rpc.line_numerator[3]);
}

BOOST_AUTO_TEST_CASE(jacobians)
{
  // image_coordinate_jac against central differences, for both RPC types
  for(int type = 0; type < 2; ++type) {
    Rpc r = (type == 0 ? rpc : rpc.rpc_type_a());
    double lat = gp.latitude(), lon = gp.longitude(), h = 1100;
    blitz::Array<double, 2> jac = r.image_coordinate_jac(lat, lon, h);
    std::array<double, 3> step = {1e-6, 1e-6, 1.0};
    std::array<double, 3> base = {lat, lon, h};
    for(int k = 0; k < 3; ++k) {
      std::array<double, 3> p = {base[0], base[1], base[2]};
      std::array<double, 3> m = {base[0], base[1], base[2]};
      p[static_cast<std::size_t>(k)] += step[static_cast<std::size_t>(k)];
      m[static_cast<std::size_t>(k)] -= step[static_cast<std::size_t>(k)];
      ImageCoordinate ip = r.image_coordinate(p[0], p[1], p[2]);
      ImageCoordinate im = r.image_coordinate(m[0], m[1], m[2]);
      double fl = (ip.line - im.line) / (2 * step[static_cast<std::size_t>(k)]);
      double fs =
          (ip.sample - im.sample) / (2 * step[static_cast<std::size_t>(k)]);
      BOOST_CHECK_SMALL(jac(0, k) - fl, 1e-5 * (1 + fabs(fl)));
      BOOST_CHECK_SMALL(jac(1, k) - fs, 1e-5 * (1 + fabs(fs)));
    }
    // Parameter jacobian with a subset of parameters flagged, in each
    // of the two types
    Rpc rr(r);
    for(int i = 0; i < 20; ++i) {
      rr.fit_line_numerator[static_cast<std::size_t>(i)] = (i % 3 == 0);
      rr.fit_sample_numerator[static_cast<std::size_t>(i)] =
          (i % 4 == 1 || i == 19);
    }
    int nl = 7, ns = 6; // i%3==0 for 0..18 is 7; i%4==1 -> 1,5,9,13,17 + 19
    blitz::Array<double, 2> jp = rr.image_coordinate_jac_parm(lat, lon, h);
    BOOST_CHECK_EQUAL(jp.rows(), 2);
    BOOST_CHECK_EQUAL(jp.cols(), nl + ns);
    ImageCoordinate i0 = rr.image_coordinate(lat, lon, h);
    int cl = 0, cs = nl;
    for(std::size_t i = 0; i < 20; ++i) {
      if(rr.fit_line_numerator[i]) {
        Rpc r2(rr);
        double d = 1e-6;
        r2.line_numerator[i] += d;
        ImageCoordinate i1 = r2.image_coordinate(lat, lon, h);
        BOOST_CHECK_SMALL(jp(0, cl) - (i1.line - i0.line) / d, 1e-3);
        BOOST_CHECK_SMALL(jp(1, cl), 1e-12); // line parm doesn't affect sample
        ++cl;
      }
      if(rr.fit_sample_numerator[i]) {
        Rpc r2(rr);
        double d = 1e-6;
        r2.sample_numerator[i] += d;
        ImageCoordinate i1 = r2.image_coordinate(lat, lon, h);
        BOOST_CHECK_SMALL(jp(1, cs) - (i1.sample - i0.sample) / d, 1e-3);
        BOOST_CHECK_SMALL(jp(0, cs), 1e-12);
        ++cs;
      }
    }
    BOOST_CHECK_EQUAL(cl, nl);
    BOOST_CHECK_EQUAL(cs, nl + ns);
    // Same via the GroundCoordinate overloads
    Geodetic g(lat, lon, h);
    blitz::Array<double, 2> jp2 = rr.image_coordinate_jac_parm(g);
    BOOST_CHECK_MATRIX_CLOSE_TOL(jp2, jp, 1e-9);
  }
}

BOOST_AUTO_TEST_CASE(type_a_b_equivalence)
{
  Rpc ra = rpc.rpc_type_a();
  BOOST_CHECK(ra.rpc_type == Rpc::RPC_A);
  // Conversion of an already converted RPC is a copy.
  Rpc ra2 = ra.rpc_type_a();
  for(std::size_t i = 0; i < 20; ++i)
    BOOST_CHECK_EQUAL(ra2.line_numerator[i], ra.line_numerator[i]);
  Rpc rb = rpc.rpc_type_b();
  for(std::size_t i = 0; i < 20; ++i)
    BOOST_CHECK_EQUAL(rb.sample_denominator[i], rpc.sample_denominator[i]);
  // The two types give the same image coordinates at a set of points.
  for(double dh : {-200.0, 0.0, 300.0})
    for(double dlat : {-0.01, 0.0, 0.015})
      for(double dlon : {-0.1, 0.0, 0.12}) {
        ImageCoordinate i1 = rpc.image_coordinate(
            gp.latitude() + dlat, gp.longitude() + dlon, 1017 + dh);
        ImageCoordinate i2 = ra.image_coordinate(
            gp.latitude() + dlat, gp.longitude() + dlon, 1017 + dh);
        BOOST_CHECK_SMALL(i1.line - i2.line, 1e-8);
        BOOST_CHECK_SMALL(i1.sample - i2.sample, 1e-8);
      }
  // Type A ground_coordinate round trip
  std::shared_ptr<GroundCoordinate> g =
      ra.ground_coordinate(ImageCoordinate(1000, 1000), 1017);
  BOOST_CHECK(distance(*g, gp) < 0.1);
}

BOOST_AUTO_TEST_CASE(invalid_rpc)
{
  Rpc r(rpc);
  r.line_denominator[0] = 2.0;
  BOOST_CHECK_THROW(r.image_coordinate(gp), Exception);
  BOOST_CHECK_THROW(r.image_coordinate_jac(35.0, 45.0, 1000), Exception);
  BOOST_CHECK_THROW(r.rpc_type_a(), Exception);
  BOOST_CHECK_THROW(r.rpc_type_b(), Exception);
  blitz::Array<double, 1> a(1);
  a = 35.0;
  BOOST_CHECK_THROW(r.image_coordinate(a, a, a), Exception);
  Rpc r2(rpc);
  r2.sample_denominator[0] = 0.5;
  BOOST_CHECK_THROW(r2.image_coordinate(gp), Exception);
  Rpc r3(rpc);
  r3.rpc_type = static_cast<Rpc::RpcType>(5);
  BOOST_CHECK_THROW(r3.image_coordinate(gp), Exception);
  // The default Rpc isn't valid (denominator not set to 1)
  Rpc r4;
  BOOST_CHECK_THROW(r4.image_coordinate(gp), Exception);
}

BOOST_AUTO_TEST_CASE(ground_coordinate_round_trip)
{
  // Dem that isn't a SimpleDem, so we use the general intersection.
  // Height varies with longitude at 200 m per degree.
  GeodeticConverter conv;
  MapInfo mi(std::make_shared<GeodeticConverter>(), 44.7, 35.95, 45.2, 35.75,
             101, 41);
  MemoryDem dem(std::make_shared<SimpleDatum>(), mi);
  for(int i = 0; i < 41; ++i)
    for(int j = 0; j < 101; ++j)
      dem.elevation_data(i, j) = 1000 + 200 * (44.7 + j * 0.005 - 44.9);
  // Constant height, all points
  for(double lat : {35.845, 35.86, 35.878})
    for(double lon : {44.84, 44.95, 45.05})
      for(double h : {900.0, 1017.0, 1300.0}) {
        ImageCoordinate ic = rpc.image_coordinate(lat, lon, h);
        std::shared_ptr<GroundCoordinate> g = rpc.ground_coordinate(ic, h);
        BOOST_CHECK_SMALL(g->latitude() - lat, 1e-4);
        BOOST_CHECK_SMALL(g->longitude() - lon, 1e-4);
        BOOST_CHECK_SMALL(g->height_reference_surface() - h, 1e-6);
        // 0.01 pixel, as ground_coordinate says (finding 39: it stopped at
        // 0.1)
        ImageCoordinate ic2 = rpc.image_coordinate(*g);
        BOOST_CHECK_SMALL(ic2.line - ic.line, 0.01);
        BOOST_CHECK_SMALL(ic2.sample - ic.sample, 0.01);
      }
  // Through a Dem
  for(double lat : {35.845, 35.86, 35.878})
    for(double lon : {44.84, 44.95, 45.05}) {
      double h = 1000 + 200 * (lon - 44.9);
      ImageCoordinate ic = rpc.image_coordinate(lat, lon, h);
      std::shared_ptr<GroundCoordinate> g = rpc.ground_coordinate(ic, dem);
      BOOST_CHECK_SMALL(g->latitude() - lat, 2e-5);
      BOOST_CHECK_SMALL(g->longitude() - lon, 2e-5);
      BOOST_CHECK_SMALL(g->height_reference_surface() - h, 1.0);
      ImageCoordinate ic2 = rpc.image_coordinate(*g);
      BOOST_CHECK_SMALL(ic2.line - ic.line, 0.1);
      BOOST_CHECK_SMALL(ic2.sample - ic.sample, 0.1);
    }
  // resolution_meter: one pixel is some meters on the ground. The
  // RPC spans a few km (0.04 degree in latitude) in about 6000 lines,
  // so we are looking at a pixel on the order of a meter.
  SimpleDem sdem(1017);
  double res = rpc.resolution_meter(sdem);
  BOOST_CHECK(res > 0.2 && res < 5);
  GeodeticConverter c2;
  std::shared_ptr<GroundCoordinate> g1 = rpc.ground_coordinate(
      ImageCoordinate(rpc.line_offset, rpc.sample_offset), 1017.0);
  std::shared_ptr<GroundCoordinate> g2 = rpc.ground_coordinate(
      ImageCoordinate(rpc.line_offset + 1, rpc.sample_offset), 1017.0);
  std::shared_ptr<GroundCoordinate> g3 = rpc.ground_coordinate(
      ImageCoordinate(rpc.line_offset, rpc.sample_offset + 1), 1017.0);
  BOOST_CHECK_CLOSE(res, std::max(distance(*g1, *g2), distance(*g1, *g3)), 0.1);
}

BOOST_AUTO_TEST_CASE(array_image_coordinate)
{
  // 2D version of the vectorized image_coordinate agrees with scalar.
  blitz::Array<double, 2> lat(3, 4), lon(3, 4), h(3, 4);
  for(int i = 0; i < 3; ++i)
    for(int j = 0; j < 4; ++j) {
      lat(i, j) = 35.84 + 0.01 * i;
      lon(i, j) = 44.9 + 0.05 * j;
      h(i, j) = 900 + 50 * i + 20 * j;
    }
  blitz::Array<double, 3> r = rpc.image_coordinate(lat, lon, h);
  BOOST_CHECK_EQUAL(r.extent(0), 2);
  BOOST_CHECK_EQUAL(r.extent(1), 3);
  BOOST_CHECK_EQUAL(r.extent(2), 4);
  for(int i = 0; i < 3; ++i)
    for(int j = 0; j < 4; ++j) {
      ImageCoordinate ic = rpc.image_coordinate(lat(i, j), lon(i, j), h(i, j));
      BOOST_CHECK_SMALL(r(0, i, j) - ic.line, 1e-8);
      BOOST_CHECK_SMALL(r(1, i, j) - ic.sample, 1e-8);
    }
}

BOOST_AUTO_TEST_CASE(rpc_project_test)
{
  // Image is a ramp in line and sample, so the projected image should
  // have the RPC line and sample of each map pixel as its value.
  MemoryRasterImage img(3000, 15000);
  for(int i = 0; i < 3000; ++i)
    for(int j = 0; j < 15000; ++j)
      img.data()(i, j) = (i + 1) * 3 + j / 10;
  MapInfo mi(std::make_shared<GeodeticConverter>(), 44.9, 35.88, 44.95, 35.84,
             5, 4);
  MemoryRasterImage res(mi);
  res.data() = -1;
  SimpleDem dem(1017);
  rpc.rpc_project(res, img, dem);
  int nvalid = 0;
  for(int i = 0; i < 4; ++i)
    for(int j = 0; j < 5; ++j) {
      std::shared_ptr<GroundCoordinate> g = mi.ground_coordinate(j, i);
      ImageCoordinate ic =
          rpc.image_coordinate(g->latitude(), g->longitude(), 1017);
      if(ic.line > 0 && ic.line < 2999 && ic.sample > 0 && ic.sample < 14999) {
        ++nvalid;
        // Value is the int truncation of the interpolated ramp
        double expect = (ic.line + 1) * 3 + ic.sample / 10;
        BOOST_CHECK(res.data()(i, j) >= static_cast<int>(expect) - 2 &&
                    res.data()(i, j) <= static_cast<int>(expect) + 1);
      } else
        BOOST_CHECK_EQUAL(res.data()(i, j), -1);
    }
  BOOST_CHECK(nvalid > 5);
  // A line/sample scale of 2 means the lookup uses half the line/sample
  MemoryRasterImage res2(mi);
  res2.data() = -1;
  rpc.rpc_project(res2, img, dem, 2.0, 2.0);
  int ndiff = 0;
  for(int i = 0; i < 4; ++i)
    for(int j = 0; j < 5; ++j)
      if(res2.data()(i, j) != res.data()(i, j))
        ++ndiff;
  BOOST_CHECK(ndiff > 0);
}

BOOST_AUTO_TEST_CASE(planet_rpc)
{
  Rpc r(rpc);
  BOOST_CHECK_EQUAL(r.naif_code(), Geodetic::EARTH_NAIF_CODE);
  r.naif_code(499); // Mars
  BOOST_CHECK_EQUAL(r.naif_code(), 499);
  BOOST_CHECK(r.coordinate_converter);
  // Back to Earth removes the converter
  r.naif_code(Geodetic::EARTH_NAIF_CODE);
  BOOST_CHECK(!r.coordinate_converter);
  BOOST_CHECK_EQUAL(r.naif_code(), Geodetic::EARTH_NAIF_CODE);
  // Using the planet code we get planet coordinates out.
  r.naif_code(499);
  std::shared_ptr<GroundCoordinate> g =
      r.ground_coordinate(ImageCoordinate(1000, 1000), 1017.0);
  BOOST_CHECK(!dynamic_cast<Geodetic*>(g.get()));
  BOOST_CHECK_SMALL(g->latitude() - gp.latitude(), 1e-3);
  BOOST_CHECK_SMALL(g->longitude() - gp.longitude(), 1e-3);
  BOOST_CHECK(r.print_to_string().contains("Planet:           MARS"));
  BOOST_CHECK(rpc.print_to_string().contains("Planet:           EARTH"));
}

BOOST_AUTO_TEST_CASE(generate_rpc_empty_image)
{
  // Finding 210: an ImageGroundConnection without an image (size 0 x 0)
  // gave "linear_least_squares was given a NaN or infinite value"
  RpcImageGroundConnection igc(rpc, std::make_shared<SimpleDem>(),
                               std::shared_ptr<RasterImage>());
  BOOST_CHECK_EQUAL(igc.number_line(), 0);
  try {
    Rpc::generate_rpc(igc, -100, 100);
    BOOST_FAIL("Should have thrown");
  } catch(const Exception& e) {
    BOOST_CHECK(std::string(e.what()).contains("nothing to fit"));
  }
}

BOOST_AUTO_TEST_CASE(generate_rpc_masked)
{
  std::shared_ptr<Camera> c(new ArgusCamera(0, 10, 0));
  Time t = Time::time_pgs(100);
  const std::shared_ptr<CartesianFixed> pos(
      new Ecr(6340038.96377099, -3153209.32145001, -371293.463374568));
  std::array<double, 3> vel = {{-7414.2, 1101.67, -7485.97}};
  boost::math::quaternion<double> qt(0.167454, 0.528917, -0.440527, -0.705791);
  std::shared_ptr<OrbitData> od(
      new QuaternionOrbitData(t + 50.0, pos, vel, qt));
  std::shared_ptr<Dem> d(new SimpleDem());
  std::shared_ptr<RasterImage> img(
      new MemoryRasterImage(c->number_line(0), c->number_sample(0)));
  OrbitDataImageGroundConnection igc(od, c, d, img);
  // Everything masked: nothing to fit
  std::shared_ptr<RasterImage> mimg(
      new MemoryRasterImage(c->number_line(0), c->number_sample(0), 0));
  igc.image_mask(std::make_shared<ImageMaskImage>(mimg, 0));
  BOOST_CHECK_THROW(Rpc::generate_rpc(igc, -100, 100, 5, 5, 3, true),
                    Exception);
  // Not skipping masked points the mask is ignored (a coarse 5 x 5 x 3
  // fit of this wide field camera, 1.3e3 pixels off: no maximum error,
  // this checks the offsets and scales)
  Rpc r =
      Rpc::generate_rpc(igc, -100, 100, 5, 5, 3, false, false, std::nullopt);
  BOOST_CHECK(r.line_scale > 0);
  // Offsets and scales are set as whole numbers (NITF convention)
  BOOST_CHECK_EQUAL(r.height_offset, 0);
  BOOST_CHECK_EQUAL(r.height_scale, 100);
  BOOST_CHECK_EQUAL(r.line_offset, floor(igc.number_line() / 2.0 + 0.5));
  BOOST_CHECK_EQUAL(r.sample_scale, floor(igc.number_sample() / 2.0 + 0.5));
  // Half the image masked: still works, and can be evaluated
  // everywhere in the unmasked half.
  for(int i = 0; i < mimg->number_line(); ++i)
    for(int j = 0; j < mimg->number_sample(); ++j)
      mimg->write(i, j, j < mimg->number_sample() / 2 ? 0 : 1);
  Rpc r2 = Rpc::generate_rpc(igc, -100, 100, 12, 12, 6, true);
  ImageCoordinate ic(c->number_line(0) / 2, c->number_sample(0) * 3 / 4);
  std::shared_ptr<GroundCoordinate> g = igc.ground_coordinate(ic);
  ImageCoordinate icr = r2.image_coordinate(*g);
  BOOST_CHECK_SMALL(icr.line - ic.line, 0.1);
  BOOST_CHECK_SMALL(icr.sample - ic.sample, 0.1);
}

// Records the points generate_rpc asks for (findings 68 and 72)
class RecordingIgc : public RpcImageGroundConnection {
public:
  // ImageGroundConnection is a virtual base, so we initialize it here
  // (an inherited constructor would leave it default constructed)
  RecordingIgc(const Rpc& R, const std::shared_ptr<Dem>& D,
               const std::shared_ptr<RasterImage>& Img)
    : ImageGroundConnection(D, Img, std::shared_ptr<RasterImageMultiBand>(),
                            "Image"),
      RpcImageGroundConnection(R, D, Img)
  {
  }
  std::shared_ptr<GroundCoordinate>
  ground_coordinate_approx_height(const ImageCoordinate& Ic,
                                  double H) const override
  {
    line.push_back(Ic.line);
    height.push_back(H);
    return RpcImageGroundConnection::ground_coordinate_approx_height(Ic, H);
  }
  mutable std::vector<double> line, height;
};

BOOST_AUTO_TEST_CASE(generate_rpc_grid)
{
  for(int nl : {39, 19, 1019}) {
    std::shared_ptr<RasterImage> img =
        std::make_shared<ConstantRasterImage>(nl, 1000, 0);
    RecordingIgc igc(rpc, std::make_shared<SimpleDem>(), img);
    BOOST_REQUIRE_EQUAL(igc.number_line(), nl);
    try {
      Rpc::generate_rpc(igc, 500, 1500);
    } catch(const Exception&) {
      // A pole is possible for these small images, we only look at the grid
    }
    std::vector<double> ln = igc.line;
    std::ranges::sort(ln);
    auto [first, last] = std::ranges::unique(ln);
    ln.erase(first, last);
    BOOST_CHECK_CLOSE(ln.back(), nl - 1, 1e-10);
    BOOST_CHECK_SMALL(ln.front(), 1e-10);
    for(std::size_t i = 1; i < ln.size(); ++i)
      BOOST_CHECK(ln[i] - ln[i - 1] <= (nl - 1) / 20.0 + 1e-9);
    BOOST_CHECK_CLOSE(*std::ranges::min_element(igc.height), 500, 1e-10);
    BOOST_CHECK_CLOSE(*std::ranges::max_element(igc.height), 1500, 1e-10);
  }
}

BOOST_AUTO_TEST_CASE(generate_rpc_regularized)
{
  // Finding 158, decision D5: a 1001 x 1001 corner of the fixture RPC
  // with heights 500 to 1500. The unregularized fit had denominators that
  // changed sign in the image (it was refused); the regularized fit has
  // none, and reproduces the connection between the fit points.
  RpcImageGroundConnection igc(
      rpc, std::make_shared<SimpleDem>(),
      std::make_shared<ConstantRasterImage>(1001, 1001, 0));
  Rpc r = Rpc::generate_rpc(igc, 500, 1500);
  double worst = 0;
  for(double h : {517.0, 1000.3, 1483.0})
    for(int i = 0; i < 22; ++i)
      for(int j = 0; j < 20; ++j) {
        double ln = 3.7 + 47.3 * i;
        double smp = 5.1 + 51.7 * j;
        ImageCoordinate ic(ln, smp);
        ImageCoordinate ic2 =
            r.image_coordinate(*igc.ground_coordinate_approx_height(ic, h));
        worst = std::max(
            {worst, std::abs(ic2.line - ln), std::abs(ic2.sample - smp)});
      }
  BOOST_CHECK(worst < 0.01);
  // The validation errors are recorded, in meters (the RPC00B fields)
  BOOST_CHECK(r.error_bias >= 0);
  BOOST_CHECK(r.error_random > 0);
  BOOST_CHECK(r.error_random < 0.01);
  // The default maximum error (1 pixel) passes (above); a tighter one
  // refuses the fit, std::nullopt turns the check off
  try {
    Rpc::generate_rpc(igc, 500, 1500, 20, 20, 20, false, false, 1e-12);
    BOOST_FAIL("Should have thrown");
  } catch(const Exception& e) {
    BOOST_CHECK(std::string(e.what()).contains("Max_error = 1e-12 pixels"));
    BOOST_CHECK(std::string(e.what()).contains("Max_error=None"));
  }
  BOOST_CHECK_NO_THROW(
      Rpc::generate_rpc(igc, 500, 1500, 20, 20, 20, false, false, 0.01));
  BOOST_CHECK_NO_THROW(Rpc::generate_rpc(igc, 500, 1500, 20, 20, 20, false,
                                         false, std::nullopt));
  // The full image of the RPC fits, and reproduces it
  RpcImageGroundConnection igc2(
      rpc, std::make_shared<SimpleDem>(),
      std::make_shared<ConstantRasterImage>(5762, 27526, 0));
  Rpc r2 = Rpc::generate_rpc(igc2, 500, 1500);
  for(double h : {500.0, 1000.0, 1500.0})
    for(double ln : {0.0, 2000.0, 5761.0})
      for(double smp : {0.0, 13000.0, 27525.0}) {
        ImageCoordinate ic(ln, smp);
        ImageCoordinate ic2 =
            r2.image_coordinate(*igc2.ground_coordinate_approx_height(ic, h));
        BOOST_CHECK_SMALL(ic2.line - ln, 0.1);
        BOOST_CHECK_SMALL(ic2.sample - smp, 0.1);
      }
}

BOOST_AUTO_TEST_CASE(fit_conditioning)
{
  // The fixture RPC's own data on a grid: the denominator is needed (a
  // real RPC), and the fit is well conditioned in the denominator
  std::vector<double> line, sample, latitude, longitude, h2;
  for(int i = 0; i <= 20; ++i)
    for(int j = 0; j <= 20; ++j)
      for(int h = 0; h < 2000; h += 100) {
        double lat = 35.8399968 + i * (35.8819 - 35.8399968) / 20;
        double lon = 44.8264539 + j * (45.0770183 - 44.8264539) / 20;
        ImageCoordinate ic = rpc.image_coordinate(Geodetic(lat, lon, h));
        latitude.push_back(lat);
        longitude.push_back(lon);
        h2.push_back(h);
        line.push_back(ic.line);
        sample.push_back(ic.sample);
      }
  auto c = rpc.fit_conditioning(line, sample, latitude, longitude, h2);
  BOOST_REQUIRE_EQUAL(c.size(), 2U);
  BOOST_CHECK_EQUAL(c[0]->singular_value_pixel().rows(), 39);
  auto cr = rpc.fit_conditioning(line, sample, latitude, longitude, h2, true);
  BOOST_CHECK_EQUAL(cr[0]->number_flat_denominator(), 0);
  BOOST_CHECK_EQUAL(cr[1]->number_flat_denominator(), 0);
  BOOST_CHECK_CLOSE(cr[0]->ridge_lambda(), 0.01 / rpc.line_scale, 1e-10);
}

BOOST_AUTO_TEST_CASE(serialize)
{
  if(!have_serialize_supported())
    return;
  std::shared_ptr<Rpc> rpc2 = std::make_shared<Rpc>(rpc);
  std::string d = serialize_write_string(rpc2);
  if(false)
    std::cerr << d;
  std::shared_ptr<Rpc> rpcr = serialize_read_string<Rpc>(d);
  BOOST_CHECK_EQUAL(rpcr->print_to_string(), rpc.print_to_string());
  BOOST_CHECK(rpcr->rpc_type == rpc.rpc_type);
  BOOST_CHECK_EQUAL(rpcr->height_scale, rpc.height_scale);
  for(std::size_t i = 0; i < 20; ++i) {
    BOOST_CHECK_EQUAL(rpcr->line_numerator[i], rpc.line_numerator[i]);
    BOOST_CHECK_EQUAL(rpcr->sample_denominator[i], rpc.sample_denominator[i]);
    BOOST_CHECK_EQUAL(rpcr->fit_line_numerator[i], rpc.fit_line_numerator[i]);
  }
  BOOST_CHECK(!rpcr->coordinate_converter);
  // A planetary RPC keeps its coordinate converter
  Rpc mars(rpc);
  mars.naif_code(499);
  mars.fit_sample_numerator[4] = true;
  std::shared_ptr<Rpc> rm = std::make_shared<Rpc>(mars);
  std::shared_ptr<Rpc> rmr =
      serialize_read_string<Rpc>(serialize_write_string(rm));
  BOOST_CHECK_EQUAL(rmr->naif_code(), 499);
  BOOST_CHECK(rmr->fit_sample_numerator[4]);
  ImageCoordinate ic1 =
      mars.image_coordinate(gp.latitude(), gp.longitude(), 1017);
  ImageCoordinate ic2 =
      rmr->image_coordinate(gp.latitude(), gp.longitude(), 1017);
  BOOST_CHECK_EQUAL(ic1.line, ic2.line);
}
BOOST_AUTO_TEST_SUITE_END()
