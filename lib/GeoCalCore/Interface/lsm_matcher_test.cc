#include "unit_test_support.h"
#include "lsm_matcher.h"
#include "matcher_fixture.h"
#include "image_mask.h"
#include <cmath>

using namespace GeoCal;

BOOST_FIXTURE_TEST_SUITE(lsm_matcher, MatcherFixture)

BOOST_AUTO_TEST_CASE(basic_test)
{
  LsmMatcher m(21, 19, 3, 0.06, 0.2, 0.5, 2.0, 0.125, 0.1);
  // NOLINTNEXTLINE(performance-unnecessary-copy-initialization): tests the copy
  LsmMatcher m2(m);
  BOOST_CHECK_EQUAL(m.number_line(), 21);
  BOOST_CHECK_EQUAL(m.number_sample(), 19);
  BOOST_CHECK_EQUAL(m.border_size(), 3);
  BOOST_CHECK_CLOSE(m.precision_goal(), 0.06, 1e-4);
  BOOST_CHECK_CLOSE(m.precision_requirement(), 0.2, 1e-4);
  BOOST_CHECK_CLOSE(m.rad_uncertainty_factor(), 2.0, 1e-4);
  BOOST_CHECK_CLOSE(m.precision_min_geo_goal(), 0.125, 1e-4);
  BOOST_CHECK_CLOSE(m.precision_min_rad_goal(), 0.1, 1e-4);
  BOOST_CHECK_EQUAL(m2.number_line(), 21);
  BOOST_CHECK_EQUAL(m2.number_sample(), 19);
  BOOST_CHECK_EQUAL(m2.border_size(), 3);
  BOOST_CHECK_CLOSE(m2.precision_goal(), 0.06, 1e-4);
  BOOST_CHECK_CLOSE(m2.precision_requirement(), 0.2, 1e-4);
  BOOST_CHECK_CLOSE(m2.rad_uncertainty_factor(), 2.0, 1e-4);
  BOOST_CHECK_CLOSE(m2.precision_min_geo_goal(), 0.125, 1e-4);
  BOOST_CHECK_CLOSE(m2.precision_min_rad_goal(), 0.1, 1e-4);

  ImageCoordinate new_res;
  double line_sigma, sample_sigma;
  bool success;
  m.match(ref_img, new_img, ref_ic,
          ImageCoordinate(new_ic.line + 0.8, new_ic.sample - 0.5), new_res,
          line_sigma, sample_sigma, success);
  BOOST_CHECK(fabs(new_res.line - new_ic.line) < m.precision_requirement());
  BOOST_CHECK(fabs(new_res.sample - new_ic.sample) < m.precision_requirement());
  BOOST_CHECK(success);
  BOOST_CHECK_CLOSE(line_sigma, m.precision_goal(), 1e-4);
  BOOST_CHECK_CLOSE(sample_sigma, m.precision_goal(), 1e-4);
  m2.match(ref_img, new_img, ref_ic,
           ImageCoordinate(new_ic.line + 0.8, new_ic.sample - 0.5), new_res,
           line_sigma, sample_sigma, success);
  BOOST_CHECK(fabs(new_res.line - new_ic.line) < m.precision_requirement());
  BOOST_CHECK(fabs(new_res.sample - new_ic.sample) < m.precision_requirement());
  BOOST_CHECK(success);
  BOOST_CHECK_CLOSE(line_sigma, m2.precision_goal(), 1e-4);
  BOOST_CHECK_CLOSE(sample_sigma, m2.precision_goal(), 1e-4);
  m.match(ref_img, new_img, ref_ic,
          ImageCoordinate(new_ic.line + 4, new_ic.sample - 5), new_res,
          line_sigma, sample_sigma, success);
  BOOST_CHECK(!success);
}

namespace {
// Mask a rectangular area of an image
class RectMask : public ImageMask {
public:
  RectMask(int L, int S, int Nl, int Ns) : l(L), s(S), nl(Nl), ns(Ns) {}
  bool mask(int Line, int Sample) const override
  {
    return Line >= l && Line < l + nl && Sample >= s && Sample < s + ns;
  }
  void print(std::ostream& Os) const override { Os << "RectMask"; }
private:
  int l, s, nl, ns;
};
}

BOOST_AUTO_TEST_CASE(diagnostics)
{
  ImageCoordinate new_res;
  double line_sigma, sample_sigma;
  bool success;
  int diag;
  ImageCoordinate guess(new_ic.line + 0.8, new_ic.sample - 0.5);
  // Normal match
  LsmMatcher m(21, 19, 3, 0.06, 0.2, 0.5, 2.0, 0.125, 0.1);
  m.match(ref_img, new_img, ref_ic, guess, new_res, line_sigma, sample_sigma,
          success, &diag);
  BOOST_CHECK(success);
  BOOST_CHECK_EQUAL(diag, static_cast<int>(LsmMatcher::NO_FAIL));
  // Too close to the edge in either image
  m.match(ref_img, new_img, ImageCoordinate(3, 30), guess, new_res, line_sigma,
          sample_sigma, success, &diag);
  BOOST_CHECK(!success);
  BOOST_CHECK_EQUAL(diag,
                    static_cast<int>(LsmMatcher::TOO_CLOSE_TO_IMAGE_EDGE));
  m.match(ref_img, new_img, ref_ic, ImageCoordinate(60, 30), new_res,
          line_sigma, sample_sigma, success, &diag);
  BOOST_CHECK(!success);
  BOOST_CHECK_EQUAL(diag,
                    static_cast<int>(LsmMatcher::TOO_CLOSE_TO_IMAGE_EDGE));
  // Also OK to not ask for diagnostic
  m.match(ref_img, new_img, ref_ic, ImageCoordinate(60, 30), new_res,
          line_sigma, sample_sigma, success);
  BOOST_CHECK(!success);
  // Masked data
  RectMask rm(30, 28, 10, 10);
  RectMask none(-100, -100, 1, 1);
  m.match_mask(ref_img, rm, new_img, none, ref_ic, guess, new_res, line_sigma,
               sample_sigma, success, &diag);
  BOOST_CHECK(!success);
  BOOST_CHECK_EQUAL(diag, static_cast<int>(LsmMatcher::IMAGE_MASKED));
  m.match_mask(ref_img, none, new_img, rm, ref_ic, guess, new_res, line_sigma,
               sample_sigma, success, &diag);
  BOOST_CHECK(!success);
  BOOST_CHECK_EQUAL(diag, static_cast<int>(LsmMatcher::IMAGE_MASKED));
  m.match_mask(ref_img, none, new_img, none, ref_ic, guess, new_res, line_sigma,
               sample_sigma, success);
  BOOST_CHECK(success);
  // Masked data, without asking for diagnostics
  m.match_mask(ref_img, rm, new_img, none, ref_ic, guess, new_res, line_sigma,
               sample_sigma, success);
  BOOST_CHECK(!success);
  // A match that is very good, but the precision we ask for can't be met
  LsmMatcher mprec(21, 19, 3, 0.06, 1e-6, 0.5, 2.0, 0.125, 0.1);
  mprec.match(ref_img, new_img, ref_ic, guess, new_res, line_sigma,
              sample_sigma, success, &diag);
  BOOST_CHECK(!success);
  BOOST_CHECK_EQUAL(diag,
                    static_cast<int>(LsmMatcher::EXCEED_PRECISION_REQUIREMENT));
  // Unreasonably small sigma
  LsmMatcher msig(21, 19, 3, 0.06, 0.2, 1e-6, 2.0, 0.125, 0.1);
  msig.match(ref_img, new_img, ref_ic, guess, new_res, line_sigma, sample_sigma,
             success, &diag);
  BOOST_CHECK(!success);
  BOOST_CHECK_EQUAL(diag, static_cast<int>(LsmMatcher::EXCEED_MAX_SIGMA));
  // Unreasonably small radiance variance
  LsmMatcher mrad(21, 19, 3, 0.06, 0.2, 0.5, 1e-9, 0.125, 0.1);
  mrad.match(ref_img, new_img, ref_ic, guess, new_res, line_sigma, sample_sigma,
             success, &diag);
  BOOST_CHECK(!success);
  BOOST_CHECK_EQUAL(diag,
                    static_cast<int>(LsmMatcher::EXCEED_MAX_RADIANCE_VARIANCE));
  // Can't reach a precision goal that is tiny
  LsmMatcher miter(21, 19, 3, 1e-14, 0.2, 0.5, 2.0, 1e-14, 1e-14);
  miter.match(ref_img, new_img, ref_ic, guess, new_res, line_sigma,
              sample_sigma, success, &diag);
  BOOST_CHECK(!success);
  BOOST_CHECK(diag == static_cast<int>(LsmMatcher::EXCEED_MAX_ITERATION) ||
              diag == static_cast<int>(LsmMatcher::SOLVE_FAILED));
  // Big initial offset, runs off the edge of the target
  m.match(ref_img, new_img, ref_ic,
          ImageCoordinate(new_ic.line + 12, new_ic.sample - 12), new_res,
          line_sigma, sample_sigma, success, &diag);
  BOOST_CHECK(!success);
  BOOST_CHECK_EQUAL(diag, static_cast<int>(LsmMatcher::MOVE_PAST_TARGET));
  // Flat images have no contrast to match on
  MemoryRasterImage flat(64, 64, 100);
  m.match(flat, flat, ImageCoordinate(32, 32), ImageCoordinate(32, 32), new_res,
          line_sigma, sample_sigma, success, &diag);
  BOOST_CHECK(!success);
}

BOOST_AUTO_TEST_CASE(constructor_errors)
{
  // Window size needs to be odd
  BOOST_CHECK_THROW(LsmMatcher(20, 21), Exception);
  BOOST_CHECK_THROW(LsmMatcher(21, 20), Exception);
  // Negative sizes are range errors (they used to give bad_alloc first)
  BOOST_CHECK_THROW(LsmMatcher(-21, 21), Exception);
  BOOST_CHECK_THROW(LsmMatcher(21, -21), Exception);
  BOOST_CHECK_THROW(LsmMatcher(21, 21, -1), Exception);
  BOOST_CHECK_THROW(LsmMatcher(21, 21, 3, -0.1), Exception);
  BOOST_CHECK_THROW(LsmMatcher(21, 21, 3, 0.06, -0.2), Exception);
  BOOST_CHECK_THROW(LsmMatcher(21, 21, 3, 0.06, 0.2, -0.5), Exception);
  BOOST_CHECK_THROW(LsmMatcher(21, 21, 3, 0.06, 0.2, 0.5, -2.0), Exception);
  BOOST_CHECK_THROW(LsmMatcher(21, 21, 3, 0.06, 0.2, 0.5, 2.0, -0.1),
                    Exception);
  BOOST_CHECK_THROW(LsmMatcher(21, 21, 3, 0.06, 0.2, 0.5, 2.0, 0.1, -1),
                    Exception);
  LsmMatcher m;
  BOOST_CHECK_EQUAL(m.number_line(), 21);
  BOOST_CHECK(!m.print_to_string().empty());
}

BOOST_AUTO_TEST_CASE(serialize)
{
  if(!have_serialize_supported())
    return;
  boost::shared_ptr<ImageMatcher> m(
      new LsmMatcher(21, 19, 3, 0.06, 0.2, 0.5, 2.0, 0.125, 0.1));
  std::string d = serialize_write_string(m);
  if(false)
    std::cerr << d;
  boost::shared_ptr<LsmMatcher> mr = serialize_read_string<LsmMatcher>(d);

  BOOST_CHECK_EQUAL(mr->number_line(), 21);
  BOOST_CHECK_EQUAL(mr->number_sample(), 19);
  BOOST_CHECK_EQUAL(mr->border_size(), 3);
  BOOST_CHECK_CLOSE(mr->precision_goal(), 0.06, 1e-4);
  BOOST_CHECK_CLOSE(mr->precision_requirement(), 0.2, 1e-4);
  BOOST_CHECK_CLOSE(mr->rad_uncertainty_factor(), 2.0, 1e-4);
  BOOST_CHECK_CLOSE(mr->precision_min_geo_goal(), 0.125, 1e-4);
  BOOST_CHECK_CLOSE(mr->precision_min_rad_goal(), 0.1, 1e-4);
  ImageCoordinate new_res;
  double line_sigma, sample_sigma;
  bool success;
  mr->match(ref_img, new_img, ref_ic,
            ImageCoordinate(new_ic.line + 0.8, new_ic.sample - 0.5), new_res,
            line_sigma, sample_sigma, success);
  BOOST_CHECK(fabs(new_res.line - new_ic.line) < mr->precision_requirement());
  BOOST_CHECK(fabs(new_res.sample - new_ic.sample) <
              mr->precision_requirement());
  BOOST_CHECK(success);
  BOOST_CHECK_CLOSE(line_sigma, mr->precision_goal(), 1e-4);
  BOOST_CHECK_CLOSE(sample_sigma, mr->precision_goal(), 1e-4);
}
BOOST_AUTO_TEST_SUITE_END()
