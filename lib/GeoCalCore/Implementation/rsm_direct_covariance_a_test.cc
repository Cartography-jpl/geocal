#include "unit_test_support.h"
#include "rsm_direct_covariance_a.h"
#include "rsm.h"
#include "rsm_image_ground_connection.h"
#include "rsm_fixture.h"
#include "local_rectangular_coordinate.h"
using namespace GeoCal;
using namespace blitz;

BOOST_FIXTURE_TEST_SUITE(rsm_direct_covariance_a, RsmFixture)
BOOST_AUTO_TEST_CASE(basic_test)
{
  // Rsm r(rp_from_rpc, cconv);
  // boost::shared_ptr<RsmAdjustableParameterA> adj = boost::make_shared<RsmAdjustableParameterA>(*igc, *r.rsm_id(), "Triangulation_1", true, false, false);
  // r.rsm_adjustable_parameter(adj);
  // if(false)
  //   std::cerr << r << "\n";
  // ImageCoordinate ic_expect = rpc.image_coordinate(gp);
  // ImageCoordinate ic;
  // bool in_valid_range;
  // r.image_coordinate(gp, ic, in_valid_range);
  // BOOST_CHECK(in_valid_range);
  // BOOST_CHECK_CLOSE(ic_expect.line, ic.line, 1e-4);
  // BOOST_CHECK_CLOSE(ic_expect.sample, ic.sample, 1e-4);
  // boost::shared_ptr<GroundCoordinate> gpcalc =
  //   r.ground_coordinate_z(ic_expect, gp.height_reference_surface());
  // BOOST_CHECK(distance(gp, *gpcalc) < 1.0);
}

BOOST_AUTO_TEST_CASE(tre)
{
  // This is test data from one of the sample files found at
  // http://www.gwg.nga.mil/ntb/baseline/software/testfile/rsm/index.htm
  // Test reading this.
  std::string tre_in =
      "2_8                                                                     "
      "        1101222272-2                            1101222272-1            "
      "                06001000062_8                                           "
      "                                  "
      "06-2.42965895449297E+06-4.76049894293300E+06+3.46898407315533E+06+8."
      "90698769551156E-01+2.48664813021570E-01-3.80554217799520E-01-4."
      "54593996792805E-01+4.87215943350720E-01-7.45630553709282E-01+0."
      "00000000000000E+00+8.37129879594448E-01+5.47004172461403E-01            "
      "                            010203040506                    "
      "+5.77388827727787E+04+2.60049315375747E+03+3.19928338117848E+03-1."
      "31174811541913E+00+2.20596677933116E+01-2.84031890108660E+00+5."
      "11824419774739E+04+1.11777635517993E+03-1.93235228164728E+01+1."
      "74818259318562E+00+7.06800879909857E+00+1.75094830424667E+04-1."
      "51827591855326E+00+2.88288601417383E+00-3.57854210117485E-01+9."
      "21252244533737E-03-1.05784554995790E-03-3.62502042683891E-03+1."
      "04702372207584E-02-1.05046419207449E-03+1.14369570920252E-02";
  auto rcov = RsmDirectCovarianceA::read_tre_string(tre_in);
  if(false)
    std::cerr << *rcov;
}

BOOST_AUTO_TEST_CASE(activate_and_names)
{
  Rsm r(rp_from_rpc, cconv);
  RsmDirectCovarianceA c(*igc, *r.rsm_id(), "Tri_1", false, false, false);
  BOOST_CHECK_EQUAL(c.parameter_name().size(), 0u);
  BOOST_CHECK_EQUAL(c.triangulation_id(), "Tri_1");
  c.activate_image_correction();
  BOOST_CHECK_EQUAL(c.parameter_name().size(), 20u);
  BOOST_CHECK_EQUAL(c.parameter_name()[0], "Image row constant");
  BOOST_CHECK_EQUAL(c.parameter_name()[10], "Image col constant");
  BOOST_CHECK_EQUAL(c.parameter_name()[19], "Image col Z*Z");
  // Activating twice doesn't add more
  c.activate_image_correction();
  BOOST_CHECK_EQUAL(c.parameter_name().size(), 20u);
  c.activate_ground_rotation();
  BOOST_CHECK_EQUAL(c.parameter_name().size(), 27u);
  BOOST_CHECK_EQUAL(c.parameter_name()[20], "Ground X constant");
  BOOST_CHECK_EQUAL(c.parameter_name()[26], "Ground scale");
  // Ground correction shares the first 3 with rotation, adds 8 more
  c.activate_ground_correction();
  BOOST_CHECK_EQUAL(c.parameter_name().size(), 35u);
  BOOST_CHECK_EQUAL(c.parameter_name()[27], "Ground X proportional to Y index");
  // Constructor flags do the same
  RsmDirectCovarianceA c2(*igc, *r.rsm_id(), "Tri_1", true, true, true);
  BOOST_CHECK_EQUAL(c2.parameter_name().size(), 35u);
  RsmDirectCovarianceA c3(*igc, *r.rsm_id(), "Tri_1", false, false, true);
  BOOST_CHECK_EQUAL(c3.parameter_name().size(), 11u);
  BOOST_CHECK_EQUAL(c3.parameter_name()[0], "Ground X constant");
  // Characterization: "Ground X proportional to X index" (full parameter
  // 27) is skipped by activate_ground_correction. It isn't clear if that is
  // intentional (the same happens in RsmAdjustableParameterA).
  BOOST_CHECK_EQUAL(c3.parameter_name()[3], "Ground X proportional to Y index");
}

BOOST_AUTO_TEST_CASE(tre_round_trip)
{
  Rsm r(rp_from_rpc, cconv);
  r.rsm_id()->image_identifier("cov_img");
  RsmDirectCovarianceA c(*igc, *r.rsm_id(), "Tri_1", false, true, false);
  c.activate_ground_rotation();
  BOOST_CHECK_EQUAL(c.image_identifier(), "cov_img");
  c.add_image("cov_img", 7);
  c.add_image("other_img", 3);
  BOOST_CHECK_EQUAL(c.number_image(), 2);
  BOOST_CHECK_EQUAL(c.image_identifier_i(1), "other_img");
  BOOST_CHECK_EQUAL(c.number_parameter_i(0), 7);
  BOOST_CHECK_THROW(c.image_identifier_i(2), Exception);
  BOOST_CHECK_THROW(c.number_parameter_i(-1), Exception);
  blitz::Array<double, 2> cov(10, 10);
  for(int i = 0; i < 10; ++i)
    for(int j = 0; j < 10; ++j)
      cov(i, j) = (i == j ? 1.0 + i : 0.01 * (i + j + 1) * (i == j ? 1 : 1));
  // Symmetrize
  for(int i = 0; i < 10; ++i)
    for(int j = 0; j < i; ++j)
      cov(i, j) = cov(j, i);
  c.covariance(cov);
  BOOST_CHECK_MATRIX_CLOSE(c.covariance(), cov);
  std::string t = c.tre_string();
  auto c2 = RsmDirectCovarianceA::read_tre_string(t);
  BOOST_CHECK_EQUAL(c2->image_identifier(), "cov_img");
  BOOST_CHECK_EQUAL(c2->triangulation_id(), "Tri_1");
  BOOST_CHECK_EQUAL(c2->number_image(), 2);
  BOOST_CHECK_EQUAL(c2->image_identifier_i(0), "cov_img");
  BOOST_CHECK_EQUAL(c2->number_parameter_i(1), 3);
  BOOST_CHECK_MATRIX_CLOSE(c2->covariance(), cov);
  BOOST_CHECK(c2->parameter_name() == c.parameter_name());
  // The local coordinate system survives (to TRE precision)
  BOOST_CHECK_EQUAL(c2->naif_code(), CoordinateConverter::EARTH_NAIF_CODE);
  boost::shared_ptr<GroundCoordinate> g1 =
      c.coordinate_converter()->convert_from_coordinate(10, 20, 30);
  boost::shared_ptr<GroundCoordinate> g2 =
      c2->coordinate_converter()->convert_from_coordinate(10, 20, 30);
  BOOST_CHECK(distance(*g1, *g2) < 1e-4);
  BOOST_CHECK_EQUAL(c2->tre_string().size(), t.size());
  // Printing
  std::ostringstream os;
  os << c;
  BOOST_CHECK(os.str().find("Number Image: 2") != std::string::npos);
  BOOST_CHECK(os.str().find("Ground rotation X") != std::string::npos);
  // Truncated
  BOOST_CHECK_THROW(
      RsmDirectCovarianceA::read_tre_string(t.substr(0, t.size() - 5)),
      Exception);
  BOOST_CHECK_THROW(RsmDirectCovarianceA::read_tre_string(""), Exception);
}

BOOST_AUTO_TEST_CASE(naif_code_test)
{
  Rsm r(rp_from_rpc, cconv);
  RsmDirectCovarianceA c(*igc, *r.rsm_id(), "Tri_1", true, false, false);
  BOOST_CHECK_EQUAL(c.naif_code(), CoordinateConverter::EARTH_NAIF_CODE);
  c.naif_code(499);
  BOOST_CHECK_EQUAL(c.naif_code(), 499);
  c.naif_code(CoordinateConverter::EARTH_NAIF_CODE);
  BOOST_CHECK_EQUAL(c.naif_code(), CoordinateConverter::EARTH_NAIF_CODE);
}

BOOST_AUTO_TEST_CASE(serialize_values)
{
  if(!have_serialize_supported())
    return;
  Rsm r(rp_from_rpc, cconv);
  boost::shared_ptr<RsmDirectCovarianceA> cp =
      boost::make_shared<RsmDirectCovarianceA>(*igc, *r.rsm_id(), "Tri_9", true,
                                               false, false);
  RsmDirectCovarianceA& c = *cp;
  c.add_image("img", 20);
  blitz::Array<double, 2> cov(20, 20);
  cov = 0;
  for(int i = 0; i < 20; ++i)
    cov(i, i) = 1.0 + 0.1 * i;
  c.covariance(cov);
  std::string d = serialize_write_string(cp);
  auto c2 = serialize_read_string<RsmDirectCovarianceA>(d);
  BOOST_CHECK_EQUAL(c2->triangulation_id(), "Tri_9");
  BOOST_CHECK_EQUAL(c2->number_image(), 1);
  BOOST_CHECK_MATRIX_CLOSE(c2->covariance(), cov);
  BOOST_CHECK(c2->parameter_name() == c.parameter_name());
}

BOOST_AUTO_TEST_CASE(serialize)
{
  // if(!have_serialize_supported())
  //   return;
  // Rsm r(rp_from_rpc, cconv);
  // boost::shared_ptr<RsmAdjustableParameterA> adj = boost::make_shared<RsmAdjustableParameterA>(*igc, *r.rsm_id(), "Triangulation_1", true, false, false);
  // std::string d = serialize_write_string(adj);
  // if(false)
  //   std::cerr << d;
  // boost::shared_ptr<RsmAdjustableParameterA> radj =
  //   serialize_read_string<RsmAdjustableParameterA>(d);
  // BOOST_CHECK_EQUAL(adj->image_identifier(), radj->image_identifier());
  // BOOST_CHECK_EQUAL(adj->rsm_support_data_edition(),
  // 		    radj->rsm_support_data_edition());
  // BOOST_CHECK_EQUAL(adj->triangulation_id(),
  // 		    radj->triangulation_id());
  // BOOST_CHECK_MATRIX_CLOSE(adj->parameter(),
  // 			   radj->parameter());
}
BOOST_AUTO_TEST_SUITE_END()
