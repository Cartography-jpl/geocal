// Table entries for RPC and RSM classes. These use the RsmFixture, which
// has an RPC and fits RSM models to it.
#include "serialize_all_instances.h"
#include "rsm_adjustable_parameter_a.h"
#include "rsm_adjustable_parameter_b.h"
#include "rsm_fixture.h"
#include "rsm_image_ground_connection.h"
#include "rsm_indirect_covariance_b.h"
#include "rsm_multi_section.h"
#include "rsm_polynomial.h"
#include "rsm_rp_plus_grid.h"

using namespace GeoCal;
using namespace blitz;

namespace {
// Building the fixtures fits RSM models, which is slow, so share one of each.
const RsmFixture& fixture()
{
  static RsmFixture f;
  return f;
}
const RsmGridFixture& grid_fixture()
{
  static RsmGridFixture f;
  return f;
}
const RsmLowOrderPolynomialFixture& lop_fixture()
{
  static RsmLowOrderPolynomialFixture f;
  return f;
}
// Fit parameters from the fixture
struct FitInfo {
  double hmin, hmax, lmin, lmax, smin, smax;
  explicit FitInfo(const RsmFixture& F)
  {
    hmin = F.rpc.height_offset - F.rpc.height_scale;
    hmax = F.rpc.height_offset + F.rpc.height_scale;
    lmin = 0;
    smin = 0;
    lmax = F.rpc.line_offset * 2;
    smax = F.rpc.sample_offset * 2;
  }
};

void check_rsm_base(const RsmBase& a, const RsmBase& b)
{
  const RsmFixture& fx = fixture();
  BOOST_CHECK_CLOSE(a.image_coordinate(fx.gp.longitude(), fx.gp.latitude(),
                                       fx.gp.height_reference_surface())
                            .line +
                        1,
                    b.image_coordinate(fx.gp.longitude(), fx.gp.latitude(),
                                       fx.gp.height_reference_surface())
                            .line +
                        1,
                    1e-8);
}
}

void GeoCal::add_serialize_instances_rsm(SerializeInstanceTable& t)
{
  add_object<RpcImageGroundConnection>(
      t, "RpcImageGroundConnection",
      []() {
        // The fixture's igc has a huge image, use a small one
        return boost::make_shared<RpcImageGroundConnection>(
            fixture().rpc, boost::make_shared<SimpleDem>(),
            boost::make_shared<MemoryRasterImage>(10, 10, 0));
      },
      [](const RpcImageGroundConnection& a, const RpcImageGroundConnection& b) {
        const RsmFixture& fx = fixture();
        ImageCoordinate ica = a.image_coordinate(fx.gp);
        ImageCoordinate icb = b.image_coordinate(fx.gp);
        BOOST_CHECK_CLOSE(ica.line, icb.line, 1e-8);
        BOOST_CHECK_CLOSE(ica.sample, icb.sample, 1e-8);
      });
  add_object<Rpc>(
      t, "Rpc", []() { return boost::make_shared<Rpc>(fixture().rpc); },
      [](const Rpc& a, const Rpc& b) {
        const RsmFixture& fx = fixture();
        ImageCoordinate ica = a.image_coordinate(fx.gp);
        ImageCoordinate icb = b.image_coordinate(fx.gp);
        BOOST_CHECK_CLOSE(ica.line, icb.line, 1e-8);
        BOOST_CHECK_CLOSE(ica.sample, icb.sample, 1e-8);
        BOOST_CHECK_EQUAL(a.rpc_type, b.rpc_type);
      });
  add_object<RsmRationalPolynomial>(
      t, "RsmRationalPolynomial", []() { return fixture().rp_from_rpc; },
      check_rsm_base);
  add_object<RsmPolynomial>(
      t, "RsmPolynomial",
      []() {
        auto p = boost::make_shared<RsmPolynomial>(2, 2, 1, false);
        Array<double, 1> c(p->fitted_coefficent().copy());
        for(int i = 0; i < c.rows(); ++i)
          c(i) = 0.5 + 0.25 * i;
        p->fitted_coefficent(c);
        return p;
      },
      [](const RsmPolynomial& a, const RsmPolynomial& b) {
        BOOST_CHECK_CLOSE(a(0.1, 0.2, 0.3), b(0.1, 0.2, 0.3), 1e-8);
        BOOST_CHECK_MATRIX_CLOSE(a.fitted_coefficent(), b.fitted_coefficent());
      });
  add_object<Rsm>(
      t, "Rsm", []() { return fixture().rsm; },
      [](const Rsm& a, const Rsm& b) {
        const RsmFixture& fx = fixture();
        ImageCoordinate ica, icb;
        bool va, vb;
        a.image_coordinate(fx.gp, ica, va);
        b.image_coordinate(fx.gp, icb, vb);
        BOOST_CHECK_EQUAL(va, vb);
        BOOST_CHECK_CLOSE(ica.line, icb.line, 1e-8);
        BOOST_CHECK_CLOSE(ica.sample, icb.sample, 1e-8);
      });
  add_object<RsmId>(
      t, "RsmId", []() { return fixture().rsm->rsm_id(); },
      [](const RsmId& a, const RsmId& b) {
        BOOST_CHECK_EQUAL(a.image_identifier(), b.image_identifier());
        BOOST_CHECK_EQUAL(a.min_line(), b.min_line());
        BOOST_CHECK_EQUAL(a.max_sample(), b.max_sample());
      });
  add_object<RsmGrid>(
      t, "RsmGrid", []() { return grid_fixture().rg_from_rpc; },
      check_rsm_base);
  add_object<RsmLowOrderPolynomial>(
      t, "RsmLowOrderPolynomial", []() { return lop_fixture().rlop; },
      [](const RsmLowOrderPolynomial& a, const RsmLowOrderPolynomial& b) {
        BOOST_CHECK_EQUAL(a.number_line_fit(), b.number_line_fit());
        BOOST_CHECK_EQUAL(a.min_line(), b.min_line());
      });
  // The polynomial is a least squares fit, so differs between machines
  t.back().fresh_write_machine_dependent = true;
  add_object<RsmRpPlusGrid>(
      t, "RsmRpPlusGrid",
      []() {
        // Fitting is slow, so fit once
        static auto cached = []() {
          const RsmFixture& fx = fixture();
          FitInfo f(fx);
          auto r = boost::make_shared<RsmRpPlusGrid>(
              boost::make_shared<RsmRationalPolynomial>(3, 3, 3, 3, 3, 3, 3, 3),
              boost::make_shared<RsmGrid>(60, 60, 20));
          r->fit(*fx.igc, *fx.cconv, f.hmin, f.hmax, static_cast<int>(f.lmin),
                 static_cast<int>(f.lmax), static_cast<int>(f.smin),
                 static_cast<int>(f.smax));
          return r;
        }();
        return cached;
      },
      check_rsm_base);
  t.back().fresh_write_machine_dependent = true;
  add_object<RsmMultiSection>(
      t, "RsmMultiSection",
      []() {
        // Fitting is slow, so fit once
        static auto cached = []() {
          const RsmFixture& fx = fixture();
          FitInfo f(fx);
          RsmRationalPolynomial rp(3, 3, 3, 3, 3, 3, 3, 3);
          auto r = boost::make_shared<RsmMultiSection>(
              fx.igc->number_line(), fx.igc->number_sample(), 3, 2, rp);
          r->fit(*fx.igc, *fx.cconv, f.hmin, f.hmax, 0,
                 fx.igc->number_line() - 1, 0, fx.igc->number_sample() - 1);
          return r;
        }();
        return cached;
      },
      [](const RsmMultiSection& a, const RsmMultiSection& b) {
        BOOST_CHECK_EQUAL(a.number_row_section(), b.number_row_section());
        BOOST_CHECK_EQUAL(a.number_col_section(), b.number_col_section());
        check_rsm_base(a, b);
      });
  t.back().fresh_write_machine_dependent = true;
  add_object<RsmAdjustableParameterA>(
      t, "RsmAdjustableParameterA",
      []() {
        const RsmFixture& fx = fixture();
        Rsm r(fx.rp_from_rpc, fx.cconv);
        return boost::make_shared<RsmAdjustableParameterA>(
            *fx.igc, *r.rsm_id(), "Triangulation_1", true, false, false);
      },
      [](const RsmAdjustableParameterA& a, const RsmAdjustableParameterA& b) {
        BOOST_CHECK_EQUAL(a.triangulation_id(), b.triangulation_id());
        BOOST_CHECK_MATRIX_CLOSE(a.parameter(), b.parameter());
      });
  add_object<RsmAdjustableParameterB>(
      t, "RsmAdjustableParameterB",
      []() {
        const RsmFixture& fx = fixture();
        FitInfo f(fx);
        Rsm r(fx.rp_from_rpc, fx.cconv);
        return boost::make_shared<RsmAdjustableParameterB>(
            *fx.igc, f.hmin, f.hmax, *r.rsm_id(), "Triangulation_1");
      },
      [](const RsmAdjustableParameterB& a, const RsmAdjustableParameterB& b) {
        BOOST_CHECK_EQUAL(a.triangulation_id(), b.triangulation_id());
        BOOST_CHECK_MATRIX_CLOSE(a.parameter(), b.parameter());
      });
  add_object<RsmIndirectCovarianceB>(
      t, "RsmIndirectCovarianceB",
      []() {
        // Same setup as in rsm_indirect_covariance_b_test.cc
        const RsmFixture& fx = fixture();
        Rsm r(fx.rp_from_rpc, fx.cconv);
        auto cov = boost::make_shared<RsmIndirectCovarianceB>(
            *fx.igc, -100, 100, *r.rsm_id(), "Triangulation_1");
        blitz::Array<int, 2> row_power(3, 3);
        row_power = 1, 0, 0, 0, 1, 0, 0, 0, 1;
        cov->row_power(row_power);
        blitz::Array<double, 2> cov_sub1(2, 2);
        cov_sub1 = 1, 0, 0, 3;
        blitz::Array<double, 2> cov_sub2(1, 1);
        cov_sub2 = 4;
        cov->add_subgroup(
            boost::make_shared<RsmBSubgroup>(cov_sub1, 1, 1, 0, 0, 10));
        cov->add_subgroup(
            boost::make_shared<RsmBSubgroup>(cov_sub2, 1, 1, 0, 0, 10));
        blitz::Array<double, 2> mapping_matrix(3, 3);
        mapping_matrix = 1, 0, 0, 0, 2, 0, 0, 0, 3;
        cov->mapping_matrix(mapping_matrix);
        blitz::Array<double, 2> cov_u(2, 2);
        cov_u = 0.25, 0, 0, 0.25;
        cov->unmodeled_covariance(boost::make_shared<RsmBUnmodeledCovariance>(
            cov_u, 1, 0, 0, 10, 1, 0, 0, 10));
        return cov;
      },
      [](const RsmIndirectCovarianceB& a, const RsmIndirectCovarianceB& b) {
        BOOST_CHECK_EQUAL(a.image_identifier(), b.image_identifier());
        BOOST_CHECK_EQUAL(a.triangulation_id(), b.triangulation_id());
      });
  add_object<RsmImageGroundConnection>(
      t, "RsmImageGroundConnection",
      []() {
        const RsmFixture& fx = fixture();
        return boost::make_shared<RsmImageGroundConnection>(
            fx.rsm, boost::make_shared<SimpleDem>(),
            boost::make_shared<MemoryRasterImage>(10, 10, 0));
      },
      [](const RsmImageGroundConnection& a, const RsmImageGroundConnection& b) {
        const RsmFixture& fx = fixture();
        ImageCoordinate ica = a.image_coordinate(fx.gp);
        ImageCoordinate icb = b.image_coordinate(fx.gp);
        BOOST_CHECK_CLOSE(ica.line, icb.line, 1e-8);
        BOOST_CHECK_CLOSE(ica.sample, icb.sample, 1e-8);
      });
}
