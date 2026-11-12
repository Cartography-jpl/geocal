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
  boost::shared_ptr<RsmAdjustableParameterA> adj =
      boost::make_shared<RsmAdjustableParameterA>(
          *igc, *r.rsm_id(), "Triangulation_1", true, false, false);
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
  RsmImageGroundConnection rigc(
      r, boost::make_shared<SimpleDem>(),
      boost::make_shared<MemoryRasterImage>(2000, 2000, 0));
  boost::shared_ptr<RsmAdjustableParameterA> adj =
      boost::make_shared<RsmAdjustableParameterA>(
          *igc, *r->rsm_id(), "Triangulation_1", true, false, false);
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
    std::cerr << jacfd << "\n" << jac << "\n";
  BOOST_CHECK_MATRIX_CLOSE_TOL(jacfd, jac, 1e-4);
}

BOOST_AUTO_TEST_CASE(ground_rotation_jac_test)
{
  double hmin = rpc.height_offset - rpc.height_scale;
  double hmax = rpc.height_offset + rpc.height_scale;
  boost::shared_ptr<Rsm> r = boost::make_shared<Rsm>(
      boost::make_shared<RsmRationalPolynomial>(3, 3, 3, 3, 3, 3, 3, 3),
      boost::make_shared<LocalRcConverter>(
          boost::make_shared<LocalRcParameter>(*igc)));
  r->fit(*igc, hmin, hmax);
  ImageCoordinate ic_expect = rpc.image_coordinate(gp);
  ImageCoordinate ic;
  bool in_valid_range;
  r->image_coordinate(gp, ic, in_valid_range);
  BOOST_CHECK_CLOSE(ic_expect.line, ic.line, 1e-2);
  BOOST_CHECK_CLOSE(ic_expect.sample, ic.sample, 1e-2);

  RsmImageGroundConnection rigc(
      r, boost::make_shared<SimpleDem>(),
      boost::make_shared<MemoryRasterImage>(100, 300, 0));
  boost::shared_ptr<RsmAdjustableParameterA> adj =
      boost::make_shared<RsmAdjustableParameterA>(
          *igc, *r->rsm_id(), "Triangulation_1", false, true, false);
  r->rsm_adjustable_parameter(adj);
  blitz::Array<double, 1> eps(rigc.parameter_subset().rows());
  eps = 1e-6;
  blitz::Array<double, 2> jacfd = rigc.image_coordinate_jac_parm_fd(gp, eps);
  blitz::Array<double, 2> jac = rigc.image_coordinate_jac_parm(gp);
  if(false)
    std::cerr << jacfd << "\n" << jac << "\n";
  BOOST_CHECK_MATRIX_CLOSE_TOL(jacfd, jac, 1e-3);
}

BOOST_AUTO_TEST_CASE(ground_correction_jac_test)
{
  double hmin = rpc.height_offset - rpc.height_scale;
  double hmax = rpc.height_offset + rpc.height_scale;
  boost::shared_ptr<Rsm> r = boost::make_shared<Rsm>(
      boost::make_shared<RsmRationalPolynomial>(3, 3, 3, 3, 3, 3, 3, 3),
      boost::make_shared<LocalRcConverter>(
          boost::make_shared<LocalRcParameter>(*igc)));
  r->fit(*igc, hmin, hmax);
  ImageCoordinate ic_expect = rpc.image_coordinate(gp);
  ImageCoordinate ic;
  bool in_valid_range;
  r->image_coordinate(gp, ic, in_valid_range);
  BOOST_CHECK_CLOSE(ic_expect.line, ic.line, 1e-2);
  BOOST_CHECK_CLOSE(ic_expect.sample, ic.sample, 1e-2);

  RsmImageGroundConnection rigc(
      r, boost::make_shared<SimpleDem>(),
      boost::make_shared<MemoryRasterImage>(100, 300, 0));
  boost::shared_ptr<RsmAdjustableParameterA> adj =
      boost::make_shared<RsmAdjustableParameterA>(
          *igc, *r->rsm_id(), "Triangulation_1", false, false, true);
  r->rsm_adjustable_parameter(adj);
  blitz::Array<double, 1> eps(rigc.parameter_subset().rows());
  eps = 1e-6;
  blitz::Array<double, 2> jacfd = rigc.image_coordinate_jac_parm_fd(gp, eps);
  blitz::Array<double, 2> jac = rigc.image_coordinate_jac_parm(gp);
  if(false)
    std::cerr << jacfd << "\n" << jac << "\n";
  BOOST_CHECK_MATRIX_CLOSE_TOL(jacfd, jac, 1e-3);
}

BOOST_AUTO_TEST_CASE(image_correction_values)
{
  // Constant and linear image corrections shift the line/sample by the
  // amount computed by hand from the polynomial in the RSM spec.
  Rsm r(rp_from_rpc, cconv);
  ImageCoordinate ic0;
  bool ok;
  r.image_coordinate(gp, ic0, ok);
  auto adj = boost::make_shared<RsmAdjustableParameterA>(
      *igc, *r.rsm_id(), "Tri_1", true, false, false);
  BOOST_CHECK(!adj->has_ground_coordinate_parameter());
  r.rsm_adjustable_parameter(adj);
  BOOST_CHECK_EQUAL(adj->parameter().rows(), 20);
  blitz::Array<double, 1> p(20);
  p = 0;
  p(0) = 1.5;    // row constant
  p(10) = -2.25; // col constant
  adj->parameter(p);
  ImageCoordinate ic1;
  r.image_coordinate(gp, ic1, ok);
  BOOST_CHECK_SMALL(ic1.line - ic0.line - 1.5, 1e-8);
  BOOST_CHECK_SMALL(ic1.sample - ic0.sample + 2.25, 1e-8);
  // Linear in local x, y, z, plus a cross term.
  double x, y, z;
  adj->coordinate_converter()->convert_to_coordinate(gp, x, y, z);
  p = 0;
  p(1) = 1e-3;   // row x
  p(8) = 2e-5;   // row y*z
  p(13) = -4e-3; // col z
  p(15) = 3e-6;  // col x*y
  adj->parameter(p);
  r.image_coordinate(gp, ic1, ok);
  BOOST_CHECK_SMALL(ic1.line - ic0.line - (1e-3 * x + 2e-5 * y * z), 1e-6);
  BOOST_CHECK_SMALL(ic1.sample - ic0.sample - (-4e-3 * z + 3e-6 * x * y), 1e-6);
  // Wrong size parameter
  blitz::Array<double, 1> bad(5);
  bad = 0;
  BOOST_CHECK_THROW(adj->parameter(bad), Exception);
  // Names
  BOOST_CHECK_EQUAL(adj->parameter_name().size(), 20u);
  BOOST_CHECK_EQUAL(adj->parameter_name()[1], "Image row X");
  // Printing
  std::ostringstream os;
  os << *adj;
  BOOST_CHECK(os.str().contains("RsmAdjustableParameterA"));
}

BOOST_AUTO_TEST_CASE(ground_adjustment_values)
{
  // Ground translation, rotation and scale from the RSM spec equations
  Rsm r(rp_from_rpc, cconv);
  auto adj = boost::make_shared<RsmAdjustableParameterA>(
      *igc, *r.rsm_id(), "Tri_1", false, true, false);
  BOOST_CHECK(adj->has_ground_coordinate_parameter());
  BOOST_CHECK_EQUAL(adj->parameter().rows(), 7);
  double x, y, z;
  adj->coordinate_converter()->convert_to_coordinate(gp, x, y, z);
  blitz::Array<double, 1> p(7);
  boost::shared_ptr<GroundCoordinate> gadj;
  double dl, ds;
  // Pure translation
  p = 10, -5, 3, 0, 0, 0, 0;
  adj->parameter(p);
  adj->adjustment(gp, gadj, dl, ds);
  double xa, ya, za;
  adj->coordinate_converter()->convert_to_coordinate(*gadj, xa, ya, za);
  BOOST_CHECK_SMALL(xa - x - 10, 1e-6);
  BOOST_CHECK_SMALL(ya - y + 5, 1e-6);
  BOOST_CHECK_SMALL(za - z - 3, 1e-6);
  BOOST_CHECK_EQUAL(dl, 0);
  BOOST_CHECK_EQUAL(ds, 0);
  // Rotation (alpha about x, beta about y, kappa about z, small angles) and
  // scale
  double alpha = 1e-4, beta = -2e-4, kappa = 3e-4, sc = 1e-5;
  p = 0, 0, 0, alpha, beta, kappa, sc;
  adj->parameter(p);
  adj->adjustment(gp, gadj, dl, ds);
  adj->coordinate_converter()->convert_to_coordinate(*gadj, xa, ya, za);
  BOOST_CHECK_SMALL(xa - x - (sc * x + kappa * y - beta * z), 1e-6);
  BOOST_CHECK_SMALL(ya - y - (-kappa * x + sc * y + alpha * z), 1e-6);
  BOOST_CHECK_SMALL(za - z - (beta * x - alpha * y + sc * z), 1e-6);
  // With derivative version agrees
  ArrayAd<double, 1> pad(7, 7);
  pad.value() = p;
  pad.jacobian() = 0;
  for(int i = 0; i < 7; ++i)
    pad.jacobian()(i, i) = 1;
  adj->parameter_with_derivative(pad);
  ArrayAd<double, 1> cfadj;
  AutoDerivative<double> ldelta, sdelta;
  adj->adjustment_with_derivative(gp, cfadj, ldelta, sdelta);
  BOOST_CHECK_EQUAL(cfadj.rows(), 3);
  boost::shared_ptr<CartesianFixed> cfa = gadj->convert_to_cf();
  for(int i = 0; i < 3; ++i)
    BOOST_CHECK_SMALL(
        cfadj.value()(i) - cfa->position[static_cast<std::size_t>(i)], 1e-5);
  // Derivative of the adjusted position wrt translation is the unit
  // vector in local coordinates, so has length 1
  p = 0;
  adj->parameter(p);
  pad.value() = 0;
  adj->parameter_with_derivative(pad);
  adj->adjustment_with_derivative(gp, cfadj, ldelta, sdelta);
  for(int k = 0; k < 3; ++k) {
    double n2 = 0;
    for(int i = 0; i < 3; ++i)
      n2 += cfadj.jacobian()(i, k) * cfadj.jacobian()(i, k);
    BOOST_CHECK_CLOSE(n2, 1.0, 1e-6);
  }
}

BOOST_AUTO_TEST_CASE(tre_round_trip)
{
  Rsm r(rp_from_rpc, cconv);
  r.rsm_id()->image_identifier("adj_image");
  auto adj = boost::make_shared<RsmAdjustableParameterA>(
      *igc, *r.rsm_id(), "Tri_3", true, true, true);
  int n = adj->parameter().rows();
  // image, ground rotation, and the 9 proportional ground terms
  BOOST_CHECK_EQUAL(n, 20 + 7 + 9);
  blitz::Array<double, 1> p(n);
  for(int i = 0; i < n; ++i)
    p(i) = 0.01 * (i + 1) * (i % 2 ? -1 : 1);
  adj->parameter(p);
  std::string t = adj->tre_string();
  auto adj2 = RsmAdjustableParameterA::read_tre_string(t);
  BOOST_CHECK_EQUAL(adj2->image_identifier(), "adj_image");
  BOOST_CHECK_EQUAL(adj2->triangulation_id(), "Tri_3");
  BOOST_CHECK_MATRIX_CLOSE(adj2->parameter(), p);
  BOOST_CHECK(adj2->parameter_name() == adj->parameter_name());
  BOOST_CHECK(adj2->has_ground_coordinate_parameter());
  BOOST_CHECK_EQUAL(adj2->tre_string().size(), t.size());
  // Adjusted ground coordinates agree
  boost::shared_ptr<GroundCoordinate> g1, g2;
  double l1, s1, l2, s2;
  adj->adjustment(gp, g1, l1, s1);
  adj2->adjustment(gp, g2, l2, s2);
  BOOST_CHECK(distance(*g1, *g2) < 1e-4);
  BOOST_CHECK_SMALL(l1 - l2, 1e-4);
  BOOST_CHECK_SMALL(s1 - s2, 1e-4);
  // Bad TRE
  BOOST_CHECK_THROW(
      RsmAdjustableParameterA::read_tre_string(t.substr(0, t.size() - 4)),
      Exception);
  BOOST_CHECK_THROW(RsmAdjustableParameterA::read_tre_string(""), Exception);
}

BOOST_AUTO_TEST_CASE(naif_code_test)
{
  Rsm r(rp_from_rpc, cconv);
  RsmAdjustableParameterA adj(*igc, *r.rsm_id(), "Tri_1", true, false, false);
  BOOST_CHECK_EQUAL(adj.naif_code(), CoordinateConverter::EARTH_NAIF_CODE);
  adj.naif_code(499);
  BOOST_CHECK_EQUAL(adj.naif_code(), 499);
  adj.naif_code(CoordinateConverter::EARTH_NAIF_CODE);
  BOOST_CHECK_EQUAL(adj.naif_code(), CoordinateConverter::EARTH_NAIF_CODE);
}

BOOST_AUTO_TEST_CASE(rsm_with_parameters_roundtrip)
{
  // Rsm::mapping_matrix needs adjustable parameter on the Rsm, the jacobian
  // on the Igc, and a LocalRcConverter. Here check the failure messages.
  Rsm r(rp_from_rpc, cconv);
  double hmin = rpc.height_offset - rpc.height_scale;
  double hmax = rpc.height_offset + rpc.height_scale;
  // Igc without parameters has an empty jacobian
  BOOST_CHECK_THROW(r.mapping_matrix(*igc, hmin, hmax, 3, 3, 3), Exception);
  auto adj = boost::make_shared<RsmAdjustableParameterA>(
      *igc, *r.rsm_id(), "Tri_1", false, true, false);
  r.rsm_adjustable_parameter(adj);
  // Ground adjustment parameters need a Local coordinate RSM
  BOOST_CHECK_THROW(r.image_coordinate_jac_parm(gp), Exception);
}

BOOST_AUTO_TEST_CASE(serialize)
{
  if(!have_serialize_supported())
    return;
  Rsm r(rp_from_rpc, cconv);
  boost::shared_ptr<RsmAdjustableParameterA> adj =
      boost::make_shared<RsmAdjustableParameterA>(
          *igc, *r.rsm_id(), "Triangulation_1", true, false, false);
  std::string d = serialize_write_string(adj);
  if(false)
    std::cerr << d;
  boost::shared_ptr<RsmAdjustableParameterA> radj =
      serialize_read_string<RsmAdjustableParameterA>(d);
  BOOST_CHECK_EQUAL(adj->image_identifier(), radj->image_identifier());
  BOOST_CHECK_EQUAL(adj->rsm_support_data_edition(),
                    radj->rsm_support_data_edition());
  BOOST_CHECK_EQUAL(adj->triangulation_id(), radj->triangulation_id());
  BOOST_CHECK_MATRIX_CLOSE(adj->parameter(), radj->parameter());
}
BOOST_AUTO_TEST_SUITE_END()
