#include "unit_test_support.h"
#include "rsm_adjustable_parameter_a.h"
#include "rsm.h"
#include "rsm_image_ground_connection.h"
#include "rsm_fixture.h"
#include "local_rectangular_coordinate.h"
using namespace GeoCal;
using namespace blitz;

  
BOOST_FIXTURE_TEST_SUITE(rsm_adjustable_parameter_a, RsmFixture)
BOOST_AUTO_TEST_CASE(basic_test)
{
  Rsm r(rp_from_rpc, cconv);
  boost::shared_ptr<RsmAdjustableParameterA> adj = boost::make_shared<RsmAdjustableParameterA>(*igc, *r.rsm_id(), "Triangulation_1", true, false, false);
  r.rsm_adjustable_parameter(adj);
  if(false)
    std::cerr << r << "\n";
  ImageCoordinate ic_expect = rpc.image_coordinate(gp);
  ImageCoordinate ic;
  bool in_valid_range;
  r.image_coordinate(gp, ic, in_valid_range);
  BOOST_CHECK(in_valid_range);
  BOOST_CHECK_CLOSE(ic_expect.line, ic.line, 1e-4);
  BOOST_CHECK_CLOSE(ic_expect.sample, ic.sample, 1e-4);
  boost::shared_ptr<GroundCoordinate> gpcalc =
    r.ground_coordinate_z(ic_expect, gp.height_reference_surface());
  BOOST_CHECK(distance(gp, *gpcalc) < 1.0);
}

BOOST_AUTO_TEST_CASE(image_correction_jac_test)
{
  boost::shared_ptr<Rsm> r = boost::make_shared<Rsm>(rp_from_rpc, cconv);
  RsmImageGroundConnection rigc(r, boost::make_shared<SimpleDem>(),
		boost::make_shared<MemoryRasterImage>(2000, 2000, 0));
  boost::shared_ptr<RsmAdjustableParameterA> adj = boost::make_shared<RsmAdjustableParameterA>(*igc, *r->rsm_id(), "Triangulation_1", true, false, false);
  r->rsm_adjustable_parameter(adj);
  ImageCoordinate ic_expect = rpc.image_coordinate(gp);
  ImageCoordinate ic = rigc.image_coordinate(gp);
  BOOST_CHECK_CLOSE(ic_expect.line, ic.line, 1e-4);
  BOOST_CHECK_CLOSE(ic_expect.sample, ic.sample, 1e-4);
  blitz::Array<double, 1> eps(rigc.parameter_subset().rows());
  eps = 1e-2;
  blitz::Array<double, 2> jacfd = rigc.image_coordinate_jac_parm_fd(gp, eps);
  blitz::Array<double, 2> jac = rigc.image_coordinate_jac_parm(gp);
  if(false)
    std::cerr << jacfd << "\n"
	      << jac << "\n";
  BOOST_CHECK_MATRIX_CLOSE_TOL(jacfd, jac, 1e-4);
}

BOOST_AUTO_TEST_CASE(ground_rotation_jac_test)
{
  double hmin = rpc.height_offset - rpc.height_scale;
  double hmax = rpc.height_offset + rpc.height_scale;
  boost::shared_ptr<Rsm> r = boost::make_shared<Rsm>
    (boost::make_shared<RsmRationalPolynomial>(3,3,3,3,3,3,3,3),
     boost::make_shared<LocalRcConverter>(boost::make_shared<LocalRcParameter>(*igc)));
  r->fit(*igc, hmin, hmax);
  ImageCoordinate ic_expect = rpc.image_coordinate(gp);
  ImageCoordinate ic;
  bool in_valid_range;
  r->image_coordinate(gp, ic, in_valid_range);
  BOOST_CHECK_CLOSE(ic_expect.line, ic.line, 1e-2);
  BOOST_CHECK_CLOSE(ic_expect.sample, ic.sample, 1e-2);

  RsmImageGroundConnection rigc(r, boost::make_shared<SimpleDem>(),
		boost::make_shared<MemoryRasterImage>(100, 300, 0));
  boost::shared_ptr<RsmAdjustableParameterA> adj = boost::make_shared<RsmAdjustableParameterA>(*igc, *r->rsm_id(), "Triangulation_1", false, true, false);
  r->rsm_adjustable_parameter(adj);
  blitz::Array<double, 1> eps(rigc.parameter_subset().rows());
  eps = 1e-6;
  blitz::Array<double, 2> jacfd = rigc.image_coordinate_jac_parm_fd(gp, eps);
  blitz::Array<double, 2> jac = rigc.image_coordinate_jac_parm(gp);
  if(false)
    std::cerr << jacfd << "\n"
	      << jac << "\n";
  BOOST_CHECK_MATRIX_CLOSE_TOL(jacfd, jac, 1e-3);
}

BOOST_AUTO_TEST_CASE(ground_correction_jac_test)
{
  double hmin = rpc.height_offset - rpc.height_scale;
  double hmax = rpc.height_offset + rpc.height_scale;
  boost::shared_ptr<Rsm> r = boost::make_shared<Rsm>
    (boost::make_shared<RsmRationalPolynomial>(3,3,3,3,3,3,3,3),
     boost::make_shared<LocalRcConverter>(boost::make_shared<LocalRcParameter>(*igc)));
  r->fit(*igc, hmin, hmax);
  ImageCoordinate ic_expect = rpc.image_coordinate(gp);
  ImageCoordinate ic;
  bool in_valid_range;
  r->image_coordinate(gp, ic, in_valid_range);
  BOOST_CHECK_CLOSE(ic_expect.line, ic.line, 1e-2);
  BOOST_CHECK_CLOSE(ic_expect.sample, ic.sample, 1e-2);

  RsmImageGroundConnection rigc(r, boost::make_shared<SimpleDem>(),
		boost::make_shared<MemoryRasterImage>(100, 300, 0));
  boost::shared_ptr<RsmAdjustableParameterA> adj = boost::make_shared<RsmAdjustableParameterA>(*igc, *r->rsm_id(), "Triangulation_1", false, false, true);
  r->rsm_adjustable_parameter(adj);
  blitz::Array<double, 1> eps(rigc.parameter_subset().rows());
  eps = 1e-6;
  blitz::Array<double, 2> jacfd = rigc.image_coordinate_jac_parm_fd(gp, eps);
  blitz::Array<double, 2> jac = rigc.image_coordinate_jac_parm(gp);
  if(false)
    std::cerr << jacfd << "\n"
	      << jac << "\n";
  BOOST_CHECK_MATRIX_CLOSE_TOL(jacfd, jac, 1e-3);
}

BOOST_AUTO_TEST_CASE(tre)
{
}

BOOST_AUTO_TEST_CASE(serialize)
{
  if(!have_serialize_supported())
    return;
  Rsm r(rp_from_rpc, cconv);
  boost::shared_ptr<RsmAdjustableParameterA> adj = boost::make_shared<RsmAdjustableParameterA>(*igc, *r.rsm_id(), "Triangulation_1", true, false, false);
  std::string d = serialize_write_string(adj);
  if(false)
    std::cerr << d;
  boost::shared_ptr<RsmAdjustableParameterA> radj =
    serialize_read_string<RsmAdjustableParameterA>(d);
  BOOST_CHECK_EQUAL(adj->image_identifier(), radj->image_identifier());
  BOOST_CHECK_EQUAL(adj->rsm_support_data_edition(),
		    radj->rsm_support_data_edition());
  BOOST_CHECK_EQUAL(adj->triangulation_id(),
		    radj->triangulation_id());
  BOOST_CHECK_MATRIX_CLOSE(adj->parameter(),
			   radj->parameter());
}
// activate_ground_correction includes "Ground X proportional to X index"
// (full parameter 27; it used to be skipped).
BOOST_AUTO_TEST_CASE(ground_correction_parameters)
{
  Rsm r(rp_from_rpc, cconv);
  RsmAdjustableParameterA adj(*igc, *r.rsm_id(), "Tri_1", false, false, true);
  BOOST_CHECK_EQUAL(adj.parameter_name().size(), 12u);
  BOOST_CHECK_EQUAL(adj.parameter_name()[3], "Ground X proportional to X index");
  RsmAdjustableParameterA adj2(*igc, *r.rsm_id(), "Tri_1", true, true, true);
  BOOST_CHECK_EQUAL(adj2.parameter().rows(), 20 + 7 + 9);
}

// Printing a default constructed object used to dereference a null
// coordinate converter.
BOOST_AUTO_TEST_CASE(print_default_constructed)
{
  RsmAdjustableParameterA d;
  std::ostringstream os;
  os << d;
  BOOST_CHECK(os.str().find("(none)") != std::string::npos);
}

BOOST_AUTO_TEST_SUITE_END()
