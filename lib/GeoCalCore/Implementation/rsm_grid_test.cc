#include "unit_test_support.h"
#include <cmath>
#include <format>
#include "rsm_grid.h"
#include "rsm_fixture.h"
#include "local_rectangular_coordinate.h"
using namespace GeoCal;
using namespace blitz;

BOOST_FIXTURE_TEST_SUITE(rsm_grid, RsmGridFixture)
BOOST_AUTO_TEST_CASE(basic)
{
  RsmGrid& r = *rg_from_rpc;
  ImageCoordinate ic_expect = rpc.image_coordinate(gp);
  ImageCoordinate ic = r.image_coordinate(gp.longitude(), gp.latitude(),
                                          gp.height_reference_surface());
  BOOST_CHECK_CLOSE(ic_expect.line, ic.line, 1e-4);
  BOOST_CHECK_CLOSE(ic_expect.sample, ic.sample, 1e-2);
  blitz::Array<double, 2> jac_exp(2, 3);
  double eps = 1e-6;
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
  if(false)
    std::cerr << "jac: " << jac << "\n"
              << "jac_exp: " << jac_exp << "\n";
  BOOST_CHECK_MATRIX_CLOSE_TOL(jac, jac_exp, 1e-2);
}

BOOST_AUTO_TEST_CASE(tre)
{
  RsmGrid& r = *rg_from_rpc;
  std::shared_ptr<RsmGrid> r2 = RsmGrid::read_tre_string(r.tre_string());
  ImageCoordinate ic_expect = rpc.image_coordinate(gp);
  ImageCoordinate ic = r2->image_coordinate(gp.longitude(), gp.latitude(),
                                            gp.height_reference_surface());
  BOOST_CHECK_CLOSE(ic_expect.line, ic.line, 1e-2);
  BOOST_CHECK_CLOSE(ic_expect.sample, ic.sample, 1e-2);
}

BOOST_AUTO_TEST_CASE(serialize)
{
  if(!have_serialize_supported())
    return;
  std::string d = serialize_write_string(rg_from_rpc);
  if(false)
    std::cerr << d;
  std::shared_ptr<RsmGrid> rr = serialize_read_string<RsmGrid>(d);
  ImageCoordinate ic_expect = rpc.image_coordinate(gp);
  ImageCoordinate ic = rr->image_coordinate(gp.longitude(), gp.latitude(),
                                            gp.height_reference_surface());
  BOOST_CHECK_CLOSE(ic_expect.line, ic.line, 1e-4);
  BOOST_CHECK_CLOSE(ic_expect.sample, ic.sample, 1e-2);
}

BOOST_AUTO_TEST_CASE(grid_nodes_and_interior)
{
  RsmGrid& r = *rg_from_rpc;
  // At grid nodes the interpolation returns the value from the Igc
  for(int i : {3, 10, 25})
    for(int j : {4, 20})
      for(int k : {0, 2, 3}) {
        double x = r.x_start() + r.x_delta() * i;
        double y = r.y_start() + r.y_delta() * j;
        double z = r.z_start() + r.z_delta() * k;
        ImageCoordinate ic = r.image_coordinate(x, y, z);
        ImageCoordinate icr = rpc.image_coordinate(Geodetic(y, x, z));
        BOOST_CHECK_SMALL(ic.line - icr.line, 1e-2);
        BOOST_CHECK_SMALL(ic.sample - icr.sample, 1e-2);
        BOOST_CHECK_SMALL(ic.line - r.line_grid()(i, j, k), 1e-6);
        BOOST_CHECK_SMALL(ic.sample - r.sample_grid()(i, j, k), 1e-6);
      }
  // Between nodes agree with the RPC to well under a pixel
  for(double fi : {3.3, 12.7, 30.1})
    for(double fj : {5.5, 21.2}) {
      double x = r.x_start() + r.x_delta() * fi;
      double y = r.y_start() + r.y_delta() * fj;
      double z = r.z_start() + r.z_delta() * 1.4;
      ImageCoordinate ic = r.image_coordinate(x, y, z);
      ImageCoordinate icr = rpc.image_coordinate(Geodetic(y, x, z));
      BOOST_CHECK_SMALL(ic.line - icr.line, 0.2);
      BOOST_CHECK_SMALL(ic.sample - icr.sample, 0.2);
    }
}

BOOST_AUTO_TEST_CASE(out_of_range)
{
  RsmGrid& r = *rg_from_rpc;
  double x0 = r.x_start() + r.x_delta() * 5;
  double y0 = r.y_start() + r.y_delta() * 5;
  double z0 = r.z_start() + r.z_delta() * 1;
  // Outside the grid is NaN unless we ask for extrapolation
  ImageCoordinate ic =
      r.image_coordinate(r.x_start() - 5 * r.x_delta(), y0, z0);
  BOOST_CHECK(std::isnan(ic.line));
  BOOST_CHECK(std::isnan(ic.sample));
  ic = r.image_coordinate(x0, r.y_start() + 100 * r.y_delta(), z0);
  BOOST_CHECK(std::isnan(ic.line));
  ic = r.image_coordinate(x0, y0, r.z_start() - 5 * r.z_delta());
  BOOST_CHECK(std::isnan(ic.line));
  ic = r.image_coordinate(x0, y0, r.z_start() + 50 * r.z_delta());
  BOOST_CHECK(std::isnan(ic.line));
  // Extrapolating clamps to the edge of the grid
  ImageCoordinate ic1 =
      r.image_coordinate(r.x_start() - 5 * r.x_delta(), y0, z0, true);
  ImageCoordinate ic2 = r.image_coordinate(r.x_start(), y0, z0, true);
  BOOST_CHECK(!std::isnan(ic1.line));
  BOOST_CHECK_SMALL(ic1.line - ic2.line, 1e-8);
  ImageCoordinate ic3 =
      r.image_coordinate(x0, y0, r.z_start() + 50 * r.z_delta(), true);
  BOOST_CHECK(!std::isnan(ic3.line));
  ic3 = r.image_coordinate(x0, r.y_start() + 100 * r.y_delta(),
                           r.z_start() - 50 * r.z_delta(), true);
  BOOST_CHECK(!std::isnan(ic3.line));
}

BOOST_AUTO_TEST_CASE(array_image_coordinate)
{
  RsmGrid& r = *rg_from_rpc;
  Array<double, 1> x1(3), y1(3), z1(3);
  for(int i = 0; i < 3; ++i) {
    x1(i) = r.x_start() + r.x_delta() * (5.5 + 3 * i);
    y1(i) = r.y_start() + r.y_delta() * (6.5 + 2 * i);
    z1(i) = r.z_start() + r.z_delta() * (0.5 + i * 0.7);
  }
  Array<double, 2> r1 = r.image_coordinate(x1, y1, z1);
  Array<double, 2> x2(2, 3), y2(2, 3), z2(2, 3);
  Array<double, 3> x3(2, 3, 2), y3(2, 3, 2), z3(2, 3, 2);
  for(int i = 0; i < 2; ++i)
    for(int j = 0; j < 3; ++j) {
      x2(i, j) = x1(j) + i * r.x_delta() * 0.3;
      y2(i, j) = y1(j);
      z2(i, j) = z1(j);
      for(int k = 0; k < 2; ++k) {
        x3(i, j, k) = x1(j);
        y3(i, j, k) = y1(j) + k * r.y_delta() * 0.3;
        z3(i, j, k) = z1(j) + i * r.z_delta() * 0.2;
      }
    }
  Array<double, 3> r2 = r.image_coordinate(x2, y2, z2);
  Array<double, 4> r3 = r.image_coordinate(x3, y3, z3, true);
  for(int j = 0; j < 3; ++j) {
    ImageCoordinate ic = r.image_coordinate(x1(j), y1(j), z1(j));
    BOOST_CHECK_CLOSE(r1(0, j), ic.line, 1e-8);
    BOOST_CHECK_CLOSE(r1(1, j), ic.sample, 1e-8);
    for(int i = 0; i < 2; ++i) {
      ImageCoordinate ic2 = r.image_coordinate(x2(i, j), y2(i, j), z2(i, j));
      BOOST_CHECK_CLOSE(r2(0, i, j), ic2.line, 1e-8);
      BOOST_CHECK_CLOSE(r2(1, i, j), ic2.sample, 1e-8);
      for(int k = 0; k < 2; ++k) {
        ImageCoordinate ic3 =
            r.image_coordinate(x3(i, j, k), y3(i, j, k), z3(i, j, k), true);
        BOOST_CHECK_CLOSE(r3(0, i, j, k), ic3.line, 1e-8);
        BOOST_CHECK_CLOSE(r3(1, i, j, k), ic3.sample, 1e-8);
      }
    }
  }
  Array<double, 1> bad(2);
  bad = 0;
  BOOST_CHECK_THROW(r.image_coordinate(x1, y1, bad), Exception);
  Array<double, 2> bad2(2, 2), bad2b(2, 3);
  bad2 = 0;
  bad2b = 0;
  BOOST_CHECK_THROW(r.image_coordinate(x2, y2, bad2), Exception);
  BOOST_CHECK_THROW(r.image_coordinate(bad2b, bad2b, bad2), Exception);
  Array<double, 3> bad3(2, 3, 3);
  bad3 = 0;
  BOOST_CHECK_THROW(r.image_coordinate(x3, y3, bad3), Exception);
}

BOOST_AUTO_TEST_CASE(jacobian_extrapolate)
{
  RsmGrid& r = *rg_from_rpc;
  double x = r.x_start() + r.x_delta() * 10.3;
  double y = r.y_start() + r.y_delta() * 11.4;
  double z = r.z_start() + r.z_delta() * 1.5;
  Array<double, 2> jac = r.image_coordinate_jacobian(x, y, z, true);
  Array<double, 2> jac2 = r.image_coordinate_jacobian(x, y, z);
  BOOST_CHECK_MATRIX_CLOSE_TOL(jac, jac2, 1e-8);
  // Finite difference, step is a fraction of a grid cell
  double ex = r.x_delta() * 1e-3, ey = r.y_delta() * 1e-3,
         ez = r.z_delta() * 1e-3;
  ImageCoordinate xp = r.image_coordinate(x + ex, y, z);
  ImageCoordinate xm = r.image_coordinate(x - ex, y, z);
  ImageCoordinate yp = r.image_coordinate(x, y + ey, z);
  ImageCoordinate ym = r.image_coordinate(x, y - ey, z);
  ImageCoordinate zp = r.image_coordinate(x, y, z + ez);
  ImageCoordinate zm = r.image_coordinate(x, y, z - ez);
  BOOST_CHECK_CLOSE(jac(0, 0), (xp.line - xm.line) / (2 * ex), 1e-3);
  BOOST_CHECK_CLOSE(jac(1, 0), (xp.sample - xm.sample) / (2 * ex), 1e-3);
  BOOST_CHECK_CLOSE(jac(0, 1), (yp.line - ym.line) / (2 * ey), 1e-3);
  BOOST_CHECK_CLOSE(jac(1, 1), (yp.sample - ym.sample) / (2 * ey), 1e-3);
  BOOST_CHECK_CLOSE(jac(0, 2), (zp.line - zm.line) / (2 * ez), 1e-3);
  BOOST_CHECK_CLOSE(jac(1, 2), (zp.sample - zm.sample) / (2 * ez), 1e-3);
  // Extrapolating outside of the grid
  Array<double, 2> jac3 =
      r.image_coordinate_jacobian(r.x_start() - 3 * r.x_delta(), y, z, true);
  BOOST_CHECK_EQUAL(jac3.rows(), 2);
  BOOST_CHECK_EQUAL(jac3.cols(), 3);
}

BOOST_AUTO_TEST_CASE(extrapolate_directions)
{
  // Knock out the outer plane of the grid (NaN, as happens when the Igc
  // fails there) and check that extrapolation fills it in by approximately
  // the right value.
  RsmGrid& r = *rg_from_rpc;
  Array<double, 3> ln = r.line_grid();
  Array<double, 3> smp = r.sample_grid();
  Array<double, 3> ln0(ln.copy()), smp0(smp.copy());
  int nx = ln.rows(), ny = ln.cols(), nz = ln.depth();
  for(int j = 0; j < ny; ++j)
    for(int k = 0; k < nz; ++k) {
      ln(nx - 1, j, k) = std::numeric_limits<double>::quiet_NaN();
      smp(nx - 1, j, k) = std::numeric_limits<double>::quiet_NaN();
    }
  r.extrapolate_x_direction();
  for(int j = 0; j < ny; ++j)
    for(int k = 0; k < nz; ++k) {
      BOOST_CHECK(!std::isnan(ln(nx - 1, j, k)));
      // Extrapolated values are only approximate, they are clamped
      // near the edge of the valid line/sample range
      BOOST_CHECK_SMALL(ln(nx - 1, j, k) - ln0(nx - 1, j, k), 100.0);
      BOOST_CHECK_SMALL(smp(nx - 1, j, k) - smp0(nx - 1, j, k), 2000.0);
    }
  for(int i = 0; i < nx; ++i)
    for(int k = 0; k < nz; ++k) {
      ln(i, 0, k) = std::numeric_limits<double>::quiet_NaN();
      smp(i, 0, k) = std::numeric_limits<double>::quiet_NaN();
    }
  r.extrapolate_y_direction();
  for(int i = 0; i < nx; ++i)
    for(int k = 0; k < nz; ++k) {
      BOOST_CHECK(!std::isnan(ln(i, 0, k)));
      BOOST_CHECK(!std::isnan(smp(i, 0, k)));
    }
  for(int i = 0; i < nx; ++i)
    for(int j = 0; j < ny; ++j) {
      ln(i, j, nz - 1) = std::numeric_limits<double>::quiet_NaN();
      smp(i, j, nz - 1) = std::numeric_limits<double>::quiet_NaN();
    }
  r.extrapolate_z_direction();
  for(int i = 0; i < nx; ++i)
    for(int j = 0; j < ny; ++j) {
      BOOST_CHECK(!std::isnan(ln(i, j, nz - 1)));
      BOOST_CHECK(!std::isnan(smp(i, j, nz - 1)));
    }
}

BOOST_AUTO_TEST_CASE(nan_in_grid_interpolation)
{
  // A NaN node makes the interpolation fall back to the other nodes
  // rather than returning NaN everywhere near it.
  RsmGrid& r = *rg_from_rpc;
  Array<double, 3> ln = r.line_grid();
  int i = 10, j = 12, k = 1;
  double x = r.x_start() + r.x_delta() * (i + 0.5);
  double y = r.y_start() + r.y_delta() * (j + 0.5);
  double z = r.z_start() + r.z_delta() * (k + 0.5);
  ImageCoordinate ic0 = r.image_coordinate(x, y, z);
  ln(i + 2, j, k) = std::numeric_limits<double>::quiet_NaN();
  ImageCoordinate ic1 = r.image_coordinate(x, y, z);
  BOOST_CHECK(!std::isnan(ic1.line));
  BOOST_CHECK_SMALL(ic1.line - ic0.line, 1.0);
}

BOOST_AUTO_TEST_CASE(fit_corr_test)
{
  // A grid of corrections to a polynomial that is a bit off. Adding the
  // correction back gives the Igc.
  double hmin = rpc.height_offset - rpc.height_scale;
  double hmax = rpc.height_offset + rpc.height_scale;
  // A linear polynomial, 120 pixels off: a first approximation the grid
  // corrects, so no maximum error
  RsmRationalPolynomial rp(1, 1, 1, 0, 0, 0, 1, 0);
  rp.fit(*igc, *cconv, hmin, hmax, 0, static_cast<int>(rpc.line_offset * 2), 0,
         static_cast<int>(rpc.sample_offset * 2), std::nullopt);
  RsmGrid g(20, 20, 4, false);
  g.fit_corr(*igc, *cconv, rp);
  BOOST_CHECK_EQUAL(g.min_line(), rp.min_line());
  BOOST_CHECK_EQUAL(g.max_sample(), rp.max_sample());
  BOOST_CHECK_CLOSE(g.min_x(), rp.min_x(), 1e-8);
  double x = 0.5 * (rp.min_x() + rp.max_x());
  double y = 0.5 * (rp.min_y() + rp.max_y());
  double z = 0.5 * (rp.min_z() + rp.max_z());
  ImageCoordinate ic_rp = rp.image_coordinate(x, y, z);
  ImageCoordinate ic_corr = g.image_coordinate(x, y, z);
  ImageCoordinate ic_igc = igc->image_coordinate(Geodetic(y, x, z));
  BOOST_CHECK_SMALL(ic_rp.line + ic_corr.line - ic_igc.line, 0.1);
  BOOST_CHECK_SMALL(ic_rp.sample + ic_corr.sample - ic_igc.sample, 0.1);
}

BOOST_AUTO_TEST_CASE(misc_accessors)
{
  RsmGrid& r = *rg_from_rpc;
  BOOST_CHECK_EQUAL(r.number_x(0), 40);
  BOOST_CHECK_EQUAL(r.number_y(0), 40);
  BOOST_CHECK_EQUAL(r.number_z(), 4);
  BOOST_CHECK_EQUAL(r.x_offset(0), 0);
  BOOST_CHECK_THROW(r.fit_data(Array<double, 2>(1, 5), 0, 1, 0, 1), Exception);
  double xg, yg;
  r.initial_guess(100, 100, r.z_start() + r.z_delta(), xg, yg);
  BOOST_CHECK(xg > r.min_x() && xg < r.max_x());
  BOOST_CHECK(yg > r.min_y() && yg < r.max_y());
  BOOST_CHECK(r.initial_guess_z(1, 1) > r.min_z());
  BOOST_CHECK(r.initial_guess_z(1, 1) < r.max_z());
  r.total_number_row_digit(8);
  r.total_number_col_digit(9);
  r.number_fractional_row_digit(2);
  r.number_fractional_col_digit(3);
  BOOST_CHECK_EQUAL(r.total_number_row_digit(), 8);
  BOOST_CHECK_EQUAL(r.total_number_col_digit(), 9);
  BOOST_CHECK_EQUAL(r.number_fractional_row_digit(), 2);
  BOOST_CHECK_EQUAL(r.number_fractional_col_digit(), 3);
  r.row_section_number(2);
  r.col_section_number(3);
  BOOST_CHECK_EQUAL(r.row_section_number(), 2);
  BOOST_CHECK_EQUAL(r.col_section_number(), 3);
  r.ignore_igc_error_in_fit(true);
  BOOST_CHECK(r.ignore_igc_error_in_fit());
  r.image_identifier("img_id");
  r.rsm_support_data_edition("ed-2");
  std::shared_ptr<RsmBase> c = r.clone();
  // clone is a copy, as RsmRationalPolynomial's (P16 S19: it was a new
  // grid with section 1, 1, no identifier and edition "fake-1")
  std::shared_ptr<RsmGrid> cg = std::dynamic_pointer_cast<RsmGrid>(c);
  BOOST_REQUIRE(cg);
  BOOST_CHECK_EQUAL(cg->number_x(0), 40);
  BOOST_CHECK_EQUAL(cg->number_z(), 4);
  BOOST_CHECK_EQUAL(cg->total_number_row_digit(), 8);
  BOOST_CHECK_EQUAL(cg->number_fractional_col_digit(), 3);
  BOOST_CHECK_EQUAL(cg->row_section_number(), 2);
  BOOST_CHECK_EQUAL(cg->col_section_number(), 3);
  BOOST_CHECK_EQUAL(cg->image_identifier(), "img_id");
  BOOST_CHECK_EQUAL(cg->rsm_support_data_edition(), "ed-2");
  BOOST_CHECK(cg->ignore_igc_error_in_fit());
  std::ostringstream os;
  os << r;
  BOOST_CHECK(os.str().contains("Number x: 40"));
}

BOOST_AUTO_TEST_CASE(tre_details)
{
  RsmGrid& r = *rg_from_rpc;
  r.image_identifier("grid_image");
  r.row_section_number(1);
  std::string t = r.tre_string();
  std::shared_ptr<RsmGrid> r2 = RsmGrid::read_tre_string(t);
  BOOST_CHECK_EQUAL(r2->image_identifier(), "grid_image");
  BOOST_CHECK_EQUAL(r2->number_x(0), r.number_x(0));
  BOOST_CHECK_EQUAL(r2->number_y(0), r.number_y(0));
  BOOST_CHECK_EQUAL(r2->number_z(), r.number_z());
  BOOST_CHECK_CLOSE(r2->x_delta(), r.x_delta(), 1e-8);
  BOOST_CHECK_CLOSE(r2->z_start(), r.z_start(), 1e-8);
  // Values are held to the TRE's fixed number of fractional digits
  BOOST_CHECK_SMALL(r2->line_grid()(7, 8, 2) - r.line_grid()(7, 8, 2), 0.01);
  BOOST_CHECK_SMALL(r2->sample_grid()(7, 8, 2) - r.sample_grid()(7, 8, 2),
                    0.01);
  // NaN grid points survive the round trip
  Array<double, 3> lg = r.line_grid();
  Array<double, 3> sg = r.sample_grid();
  lg(0, 0, 0) = std::numeric_limits<double>::quiet_NaN();
  sg(0, 0, 0) = std::numeric_limits<double>::quiet_NaN();
  std::shared_ptr<RsmGrid> r3 = RsmGrid::read_tre_string(r.tre_string());
  BOOST_CHECK(std::isnan(r3->line_grid()(0, 0, 0)));
  BOOST_CHECK(std::isnan(r3->sample_grid()(0, 0, 0)));
  BOOST_CHECK(!std::isnan(r3->line_grid()(1, 1, 1)));
  // Bad TRE
  BOOST_CHECK_THROW(RsmGrid::read_tre_string(t.substr(0, t.size() - 7)),
                    Exception);
  BOOST_CHECK_THROW(RsmGrid::read_tre_string(t + "xx"), Exception);
  // A negative number of x or y points is an error, not a huge allocation
  // (std::bad_alloc, an abort under the sanitizers; Phase 10 finding 23).
  // The counts follow 322 characters and 8 per z plane after the first.
  const std::size_t at = 322 + 8 * static_cast<std::size_t>(r.number_z() - 1);
  BOOST_CHECK_EQUAL(std::stoi(t.substr(at, 3)), r.number_x(0));
  BOOST_CHECK_EQUAL(std::stoi(t.substr(at + 3, 3)), r.number_y(0));
  for(std::size_t field : {at, at + 3}) {
    std::string bad = t;
    bad.replace(field, 3, "-01");
    BOOST_CHECK_THROW(RsmGrid::read_tre_string(bad), Exception);
  }
  // Line and sample have their own number of fractional digits (the sample
  // values used to be scaled with the line's count, on write and read).
  r.total_number_row_digit(6);
  r.total_number_col_digit(8);
  r.number_fractional_row_digit(1);
  r.number_fractional_col_digit(3);
  std::shared_ptr<RsmGrid> r4 = RsmGrid::read_tre_string(r.tre_string());
  BOOST_CHECK_EQUAL(r4->number_fractional_col_digit(), 3);
  BOOST_CHECK_SMALL(r4->sample_grid()(7, 8, 2) - r.sample_grid()(7, 8, 2),
                    1e-3);
  BOOST_CHECK_SMALL(r4->line_grid()(7, 8, 2) - r.line_grid()(7, 8, 2), 0.1);
  // Too large for a TRE
  RsmGrid big(100, 100, 20);
  BOOST_CHECK_THROW(big.tre_string(), Exception);
  RsmGrid wide(1000, 2, 2);
  BOOST_CHECK_THROW(wide.tre_string(), Exception);
}

// Findings 202 and 207: a plane can start at an offset from the first
// plane, and have its own number of points (STDI-0002 allows both)
BOOST_AUTO_TEST_CASE(tre_offset_and_variable_size)
{
  RsmGrid& r = *rg_from_rpc;
  const std::string t = r.tre_string();
  std::shared_ptr<RsmGrid> r0 = RsmGrid::read_tre_string(t);
  int nx = r.number_x(0), ny = r.number_y(0), nz = r.number_z();
  BOOST_REQUIRE(nz >= 2);
  const std::size_t at = 322 + 8 * static_cast<std::size_t>(nz - 1);
  const std::size_t vsz = static_cast<std::size_t>(r.total_number_row_digit()) +
                          static_cast<std::size_t>(r.total_number_col_digit());
  const std::size_t plane1 =
      at + 6 +
      static_cast<std::size_t>(nx) * static_cast<std::size_t>(ny) * vsz;
  BOOST_CHECK_EQUAL(t.substr(322, 8), "+000+000");
  BOOST_CHECK_EQUAL(std::stoi(t.substr(plane1, 3)), nx);
  // Plane 1 starts one x node later, with one x node fewer
  std::string t1 = t;
  t1.replace(plane1, 6 + static_cast<std::size_t>(ny) * vsz,
             std::format("{:03d}{:03d}", nx - 1, ny));
  t1.replace(322, 8, "+001+000");
  std::shared_ptr<RsmGrid> r1 = RsmGrid::read_tre_string(t1);
  BOOST_CHECK_EQUAL(r1->number_x(0), nx);
  BOOST_CHECK_CLOSE(r1->x_start(), r0->x_start(), 1e-12);
  for(int j = 0; j < ny; ++j) {
    BOOST_CHECK(std::isnan(r1->line_grid()(0, j, 1)));
    BOOST_CHECK_CLOSE(r1->line_grid()(3, j, 1), r0->line_grid()(3, j, 1),
                      1e-12);
    BOOST_CHECK_CLOSE(r1->sample_grid()(0, j, 0), r0->sample_grid()(0, j, 0),
                      1e-12);
  }
  // Plane 1 starts one x node earlier (a negative offset, as in NGA's
  // i_6130e): the grid starts there, the other planes move by one node
  std::string t2 = t;
  t2.replace(322, 8, "-001+000");
  std::shared_ptr<RsmGrid> r2 = RsmGrid::read_tre_string(t2);
  BOOST_CHECK_EQUAL(r2->number_x(0), nx + 1);
  BOOST_CHECK_CLOSE(r2->x_start(), r0->x_start() - r0->x_delta(), 1e-12);
  for(int j = 0; j < ny; ++j) {
    BOOST_CHECK(std::isnan(r2->line_grid()(0, j, 0)));
    BOOST_CHECK(std::isnan(r2->line_grid()(nx, j, 1)));
    BOOST_CHECK_CLOSE(r2->line_grid()(5, j, 0), r0->line_grid()(4, j, 0),
                      1e-12);
    BOOST_CHECK_CLOSE(r2->line_grid()(4, j, 1), r0->line_grid()(4, j, 1),
                      1e-12);
  }
  // Written again, each plane is trimmed to its values, with the offsets:
  // the same TRE
  std::string t3 = r2->tre_string();
  BOOST_CHECK_EQUAL(t3.substr(322, 8), "-001+000");
  BOOST_CHECK(t3 == t2);
  // Planes other than 1 are where they were, so a point on plane 0 gives
  // the same image coordinate
  ImageCoordinate ic0 =
      r0->image_coordinate(r0->x_start() + 10.3 * r0->x_delta(),
                           r0->y_start() + 11.6 * r0->y_delta(), r0->z_start());
  ImageCoordinate ic2 =
      r2->image_coordinate(r0->x_start() + 10.3 * r0->x_delta(),
                           r0->y_start() + 11.6 * r0->y_delta(), r0->z_start());
  BOOST_CHECK_CLOSE(ic0.line, ic2.line, 1e-10);
  BOOST_CHECK_CLOSE(ic0.sample, ic2.sample, 1e-10);
  // A grid read from its TRE has no image range until it is given one
  // (finding 104)
  BOOST_CHECK(!r0->have_image_range());
  r0->image_range(0, 99, 0, 199);
  BOOST_CHECK(r0->have_image_range());
  BOOST_CHECK_EQUAL(r0->max_sample(), 199);
}

// Finding 105: a value its field can't hold is refused, not overflowed
BOOST_AUTO_TEST_CASE(tre_field_overflow)
{
  double hmin = rpc.height_offset - rpc.height_scale;
  double hmax = rpc.height_offset + rpc.height_scale;
  RsmGrid r(10, 10, 3, false, 7, 7);
  r.fit(*igc, *cconv, hmin, hmax, 0, static_cast<int>(rpc.line_offset * 2), 0,
        static_cast<int>(rpc.sample_offset * 2));
  // 7 total digits, 2 fractional: values up to 99999 lines from the
  // reference row. This grid has about 5800 lines, so 4 fractional digits
  // is too many.
  r.number_fractional_row_digit(4);
  try {
    r.tre_string();
    BOOST_FAIL("Should have thrown");
  } catch(const Exception& e) {
    BOOST_CHECK(std::string(e.what()).contains("doesn't fit"));
  }
  r.number_fractional_row_digit(2);
  // 11 digits with 5 fractional digits: more than an int holds, written
  // right now
  r.total_number_row_digit(11);
  r.total_number_col_digit(11);
  r.number_fractional_row_digit(5);
  r.number_fractional_col_digit(5);
  std::shared_ptr<RsmGrid> r2 = RsmGrid::read_tre_string(r.tre_string());
  Array<double, 3> d(r.line_grid().shape());
  d = where(blitz_isnan(r.line_grid()), 0, r2->line_grid() - r.line_grid());
  BOOST_CHECK(max(abs(d)) < 1e-5);
  d = where(blitz_isnan(r.sample_grid()), 0,
            r2->sample_grid() - r.sample_grid());
  BOOST_CHECK(max(abs(d)) < 1e-5);
}

// Finding 92: a TRE whose nodes have no digits, or whose plane offsets
// spread the planes over a grid mostly padding, could ask for any amount of
// memory. Both are refused, naming the field.
BOOST_AUTO_TEST_CASE(tre_size_refused)
{
  RsmGrid& r = *rg_from_rpc;
  const std::string t = r.tre_string();
  BOOST_REQUIRE(r.number_z() >= 2);
  BOOST_CHECK_EQUAL(t.substr(322, 8), "+000+000");
  auto refused = [](const std::string& Tre, const std::string& Field) {
    try {
      RsmGrid::read_tre_string(Tre);
      BOOST_ERROR("Should have thrown for " + Field);
    } catch(const Exception& e) {
      std::string msg = e.what();
      BOOST_CHECK_MESSAGE(msg.contains(Field), msg);
    }
  };
  std::string t1 = t;
  t1.replace(316, 2, "00");
  refused(t1, "TNUMRD");
  std::string t2 = t;
  t2.replace(318, 2, "00");
  refused(t2, "TNUMCD");
  std::string t3 = t;
  t3.replace(322, 8, "99999999");
  refused(t3, "GRDXO");
  // A plane count larger than the characters there are
  std::string t4 = t;
  t4.replace(322 + 8 * static_cast<std::size_t>(r.number_z() - 1), 6, "999999");
  refused(t4, "RSMGGA grid nodes");
  // A small offset is still read (tre_offset_and_variable_size)
  std::string t5 = t;
  t5.replace(322, 8, "+005+003");
  BOOST_CHECK_EQUAL(RsmGrid::read_tre_string(t5)->number_x(0),
                    r.number_x(0) + 5);
}

// RsmGrid::max_x/y/z are the last grid node, start + delta * (number - 1)
// (they used to be start + delta * number).
BOOST_AUTO_TEST_CASE(max_is_last_node)
{
  double hmin = rpc.height_offset - rpc.height_scale;
  double hmax = rpc.height_offset + rpc.height_scale;
  // A linear polynomial, 120 pixels off: a first approximation the grid
  // corrects, so no maximum error
  RsmRationalPolynomial rp(1, 1, 1, 0, 0, 0, 1, 0);
  rp.fit(*igc, *cconv, hmin, hmax, 0, static_cast<int>(rpc.line_offset * 2), 0,
         static_cast<int>(rpc.sample_offset * 2), std::nullopt);
  RsmGrid g(20, 20, 4, false);
  g.fit_corr(*igc, *cconv, rp);
  BOOST_CHECK_CLOSE(g.max_z(), rp.max_z(), 1e-6);
}

// fit used to overwrite the z spacing set_z_range gave
BOOST_AUTO_TEST_CASE(set_z_range_fit)
{
  // With a z range given, the fit uses it rather than determining it
  // (this is for LocalRcConverter, where z is not height)
  std::shared_ptr<LocalRcConverter> lconv = std::make_shared<LocalRcConverter>(
      std::make_shared<LocalRcParameter>(*igc));
  RsmGrid g(20, 20, 4);
  g.set_z_range(-500, 500);
  g.fit(*igc, *lconv, 0, 0, 0, static_cast<int>(rpc.line_offset * 2), 0,
        static_cast<int>(rpc.sample_offset * 2));
  BOOST_CHECK_CLOSE(g.z_start(), -500, 1e-8);
  BOOST_CHECK_CLOSE(g.z_delta(), 1000.0 / 3, 1e-8);
}

// A z range needs a LocalRcConverter: another converter is an Exception,
// not a std::bad_cast (review pass 2, 3.14)
BOOST_AUTO_TEST_CASE(set_z_range_other_converter)
{
  RsmGrid g(20, 20, 4);
  g.set_z_range(-500, 500);
  BOOST_CHECK_THROW(g.fit(*igc, *cconv, 0, 0, 0,
                          static_cast<int>(rpc.line_offset * 2), 0,
                          static_cast<int>(rpc.sample_offset * 2)),
                    Exception);
}

BOOST_AUTO_TEST_CASE(problem_case)
{
  // Specific error case we ran into with testing. Don't normally run
  // this, but leave in place in case we need to come back to this.
  return;
  std::shared_ptr<Rsm> local_rsm =
      serialize_read_binary<Rsm>("/home/smyth/Local/RsmPlay/rsm_test.bin");
  std::shared_ptr<GroundCoordinate> gc = serialize_read<GroundCoordinate>(
      "/home/smyth/Local/RsmPlay/test_point.xml");
  ImageCoordinate ic;
  bool in_valid_range;
  std::cerr << "gc: " << *gc << "\n";
  local_rsm->image_coordinate(*gc, ic, in_valid_range);
  std::cerr << "ic: " << ic << "\n";
}

BOOST_AUTO_TEST_CASE(initial_grid_nan)
{
  // Phase 10 finding 14: the grid was uninitialized memory before a fit.
  RsmGrid g(3, 4, 2);
  bool all_nan = true;
  for(int i = 0; i < 3; ++i)
    for(int j = 0; j < 4; ++j)
      for(int k = 0; k < 2; ++k)
        all_nan = all_nan && std::isnan(g.line_grid()(i, j, k)) &&
                  std::isnan(g.sample_grid()(i, j, k));
  BOOST_CHECK(all_nan);
  // A negative size raises (the fill wrote outside the array)
  BOOST_CHECK_THROW(RsmGrid(-1, 1, 1), Exception);
  BOOST_CHECK_THROW(RsmGrid(1, -1, 1), Exception);
  BOOST_CHECK_THROW(RsmGrid(1, 1, -1), Exception);
}

// Findings 206 and 208: Lagrange interpolation of the grid's order along
// each axis. A tensor product of polynomials of degree Order in the node
// index is reproduced exactly (to round off) at points whose window is
// inside the grid, the value and the jacobian; one degree higher isn't.
namespace {
double poly1(double U, int Deg, double A)
{
  double r = 1 + 0.3 * U * A;
  if(Deg >= 2)
    r += 0.05 * A * U * U;
  if(Deg >= 3)
    r += -0.004 * A * U * U * U;
  return r;
}
double dpoly1(double U, int Deg, double A)
{
  double r = 0.3 * A;
  if(Deg >= 2)
    r += 0.1 * A * U;
  if(Deg >= 3)
    r += -0.012 * A * U * U;
  return r;
}
} // namespace

BOOST_AUTO_TEST_CASE(interpolation_order_exact)
{
  RsmGrid& r = *rg_from_rpc;
  BOOST_CHECK_EQUAL(r.interpolation_order(), 3);
  // Shares the data with the grid, so this sets the grid's values
  Array<double, 3> ln = r.line_grid();
  Array<double, 3> smp = r.sample_grid();
  const int nx = ln.rows(), ny = ln.cols(), nz = ln.depth();
  BOOST_REQUIRE(nz >= 4);
  for(int order = 1; order <= 3; ++order)
    for(int deg = order; deg <= order + 1; ++deg) {
      if(deg > 3)
        continue;
      r.interpolation_order(order);
      for(int i = 0; i < nx; ++i)
        for(int j = 0; j < ny; ++j)
          for(int k = 0; k < nz; ++k) {
            ln(i, j, k) =
                1000 * poly1(i, deg, 1) * poly1(j, deg, 0.7) * poly1(k, deg, 2);
            smp(i, j, k) = 500 * poly1(i, deg, -0.4) * poly1(j, deg, 1.1) *
                           poly1(k, deg, 0.5);
          }
      double max_err = 0, max_jac_err = 0;
      // Points whose 4 node window is in the grid along every axis
      for(double u : {1.0, 1.3, 2.5, 3.7, 5.9, nx - 3.2})
        for(double v : {1.1, 2.6, 4.45, ny - 3.01})
          for(double w : {1.0, 1.25, 1.5, 1.8}) {
            double x = r.x_start() + r.x_delta() * u;
            double y = r.y_start() + r.y_delta() * v;
            double z = r.z_start() + r.z_delta() * w;
            ImageCoordinate ic = r.image_coordinate(x, y, z);
            double lexp =
                1000 * poly1(u, deg, 1) * poly1(v, deg, 0.7) * poly1(w, deg, 2);
            double sexp = 500 * poly1(u, deg, -0.4) * poly1(v, deg, 1.1) *
                          poly1(w, deg, 0.5);
            // Relative: the values are large, and x, y, z to node index
            // has round off
            max_err =
                std::max({max_err, std::abs(ic.line - lexp) / std::abs(lexp),
                          std::abs(ic.sample - sexp) / std::abs(sexp)});
            Array<double, 2> jac = r.image_coordinate_jacobian(x, y, z);
            std::array<double, 3> jl = {
                1000 * dpoly1(u, deg, 1) * poly1(v, deg, 0.7) *
                    poly1(w, deg, 2) / r.x_delta(),
                1000 * poly1(u, deg, 1) * dpoly1(v, deg, 0.7) *
                    poly1(w, deg, 2) / r.y_delta(),
                1000 * poly1(u, deg, 1) * poly1(v, deg, 0.7) *
                    dpoly1(w, deg, 2) / r.z_delta()};
            std::array<double, 3> js = {
                500 * dpoly1(u, deg, -0.4) * poly1(v, deg, 1.1) *
                    poly1(w, deg, 0.5) / r.x_delta(),
                500 * poly1(u, deg, -0.4) * dpoly1(v, deg, 1.1) *
                    poly1(w, deg, 0.5) / r.y_delta(),
                500 * poly1(u, deg, -0.4) * poly1(v, deg, 1.1) *
                    dpoly1(w, deg, 0.5) / r.z_delta()};
            for(std::size_t c = 0; c < 3; ++c) {
              const int ci = static_cast<int>(c);
              max_jac_err = std::max(
                  {max_jac_err, std::abs(jac(0, ci) - jl[c]) / std::abs(jl[c]),
                   std::abs(jac(1, ci) - js[c]) / std::abs(js[c])});
            }
          }
      if(deg == order) {
        BOOST_CHECK_MESSAGE(max_err < 1e-11, "order " << order << " degree "
                                                      << deg << " error "
                                                      << max_err);
        BOOST_CHECK_MESSAGE(max_jac_err < 1e-8,
                            "order " << order << " degree " << deg
                                     << " jacobian error " << max_jac_err);
      } else {
        BOOST_CHECK_MESSAGE(max_err > 1e-5, "order " << order << " degree "
                                                     << deg << " error "
                                                     << max_err);
      }
    }
  // At the grid's nodes every order gives the node's value
  for(int order = 1; order <= 3; ++order) {
    r.interpolation_order(order);
    for(int i : {0, 1, nx - 1})
      for(int k : {0, nz - 1}) {
        ImageCoordinate ic = r.image_coordinate(r.x_start() + r.x_delta() * i,
                                                r.y_start() + r.y_delta() * 2,
                                                r.z_start() + r.z_delta() * k);
        BOOST_CHECK_CLOSE(ic.line, ln(i, 2, k), 1e-10);
      }
  }
  BOOST_CHECK_THROW(r.interpolation_order(0), Exception);
  BOOST_CHECK_THROW(r.interpolation_order(4), Exception);
}

BOOST_AUTO_TEST_CASE(interpolation_order_edge_and_nan)
{
  // At the edges of the grid the window is shifted back inside it (as
  // the independent evaluator does), so a polynomial of the grid's
  // order is still exact in the cells at the edges, and past the last
  // node (extrapolated with the last window's polynomial), for the
  // value and the jacobian.
  RsmGrid& r = *rg_from_rpc;
  Array<double, 3> ln = r.line_grid();
  const int nx = ln.rows(), ny = ln.cols(), nz = ln.depth();
  for(int order = 1; order <= 3; ++order) {
    r.interpolation_order(order);
    const int deg = order;
    for(int i = 0; i < nx; ++i)
      for(int j = 0; j < ny; ++j)
        for(int k = 0; k < nz; ++k)
          ln(i, j, k) =
              100 * poly1(i, deg, 1) * poly1(j, deg, 0.7) * poly1(k, deg, 2);
    double max_err = 0, max_jac_err = 0;
    for(double u : {0.0, 0.2, 0.4, 0.7, 1.4, nx - 2.6, nx - 1.6, nx - 1.3,
                    nx - 1.0, nx - 0.6})
      for(double v : {0.1, 0.6, ny - 1.5, ny - 0.3})
        for(double w : {0.0, 0.2, 0.5, 0.8, nz - 1.5, nz - 1.2, nz - 0.4}) {
          double x = r.x_start() + r.x_delta() * u;
          double y = r.y_start() + r.y_delta() * v;
          double z = r.z_start() + r.z_delta() * w;
          ImageCoordinate ic = r.image_coordinate(x, y, z);
          double expect =
              100 * poly1(u, deg, 1) * poly1(v, deg, 0.7) * poly1(w, deg, 2);
          max_err = std::max(max_err, std::abs((ic.line - expect) / expect));
          Array<double, 2> jac = r.image_coordinate_jacobian(x, y, z);
          std::array<double, 3> jl = {
              100 * dpoly1(u, deg, 1) * poly1(v, deg, 0.7) * poly1(w, deg, 2) /
                  r.x_delta(),
              100 * poly1(u, deg, 1) * dpoly1(v, deg, 0.7) * poly1(w, deg, 2) /
                  r.y_delta(),
              100 * poly1(u, deg, 1) * poly1(v, deg, 0.7) * dpoly1(w, deg, 2) /
                  r.z_delta()};
          for(std::size_t c = 0; c < 3; ++c)
            max_jac_err = std::max(
                max_jac_err, std::abs(jac(0, static_cast<int>(c)) - jl[c]) /
                                 std::abs(jl[c]));
        }
    BOOST_CHECK_MESSAGE(max_err < 1e-11,
                        "order " << order << " edge error " << max_err);
    BOOST_CHECK_MESSAGE(max_jac_err < 1e-8, "order " << order
                                                     << " edge jacobian error "
                                                     << max_jac_err);
  }
  // Next to a missing node, the order 3 interpolation falls back to the
  // run of nodes it has (the evaluator has no missing nodes): a
  // quadratic is still exact with 3 of them, and the value is never NaN.
  r.interpolation_order(3);
  for(int i = 0; i < nx; ++i)
    for(int j = 0; j < ny; ++j)
      for(int k = 0; k < nz; ++k)
        ln(i, j, k) = 100 * poly1(i, 2, 1) * poly1(j, 2, 0.7) * poly1(k, 2, 2);
  auto check = [&](double u, double v, double w) {
    ImageCoordinate ic = r.image_coordinate(r.x_start() + r.x_delta() * u,
                                            r.y_start() + r.y_delta() * v,
                                            r.z_start() + r.z_delta() * w);
    double expect = 100 * poly1(u, 2, 1) * poly1(v, 2, 0.7) * poly1(w, 2, 2);
    BOOST_CHECK_SMALL((ic.line - expect) / expect, 1e-11);
  };
  ln(5, 5, 1) = std::numeric_limits<double>::quiet_NaN();
  // Cell 6 to 7 along x: the window 5..8 lost node 5
  check(6.5, 5, 1);
  // Cell 4 to 5 along x: node 5 missing, node 4 there, the run is 3..4
  // (linear extrapolation is exact only for a linear function, so just
  // check it has a value)
  ImageCoordinate ic = r.image_coordinate(r.x_start() + r.x_delta() * 4.5,
                                          r.y_start() + r.y_delta() * 5,
                                          r.z_start() + r.z_delta() * 1);
  BOOST_CHECK(!std::isnan(ic.line));
  // A missing node at the edge: the shifted window 0..3 lost node 0, so
  // the first cell is interpolated with nodes 1..3 (a quadratic, exact)
  ln(0, 5, 1) = std::numeric_limits<double>::quiet_NaN();
  check(0.5, 5, 1);
}

BOOST_AUTO_TEST_CASE(interpolation_order_few_nodes)
{
  // An axis with fewer nodes than the order needs (mars_rsm's
  // correction grids have 3 in x) uses all of them: order 3 on 3 nodes
  // is a quadratic, exact for a quadratic everywhere along the axis.
  RsmGrid r(3, 6, 2);
  r.fit(*igc, *cconv, rpc.height_offset - rpc.height_scale,
        rpc.height_offset + rpc.height_scale, 0,
        static_cast<int>(rpc.line_offset * 2), 0,
        static_cast<int>(rpc.sample_offset * 2));
  BOOST_CHECK_EQUAL(r.interpolation_order(), 3);
  Array<double, 3> ln = r.line_grid();
  for(int i = 0; i < 3; ++i)
    for(int j = 0; j < 6; ++j)
      for(int k = 0; k < 2; ++k)
        ln(i, j, k) = 100 * poly1(i, 2, 1) * poly1(j, 3, 0.7) * poly1(k, 1, 2);
  for(double u : {0.0, 0.3, 1.0, 1.6, 2.0, 2.5})
    for(double v : {0.0, 0.4, 2.5, 4.7})
      for(double w : {0.0, 0.3, 1.0}) {
        ImageCoordinate ic = r.image_coordinate(r.x_start() + r.x_delta() * u,
                                                r.y_start() + r.y_delta() * v,
                                                r.z_start() + r.z_delta() * w);
        double expect =
            100 * poly1(u, 2, 1) * poly1(v, 3, 0.7) * poly1(w, 1, 2);
        BOOST_CHECK_SMALL((ic.line - expect) / expect, 1e-11);
      }
}

BOOST_AUTO_TEST_CASE(interpolation_order_tre)
{
  // The RSMGGA's INTORD (offset 168 of the TRE string) is the grid's
  // order, and is honoured when read (it was always written "1", and
  // ignored on read: findings 206 and 208).
  RsmGrid& r = *rg_from_rpc;
  for(int order = 1; order <= 3; ++order) {
    r.interpolation_order(order);
    std::string t = r.tre_string();
    BOOST_CHECK_EQUAL(t.substr(168, 1), std::to_string(order));
    std::shared_ptr<RsmGrid> r2 = RsmGrid::read_tre_string(t);
    BOOST_CHECK_EQUAL(r2->interpolation_order(), order);
    BOOST_CHECK_EQUAL(
        RsmGrid::read_tre_string(r2->tre_string())->interpolation_order(),
        order);
  }
  std::string t = r.tre_string();
  for(const char* bad : {"0", "4", " "}) {
    std::string t2 = t;
    t2.replace(168, 1, bad);
    try {
      RsmGrid::read_tre_string(t2);
      BOOST_FAIL("Should have thrown");
    } catch(const Exception& e) {
      BOOST_CHECK(std::string(e.what()).contains("interpolation order"));
    }
  }
}

namespace {
// Remove the plane extents (class version 4) from an RsmGrid XML archive
void erase_plane_extent(std::string& D)
{
  auto p = D.find("<plane_x0");
  const std::string end = "</plane_ny>";
  auto q = D.find(end);
  BOOST_REQUIRE(p != std::string::npos && q != std::string::npos);
  D.erase(p, q + end.size() - p);
}
} // namespace

BOOST_AUTO_TEST_CASE(interpolation_order_serialize)
{
  if(!have_serialize_supported())
    return;
  RsmGrid& r = *rg_from_rpc;
  r.interpolation_order(1);
  std::string d = serialize_write_string(rg_from_rpc);
  BOOST_CHECK_EQUAL(serialize_read_string<RsmGrid>(d)->interpolation_order(),
                    1);
  // An archive written before the order was saved (class version 2) was
  // evaluated with 3 points: it loads as order 2
  std::string old = d;
  const std::string v4 = "class_name=\"GeoCal::RsmGrid\" tracking_level=\"1\" "
                         "version=\"4\"";
  auto p = old.find(v4);
  BOOST_REQUIRE(p != std::string::npos);
  old.replace(p + v4.size() - 2, 1, "2");
  const std::string elem = "<interpolation_order>1</interpolation_order>";
  p = old.find(elem);
  BOOST_REQUIRE(p != std::string::npos);
  old.erase(p, elem.size());
  erase_plane_extent(old);
  BOOST_CHECK_EQUAL(serialize_read_string<RsmGrid>(old)->interpolation_order(),
                    2);
  // A fresh grid, and its clone, have order 3
  BOOST_CHECK_EQUAL(RsmGrid(3, 3, 3).interpolation_order(), 3);
  BOOST_CHECK_EQUAL(
      std::dynamic_pointer_cast<RsmGrid>(
          RsmGrid(3, 3, 3, false, 11, 11, 2, 2, 1, 1, "", "fake-1", 1).clone())
          ->interpolation_order(),
      1);
}

// A plane's extent is an edge (fix plan 2, section 18): the RSMGGA lets
// each plane have its own offset and size, and the window along x and y
// is shifted inside the plane's extent (as the independent evaluator
// does), not just inside the grid. So a polynomial of the grid's order
// is exact anywhere in the grid, at the edges of each plane and outside
// of a plane's extent (an extrapolation), the value and the jacobian.
BOOST_AUTO_TEST_CASE(ragged_plane_extent)
{
  RsmGrid& r = *rg_from_rpc;
  Array<double, 3> ln = r.line_grid();
  Array<double, 3> smp = r.sample_grid();
  const int nx = ln.rows(), ny = ln.cols(), nz = ln.depth();
  BOOST_REQUIRE(nz == 4);
  // The extents of the planes: x0, y0, nx, ny
  const std::array<std::array<int, 4>, 4> ext = {{{2, 0, nx - 5, ny},
                                                  {0, 3, nx - 2, ny - 3},
                                                  {5, 1, nx - 6, ny - 4},
                                                  {1, 2, nx - 1, ny - 2}}};
  // Write it with the planes trimmed (tre_string writes each plane's
  // nodes that have a value, with its offset), and read it back
  for(int k = 0; k < nz; ++k)
    for(int i = 0; i < nx; ++i)
      for(int j = 0; j < ny; ++j) {
        const auto& e = ext[static_cast<std::size_t>(k)];
        if(i < e[0] || i >= e[0] + e[2] || j < e[1] || j >= e[1] + e[3]) {
          ln(i, j, k) = std::numeric_limits<double>::quiet_NaN();
          smp(i, j, k) = std::numeric_limits<double>::quiet_NaN();
        }
      }
  std::shared_ptr<RsmGrid> rr = RsmGrid::read_tre_string(r.tre_string());
  BOOST_REQUIRE_EQUAL(rr->line_grid().rows(), nx);
  BOOST_REQUIRE_EQUAL(rr->line_grid().cols(), ny);
  for(int k = 0; k < nz; ++k) {
    const auto& e = ext[static_cast<std::size_t>(k)];
    BOOST_CHECK_EQUAL(rr->plane_extent(k).x0, e[0]);
    BOOST_CHECK_EQUAL(rr->plane_extent(k).y0, e[1]);
    BOOST_CHECK_EQUAL(rr->plane_extent(k).nx, e[2]);
    BOOST_CHECK_EQUAL(rr->plane_extent(k).ny, e[3]);
  }
  // A fitted grid's planes are the whole grid
  BOOST_CHECK_EQUAL(r.plane_extent(2).x0, 0);
  BOOST_CHECK_EQUAL(r.plane_extent(2).nx, nx);
  // Put exact polynomial values in each plane (the TRE has 2 fractional
  // digits)
  Array<double, 3> rln = rr->line_grid();
  for(int order = 1; order <= 3; ++order) {
    rr->interpolation_order(order);
    const int deg = order;
    for(int k = 0; k < nz; ++k) {
      const auto& e = ext[static_cast<std::size_t>(k)];
      for(int i = e[0]; i < e[0] + e[2]; ++i)
        for(int j = e[1]; j < e[1] + e[3]; ++j)
          rln(i, j, k) =
              100 * poly1(i, deg, 1) * poly1(j, deg, 0.7) * poly1(k, deg, 2);
    }
    double max_err = 0, max_jac_err = 0;
    int n = 0;
    for(int iu = 0; 0.37 * iu < nx - 0.05; ++iu)
      for(double v : {0.0, 0.4, 1.5, 2.2, 3.6, 5.5, ny - 4.5, ny - 3.3,
                      ny - 1.6, ny - 0.7})
        for(double w : {0.0, 0.3, 0.5, 1.2, 1.7, 2.5, 2.9}) {
          const double u = 0.37 * iu;
          double x = rr->x_start() + rr->x_delta() * u;
          double y = rr->y_start() + rr->y_delta() * v;
          double z = rr->z_start() + rr->z_delta() * w;
          ImageCoordinate ic = rr->image_coordinate(x, y, z);
          double expect =
              100 * poly1(u, deg, 1) * poly1(v, deg, 0.7) * poly1(w, deg, 2);
          max_err = std::max(max_err, std::abs((ic.line - expect) / expect));
          Array<double, 2> jac = rr->image_coordinate_jacobian(x, y, z);
          std::array<double, 3> jl = {
              100 * dpoly1(u, deg, 1) * poly1(v, deg, 0.7) * poly1(w, deg, 2) /
                  rr->x_delta(),
              100 * poly1(u, deg, 1) * dpoly1(v, deg, 0.7) * poly1(w, deg, 2) /
                  rr->y_delta(),
              100 * poly1(u, deg, 1) * poly1(v, deg, 0.7) * dpoly1(w, deg, 2) /
                  rr->z_delta()};
          for(std::size_t c = 0; c < 3; ++c)
            max_jac_err = std::max(
                max_jac_err, std::abs(jac(0, static_cast<int>(c)) - jl[c]) /
                                 std::abs(jl[c]));
          ++n;
        }
    BOOST_CHECK(n > 3000);
    BOOST_CHECK_MESSAGE(max_err < 1e-10,
                        "order " << order << " ragged error " << max_err);
    BOOST_CHECK_MESSAGE(max_jac_err < 1e-8,
                        "order " << order << " ragged jacobian error "
                                 << max_jac_err);
  }
  // A missing node inside a plane still falls back to a lower order: a
  // quadratic is exact with 3 of the 4 nodes, and the value is never NaN
  rr->interpolation_order(3);
  for(int k = 0; k < nz; ++k) {
    const auto& e = ext[static_cast<std::size_t>(k)];
    for(int i = e[0]; i < e[0] + e[2]; ++i)
      for(int j = e[1]; j < e[1] + e[3]; ++j)
        rln(i, j, k) = 100 * poly1(i, 2, 1) * poly1(j, 2, 0.7) * poly1(k, 2, 2);
  }
  rln(10, 10, 1) = std::numeric_limits<double>::quiet_NaN();
  ImageCoordinate ic = rr->image_coordinate(
      rr->x_start() + rr->x_delta() * 11.5, rr->y_start() + rr->y_delta() * 10,
      rr->z_start() + rr->z_delta() * 1);
  double expect = 100 * poly1(11.5, 2, 1) * poly1(10, 2, 0.7) * poly1(1, 2, 2);
  BOOST_CHECK_SMALL((ic.line - expect) / expect, 1e-11);
  rln(10, 10, 1) = 100 * poly1(10, 2, 1) * poly1(10, 2, 0.7) * poly1(1, 2, 2);
  // The extents are kept by serialization; an archive of class version 3
  // or older has planes of the whole grid
  if(have_serialize_supported()) {
    std::string d = serialize_write_string(rr);
    std::shared_ptr<RsmGrid> rs = serialize_read_string<RsmGrid>(d);
    for(int k = 0; k < nz; ++k) {
      BOOST_CHECK_EQUAL(rs->plane_extent(k).x0, rr->plane_extent(k).x0);
      BOOST_CHECK_EQUAL(rs->plane_extent(k).y0, rr->plane_extent(k).y0);
      BOOST_CHECK_EQUAL(rs->plane_extent(k).nx, rr->plane_extent(k).nx);
      BOOST_CHECK_EQUAL(rs->plane_extent(k).ny, rr->plane_extent(k).ny);
    }
    double x = rr->x_start() + rr->x_delta() * 0.5;
    double y = rr->y_start() + rr->y_delta() * 1.2;
    double z = rr->z_start() + rr->z_delta() * 1.4;
    BOOST_CHECK_CLOSE(rs->image_coordinate(x, y, z).line,
                      rr->image_coordinate(x, y, z).line, 1e-12);
    const std::string v4 =
        "class_name=\"GeoCal::RsmGrid\" tracking_level=\"1\" "
        "version=\"4\"";
    auto p = d.find(v4);
    BOOST_REQUIRE(p != std::string::npos);
    d.replace(p + v4.size() - 2, 1, "3");
    erase_plane_extent(d);
    rs = serialize_read_string<RsmGrid>(d);
    BOOST_CHECK_EQUAL(rs->plane_extent(1).x0, 0);
    BOOST_CHECK_EQUAL(rs->plane_extent(1).nx, nx);
    BOOST_CHECK_EQUAL(rs->plane_extent(1).ny, ny);
  }
  // A clone is a copy: the same planes and values (P16 S19)
  auto cl = std::dynamic_pointer_cast<RsmGrid>(rr->clone());
  for(int k = 0; k < rr->number_z(); ++k) {
    BOOST_CHECK_EQUAL(cl->plane_extent(k).x0, rr->plane_extent(k).x0);
    BOOST_CHECK_EQUAL(cl->plane_extent(k).nx, rr->plane_extent(k).nx);
  }
  {
    double x = rr->x_start() + rr->x_delta() * 11.5;
    double y = rr->y_start() + rr->y_delta() * 10;
    double z = rr->z_start() + rr->z_delta() * 1;
    BOOST_CHECK_CLOSE(cl->image_coordinate(x, y, z).line,
                      rr->image_coordinate(x, y, z).line, 1e-12);
  }
}

BOOST_AUTO_TEST_SUITE_END()
