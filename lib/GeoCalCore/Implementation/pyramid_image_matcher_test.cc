#include "unit_test_support.h"
#include "pyramid_image_matcher.h"
#include "ccorr_lsm_matcher.h"
#include "ccorr_matcher.h"
#include "lsm_matcher.h"
#include <boost/foreach.hpp>
#include "memory_raster_image.h"
#include <cmath>

using namespace GeoCal;

class PyramidImageMatcherFixture : public GlobalFixture {
public:
  // Smooth texture, with structure on a range of scales so that it is still
  // matchable after averaging down by a factor of 4.
  static double texture(double l, double s)
  {
    return 120 + 40 * sin(l / 11.0 + 0.3) * cos(s / 13.0) +
      30 * sin((l + 2 * s) / 17.0) + 20 * cos((3 * l - s) / 23.0) +
      10 * sin(l / 5.0) * sin(s / 7.0);
  }
  PyramidImageMatcherFixture() : ref(256, 256), nw(256, 256), shift_line(6),
				 shift_sample(-10)
  {
    for(int i = 0; i < 256; ++i)
      for(int j = 0; j < 256; ++j) {
        ref.write(i, j, texture(i, j));
        // Features at (l, s) in ref are at (l + shift_line, s +
        // shift_sample) in new
        nw.write(i, j, texture(i - shift_line, j - shift_sample));
      }
  }
  MemoryRasterImage ref, nw;
  int shift_line, shift_sample;
};

BOOST_FIXTURE_TEST_SUITE(pyramid_image_matcher, PyramidImageMatcherFixture)

// With only_accept_finest_resolution a successful match at a coarser level
// goes on to the finer levels (it used to return with Success false).
BOOST_AUTO_TEST_CASE(only_finest_with_coarse_start)
{
  boost::shared_ptr<ImageMatcher> base(new CcorrLsmMatcher);
  PyramidImageMatcher m(base, 2, true);
  ImageCoordinate res, expect(128 + shift_line, 128 + shift_sample);
  double lsig, ssig;
  bool success;
  m.match(ref, nw, ImageCoordinate(128, 128), expect, res, lsig, ssig,
	  success);
  BOOST_CHECK(success);
  // The finest level is averaged by a factor of 2, so we get to a pixel or
  // so
  BOOST_CHECK_SMALL(res.line - expect.line, 1.5);
  BOOST_CHECK_SMALL(res.sample - expect.sample, 1.5);
}

// A failed match gives NaN location and sigmas, not a stale or
// uninitialized location, even when the result variable starts out with a
// value (e.g., it is also the guess).
BOOST_AUTO_TEST_CASE(failed_match_nan)
{
  std::vector<boost::shared_ptr<ImageMatcher> > ml;
  ml.push_back(boost::shared_ptr<ImageMatcher>(new CcorrLsmMatcher));
  ml.push_back(boost::shared_ptr<ImageMatcher>(new CcorrMatcher));
  ml.push_back(boost::shared_ptr<ImageMatcher>(new LsmMatcher));
  ml.push_back(boost::shared_ptr<ImageMatcher>
	       (new PyramidImageMatcher(ml[0], 2)));
  BOOST_FOREACH(boost::shared_ptr<ImageMatcher> im, ml) {
    ImageCoordinate r2(5, 5);
    double lsig = 1.0, ssig = 1.0;
    bool success = true;
    im->match(ref, nw, ImageCoordinate(5, 5), r2, r2, lsig, ssig, success);
    BOOST_CHECK(!success);
    BOOST_CHECK(std::isnan(r2.line) && std::isnan(r2.sample));
    BOOST_CHECK(std::isnan(lsig) && std::isnan(ssig));
  }
}

BOOST_AUTO_TEST_SUITE_END()
