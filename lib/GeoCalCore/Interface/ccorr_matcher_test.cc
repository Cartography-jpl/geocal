#include "unit_test_support.h"
#include <boost/cstdint.hpp>
#include "memory_raster_image.h"
#include "ccorr_lsm_matcher.h"
#include "ccorr_matcher.h"
#include "matcher_fixture.h"
#include <cmath>

using namespace GeoCal;

BOOST_FIXTURE_TEST_SUITE(ccorr_matcher, MatcherFixture)

BOOST_AUTO_TEST_CASE(basic_test)
{
  CcorrMatcher m(25, 23, 9, 11, 0.7);
  BOOST_CHECK_CLOSE(m.min_correlation(), 0.7, 1e-4);
  BOOST_CHECK_EQUAL(m.target_number_line(), 25);
  BOOST_CHECK_EQUAL(m.target_number_sample(), 23);
  BOOST_CHECK_EQUAL(m.template_number_line(), 9);
  BOOST_CHECK_EQUAL(m.template_number_sample(), 11);
  ImageCoordinate new_res;
  double line_sigma, sample_sigma;
  bool success;
  m.match(ref_img, new_img, ref_ic, 
	  ImageCoordinate(new_ic.line + 5, new_ic.sample - 4), new_res,
	  line_sigma, sample_sigma, success);
  BOOST_CHECK(fabs(new_res.line - new_ic.line) < 1);
  BOOST_CHECK(fabs(new_res.sample - new_ic.sample) < 1);
  BOOST_CHECK(success);
  BOOST_CHECK_CLOSE(line_sigma, 0.5, 1e-4);
  BOOST_CHECK_CLOSE(sample_sigma, 0.5, 1e-4);
  m.match(ref_img, new_img, ref_ic, 
	  ImageCoordinate(new_ic.line + 11, new_ic.sample - 4), new_res,
	  line_sigma, sample_sigma, success);
  BOOST_CHECK(!success);
}

BOOST_AUTO_TEST_CASE(serialization)
{
  if(!have_serialize_supported())
    return;
  boost::shared_ptr<ImageMatcher> m(new CcorrMatcher(25, 23, 9, 11, 0.7));
  std::string d = serialize_write_string(m);
  if(false)
    std::cerr << d;
  boost::shared_ptr<CcorrMatcher> mr = serialize_read_string<CcorrMatcher>(d);
  BOOST_CHECK_CLOSE(mr->min_correlation(), 0.7, 1e-4);
  BOOST_CHECK_EQUAL(mr->target_number_line(), 25);
  BOOST_CHECK_EQUAL(mr->target_number_sample(), 23);
  BOOST_CHECK_EQUAL(mr->template_number_line(), 9);
  BOOST_CHECK_EQUAL(mr->template_number_sample(), 11);
  ImageCoordinate new_res;
  double line_sigma, sample_sigma;
  bool success;
  mr->match(ref_img, new_img, ref_ic, 
	  ImageCoordinate(new_ic.line + 5, new_ic.sample - 4), new_res,
	  line_sigma, sample_sigma, success);
  BOOST_CHECK(fabs(new_res.line - new_ic.line) < 1);
  BOOST_CHECK(fabs(new_res.sample - new_ic.sample) < 1);
  BOOST_CHECK(success);
  BOOST_CHECK_CLOSE(line_sigma, 0.5, 1e-4);
  BOOST_CHECK_CLOSE(sample_sigma, 0.5, 1e-4);
  mr->match(ref_img, new_img, ref_ic, 
	  ImageCoordinate(new_ic.line + 11, new_ic.sample - 4), new_res,
	  line_sigma, sample_sigma, success);
  BOOST_CHECK(!success);
}

namespace {
// A fixed, noise like value in [0, High) for pixel (I, J): a hash of
// the position.
int pattern(int I, int J, int High)
{
  boost::uint32_t h = static_cast<boost::uint32_t>(I * 100 + J);
  h ^= h >> 16;
  h *= 0x7feb352dU;
  h ^= h >> 15;
  h *= 0x846ca68bU;
  h ^= h >> 16;
  return static_cast<int>(h % static_cast<boost::uint32_t>(High));
}
}

BOOST_AUTO_TEST_CASE(large_values)
{
  // geocal 2.0 Phase 10 finding 8: the correlation sums were int, and
  // overflowed for pixel values in the tens of thousands.
  int cases[3][2] = {{1, 2000}, {30, 2000}, {1, 60000}};
  for(int c = 0; c < 3; ++c) {
    MemoryRasterImage ref(100, 100), nw(100, 100);
    for(int i = 0; i < 100; ++i)
      for(int j = 0; j < 100; ++j) {
        ref.write(i, j, pattern(i, j, cases[c][1]) * cases[c][0]);
        nw.write(i, j, pattern((i + 98) % 100, (j + 97) % 100, cases[c][1]) *
                 cases[c][0]);
      }
    CcorrMatcher cm;
    CcorrLsmMatcher lm;
    ImageMatcher* m[2] = {&cm, &lm};
    for(int k = 0; k < 2; ++k) {
      ImageCoordinate res;
      double line_sigma, sample_sigma;
      bool success;
      m[k]->match(ref, nw, ImageCoordinate(50, 50), ImageCoordinate(50, 50),
                  res, line_sigma, sample_sigma, success);
      BOOST_CHECK(success);
      BOOST_CHECK(fabs(res.line - 52) < 0.5);
      BOOST_CHECK(fabs(res.sample - 53) < 0.5);
    }
  }
}

BOOST_AUTO_TEST_SUITE_END()
