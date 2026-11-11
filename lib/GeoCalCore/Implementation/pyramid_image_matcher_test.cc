#include "unit_test_support.h"
#include "pyramid_image_matcher.h"
#include "ccorr_lsm_matcher.h"
#include "memory_raster_image.h"
#include <sstream>

using namespace GeoCal;

class NoImageMask : public ImageMask {
public:
  bool mask([[maybe_unused]] int Line,
            [[maybe_unused]] int Sample) const override
  {
    return false;
  }
  void print(std::ostream& Os) const override { Os << "NoImageMask\n"; }
};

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
  PyramidImageMatcherFixture()
    : ref(256, 256), nw(256, 256), shift_line(6), shift_sample(-10)
  {
    for(int i = 0; i < 256; ++i)
      for(int j = 0; j < 256; ++j) {
        ref.write(i, j, texture(i, j));
        // new(i, j) = ref(i - shift_line, j - shift_sample): features that
        // are at (l, s) in ref are at (l + shift_line, s + shift_sample) in
        // new
        nw.write(i, j, texture(i - shift_line, j - shift_sample));
      }
  }
  MemoryRasterImage ref, nw;
  int shift_line, shift_sample;
};

BOOST_FIXTURE_TEST_SUITE(pyramid_image_matcher, PyramidImageMatcherFixture)

BOOST_AUTO_TEST_CASE(recovers_shift)
{
  boost::shared_ptr<ImageMatcher> base(new CcorrLsmMatcher);
  ImageCoordinate ref_loc(128, 128);
  ImageCoordinate expect(128 + shift_line, 128 + shift_sample);
  // Guess is off by several pixels at full resolution, which is only a
  // pixel or so at the coarse levels
  ImageCoordinate guess(expect.line + 3, expect.sample - 2);
  for(int level : {1, 2}) {
    for(bool finest : {false, true}) {
      // (level 2 with finest is the bug case, see below)
      if(level == 2 && finest)
        continue;
      PyramidImageMatcher m(base, level, finest);
      BOOST_CHECK_EQUAL(m.start_level(), level);
      BOOST_CHECK_EQUAL(m.only_accept_finest_resolution(), finest);
      ImageCoordinate res;
      double lsig, ssig;
      bool success;
      m.match(ref, nw, ref_loc, guess, res, lsig, ssig, success);
      BOOST_CHECK(success);
      // Final level is averaged by a factor of 2, so we get to a pixel or so
      BOOST_CHECK_SMALL(res.line - expect.line, 1.5);
      BOOST_CHECK_SMALL(res.sample - expect.sample, 1.5);
      // Sigmas are scaled up by the averaging factor, so they are at least
      // that of a single level match at the finest averaging (factor 2)
      BOOST_CHECK(lsig > 0);
      BOOST_CHECK(ssig > 0);
      BOOST_CHECK(lsig < 5);
      BOOST_CHECK(ssig < 5);
    }
  }
}

// Expected failure: with only_accept_finest_resolution a successful match at
// a coarser level makes match_mask return (with Success false) right away,
// rather than going on to the finer levels as the class description says.
BOOST_AUTO_TEST_CASE(only_finest_with_coarse_start,
                     *boost::unit_test::expected_failures(1))
{
  boost::shared_ptr<ImageMatcher> base(new CcorrLsmMatcher);
  PyramidImageMatcher m(base, 2, true);
  ImageCoordinate res, expect(128 + shift_line, 128 + shift_sample);
  double lsig, ssig;
  bool success;
  m.match(ref, nw, ImageCoordinate(128, 128), expect, res, lsig, ssig, success);
  BOOST_CHECK(success);
}

BOOST_AUTO_TEST_CASE(sigma_scaling)
{
  // The sigmas get scaled by the averaging factor of the level at which we
  // matched. Coarser start levels don't change this, since the last level
  // always determines the result.
  boost::shared_ptr<ImageMatcher> base(new CcorrLsmMatcher);
  PyramidImageMatcher m(base, 1);
  ImageCoordinate res, expect(128 + shift_line, 128 + shift_sample);
  double lsig, ssig;
  bool success;
  m.match(ref, nw, ImageCoordinate(128, 128), expect, res, lsig, ssig, success);
  BOOST_CHECK(success);
  // Compare against matching directly on averaged data: sigma is the
  // precision goal of the lsm matcher times the factor of 2.
  boost::shared_ptr<CcorrLsmMatcher> cm =
      boost::dynamic_pointer_cast<CcorrLsmMatcher>(base);
  boost::shared_ptr<LsmMatcher> lm =
      boost::dynamic_pointer_cast<LsmMatcher>(cm->lsm_matcher_ptr());
  BOOST_CHECK_CLOSE(lsig, 2 * lm->precision_goal(), 1e-4);
  BOOST_CHECK_CLOSE(ssig, 2 * lm->precision_goal(), 1e-4);
}

BOOST_AUTO_TEST_CASE(no_match)
{
  boost::shared_ptr<ImageMatcher> base(new CcorrLsmMatcher);
  PyramidImageMatcher m(base, 2);
  ImageCoordinate res;
  double lsig, ssig;
  bool success = true;
  int diag = -1;
  // Unrelated image: pseudo random noise
  MemoryRasterImage noise(256, 256);
  unsigned int state = 12345;
  for(int i = 0; i < 256; ++i)
    for(int j = 0; j < 256; ++j) {
      state = state * 1103515245u + 12345u;
      noise.write(i, j, (int)((state >> 16) % 256));
    }
  m.match_mask(ref, NoImageMask(), noise, NoImageMask(),
               ImageCoordinate(128, 128), ImageCoordinate(128, 128), res, lsig,
               ssig, success, &diag);
  BOOST_CHECK(!success);
  BOOST_CHECK(diag >= 0);
  // Right image, but the guess is far outside the capture range
  success = true;
  m.match(ref, nw, ImageCoordinate(128, 128),
          ImageCoordinate(128 + 90, 128 + 90), res, lsig, ssig, success);
  BOOST_CHECK(!success);
}

BOOST_AUTO_TEST_CASE(failure_paths_and_print)
{
  boost::shared_ptr<ImageMatcher> base(new CcorrLsmMatcher);
  BOOST_CHECK_THROW(PyramidImageMatcher(base, 0), Exception);
  BOOST_CHECK_THROW(PyramidImageMatcher(base, -1), Exception);
  PyramidImageMatcher m(base, 3, true);
  BOOST_CHECK(m.underlying_matcher() == base);
  std::ostringstream os;
  os << m;
  BOOST_CHECK(os.str().find("PyramidImageMatcher") != std::string::npos);
  BOOST_CHECK(os.str().find("Start level: 3") != std::string::npos);
  BOOST_CHECK(os.str().find("Underlying matcher") != std::string::npos);
}

BOOST_AUTO_TEST_CASE(serialization)
{
  if(!have_serialize_supported())
    return;
  boost::shared_ptr<ImageMatcher> base(new CcorrLsmMatcher);
  boost::shared_ptr<ImageMatcher> m(new PyramidImageMatcher(base, 2, false));
  std::string d = serialize_write_string(m);
  boost::shared_ptr<PyramidImageMatcher> mr =
      serialize_read_string<PyramidImageMatcher>(d);
  BOOST_CHECK_EQUAL(mr->start_level(), 2);
  BOOST_CHECK(!mr->only_accept_finest_resolution());
  ImageCoordinate expect(128 + shift_line, 128 + shift_sample), res;
  double lsig, ssig;
  bool success;
  mr->match(ref, nw, ImageCoordinate(128, 128),
            ImageCoordinate(expect.line + 3, expect.sample - 2), res, lsig,
            ssig, success);
  BOOST_CHECK(success);
  BOOST_CHECK_SMALL(res.line - expect.line, 1.5);
  BOOST_CHECK_SMALL(res.sample - expect.sample, 1.5);
}

BOOST_AUTO_TEST_SUITE_END()
