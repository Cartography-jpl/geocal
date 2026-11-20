#include "unit_test_support.h"
#include <cmath>
#include "rsm_grid.h"
#include "rsm_fixture.h"
#include "local_rectangular_coordinate.h"
#include "rsm_rational_polynomial.h"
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
  blitz::Array<double, 2> jac_exp(2,3);
  double eps = 1e-6;
  ImageCoordinate ic_x = r.image_coordinate(gp.longitude()+eps, gp.latitude(),
					  gp.height_reference_surface());
  ImageCoordinate ic_y = r.image_coordinate(gp.longitude(), gp.latitude()+eps,
					  gp.height_reference_surface());
  ImageCoordinate ic_z = r.image_coordinate(gp.longitude(), gp.latitude(),
					    gp.height_reference_surface()+eps);
  jac_exp(0,0) = (ic_x.line - ic.line)/eps;
  jac_exp(0,1) = (ic_y.line - ic.line)/eps;
  jac_exp(0,2) = (ic_z.line - ic.line)/eps;
  jac_exp(1,0) = (ic_x.sample - ic.sample)/eps;
  jac_exp(1,1) = (ic_y.sample - ic.sample)/eps;
  jac_exp(1,2) = (ic_z.sample - ic.sample)/eps;
  Array<double, 2> jac =
    r.image_coordinate_jacobian(gp.longitude(), gp.latitude(),
				gp.height_reference_surface());
  if(false)
    std::cerr << "jac: " << jac << "\n"
	      << "jac_exp: " << jac_exp << "\n";
  BOOST_CHECK_MATRIX_CLOSE_TOL(jac, jac_exp,1e-2);
}

BOOST_AUTO_TEST_CASE(tre)
{
  RsmGrid& r = *rg_from_rpc;
  boost::shared_ptr<RsmGrid> r2 =
    RsmGrid::read_tre_string(r.tre_string());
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
  boost::shared_ptr<RsmGrid> rr = 
    serialize_read_string<RsmGrid>(d);
  ImageCoordinate ic_expect = rpc.image_coordinate(gp);
  ImageCoordinate ic = rr->image_coordinate(gp.longitude(), gp.latitude(),
					    gp.height_reference_surface());
  BOOST_CHECK_CLOSE(ic_expect.line, ic.line, 1e-4);
  BOOST_CHECK_CLOSE(ic_expect.sample, ic.sample, 1e-2);
}

BOOST_AUTO_TEST_CASE(problem_case)
{
  // Specific error case we ran into with testing. Don't normally run
  // this, but leave in place in case we need to come back to this.
  return;
  boost::shared_ptr<Rsm> rsm = serialize_read_binary<Rsm>("/home/smyth/Local/RsmPlay/rsm_test.bin");
  boost::shared_ptr<GroundCoordinate> gc = serialize_read<GroundCoordinate>("/home/smyth/Local/RsmPlay/test_point.xml");
  ImageCoordinate ic;
  bool in_valid_range;
  std::cerr << "gc: " << *gc << "\n";
  rsm->image_coordinate(*gc, ic, in_valid_range);
  std::cerr << "ic: " << ic << "\n";
}

// RsmGrid::max_x/y/z are the last grid node, start + delta * (number - 1)
// (they used to be start + delta * number).
BOOST_AUTO_TEST_CASE(max_is_last_node)
{
  double hmin = rpc.height_offset - rpc.height_scale;
  double hmax = rpc.height_offset + rpc.height_scale;
  RsmRationalPolynomial rp(1, 1, 1, 0, 0, 0, 1, 0);
  rp.fit(*igc, *cconv, hmin, hmax, 0, rpc.line_offset * 2, 0,
         rpc.sample_offset * 2);
  RsmGrid g(20, 20, 4, false);
  g.fit_corr(*igc, *cconv, rp);
  BOOST_CHECK_CLOSE(g.max_z(), rp.max_z(), 1e-6);
  BOOST_CHECK_CLOSE(g.max_x(), g.x_start() + g.x_delta() * (g.number_x(0) - 1),
                    1e-8);
}

// fit used to overwrite the z spacing set_z_range gave
BOOST_AUTO_TEST_CASE(set_z_range_fit)
{
  boost::shared_ptr<LocalRcConverter> lconv =
    boost::make_shared<LocalRcConverter>
    (boost::make_shared<LocalRcParameter>(*igc));
  RsmGrid g(20, 20, 4);
  g.set_z_range(-500, 500);
  g.fit(*igc, *lconv, 0, 0, 0, rpc.line_offset * 2, 0, rpc.sample_offset * 2);
  BOOST_CHECK_CLOSE(g.z_start(), -500, 1e-8);
  BOOST_CHECK_CLOSE(g.z_delta(), 1000.0 / 3, 1e-8);
}

// Line and sample have their own number of fractional digits in the TRE
// (the sample values used to be scaled with the line's count, on write and
// read).
BOOST_AUTO_TEST_CASE(tre_sample_digits)
{
  RsmGrid& r = *rg_from_rpc;
  r.total_number_row_digit(6);
  r.total_number_col_digit(8);
  r.number_fractional_row_digit(1);
  r.number_fractional_col_digit(3);
  boost::shared_ptr<RsmGrid> r4 = RsmGrid::read_tre_string(r.tre_string());
  BOOST_CHECK_EQUAL(r4->number_fractional_col_digit(), 3);
  BOOST_CHECK_SMALL(r4->sample_grid()(7, 8, 2) - r.sample_grid()(7, 8, 2),
                    1e-3);
  BOOST_CHECK_SMALL(r4->line_grid()(7, 8, 2) - r.line_grid()(7, 8, 2), 0.1);
}

BOOST_AUTO_TEST_CASE(initial_grid_nan)
{
  // geocal 2.0 Phase 10 finding 14: the grid was uninitialized memory
  // before a fit.
  RsmGrid g(3, 4, 2);
  bool all_nan = true;
  for(int i = 0; i < 3; ++i)
    for(int j = 0; j < 4; ++j)
      for(int k = 0; k < 2; ++k)
        all_nan = all_nan && std::isnan(g.line_grid()(i, j, k)) &&
                  std::isnan(g.sample_grid()(i, j, k));
  BOOST_CHECK(all_nan);
  // A negative size raises (the fill would write outside the array)
  BOOST_CHECK_THROW(RsmGrid(-1, 1, 1), Exception);
  BOOST_CHECK_THROW(RsmGrid(1, -1, 1), Exception);
  BOOST_CHECK_THROW(RsmGrid(1, 1, -1), Exception);
}

BOOST_AUTO_TEST_SUITE_END()
