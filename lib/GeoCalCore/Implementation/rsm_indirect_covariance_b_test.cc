#include "unit_test_support.h"
#include "rsm_indirect_covariance_b.h"
#include "rsm.h"
#include "rsm_image_ground_connection.h"
#include "rsm_fixture.h"
#include "local_rectangular_coordinate.h"
using namespace GeoCal;
using namespace blitz;

BOOST_FIXTURE_TEST_SUITE(rsm_indirect_covariance_b, RsmFixture)
BOOST_AUTO_TEST_CASE(basic_test)
{
  Rsm r(rp_from_rpc, cconv);
  auto cov = std::make_shared<RsmIndirectCovarianceB>(
      *igc, -100, 100, *r.rsm_id(), "Triangulation_1");
  blitz::Array<int, 2> row_power(3, 3);
  row_power = 1, 0, 0, 0, 1, 0, 0, 0, 1;
  cov->row_power(row_power);
  blitz::Array<double, 2> cov_sub1(2, 2);
  cov_sub1 = 1, 2, 2, 3;
  blitz::Array<double, 2> cov_sub2(1, 1);
  cov_sub2 = 4;
  cov->add_subgroup(std::make_shared<RsmBSubgroup>(cov_sub1, 1, 1, 0, 0, 10));
  cov->add_subgroup(std::make_shared<RsmBSubgroup>(cov_sub2, 1, 1, 0, 0, 10));
  blitz::Array<double, 2> mapping_matrix(3, 3);
  mapping_matrix = 1, 0, 0, 0, 2, 0, 0, 0, 3;
  cov->mapping_matrix(mapping_matrix);
  blitz::Array<double, 2> cov_u(2, 2);
  cov_u = 0.25, 0, 0, 0.25;
  cov->unmodeled_covariance(std::make_shared<RsmBUnmodeledCovariance>(
      cov_u, 1, 0, 0, 10, 1, 0, 0, 10));
  r.rsm_indirect_covariance(cov);
  if(false)
    std::cerr << r << "\n";
  std::string tre = cov->tre_string();
  auto cov2 = RsmIndirectCovarianceB::read_tre_string(tre);
  r.rsm_indirect_covariance(cov2);
  if(false)
    std::cerr << r << "\n";
}

namespace {
std::shared_ptr<RsmIndirectCovarianceB> make_cov(const RsmFixture& f,
                                                 bool csm = true)
{
  Rsm r(f.rp_from_rpc, f.cconv);
  auto cov = std::make_shared<RsmIndirectCovarianceB>(*f.igc, -100, 100,
                                                      *r.rsm_id(), "Tri_2");
  blitz::Array<int, 2> row_power(3, 3);
  row_power = 1, 0, 0, 0, 1, 0, 0, 0, 1;
  cov->row_power(row_power);
  blitz::Array<double, 2> cov_sub1(2, 2);
  cov_sub1 = 1, 2, 2, 5;
  blitz::Array<double, 2> cov_sub2(1, 1);
  cov_sub2 = 4;
  if(csm) {
    cov->add_subgroup(
        std::make_shared<RsmBSubgroup>(cov_sub1, 1, 1, 0.5, 0.25, 10));
    cov->add_subgroup(std::make_shared<RsmBSubgroup>(cov_sub2, 2, 2, 0, 0, 20));
  } else {
    blitz::Array<double, 2> tc1(2, 2), tc2(1, 2);
    tc1 = 1.0, 0.0, 0.5, 100.0;
    tc2 = 0.75, 50.0;
    cov->add_subgroup(std::make_shared<RsmBSubgroup>(cov_sub1, 0, tc1));
    cov->add_subgroup(std::make_shared<RsmBSubgroup>(cov_sub2, 1, tc2));
  }
  blitz::Array<double, 2> mapping_matrix(3, 3);
  mapping_matrix = 1, 0, 0, 0, 2, 0.5, 0, 0, 3;
  cov->mapping_matrix(mapping_matrix);
  blitz::Array<double, 2> cov_u(2, 2);
  cov_u = 0.25, 0.1, 0.1, 0.5;
  if(csm)
    cov->unmodeled_covariance(std::make_shared<RsmBUnmodeledCovariance>(
        cov_u, 1, 0, 0, 10, 2, 0.1, 0.2, 11));
  else {
    blitz::Array<double, 2> r1(2, 2), c1(1, 2);
    r1 = 1.0, 0.0, 0.5, 20.0;
    c1 = 0.9, 30.0;
    cov->unmodeled_covariance(
        std::make_shared<RsmBUnmodeledCovariance>(cov_u, r1, c1));
  }
  return cov;
}
}

BOOST_AUTO_TEST_CASE(tre_round_trip_values)
{
  for(bool csm : {true, false}) {
    auto cov = make_cov(*this, csm);
    BOOST_CHECK(cov->has_indirect_error_covariance());
    BOOST_CHECK(cov->has_unmodeled_error_covariance());
    BOOST_CHECK_EQUAL(cov->number_original_parameter(), 3);
    cov->check_consistent();
    auto cov2 = RsmIndirectCovarianceB::read_tre_string(cov->tre_string());
    BOOST_CHECK_EQUAL(cov2->image_identifier(), cov->image_identifier());
    BOOST_CHECK_EQUAL(cov2->triangulation_id(), "Tri_2");
    BOOST_CHECK_EQUAL(cov2->covariance_version_date(), "20200707");
    BOOST_REQUIRE_EQUAL(cov2->subgroup().size(), 2u);
    for(int g = 0; g < 2; ++g) {
      const RsmBSubgroup& a = cov->subgroup_i(g);
      const RsmBSubgroup& b = cov2->subgroup_i(g);
      BOOST_CHECK_EQUAL(a.number_parameter(), b.number_parameter());
      BOOST_CHECK_EQUAL(a.is_csm_correlation(), csm);
      BOOST_CHECK_EQUAL(b.is_csm_correlation(), csm);
      BOOST_CHECK_EQUAL(a.time_correlation_domain_flag(),
                        b.time_correlation_domain_flag());
      BOOST_CHECK_MATRIX_CLOSE(a.covariance(), b.covariance());
      BOOST_CHECK_MATRIX_CLOSE(a.time_correlation(), b.time_correlation());
    }
    BOOST_CHECK_MATRIX_CLOSE(cov->mapping_matrix(), cov2->mapping_matrix());
    BOOST_REQUIRE(cov2->unmodeled_covariance());
    BOOST_CHECK_MATRIX_CLOSE(cov->unmodeled_covariance()->covariance(),
                             cov2->unmodeled_covariance()->covariance());
    BOOST_CHECK_MATRIX_CLOSE(
        cov->unmodeled_covariance()->row_time_correlation(),
        cov2->unmodeled_covariance()->row_time_correlation());
    BOOST_CHECK_MATRIX_CLOSE(
        cov->unmodeled_covariance()->col_time_correlation(),
        cov2->unmodeled_covariance()->col_time_correlation());
    BOOST_CHECK_EQUAL(cov2->unmodeled_covariance()->is_csm_correlation(), csm);
    // Same size when written again
    BOOST_CHECK_EQUAL(cov2->tre_string().size(), cov->tre_string().size());
    // Copy constructor makes an independent copy
    // NOLINTNEXTLINE(performance-unnecessary-copy-initialization): tests the copy
    RsmIndirectCovarianceB cov3(*cov);
    BOOST_CHECK_MATRIX_CLOSE(cov3.mapping_matrix(), cov->mapping_matrix());
    BOOST_CHECK_EQUAL(cov3.subgroup().size(), 2u);
    BOOST_CHECK(cov3.subgroup()[0] != cov->subgroup()[0]);
    BOOST_CHECK_MATRIX_CLOSE(cov3.subgroup_i(0).covariance(),
                             cov->subgroup_i(0).covariance());
    // The RsmBParameterDesc part is copied too (it used to be default
    // constructed), and is independent of the original
    BOOST_CHECK_MATRIX_CLOSE(cov3.normalization_scale(),
                             cov->normalization_scale());
    BOOST_CHECK_MATRIX_CLOSE(cov3.normalization_offset(),
                             cov->normalization_offset());
    BOOST_CHECK(blitz::all(cov3.row_power() == cov->row_power()));
    BOOST_CHECK(blitz::all(cov3.col_power() == cov->col_power()));
    BOOST_CHECK_EQUAL(cov3.number_parameter(), cov->number_parameter());
    BOOST_CHECK(cov3.normalization_scale().data() !=
                cov->normalization_scale().data());
    // Printing
    std::ostringstream os;
    cov->print(os);
    BOOST_CHECK(os.str().contains("Subgroups:"));
    BOOST_CHECK(os.str().contains("mapping_matrix"));
    BOOST_CHECK(os.str().contains("Unmodeled covariance:"));
    std::ostringstream os2;
    os2 << cov->subgroup_i(0) << *cov->unmodeled_covariance();
    BOOST_CHECK(os2.str().contains("RsmBSubgroup"));
    BOOST_CHECK(os2.str().contains("RsmBUnmodeledCovariance"));
  }
}

BOOST_AUTO_TEST_CASE(optional_pieces)
{
  // Only an unmodeled covariance, and only an indirect covariance
  auto cov = make_cov(*this);
  Rsm r0(rp_from_rpc, cconv);
  RsmIndirectCovarianceB only_u(*igc, -100, 100, *r0.rsm_id(), "t");
  only_u.unmodeled_covariance(cov->unmodeled_covariance());
  BOOST_CHECK(!only_u.has_indirect_error_covariance());
  BOOST_CHECK(only_u.has_unmodeled_error_covariance());
  std::ostringstream os;
  os << only_u;
  BOOST_CHECK(os.str().contains("Subgroups: None"));
  RsmIndirectCovarianceB none(*igc, -100, 100, *r0.rsm_id(), "t");
  std::ostringstream os2;
  none.print(os2);
  BOOST_CHECK(os2.str().contains("Unmodeled covariance: None"));
  auto cov2 = RsmIndirectCovarianceB::read_tre_string(cov->tre_string());
  cov2->unmodeled_covariance(std::shared_ptr<RsmBUnmodeledCovariance>());
  BOOST_CHECK(!cov2->has_unmodeled_error_covariance());
}

BOOST_AUTO_TEST_CASE(failures)
{
  auto cov = make_cov(*this);
  // Subgroup argument checks
  blitz::Array<double, 2> nonsq(2, 3), sq(2, 2), bad_tc(2, 3);
  nonsq = 0;
  sq = 1, 0, 0, 1;
  bad_tc = 0;
  BOOST_CHECK_THROW(RsmBSubgroup(nonsq, 1, 1, 0, 0, 10), Exception);
  BOOST_CHECK_THROW(RsmBSubgroup(sq, 3, 1, 0, 0, 10), Exception);
  BOOST_CHECK_THROW(RsmBSubgroup(sq, -1, 1, 0, 0, 10), Exception);
  BOOST_CHECK_THROW(RsmBSubgroup(nonsq, 1, bad_tc), Exception);
  BOOST_CHECK_THROW(RsmBSubgroup(sq, 1, bad_tc), Exception);
  // Unmodeled covariance argument checks
  blitz::Array<double, 2> tc2(2, 2), tc4(1, 4);
  tc2 = 1, 0, 1, 1;
  tc4 = 1, 0, 0, 1;
  BOOST_CHECK_THROW(RsmBUnmodeledCovariance(nonsq, 1, 0, 0, 1, 1, 0, 0, 1),
                    Exception);
  BOOST_CHECK_THROW(RsmBUnmodeledCovariance(nonsq, tc2, tc2), Exception);
  BOOST_CHECK_THROW(RsmBUnmodeledCovariance(sq, bad_tc, tc2), Exception);
  BOOST_CHECK_THROW(RsmBUnmodeledCovariance(sq, tc2, bad_tc), Exception);
  BOOST_CHECK_THROW(RsmBUnmodeledCovariance(sq, tc2, tc4), Exception);
  // Mapping matrix of the wrong size
  blitz::Array<double, 2> mm(2, 3);
  mm = 0;
  cov->mapping_matrix(mm);
  BOOST_CHECK_THROW(cov->check_consistent(), Exception);
  BOOST_CHECK_THROW(cov->tre_string(), Exception);
  BOOST_CHECK_THROW(cov->subgroup_i(2), Exception);
  // Truncated TRE
  auto good = make_cov(*this);
  std::string t = good->tre_string();
  BOOST_CHECK_THROW(
      RsmIndirectCovarianceB::read_tre_string(t.substr(0, t.size() - 7)),
      Exception);
  // The number of original parameters must be the subgroups' (finding 56,
  // its TRE parts: it was read and not used)
  BOOST_CHECK_EQUAL(t.substr(160, 4), "YY03");
  std::string bad = t;
  bad.replace(162, 2, "04");
  BOOST_CHECK_EXCEPTION(RsmIndirectCovarianceB::read_tre_string(bad), Exception,
                        [](const Exception& e) {
                          return std::string(e.what()).contains("NPARO");
                        });
}

BOOST_AUTO_TEST_CASE(naif_and_ground_coordinate)
{
  auto cov = make_cov(*this);
  BOOST_CHECK_EQUAL(cov->naif_code(), CoordinateConverter::EARTH_NAIF_CODE);
  cov->naif_code(499);
  BOOST_CHECK_EQUAL(cov->naif_code(), 499);
  cov->naif_code(CoordinateConverter::EARTH_NAIF_CODE);
  BOOST_CHECK_EQUAL(cov->naif_code(), CoordinateConverter::EARTH_NAIF_CODE);
  // row_power only has image terms (x, y, z linear)
  BOOST_CHECK(!cov->has_ground_coordinate_parameter());
}

BOOST_AUTO_TEST_CASE(serialize)
{
  if(!have_serialize_supported())
    return;
  Rsm r(rp_from_rpc, cconv);
  auto cov = std::make_shared<RsmIndirectCovarianceB>(
      *igc, -100, 100, *r.rsm_id(), "Triangulation_1");
  blitz::Array<int, 2> row_power(3, 3);
  row_power = 1, 0, 0, 0, 1, 0, 0, 0, 1;
  cov->row_power(row_power);
  blitz::Array<double, 2> cov_sub1(2, 2);
  cov_sub1 = 1, 0, 0, 3;
  blitz::Array<double, 2> cov_sub2(1, 1);
  cov_sub2 = 4;
  cov->add_subgroup(std::make_shared<RsmBSubgroup>(cov_sub1, 1, 1, 0, 0, 10));
  cov->add_subgroup(std::make_shared<RsmBSubgroup>(cov_sub2, 1, 1, 0, 0, 10));
  blitz::Array<double, 2> mapping_matrix(3, 3);
  mapping_matrix = 1, 0, 0, 0, 2, 0, 0, 0, 3;
  cov->mapping_matrix(mapping_matrix);
  blitz::Array<double, 2> cov_u(2, 2);
  cov_u = 0.25, 0, 0, 0.25;
  cov->unmodeled_covariance(std::make_shared<RsmBUnmodeledCovariance>(
      cov_u, 1, 0, 0, 10, 1, 0, 0, 10));
  std::string d = serialize_write_string(cov);
  if(false)
    std::cerr << d;
  auto rcov = serialize_read_string<RsmIndirectCovarianceB>(d);
  BOOST_CHECK_EQUAL(cov->image_identifier(), rcov->image_identifier());
  BOOST_CHECK_EQUAL(cov->rsm_support_data_edition(),
                    rcov->rsm_support_data_edition());
  BOOST_CHECK_EQUAL(cov->triangulation_id(), rcov->triangulation_id());
}
BOOST_AUTO_TEST_SUITE_END()
