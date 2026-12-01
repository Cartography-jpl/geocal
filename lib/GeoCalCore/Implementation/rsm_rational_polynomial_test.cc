#include <algorithm>
#include "unit_test_support.h"
#include "rsm_rational_polynomial.h"
#include "rational_fit.h"
#include "rsm_fixture.h"
#include "image_ground_connection.h"
#include <array>
using namespace GeoCal;
using namespace blitz;

BOOST_FIXTURE_TEST_SUITE(rsm_rational_polynomial, RsmFixture)
BOOST_AUTO_TEST_CASE(basic_test)
{
  RsmRationalPolynomial r(3, 3, 3, 3, 3, 3, 3, 3);
  r.set_rpc_coeff(rpc);
  ImageCoordinate ic_expect = rpc.image_coordinate(gp);
  ImageCoordinate ic = r.image_coordinate(gp.longitude(), gp.latitude(),
                                          gp.height_reference_surface());
  BOOST_CHECK_CLOSE(ic_expect.line, ic.line, 1e-4);
  BOOST_CHECK_CLOSE(ic_expect.sample, ic.sample, 1e-4);
  Array<double, 2> jac_exp = rpc.image_coordinate_jac(
      gp.latitude(), gp.longitude(), gp.height_reference_surface());
  Array<double, 2> jac = r.image_coordinate_jacobian(
      gp.longitude(), gp.latitude(), gp.height_reference_surface());
  // We have first column swapped because RPC has lat at x, while RSM
  // has lon as x.
  BOOST_CHECK_MATRIX_CLOSE(jac(Range::all(), 0), jac_exp(Range::all(), 1));
  BOOST_CHECK_MATRIX_CLOSE(jac(Range::all(), 1), jac_exp(Range::all(), 0));
  BOOST_CHECK_MATRIX_CLOSE(jac(Range::all(), 2), jac_exp(Range::all(), 2));
}

BOOST_AUTO_TEST_CASE(tre)
{
  RsmRationalPolynomial r(3, 3, 3, 3, 3, 3, 3, 3);
  r.set_rpc_coeff(rpc);
  std::shared_ptr<RsmRationalPolynomial> r2 =
      RsmRationalPolynomial::read_tre_string(r.tre_string());
  ImageCoordinate ic_expect = rpc.image_coordinate(gp);
  ImageCoordinate ic = r2->image_coordinate(gp.longitude(), gp.latitude(),
                                            gp.height_reference_surface());
  BOOST_CHECK_CLOSE(ic_expect.line, ic.line, 1e-4);
  BOOST_CHECK_CLOSE(ic_expect.sample, ic.sample, 1e-4);
}

BOOST_AUTO_TEST_CASE(fit_data_test)
{
  RsmRationalPolynomial r(3, 3, 3, 3, 3, 3, 3, 3);
  double hmin = rpc.height_offset - rpc.height_scale;
  double hmax = rpc.height_offset + rpc.height_scale;
  double lmin = 0;
  double smin = 0;
  double lmax = rpc.line_offset * 2;
  double smax = rpc.sample_offset * 2;
  std::vector<double> line, sample, x, y, z;
  for(int i = 0; i < 20; ++i)
    for(int j = 0; j < 20; ++j)
      for(int k = 0; k < 20; ++k) {
        double ln = lmin + (lmax - lmin) / (20 - 1) * i;
        double smp = smin + (smax - smin) / (20 - 1) * j;
        double h = hmin + (hmax - hmin) / (20 - 1) * k;
        std::shared_ptr<GroundCoordinate> gc =
            rpc.ground_coordinate(ImageCoordinate(ln, smp), h);
        line.push_back(ln);
        sample.push_back(smp);
        x.push_back(gc->longitude());
        y.push_back(gc->latitude());
        z.push_back(gc->height_reference_surface());
      }
  r.fit_offset_and_scale(
      *std::ranges::min_element(line), *std::ranges::max_element(line),
      *std::ranges::min_element(sample), *std::ranges::max_element(sample),
      *std::ranges::min_element(x), *std::ranges::max_element(x),
      *std::ranges::min_element(y), *std::ranges::max_element(y),
      *std::ranges::min_element(z), *std::ranges::max_element(z));
  r.fit_data(line, sample, x, y, z);
  ImageCoordinate ic_expect = rpc.image_coordinate(gp);
  ImageCoordinate ic = r.image_coordinate(gp.longitude(), gp.latitude(),
                                          gp.height_reference_surface());
  BOOST_CHECK_CLOSE(ic_expect.line, ic.line, 1e-2);
  BOOST_CHECK_CLOSE(ic_expect.sample, ic.sample, 1e-2);
  // The RMS error at the held out points (one in 5) is recorded
  // (decision D5)
  BOOST_REQUIRE(r.line_fit_error());
  BOOST_REQUIRE(r.sample_fit_error());
  BOOST_CHECK(r.line_fit_error().value_or(1) < 0.05);
  BOOST_CHECK(r.sample_fit_error().value_or(1) < 0.05);
  // With the starting regularization no denominator direction is flat
  auto c = r.fit_conditioning(line, sample, x, y, z, true);
  BOOST_REQUIRE_EQUAL(c.size(), 2U);
  BOOST_CHECK_EQUAL(c[0]->number_flat_denominator(), 0);
  BOOST_CHECK_EQUAL(c[1]->number_flat_denominator(), 0);
}

BOOST_AUTO_TEST_CASE(fit)
{
  RsmRationalPolynomial r(3, 3, 3, 3, 3, 3, 3, 3);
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
  BOOST_CHECK_CLOSE(ic_expect.line, ic.line, 1e-2);
  BOOST_CHECK_CLOSE(ic_expect.sample, ic.sample, 1e-2);
  // The RMS error at the centres of the fit grid's cells is recorded
  // (decision D5)
  BOOST_REQUIRE(r.line_fit_error());
  BOOST_REQUIRE(r.sample_fit_error());
  BOOST_CHECK(r.line_fit_error().value_or(1) < 0.05);
  BOOST_CHECK(r.sample_fit_error().value_or(1) < 0.05);
}

BOOST_AUTO_TEST_CASE(array_image_coordinate)
{
  // The array versions of image_coordinate should agree with the scalar one.
  RsmRationalPolynomial r(3, 3, 3, 3, 3, 3, 3, 3);
  r.set_rpc_coeff(rpc);
  Array<double, 1> x1(3), y1(3), z1(3);
  for(int i = 0; i < 3; ++i) {
    x1(i) = gp.longitude() + 0.01 * i;
    y1(i) = gp.latitude() - 0.01 * i;
    z1(i) = 800 + 100 * i;
  }
  Array<double, 2> r1 = r.image_coordinate(x1, y1, z1);
  BOOST_CHECK_EQUAL(r1.rows(), 2);
  BOOST_CHECK_EQUAL(r1.cols(), 3);
  Array<double, 2> x2(2, 3), y2(2, 3), z2(2, 3);
  Array<double, 3> x3(2, 3, 2), y3(2, 3, 2), z3(2, 3, 2);
  for(int i = 0; i < 2; ++i)
    for(int j = 0; j < 3; ++j) {
      x2(i, j) = x1(j) + 0.001 * i;
      y2(i, j) = y1(j);
      z2(i, j) = z1(j);
      for(int k = 0; k < 2; ++k) {
        x3(i, j, k) = x1(j);
        y3(i, j, k) = y1(j) + 0.001 * k;
        z3(i, j, k) = z1(j) + 10 * i;
      }
    }
  Array<double, 3> r2 = r.image_coordinate(x2, y2, z2);
  Array<double, 4> r3 = r.image_coordinate(x3, y3, z3);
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
            r.image_coordinate(x3(i, j, k), y3(i, j, k), z3(i, j, k));
        BOOST_CHECK_CLOSE(r3(0, i, j, k), ic3.line, 1e-8);
        BOOST_CHECK_CLOSE(r3(1, i, j, k), ic3.sample, 1e-8);
      }
    }
  }
}

BOOST_AUTO_TEST_CASE(jacobian_fd)
{
  RsmRationalPolynomial r(3, 3, 3, 3, 3, 3, 3, 3);
  r.set_rpc_coeff(rpc);
  std::array<double, 3> v = {gp.longitude(), gp.latitude(), 1017.0};
  std::array<double, 3> eps = {1e-6, 1e-6, 1.0};
  Array<double, 2> jac = r.image_coordinate_jacobian(v[0], v[1], v[2]);
  for(int k = 0; k < 3; ++k) {
    std::array<double, 3> vp = {v[0], v[1], v[2]}, vm = {v[0], v[1], v[2]};
    vp[static_cast<std::size_t>(k)] += eps[static_cast<std::size_t>(k)];
    vm[static_cast<std::size_t>(k)] -= eps[static_cast<std::size_t>(k)];
    ImageCoordinate icp = r.image_coordinate(vp[0], vp[1], vp[2]);
    ImageCoordinate icm = r.image_coordinate(vm[0], vm[1], vm[2]);
    BOOST_CHECK_CLOSE(
        jac(0, k),
        (icp.line - icm.line) / (2 * eps[static_cast<std::size_t>(k)]), 1e-3);
    BOOST_CHECK_CLOSE(jac(1, k),
                      (icp.sample - icm.sample) /
                          (2 * eps[static_cast<std::size_t>(k)]),
                      1e-3);
  }
}

BOOST_AUTO_TEST_CASE(fit_recovers_rational_polynomial)
{
  // Data generated from a rational polynomial of the same order is fit
  // closely, since the fit is a linear least squares problem. Not exactly:
  // the fit regularizes the denominator (decision D5), which costs up to
  // the regularization's tolerance, 0.01 pixel (0.0015 here; it was 1e-3
  // before the regularization).
  RsmRationalPolynomial truth(3, 3, 3, 3, 3, 3, 3, 3);
  truth.set_rpc_coeff(rpc);
  Array<double, 2> data(8 * 8 * 5, 5);
  int n = 0;
  for(int i = 0; i < 8; ++i)
    for(int j = 0; j < 8; ++j)
      for(int k = 0; k < 5; ++k, ++n) {
        double x = truth.min_x() + (truth.max_x() - truth.min_x()) * i / 7.0;
        double y = truth.min_y() + (truth.max_y() - truth.min_y()) * j / 7.0;
        double z = truth.min_z() + (truth.max_z() - truth.min_z()) * k / 4.0;
        ImageCoordinate ic = truth.image_coordinate(x, y, z);
        data(n, 0) = ic.line;
        data(n, 1) = ic.sample;
        data(n, 2) = x;
        data(n, 3) = y;
        data(n, 4) = z;
      }
  RsmRationalPolynomial r(3, 3, 3, 3, 3, 3, 3, 3);
  r.fit_data(data, (truth.min_line()) - 10, (truth.max_line()) + 10,
             (truth.min_sample()) - 10, (truth.max_sample()) + 10);
  for(int i = 0; i < data.rows(); i += 7) {
    ImageCoordinate ic = r.image_coordinate(data(i, 2), data(i, 3), data(i, 4));
    BOOST_CHECK_SMALL(ic.line - data(i, 0), 0.01);
    BOOST_CHECK_SMALL(ic.sample - data(i, 1), 0.01);
  }
  // Fit with a line/sample range containing none of the data fails
  RsmRationalPolynomial r2(3, 3, 3, 3, 3, 3, 3, 3);
  BOOST_CHECK_THROW(r2.fit_data(data, -100000, -99999, -100000, -99999),
                    Exception);
}

BOOST_AUTO_TEST_CASE(fit_data_failure)
{
  RsmRationalPolynomial r(1, 1, 1, 0, 0, 0, 1, 0);
  std::vector<double> a(5, 1.0), b(4, 1.0);
  BOOST_CHECK_THROW(r.fit_data(a, a, a, a, b), Exception);
  BOOST_CHECK_THROW(r.fit_data(a, a, a, b, a), Exception);
  BOOST_CHECK_THROW(r.fit_data(a, a, b, a, a), Exception);
  BOOST_CHECK_THROW(r.fit_data(a, b, a, a, a), Exception);
  BOOST_CHECK_THROW(r.fit_data(b, a, a, a, a), Exception);
}

BOOST_AUTO_TEST_CASE(fit_no_valid_points)
{
  // An Igc that always fails gives no points to fit
  class FailIgc : public ImageGroundConnection {
  public:
    FailIgc()
      : ImageGroundConnection(std::make_shared<SimpleDem>(),
                              std::make_shared<MemoryRasterImage>(100, 100),
                              std::shared_ptr<RasterImageMultiBand>(), "fail")
    {
    }
    std::shared_ptr<GroundCoordinate>
    ground_coordinate_dem(const ImageCoordinate&, const Dem&) const override
    {
      throw ImageGroundConnectionFailed();
    }
    ImageCoordinate image_coordinate(const GroundCoordinate&) const override
    {
      throw ImageGroundConnectionFailed();
    }
    void print(std::ostream& Os) const override { Os << "FailIgc"; }
  };
  FailIgc fi;
  RsmRationalPolynomial r(1, 1, 1, 0, 0, 0, 1, 0, 3, 3, 3, 0);
  GeodeticConverter local_cconv;
  BOOST_CHECK_THROW(r.fit(fi, local_cconv, 0, 100, 0, 99, 0, 99), Exception);
}

BOOST_AUTO_TEST_CASE(tre_roundtrip_values)
{
  RsmRationalPolynomial r(3, 3, 3, 3, 3, 3, 3, 3, 20, 20, 20, 20, false, 2, 4,
                          "image_id_1", "ed1");
  r.set_rpc_coeff(rpc);
  r.line_fit_error(1.5);
  std::string t = r.tre_string();
  std::shared_ptr<RsmRationalPolynomial> r2 =
      RsmRationalPolynomial::read_tre_string(t);
  BOOST_CHECK_EQUAL(r2->image_identifier(), "image_id_1");
  BOOST_CHECK_EQUAL(r2->rsm_support_data_edition(), "ed1");
  BOOST_CHECK_EQUAL(r2->row_section_number(), 2);
  BOOST_CHECK_EQUAL(r2->col_section_number(), 4);
  BOOST_CHECK(r2->line_fit_error());
  BOOST_CHECK_CLOSE(r2->line_fit_error().value_or(-1), 1.5, 1e-8);
  BOOST_CHECK(!r2->sample_fit_error());
  BOOST_CHECK_CLOSE(r2->line_offset(), r.line_offset(), 1e-8);
  BOOST_CHECK_CLOSE(r2->z_scale(), r.z_scale(), 1e-8);
  BOOST_CHECK_EQUAL(r2->min_line(), r.min_line());
  BOOST_CHECK_EQUAL(r2->max_sample(), r.max_sample());
  // TRE text is fixed width
  std::string t2 = r2->tre_string();
  BOOST_CHECK_EQUAL(t.size(), t2.size());
  // Truncated and extended TRE fail to read
  BOOST_CHECK_THROW(
      RsmRationalPolynomial::read_tre_string(t.substr(0, t.size() - 5)),
      Exception);
  BOOST_CHECK_THROW(RsmRationalPolynomial::read_tre_string(t + "extra"),
                    Exception);
  BOOST_CHECK_THROW(RsmRationalPolynomial::read_tre_string(""), Exception);
}

BOOST_AUTO_TEST_CASE(misc_accessors)
{
  RsmRationalPolynomial r(3, 3, 3, 3, 3, 3, 3, 3);
  r.set_rpc_coeff(rpc);
  r.number_line_fit(11);
  r.number_sample_fit(12);
  r.number_height_fit(13);
  r.number_second_pass_fit(14);
  r.ignore_igc_error_in_fit(true);
  BOOST_CHECK_EQUAL(r.number_line_fit(), 11);
  BOOST_CHECK_EQUAL(r.number_sample_fit(), 12);
  BOOST_CHECK_EQUAL(r.number_height_fit(), 13);
  BOOST_CHECK_EQUAL(r.number_second_pass_fit(), 14);
  BOOST_CHECK(r.ignore_igc_error_in_fit());
  r.sample_fit_error(2.5);
  BOOST_CHECK_CLOSE(r.sample_fit_error().value_or(-1), 2.5, 1e-8);
  double xg, yg;
  r.initial_guess(0, 0, 0, xg, yg);
  BOOST_CHECK_CLOSE(xg, r.x_offset(), 1e-8);
  BOOST_CHECK_CLOSE(yg, r.y_offset(), 1e-8);
  BOOST_CHECK_CLOSE(r.initial_guess_z(0, 0), r.z_offset(), 1e-8);
  std::shared_ptr<RsmBase> c = r.clone();
  ImageCoordinate ic1 = r.image_coordinate(gp.longitude(), gp.latitude(), 1000);
  ImageCoordinate ic2 =
      c->image_coordinate(gp.longitude(), gp.latitude(), 1000);
  BOOST_CHECK_CLOSE(ic1.line, ic2.line, 1e-10);
  std::ostringstream os;
  os << r;
  BOOST_CHECK(os.str().contains("Nline fit:     11"));
  // RPC denominators are positive over this range
  BOOST_CHECK(!r.check_zero_crossing());
}

BOOST_AUTO_TEST_CASE(base_generate_data)
{
  // Static RsmBase::generate_data gives Igc line/sample on a regular X/Y/Z grid
  Array<double, 4> d = RsmBase::generate_data(
      *igc, *cconv, gp.longitude() - 0.02, gp.longitude() + 0.02,
      gp.latitude() - 0.02, gp.latitude() + 0.02, 900, 1100, 3, 4, 2);
  BOOST_CHECK_EQUAL(d.extent(0), 2);
  BOOST_CHECK_EQUAL(d.extent(1), 3);
  BOOST_CHECK_EQUAL(d.extent(2), 4);
  BOOST_CHECK_EQUAL(d.extent(3), 2);
  for(int i = 0; i < 3; ++i)
    for(int j = 0; j < 4; ++j)
      for(int k = 0; k < 2; ++k) {
        Geodetic g(gp.latitude() - 0.02 + 0.04 * j / 3.0,
                   gp.longitude() - 0.02 + 0.04 * i / 2.0, 900 + 200 * k);
        ImageCoordinate ic = igc->image_coordinate(g);
        BOOST_CHECK_CLOSE(d(0, i, j, k), ic.line, 1e-6);
        BOOST_CHECK_CLOSE(d(1, i, j, k), ic.sample, 1e-6);
      }
}

BOOST_AUTO_TEST_CASE(serialize)
{
  if(!have_serialize_supported())
    return;
  std::shared_ptr<RsmRationalPolynomial> r =
      std::make_shared<RsmRationalPolynomial>(3, 3, 3, 3, 3, 3, 3, 3);
  r->set_rpc_coeff(rpc);
  std::string d = serialize_write_string(r);
  if(false)
    std::cerr << d;
  std::shared_ptr<RsmRationalPolynomial> rr =
      serialize_read_string<RsmRationalPolynomial>(d);
  ImageCoordinate ic_expect = rpc.image_coordinate(gp);
  ImageCoordinate ic = rr->image_coordinate(gp.longitude(), gp.latitude(),
                                            gp.height_reference_surface());
  BOOST_CHECK_CLOSE(ic_expect.line, ic.line, 1e-4);
  BOOST_CHECK_CLOSE(ic_expect.sample, ic.sample, 1e-4);
}
// The maximum fit error (decided 2026-11-30, 1 pixel by default): a fit
// whose largest error at the validation points is larger throws, naming
// the error, the limit and how to turn the check off; std::nullopt
// turns it off. The fixture's RPC fits to 0.01 pixel, so the default
// passes.
BOOST_AUTO_TEST_CASE(max_error)
{
  double hmin = rpc.height_offset - rpc.height_scale;
  double hmax = rpc.height_offset + rpc.height_scale;
  int lmax = static_cast<int>(rpc.line_offset * 2);
  int smax = static_cast<int>(rpc.sample_offset * 2);
  RsmRationalPolynomial r(3, 3, 3, 3, 3, 3, 3, 3, 10, 10, 5, 10);
  BOOST_CHECK_NO_THROW(r.fit(*igc, *cconv, hmin, hmax, 0, lmax, 0, smax));
  try {
    r.fit(*igc, *cconv, hmin, hmax, 0, lmax, 0, smax, 1e-9);
    BOOST_FAIL("Should have thrown");
  } catch(const Exception& e) {
    std::string msg = e.what();
    BOOST_CHECK(msg.contains("row section 1, column section 1"));
    BOOST_CHECK(msg.contains("Max_error = 1e-09 pixels"));
    BOOST_CHECK(msg.contains("Max_error=None"));
  }
  BOOST_CHECK_NO_THROW(
      r.fit(*igc, *cconv, hmin, hmax, 0, lmax, 0, smax, std::nullopt));
  // Rsm::fit passes it on
  Rsm rsm2(std::make_shared<RsmRationalPolynomial>(3, 3, 3, 3, 3, 3, 3, 3, 10,
                                                   10, 5, 10),
           cconv);
  BOOST_CHECK_THROW(rsm2.fit(*igc, hmin, hmax, 1e-9), Exception);
  BOOST_CHECK_NO_THROW(rsm2.fit(*igc, hmin, hmax));
}

BOOST_AUTO_TEST_SUITE_END()
