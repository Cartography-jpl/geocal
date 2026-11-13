#include "unit_test_support.h"
#include "rsm_adjustable_parameter_b.h"
#include "rsm.h"
#include "rsm_image_ground_connection.h"
#include "rsm_fixture.h"
#include "local_rectangular_coordinate.h"
using namespace GeoCal;
using namespace blitz;

  
BOOST_FIXTURE_TEST_SUITE(rsm_adjustable_parameter_b, RsmFixture)
BOOST_AUTO_TEST_CASE(basic_test)
{
  Rsm r(rp_from_rpc, cconv);
  auto adj = boost::make_shared<RsmAdjustableParameterB>
    (*igc, -100, 100, *r.rsm_id(), "Triangulation_1");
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
  auto r = boost::make_shared<Rsm>(rp_from_rpc, cconv);
  RsmImageGroundConnection rigc(r, boost::make_shared<SimpleDem>(),
		boost::make_shared<MemoryRasterImage>(100, 300, 0));
  auto adj = boost::make_shared<RsmAdjustableParameterB>
    (*igc, -100, 100, *r->rsm_id(), "Triangulation_1");    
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
  auto r = boost::make_shared<Rsm>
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
  auto adj = boost::make_shared<RsmAdjustableParameterB>
    (*igc, -100, 100, *r->rsm_id(), "Triangulation_1");    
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
  auto r = boost::make_shared<Rsm>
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
  auto adj = boost::make_shared<RsmAdjustableParameterB>
    (*igc, -100, 100, *r->rsm_id(), "Triangulation_1");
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

BOOST_AUTO_TEST_CASE(serialize)
{
  if(!have_serialize_supported())
    return;
  Rsm r(rp_from_rpc, cconv);
  auto adj = boost::make_shared<RsmAdjustableParameterB>
    (*igc, -100, 100, *r.rsm_id(), "Triangulation_1");
  std::string d = serialize_write_string(adj);
  if(false)
    std::cerr << d;
  boost::shared_ptr<RsmAdjustableParameterB> radj =
    serialize_read_string<RsmAdjustableParameterB>(d);
  BOOST_CHECK_EQUAL(adj->image_identifier(), radj->image_identifier());
  BOOST_CHECK_EQUAL(adj->rsm_support_data_edition(),
		    radj->rsm_support_data_edition());
  BOOST_CHECK_EQUAL(adj->triangulation_id(),
		    radj->triangulation_id());
  BOOST_CHECK_MATRIX_CLOSE(adj->parameter(),
			   radj->parameter());
}
// Ground space parameters (APTYP G) aren't supported: an exception, rather
// than skipping their fields and misreading the rest of the TRE.
BOOST_AUTO_TEST_CASE(ground_space_parameters_not_supported)
{
  Rsm r(rp_from_rpc, cconv);
  boost::shared_ptr<RsmAdjustableParameterB> adj =
    boost::make_shared<RsmAdjustableParameterB>(*igc, -100, 100, *r.rsm_id(),
                                                "Tri_B");
  blitz::Array<int, 2> rp(2, 3), cp(2, 3);
  rp = 1, 0, 0, 0, 1, 1;
  cp = 0, 0, 0, 2, 0, 0;
  adj->row_power(rp);
  adj->col_power(cp);
  blitz::Array<double, 1> p(4);
  p = 2.0, -3.0, 0.5, 4.0;
  adj->parameter(p);
  std::string t = adj->tre_string();
  BOOST_CHECK_NO_THROW(RsmAdjustableParameterB::read_tre_string(t));
  std::string bad = t;
  size_t pos = 80 + 40 + 40 + 2;
  BOOST_CHECK_EQUAL(bad[pos], 'I');
  bad[pos] = 'G';
  BOOST_CHECK_THROW(RsmAdjustableParameterB::read_tre_string(bad), Exception);
}

// Printing a default constructed object used to dereference a null
// coordinate converter.
BOOST_AUTO_TEST_CASE(print_default_constructed)
{
  RsmBParameterDesc d;
  std::ostringstream os;
  os << d;
  BOOST_CHECK(os.str().find("(none)") != std::string::npos);
  RsmAdjustableParameterB d2;
  std::ostringstream os2;
  d2.print(os2);
  BOOST_CHECK(os2.str().find("(none)") != std::string::npos);
}

BOOST_AUTO_TEST_SUITE_END()
