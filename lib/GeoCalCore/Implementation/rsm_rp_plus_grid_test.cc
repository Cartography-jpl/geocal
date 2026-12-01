#include "unit_test_support.h"
#include "rsm_rp_plus_grid.h"
#include "rsm_multi_section.h"
#include "rsm_fixture.h"
using namespace GeoCal;
using namespace blitz;

BOOST_FIXTURE_TEST_SUITE(rsm_rp_plus_grid, RsmFixture)
BOOST_AUTO_TEST_CASE(basic)
{
  RsmRpPlusGrid r(
      std::make_shared<RsmRationalPolynomial>(3, 3, 3, 3, 3, 3, 3, 3),
      std::make_shared<RsmGrid>(60, 60, 20));
  double hmin = rpc.height_offset - rpc.height_scale;
  double hmax = rpc.height_offset + rpc.height_scale;
  double lmin = 0;
  double smin = 0;
  double lmax = rpc.line_offset * 2;
  double smax = rpc.sample_offset * 2;
  GeodeticConverter local_cconv;
  r.fit(*igc, local_cconv, hmin, hmax, static_cast<int>(lmin),
        static_cast<int>(lmax), static_cast<int>(smin), static_cast<int>(smax));
  ImageCoordinate ic_expect = rpc.image_coordinate(gp);
  ImageCoordinate ic = r.image_coordinate(gp.longitude(), gp.latitude(),
                                          gp.height_reference_surface());
  BOOST_CHECK_CLOSE(ic_expect.line, ic.line, 1e-4);
  BOOST_CHECK_CLOSE(ic_expect.sample, ic.sample, 1e-4);
  blitz::Array<double, 2> jac_exp(2, 3);
  double eps = 1e-4;
  ImageCoordinate ic_x = r.image_coordinate(gp.longitude() + eps, gp.latitude(),
                                            gp.height_reference_surface());
  ImageCoordinate ic_y = r.image_coordinate(gp.longitude(), gp.latitude() + eps,
                                            gp.height_reference_surface());
  ImageCoordinate ic_z = r.image_coordinate(
      gp.longitude(), gp.latitude(), gp.height_reference_surface() + eps);
  jac_exp(0, 0) = (ic_x.line - ic.line) / eps;
  jac_exp(0, 1) = (ic_y.line - ic.line) / eps;
  jac_exp(0, 2) = (ic_z.line - ic.line) / eps;
  jac_exp(1, 0) = (ic_x.sample - ic.sample) / eps;
  jac_exp(1, 1) = (ic_y.sample - ic.sample) / eps;
  jac_exp(1, 2) = (ic_z.sample - ic.sample) / eps;
  Array<double, 2> jac = r.image_coordinate_jacobian(
      gp.longitude(), gp.latitude(), gp.height_reference_surface());
  for(int i = 0; i < jac.rows(); ++i)
    for(int j = 0; j < jac.cols(); ++j)
      BOOST_CHECK_CLOSE(jac(i, j), jac_exp(i, j), 1e-1);
}

namespace {
std::shared_ptr<RsmRpPlusGrid> make_fit(const RsmFixture& f)
{
  // Low order rational polynomial, so the grid correction is doing real work
  std::shared_ptr<RsmRpPlusGrid> r = std::make_shared<RsmRpPlusGrid>(
      std::make_shared<RsmRationalPolynomial>(1, 1, 1, 0, 0, 0, 1, 0),
      std::make_shared<RsmGrid>(30, 30, 6));
  double hmin = f.rpc.height_offset - f.rpc.height_scale;
  double hmax = f.rpc.height_offset + f.rpc.height_scale;
  GeodeticConverter cconv;
  r->fit(*f.igc, cconv, hmin, hmax, 0, static_cast<int>(f.rpc.line_offset * 2),
         0, static_cast<int>(f.rpc.sample_offset * 2));
  return r;
}
}

BOOST_AUTO_TEST_CASE(grid_improves_on_rp)
{
  std::shared_ptr<RsmRpPlusGrid> r = make_fit(*this);
  RsmRationalPolynomial& rp =
      dynamic_cast<RsmRationalPolynomial&>(*r->rational_polynomial());
  double worst_rp = 0, worst_both = 0;
  for(double fl : {0.2, 0.5, 0.8})
    for(double fs : {0.2, 0.5, 0.8})
      for(double h : {500.0, 1017.0, 1500.0}) {
        std::shared_ptr<GroundCoordinate> g =
            igc->ground_coordinate_approx_height(
                ImageCoordinate(fl * igc->number_line(),
                                fs * igc->number_sample()),
                h);
        ImageCoordinate ic_true = igc->image_coordinate(*g);
        ImageCoordinate ic_rp =
            rp.image_coordinate(g->longitude(), g->latitude(), h);
        ImageCoordinate ic =
            r->image_coordinate(g->longitude(), g->latitude(), h);
        worst_rp = std::max(worst_rp, fabs(ic_rp.line - ic_true.line));
        worst_both = std::max(worst_both, fabs(ic.line - ic_true.line));
        BOOST_CHECK_SMALL(ic.line - ic_true.line, 0.3);
        BOOST_CHECK_SMALL(ic.sample - ic_true.sample, 0.3);
      }
  // The low order polynomial alone is not that good, so the grid matters
  BOOST_CHECK(worst_both < worst_rp);
  // Settings pass through to the pieces
  BOOST_CHECK_EQUAL(r->min_line(), rp.min_line());
  BOOST_CHECK_EQUAL(r->max_sample(), rp.max_sample());
  BOOST_CHECK_CLOSE(r->min_x(), rp.min_x(), 1e-10);
  BOOST_CHECK_CLOSE(r->max_x(), rp.max_x(), 1e-10);
  BOOST_CHECK_CLOSE(r->min_y(), rp.min_y(), 1e-10);
  BOOST_CHECK_CLOSE(r->max_y(), rp.max_y(), 1e-10);
  BOOST_CHECK_CLOSE(r->min_z(), rp.min_z(), 1e-10);
  BOOST_CHECK_CLOSE(r->max_z(), rp.max_z(), 1e-10);
  BOOST_CHECK_EQUAL(r->min_sample(), rp.min_sample());
  BOOST_CHECK_EQUAL(r->max_line(), rp.max_line());
  double xg, yg, xg2, yg2;
  r->initial_guess(10, 10, 1000, xg, yg);
  rp.initial_guess(10, 10, 1000, xg2, yg2);
  BOOST_CHECK_EQUAL(xg, xg2);
  BOOST_CHECK_EQUAL(yg, yg2);
  BOOST_CHECK_EQUAL(r->initial_guess_z(1, 1), rp.initial_guess_z(1, 1));
  BOOST_CHECK_EQUAL(r->check_zero_crossing(),
                    rp.check_zero_crossing() ||
                        r->correction_grid()->check_zero_crossing());
}

BOOST_AUTO_TEST_CASE(array_image_coordinate)
{
  std::shared_ptr<RsmRpPlusGrid> r = make_fit(*this);
  Array<double, 1> x1(3), y1(3), z1(3);
  for(int i = 0; i < 3; ++i) {
    x1(i) = gp.longitude() + 0.03 * i;
    y1(i) = gp.latitude() - 0.01 * i;
    z1(i) = 900 + 100 * i;
  }
  Array<double, 2> a1 = r->image_coordinate(x1, y1, z1);
  Array<double, 2> x2(2, 3), y2(2, 3), z2(2, 3);
  Array<double, 3> x3(2, 3, 2), y3(2, 3, 2), z3(2, 3, 2);
  for(int i = 0; i < 2; ++i)
    for(int j = 0; j < 3; ++j) {
      x2(i, j) = x1(j) + 0.005 * i;
      y2(i, j) = y1(j);
      z2(i, j) = z1(j);
      for(int k = 0; k < 2; ++k) {
        x3(i, j, k) = x1(j);
        y3(i, j, k) = y1(j) - 0.005 * k;
        z3(i, j, k) = z1(j) + 10 * i;
      }
    }
  Array<double, 3> a2 = r->image_coordinate(x2, y2, z2);
  Array<double, 4> a3 = r->image_coordinate(x3, y3, z3);
  for(int j = 0; j < 3; ++j) {
    ImageCoordinate ic = r->image_coordinate(x1(j), y1(j), z1(j));
    BOOST_CHECK_CLOSE(a1(0, j), ic.line, 1e-8);
    BOOST_CHECK_CLOSE(a1(1, j), ic.sample, 1e-8);
    for(int i = 0; i < 2; ++i) {
      ImageCoordinate ic2 = r->image_coordinate(x2(i, j), y2(i, j), z2(i, j));
      BOOST_CHECK_CLOSE(a2(0, i, j), ic2.line, 1e-8);
      BOOST_CHECK_CLOSE(a2(1, i, j), ic2.sample, 1e-8);
      for(int k = 0; k < 2; ++k) {
        ImageCoordinate ic3 =
            r->image_coordinate(x3(i, j, k), y3(i, j, k), z3(i, j, k));
        BOOST_CHECK_CLOSE(a3(0, i, j, k), ic3.line, 1e-8);
        BOOST_CHECK_CLOSE(a3(1, i, j, k), ic3.sample, 1e-8);
      }
    }
  }
  Array<double, 1> badz(2);
  badz = 0;
  BOOST_CHECK_THROW(r->image_coordinate(x1, y1, badz), Exception);
  Array<double, 2> bad2(2, 2);
  bad2 = 0;
  BOOST_CHECK_THROW(r->image_coordinate(x2, y2, bad2), Exception);
  Array<double, 3> bad3(2, 3, 3);
  bad3 = 0;
  BOOST_CHECK_THROW(r->image_coordinate(x3, y3, bad3), Exception);
}

BOOST_AUTO_TEST_CASE(identifiers_clone_print_failures)
{
  std::shared_ptr<RsmRpPlusGrid> r = make_fit(*this);
  r->image_identifier("rpg_id");
  r->rsm_support_data_edition("rpg_ed");
  BOOST_CHECK_EQUAL(r->image_identifier(), "rpg_id");
  BOOST_CHECK_EQUAL(r->rsm_support_data_edition(), "rpg_ed");
  BOOST_CHECK_EQUAL(r->rational_polynomial()->image_identifier(), "rpg_id");
  BOOST_CHECK_EQUAL(r->correction_grid()->image_identifier(), "rpg_id");
  BOOST_CHECK_EQUAL(r->rational_polynomial()->rsm_support_data_edition(),
                    "rpg_ed");
  BOOST_CHECK_EQUAL(r->correction_grid()->rsm_support_data_edition(), "rpg_ed");
  std::shared_ptr<RsmBase> c = r->clone();
  BOOST_CHECK(std::dynamic_pointer_cast<RsmRpPlusGrid>(c));
  BOOST_CHECK(c.get() != r.get());
  std::ostringstream os;
  os << *r;
  BOOST_CHECK(os.str().contains("Rational Polynomial"));
  BOOST_CHECK(os.str().contains("Grid:"));
  BOOST_CHECK_THROW(r->fit_data(Array<double, 2>(1, 5), 0, 1, 0, 1), Exception);
  // Jacobian is the sum of the pieces, check against finite differences
  double x = gp.longitude(), y = gp.latitude(), z = 1017;
  Array<double, 2> jac = r->image_coordinate_jacobian(x, y, z);
  double e = 1e-5;
  ImageCoordinate xp = r->image_coordinate(x + e, y, z);
  ImageCoordinate xm = r->image_coordinate(x - e, y, z);
  ImageCoordinate yp = r->image_coordinate(x, y + e, z);
  ImageCoordinate ym = r->image_coordinate(x, y - e, z);
  BOOST_CHECK_CLOSE(jac(0, 0), (xp.line - xm.line) / (2 * e), 1.0);
  BOOST_CHECK_CLOSE(jac(1, 1), (yp.sample - ym.sample) / (2 * e), 1.0);
}

// Finding 207: the correction grid can be a multi-section grid
BOOST_AUTO_TEST_CASE(multi_section_grid)
{
  double hmin = rpc.height_offset - rpc.height_scale;
  double hmax = rpc.height_offset + rpc.height_scale;
  int nl = igc->number_line(), ns = igc->number_sample();
  auto rp = std::make_shared<RsmRationalPolynomial>(3, 3, 3, 3, 3, 3, 3, 3);
  rp->fit(*igc, *cconv, hmin, hmax, 0, nl - 1, 0, ns - 1);
  // A grid of corrections in each section, all 0.5 line and -0.25 sample
  auto ms = std::make_shared<RsmMultiSection>(nl, ns, 2, 2,
                                              RsmGrid(10, 10, 3, false));
  ms->fit(*igc, *cconv, hmin, hmax, 0, nl - 1, 0, ns - 1);
  for(int i = 0; i < 2; ++i)
    for(int j = 0; j < 2; ++j) {
      auto g = std::dynamic_pointer_cast<RsmGrid>(ms->section(i, j));
      BOOST_REQUIRE(g);
      Array<double, 3> lg = g->line_grid();
      Array<double, 3> sg = g->sample_grid();
      lg = 0.5;
      sg = -0.25;
    }
  RsmRpPlusGrid r(rp, ms);
  BOOST_CHECK(std::dynamic_pointer_cast<RsmMultiSection>(r.correction_grid()));
  ImageCoordinate ic0 = rp->image_coordinate(gp.longitude(), gp.latitude(),
                                             gp.height_reference_surface());
  ImageCoordinate ic = r.image_coordinate(gp.longitude(), gp.latitude(),
                                          gp.height_reference_surface());
  BOOST_CHECK_CLOSE(ic.line, ic0.line + 0.5, 1e-8);
  BOOST_CHECK_CLOSE(ic.sample, ic0.sample - 0.25, 1e-8);
  BOOST_CHECK(r.clone());
  // fit is only for a single RsmGrid
  BOOST_CHECK_THROW(r.fit(*igc, *cconv, hmin, hmax, 0, nl - 1, 0, ns - 1),
                    Exception);
  // The correction grid must be a grid
  BOOST_CHECK_THROW(RsmRpPlusGrid(rp, rp), TypeError);
}

BOOST_AUTO_TEST_CASE(serialize)
{
  if(!have_serialize_supported())
    return;
  std::shared_ptr<RsmRpPlusGrid> r = std::make_shared<RsmRpPlusGrid>(
      std::make_shared<RsmRationalPolynomial>(3, 3, 3, 3, 3, 3, 3, 3),
      std::make_shared<RsmGrid>(60, 60, 20));
  double hmin = rpc.height_offset - rpc.height_scale;
  double hmax = rpc.height_offset + rpc.height_scale;
  double lmin = 0;
  double smin = 0;
  double lmax = rpc.line_offset * 2;
  double smax = rpc.sample_offset * 2;
  GeodeticConverter local_cconv;
  r->fit(*igc, local_cconv, hmin, hmax, static_cast<int>(lmin),
         static_cast<int>(lmax), static_cast<int>(smin),
         static_cast<int>(smax));
  std::string d = serialize_write_string(r);
  if(false)
    std::cerr << d;
  std::shared_ptr<RsmRpPlusGrid> rr = serialize_read_string<RsmRpPlusGrid>(d);
  ImageCoordinate ic_expect = rpc.image_coordinate(gp);
  ImageCoordinate ic = rr->image_coordinate(gp.longitude(), gp.latitude(),
                                            gp.height_reference_surface());
  BOOST_CHECK_CLOSE(ic_expect.line, ic.line, 1e-4);
  BOOST_CHECK_CLOSE(ic_expect.sample, ic.sample, 1e-4);
}
BOOST_AUTO_TEST_SUITE_END()
