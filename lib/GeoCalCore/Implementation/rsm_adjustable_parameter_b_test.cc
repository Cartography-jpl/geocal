#include "unit_test_support.h"
#include "rsm_adjustable_parameter_b.h"
#include "rsm_indirect_covariance_b.h"
#include "igc_map_projected.h"
#include <format>
#include "rsm.h"
#include "rsm_image_ground_connection.h"
#include "rsm_fixture.h"
#include "local_rectangular_coordinate.h"
#include <array>
using namespace GeoCal;
using namespace blitz;

BOOST_FIXTURE_TEST_SUITE(rsm_adjustable_parameter_b, RsmFixture)
BOOST_AUTO_TEST_CASE(basic_test)
{
  Rsm r(rp_from_rpc, cconv);
  auto adj = std::make_shared<RsmAdjustableParameterB>(
      *igc, -100, 100, *r.rsm_id(), "Triangulation_1");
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
  std::shared_ptr<GroundCoordinate> gpcalc =
      r.ground_coordinate_z(ic_expect, gp.height_reference_surface());
  BOOST_CHECK(distance(gp, *gpcalc) < 1.0);
}

BOOST_AUTO_TEST_CASE(image_correction_jac_test)
{
  auto r = std::make_shared<Rsm>(rp_from_rpc, cconv);
  RsmImageGroundConnection rigc(
      r, std::make_shared<SimpleDem>(),
      std::make_shared<MemoryRasterImage>(100, 300, 0));
  auto adj = std::make_shared<RsmAdjustableParameterB>(
      *igc, -100, 100, *r->rsm_id(), "Triangulation_1");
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
  auto r = std::make_shared<Rsm>(
      std::make_shared<RsmRationalPolynomial>(3, 3, 3, 3, 3, 3, 3, 3),
      std::make_shared<LocalRcConverter>(
          std::make_shared<LocalRcParameter>(*igc)));
  r->fit(*igc, hmin, hmax);
  ImageCoordinate ic_expect = rpc.image_coordinate(gp);
  ImageCoordinate ic;
  bool in_valid_range;
  r->image_coordinate(gp, ic, in_valid_range);
  BOOST_CHECK_CLOSE(ic_expect.line, ic.line, 1e-2);
  BOOST_CHECK_CLOSE(ic_expect.sample, ic.sample, 1e-2);

  RsmImageGroundConnection rigc(
      r, std::make_shared<SimpleDem>(),
      std::make_shared<MemoryRasterImage>(100, 300, 0));
  auto adj = std::make_shared<RsmAdjustableParameterB>(
      *igc, -100, 100, *r->rsm_id(), "Triangulation_1");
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
  auto r = std::make_shared<Rsm>(
      std::make_shared<RsmRationalPolynomial>(3, 3, 3, 3, 3, 3, 3, 3),
      std::make_shared<LocalRcConverter>(
          std::make_shared<LocalRcParameter>(*igc)));
  r->fit(*igc, hmin, hmax);
  ImageCoordinate ic_expect = rpc.image_coordinate(gp);
  ImageCoordinate ic;
  bool in_valid_range;
  r->image_coordinate(gp, ic, in_valid_range);
  BOOST_CHECK_CLOSE(ic_expect.line, ic.line, 1e-2);
  BOOST_CHECK_CLOSE(ic_expect.sample, ic.sample, 1e-2);

  RsmImageGroundConnection rigc(
      r, std::make_shared<SimpleDem>(),
      std::make_shared<MemoryRasterImage>(100, 300, 0));
  auto adj = std::make_shared<RsmAdjustableParameterB>(
      *igc, -100, 100, *r->rsm_id(), "Triangulation_1");
  r->rsm_adjustable_parameter(adj);
  blitz::Array<double, 1> eps(rigc.parameter_subset().rows());
  eps = 1e-6;
  blitz::Array<double, 2> jacfd = rigc.image_coordinate_jac_parm_fd(gp, eps);
  blitz::Array<double, 2> jac = rigc.image_coordinate_jac_parm(gp);
  if(false)
    std::cerr << jacfd << "\n" << jac << "\n";
  BOOST_CHECK_MATRIX_CLOSE_TOL(jacfd, jac, 1e-3);
}

namespace {
std::shared_ptr<RsmAdjustableParameterB> make_adj(const RsmFixture& f, Rsm& r)
{
  auto adj = std::make_shared<RsmAdjustableParameterB>(*f.igc, -100, 100,
                                                       *r.rsm_id(), "Tri_B");
  blitz::Array<int, 2> rp(2, 3), cp(2, 3);
  rp = 1, 0, 0, 0, 1, 1;
  cp = 0, 0, 0, 2, 0, 0;
  adj->row_power(rp);
  adj->col_power(cp);
  return adj;
}
}

BOOST_AUTO_TEST_CASE(polynomial_values)
{
  Rsm r(rp_from_rpc, cconv);
  ImageCoordinate ic0;
  bool ok;
  r.image_coordinate(gp, ic0, ok);
  auto adj = make_adj(*this, r);
  r.rsm_adjustable_parameter(adj);
  BOOST_CHECK_EQUAL(adj->number_parameter(), 4);
  BOOST_CHECK(!adj->has_ground_coordinate_parameter());
  blitz::Array<double, 1> p(4);
  p = 2.0, -3.0, 0.5, 4.0;
  adj->parameter(p);
  // Hand calculation: polynomial in the normalized local coordinates
  double x, y, z;
  adj->coordinate_converter()->convert_to_coordinate(gp, x, y, z);
  double xn =
      (x - adj->normalization_offset()(0)) / adj->normalization_scale()(0);
  double yn =
      (y - adj->normalization_offset()(1)) / adj->normalization_scale()(1);
  double zn =
      (z - adj->normalization_offset()(2)) / adj->normalization_scale()(2);
  ImageCoordinate ic1;
  r.image_coordinate(gp, ic1, ok);
  BOOST_CHECK_SMALL(ic1.line - ic0.line - (2.0 * xn - 3.0 * yn * zn), 1e-8);
  BOOST_CHECK_SMALL(ic1.sample - ic0.sample - (0.5 + 4.0 * xn * xn), 1e-8);
  // Normalized coordinates should be within [-1,1] (roughly) in the image
  BOOST_CHECK(fabs(xn) < 1.5 && fabs(yn) < 1.5 && fabs(zn) < 1.5);
  // The version with derivative agrees
  ArrayAd<double, 1> pad(4, 4);
  pad.value() = p;
  pad.jacobian() = 0;
  for(int i = 0; i < 4; ++i)
    pad.jacobian()(i, i) = 1;
  adj->parameter_with_derivative(pad);
  ArrayAd<double, 1> cfadj;
  AutoDerivative<double> ld, sd;
  adj->adjustment_with_derivative(gp, cfadj, ld, sd);
  BOOST_CHECK_SMALL(ld.value() - (ic1.line - ic0.line), 1e-8);
  BOOST_CHECK_SMALL(sd.value() - (ic1.sample - ic0.sample), 1e-8);
  // d(line)/d p = [xn, yn*zn, 0, 0] and d(sample)/d p = [0, 0, 1, xn^2]
  BOOST_CHECK_SMALL(ld.gradient()(0) - xn, 1e-8);
  BOOST_CHECK_SMALL(ld.gradient()(1) - yn * zn, 1e-8);
  BOOST_CHECK_SMALL(ld.gradient()(2), 1e-8);
  BOOST_CHECK_SMALL(sd.gradient()(2) - 1.0, 1e-8);
  BOOST_CHECK_SMALL(sd.gradient()(3) - xn * xn, 1e-8);
  // No ground adjustment for the B version image only type
  std::shared_ptr<GroundCoordinate> gadj;
  double dl, ds;
  adj->adjustment(gp, gadj, dl, ds);
  BOOST_CHECK(distance(*gadj, gp) < 1e-6);
}

// The jacobian with respect to the ground includes the adjustment's
// dependence on the ground point (finding 165: it was the polynomial's
// alone, 20% off with these corrections)
BOOST_AUTO_TEST_CASE(image_coordinate_jacobian_with_adjustment)
{
  Rsm r(rp_from_rpc, cconv);
  auto adj = make_adj(*this, r);
  r.rsm_adjustable_parameter(adj);
  blitz::Array<double, 1> p(4);
  p = 20.0, -30.0, 5.0, 40.0;
  adj->parameter(p);
  double x = gp.longitude(), y = gp.latitude(), z = 1017;
  blitz::Array<double, 2> jac = r.image_coordinate_jacobian(x, y, z);
  std::array<double, 3> eps = {1e-6, 1e-6, 1.0};
  std::array<double, 3> v = {x, y, z};
  for(int k = 0; k < 3; ++k) {
    std::size_t ku = static_cast<std::size_t>(k);
    std::array<double, 3> vp = v, vm = v;
    vp[ku] += eps[ku];
    vm[ku] -= eps[ku];
    ImageCoordinate icp, icm;
    bool ok;
    r.image_coordinate(vp[0], vp[1], vp[2], icp, ok);
    r.image_coordinate(vm[0], vm[1], vm[2], icm, ok);
    double dl = (icp.line - icm.line) / (2 * eps[ku]);
    double ds = (icp.sample - icm.sample) / (2 * eps[ku]);
    BOOST_CHECK_SMALL((jac(0, k) - dl) / std::max(fabs(dl), 1e-3), 1e-4);
    BOOST_CHECK_SMALL((jac(1, k) - ds) / std::max(fabs(ds), 1e-3), 1e-4);
  }
}

BOOST_AUTO_TEST_CASE(tre_round_trip_values)
{
  Rsm r(rp_from_rpc, cconv);
  r.rsm_id()->image_identifier("adjb_img");
  auto adj = make_adj(*this, r);
  blitz::Array<double, 1> p(4);
  p = 2.0, -3.0, 0.5, 4.0;
  adj->parameter(p);
  std::string t = adj->tre_string();
  auto adj2 = RsmAdjustableParameterB::read_tre_string(t);
  BOOST_CHECK_EQUAL(adj2->image_identifier(), "adjb_img");
  BOOST_CHECK_EQUAL(adj2->triangulation_id(), "Tri_B");
  BOOST_CHECK_EQUAL(adj2->number_parameter(), 4);
  BOOST_CHECK_MATRIX_CLOSE(adj2->parameter(), p);
  BOOST_CHECK_EQUAL(adj2->row_power().rows(), adj->row_power().rows());
  for(int i = 0; i < 2; ++i)
    for(int j = 0; j < 3; ++j) {
      BOOST_CHECK_EQUAL(adj2->row_power()(i, j), adj->row_power()(i, j));
      BOOST_CHECK_EQUAL(adj2->col_power()(i, j), adj->col_power()(i, j));
    }
  for(int i = 0; i < 3; ++i) {
    BOOST_CHECK_CLOSE(adj2->normalization_scale()(i),
                      adj->normalization_scale()(i), 1e-8);
    BOOST_CHECK_CLOSE(adj2->normalization_offset()(i),
                      adj->normalization_offset()(i), 1e-8);
  }
  BOOST_CHECK_EQUAL(adj2->tre_string().size(), t.size());
  BOOST_CHECK_THROW(
      RsmAdjustableParameterB::read_tre_string(t.substr(0, t.size() - 4)),
      Exception);
  // Unsupported LOCTYP N
  std::string bad = t;
  size_t pos = 80 + 40 + 40 + 2 + 1;
  BOOST_CHECK_EQUAL(bad[pos], 'R');
  bad[pos] = 'N';
  BOOST_CHECK_THROW(RsmAdjustableParameterB::read_tre_string(bad), Exception);
  // Ground space parameters (APTYP G) aren't supported: an exception, rather
  // than misreading the rest of the TRE (a known, documented limitation)
  bad = t;
  BOOST_CHECK_EQUAL(bad[pos - 1], 'I');
  bad[pos - 1] = 'G';
  BOOST_CHECK_THROW(RsmAdjustableParameterB::read_tre_string(bad), Exception);
  // NISAP must be NISAPR plus NISAPC (finding 56, its TRE parts: it was
  // read and not used)
  const std::size_t nisap_pos = pos + 1 + std::size_t{18} * 21 + 1;
  BOOST_CHECK_EQUAL(t.substr(nisap_pos, 4), "0402");
  bad = t;
  bad.replace(nisap_pos, 2, "05");
  BOOST_CHECK_EXCEPTION(RsmAdjustableParameterB::read_tre_string(bad),
                        Exception, [](const Exception& e) {
                          return std::string(e.what()).contains("NISAP is 5");
                        });
}

BOOST_AUTO_TEST_CASE(misc)
{
  Rsm r(rp_from_rpc, cconv);
  auto adj = make_adj(*this, r);
  BOOST_CHECK_EQUAL(adj->naif_code(), CoordinateConverter::EARTH_NAIF_CODE);
  adj->naif_code(499);
  BOOST_CHECK_EQUAL(adj->naif_code(), 499);
  adj->naif_code(CoordinateConverter::EARTH_NAIF_CODE);
  std::ostringstream os;
  os << *adj;
  BOOST_CHECK(os.str().contains("Normalization scale"));
  BOOST_CHECK(os.str().contains("Tri_B"));
  // Two Printable bases: <<, print_to_string and std::format agree
  BOOST_CHECK_EQUAL(adj->print_to_string(), os.str());
  BOOST_CHECK_EQUAL(std::format("{}", *adj), os.str());
  static_assert(PrintableObject<RsmAdjustableParameterB>);
  static_assert(PrintableObject<RsmIndirectCovarianceB>);
  static_assert(PrintableObject<IgcMapProjected>);
  static_assert(PrintableObject<IgcMapProjectedMultiBand>);
}

BOOST_AUTO_TEST_CASE(serialize)
{
  if(!have_serialize_supported())
    return;
  Rsm r(rp_from_rpc, cconv);
  auto adj = std::make_shared<RsmAdjustableParameterB>(
      *igc, -100, 100, *r.rsm_id(), "Triangulation_1");
  std::string d = serialize_write_string(adj);
  if(false)
    std::cerr << d;
  std::shared_ptr<RsmAdjustableParameterB> radj =
      serialize_read_string<RsmAdjustableParameterB>(d);
  BOOST_CHECK_EQUAL(adj->image_identifier(), radj->image_identifier());
  BOOST_CHECK_EQUAL(adj->rsm_support_data_edition(),
                    radj->rsm_support_data_edition());
  BOOST_CHECK_EQUAL(adj->triangulation_id(), radj->triangulation_id());
  BOOST_CHECK_MATRIX_CLOSE(adj->parameter(), radj->parameter());
}
BOOST_AUTO_TEST_SUITE_END()
