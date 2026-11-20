#include "unit_test_support.h"
#include "phase_correlation_matcher.h"
#include "geometric_model_image.h"
#include "quadratic_geometric_model.h"
#include "geocal_thread_pool.h"
#include "vicar_lite_file.h"
#include "memory_raster_image.h"
#include "image_mask_image.h"
#include <cmath>
#include <memory>
#include <array>
using namespace GeoCal;

BOOST_FIXTURE_TEST_SUITE(phase_correlation_matcher, GlobalFixture)

BOOST_AUTO_TEST_CASE(picmtch4_test)
{
  // This test matches the picmtch4 tests. The data used here was
  // extracted for that test.
  std::shared_ptr<RasterImage> img1(
      new VicarLiteRasterImage(test_data_dir() + "phase_correlation/xxim1"));
  std::shared_ptr<RasterImage> img2(
      new VicarLiteRasterImage(test_data_dir() + "phase_correlation/xxim2"));
  ImageCoordinate ref_ic(150.0, 150.0);
  PhaseCorrelationMatcher m(32, 32);
  ImageCoordinate new_res;
  double line_sigma, sample_sigma;
  bool success;
  ImageCoordinate new_ic_expected(ref_ic.line - 4, ref_ic.sample - 5);
  // Perfect prediction
  ImageCoordinate new_ic = new_ic_expected;
  m.match(*img1, *img2, ref_ic, new_ic, new_res, line_sigma, sample_sigma,
          success);
  BOOST_CHECK(success);
  BOOST_CHECK_CLOSE(new_res.line, new_ic_expected.line, 1e-2);
  BOOST_CHECK_CLOSE(new_res.sample, new_ic_expected.sample, 1e-2);
  BOOST_CHECK_CLOSE(m.correlation_last_match(), 0.4805, 1e-2);
  // Off by 6 pixels
  PhaseCorrelationMatcher m2(32, 96);
  new_ic.line = ref_ic.line;
  new_ic.sample = ref_ic.sample;
  m2.match(*img1, *img2, ref_ic, new_ic, new_res, line_sigma, sample_sigma,
           success);
  BOOST_CHECK(success);
  BOOST_CHECK(fabs(new_res.line - new_ic_expected.line) < line_sigma);
  BOOST_CHECK(fabs(new_res.sample - new_ic_expected.sample) < sample_sigma);
  BOOST_CHECK_CLOSE(m2.correlation_last_match(), 0.128168, 1e-2);
  // More careful check that we get very close to what picmtch4 got
  // (even including the slight error). This was compared to the
  // results from picmtch4 to get the expected results here.
  BOOST_CHECK_CLOSE(new_res.line, ref_ic.line - 3.98539, 1e-4);
  BOOST_CHECK_CLOSE(new_res.sample, ref_ic.sample - 5.017241, 1e-4);

  // Now, start doing geometric resampling of the second image to
  // match what picmtch4 is doing.
  std::shared_ptr<QuadraticGeometricModel> geom_model =
      std::make_shared<QuadraticGeometricModel>();
  GeometricModelImage gimg2(img2, geom_model, img1->number_line(),
                            img1->number_sample());
  GeometricTiePoints tp;
  tp.add_point(ImageCoordinate(1, 2), ImageCoordinate(1, 1));
  tp.add_point(ImageCoordinate(1, 310), ImageCoordinate(1, 301));
  tp.add_point(ImageCoordinate(309, 2), ImageCoordinate(301, 1));
  geom_model->fit_transformation(tp);
  m2.match(*img1, gimg2, ref_ic, ref_ic, new_res, line_sigma, sample_sigma,
           success);
  BOOST_CHECK(new_res == ImageCoordinate(149.96, 150.01));
  BOOST_CHECK_CLOSE(m2.correlation_last_match(), 0.104, 1e-2);
}

// Texture for the shift tests. White noise style synthetic textures
// don't work well with this matcher (the window edges dominate the
// phase correlation), so use the real image from the picmtch4 test and
// make a copy shifted by a known amount with bilinear interpolation.
namespace {
std::shared_ptr<MemoryRasterImage> shifted_image(const std::string& dir,
                                                 double dl, double ds)
{
  // Feature at (l, s) in the reference is at (l + dl, s + ds) in the new image.
  static std::shared_ptr<RasterImage> src;
  if(!src)
    src =
        std::make_shared<VicarLiteRasterImage>(dir + "phase_correlation/xxim1");
  // The border has to be wider than the largest shift (plus one for the
  // interpolation); the tests shift by up to 6 pixels.
  const int n = 100, l0 = 100, s0 = 100, pad = 8;
  BOOST_REQUIRE(std::abs(dl) + 1 < pad && std::abs(ds) + 1 < pad);
  std::shared_ptr<MemoryRasterImage> img =
      std::make_shared<MemoryRasterImage>(n, n);
  blitz::Array<double, 2> d =
      src->read_double(l0 - pad, s0 - pad, n + 2 * pad, n + 2 * pad);
  for(int i = 0; i < n; i++)
    for(int j = 0; j < n; j++) {
      double l = i + pad - dl, s = j + pad - ds;
      int il = static_cast<int>(floor(l)), is = static_cast<int>(floor(s));
      double fl = l - il, fs = s - is;
      img->data()(i, j) = static_cast<int>(lround(
          (1 - fl) * (1 - fs) * d(il, is) + (1 - fl) * fs * d(il, is + 1) +
          fl * (1 - fs) * d(il + 1, is) + fl * fs * d(il + 1, is + 1)));
    }
  return img;
}
} // namespace

BOOST_AUTO_TEST_CASE(known_shift)
{
  std::shared_ptr<MemoryRasterImage> ref = shifted_image(test_data_dir(), 0, 0);
  PhaseCorrelationMatcher m(32, 48);
  ImageCoordinate ref_loc(50, 50);
  // Integer shifts are recovered to a small fraction of a pixel, even
  // when our initial guess is wrong
  auto shifts =
      std::to_array<std::array<double, 2>>({{0, 0}, {3, -2}, {-4, 5}, {6, 6}});
  for(auto& sh : shifts) {
    std::shared_ptr<MemoryRasterImage> nimg =
        shifted_image(test_data_dir(), sh[0], sh[1]);
    ImageCoordinate res;
    double ls, ss;
    bool success;
    int diag = -1;
    m.match(*ref, *nimg, ref_loc, ImageCoordinate(50, 50), res, ls, ss, success,
            &diag);
    BOOST_CHECK(success);
    BOOST_CHECK_EQUAL(diag, static_cast<int>(PhaseCorrelationMatcher::NO_FAIL));
    BOOST_CHECK(fabs(res.line - (50 + sh[0])) < 0.2);
    BOOST_CHECK(fabs(res.sample - (50 + sh[1])) < 0.2);
    BOOST_CHECK(ls > 0 && ss > 0);
    BOOST_CHECK(m.correlation_last_match() > 0);
  }
  // Sub pixel shifts
  auto sub = std::to_array<std::array<double, 2>>(
      {{0.5, 0.0}, {-1.3, 2.7}, {2.25, -0.75}});
  for(auto& sh : sub) {
    std::shared_ptr<MemoryRasterImage> nimg =
        shifted_image(test_data_dir(), sh[0], sh[1]);
    ImageCoordinate res;
    double ls, ss;
    bool success;
    m.match(*ref, *nimg, ref_loc, ImageCoordinate(50, 50), res, ls, ss,
            success);
    BOOST_CHECK(success);
    BOOST_CHECK(fabs(res.line - (50 + sh[0])) < 0.35);
    BOOST_CHECK(fabs(res.sample - (50 + sh[1])) < 0.35);
  }
}

BOOST_AUTO_TEST_CASE(parameters)
{
  PhaseCorrelationMatcher m(16, 32);
  BOOST_CHECK_EQUAL(m.template_size(), 16);
  BOOST_CHECK_EQUAL(m.search_size(), 32);
  std::ostringstream os;
  os << m;
  BOOST_CHECK(os.str().contains("Template size: 16"));
  BOOST_CHECK(os.str().contains("Search size:   32"));
  // Without subpixel refinement we get whole pixels and a bigger sigma.
  std::shared_ptr<MemoryRasterImage> ref = shifted_image(test_data_dir(), 0, 0);
  std::shared_ptr<MemoryRasterImage> nimg =
      shifted_image(test_data_dir(), 2, -3);
  ImageCoordinate res;
  double ls, ss;
  bool success;
  m.subpix = false;
  m.match(*ref, *nimg, ImageCoordinate(50, 50), ImageCoordinate(50, 50), res,
          ls, ss, success);
  BOOST_CHECK(success);
  BOOST_CHECK_CLOSE(res.line, 52, 1e-8);
  BOOST_CHECK_CLOSE(res.sample, 47, 1e-8);
  BOOST_CHECK_CLOSE(ls, 0.5, 1e-8);
  BOOST_CHECK_CLOSE(ss, 0.5, 1e-8);
  m.subpix = true;
  m.match(*ref, *nimg, ImageCoordinate(50, 50), ImageCoordinate(50, 50), res,
          ls, ss, success);
  BOOST_CHECK(success);
  BOOST_CHECK_CLOSE(ls, 0.1, 1e-8);
  BOOST_CHECK_CLOSE(ss, 0.1, 1e-8);
  // No high pass filter still finds the shift
  m.nohpf = true;
  m.match(*ref, *nimg, ImageCoordinate(50, 50), ImageCoordinate(50, 50), res,
          ls, ss, success);
  BOOST_CHECK(success);
  BOOST_CHECK(fabs(res.line - 52) < 0.5);
  BOOST_CHECK(fabs(res.sample - 47) < 0.5);
}

BOOST_AUTO_TEST_CASE(failure_cases)
{
  PhaseCorrelationMatcher m(32, 32);
  std::shared_ptr<MemoryRasterImage> ref = shifted_image(test_data_dir(), 0, 0);
  ImageCoordinate res;
  double ls, ss;
  bool success = true;
  int diag = -1;
  // Too close to the edge in either image
  m.match(*ref, *ref, ImageCoordinate(5, 50), ImageCoordinate(50, 50), res, ls,
          ss, success, &diag);
  BOOST_CHECK(!success);
  BOOST_CHECK_EQUAL(
      diag, static_cast<int>(PhaseCorrelationMatcher::TOO_CLOSE_TO_IMAGE_EDGE));
  success = true;
  m.match(*ref, *ref, ImageCoordinate(50, 50), ImageCoordinate(50, 95), res, ls,
          ss, success, &diag);
  BOOST_CHECK(!success);
  BOOST_CHECK_EQUAL(
      diag, static_cast<int>(PhaseCorrelationMatcher::TOO_CLOSE_TO_IMAGE_EDGE));
  // Masked data. Mask value 0 is masked, so zero one pixel in the
  // template area.
  std::shared_ptr<MemoryRasterImage> mimg =
      std::make_shared<MemoryRasterImage>(100, 100, 1);
  ImageMaskImage mask(mimg);
  m.match_mask(*ref, mask, *ref, mask, ImageCoordinate(50, 50),
               ImageCoordinate(50, 50), res, ls, ss, success, &diag);
  BOOST_CHECK(success);
  mimg->data()(50, 50) = 0;
  m.match_mask(*ref, mask, *ref, mask, ImageCoordinate(50, 50),
               ImageCoordinate(50, 50), res, ls, ss, success, &diag);
  BOOST_CHECK(!success);
  BOOST_CHECK_EQUAL(diag,
                    static_cast<int>(PhaseCorrelationMatcher::IMAGE_MASKED));
  // Bad constructor arguments
  BOOST_CHECK_THROW(PhaseCorrelationMatcher(31, 32), Exception);
  BOOST_CHECK_THROW(PhaseCorrelationMatcher(32, 31), Exception);
  BOOST_CHECK_THROW(PhaseCorrelationMatcher(32, 16), Exception);
  BOOST_CHECK_THROW(PhaseCorrelationMatcher(-2, 16), Exception);
}

BOOST_AUTO_TEST_CASE(refine_failure)
{
  PhaseCorrelationMatcher m(32, 32);
  // Flat correlation surface: the quadratic fit is singular
  std::array<std::array<double, 3>, 3> flat = {
      {{1, 1, 1}, {1, 1, 1}, {1, 1, 1}}};
  double vl = 0, vs = 0;
  int err = 0;
  m.refine(flat, &vl, &vs, &err);
  BOOST_CHECK_EQUAL(err, 1);
  // A good paraboloid peaked at (di, dj) = (0.3, -0.2) is recovered.
  std::array<std::array<double, 3>, 3> c{};
  for(std::size_t i = 0; i < 3; i++)
    for(std::size_t j = 0; j < 3; j++) {
      double di = static_cast<double>(i) - 1 - 0.3;
      double dj = static_cast<double>(j) - 1 + 0.2;
      c[i][j] = 10 - di * di - 2 * dj * dj;
    }
  vl = 5;
  vs = 7;
  m.refine(c, &vl, &vs, &err);
  BOOST_CHECK_EQUAL(err, 0);
  BOOST_CHECK_CLOSE(vl, 5.3, 1e-4);
  BOOST_CHECK_CLOSE(vs, 6.8, 1e-4);
  // Peak far outside of the 3x3 is rejected
  for(std::size_t i = 0; i < 3; i++)
    for(std::size_t j = 0; j < 3; j++) {
      double di = static_cast<double>(i) - 1 - 3.0;
      double dj = static_cast<double>(j) - 1;
      c[i][j] = 10 - di * di - dj * dj;
    }
  m.refine(c, &vl, &vs, &err);
  BOOST_CHECK_EQUAL(err, 1);
}

BOOST_AUTO_TEST_CASE(getzvl_test)
{
  PhaseCorrelationMatcher m(32, 32);
  // Constant array of value 4. The weighted window sum, normalized by
  // (nw-1)^2, is 4 for a window at pixel centers (edges get half weight).
  blitz::Array<double, 2> a(10, 10);
  a = 4.0;
  BOOST_CHECK_CLOSE(m.getzvl(a, ImageCoordinate(5.5, 5.5), 3, 0), 4.0, 1e-8);
  // Window runs off the array
  BOOST_CHECK_EQUAL(m.getzvl(a, ImageCoordinate(0.5, 5.5), 3, 0), 0.0);
  BOOST_CHECK_EQUAL(m.getzvl(a, ImageCoordinate(5.5, 9.5), 3, 0), 0.0);
  // Too many "zero" (<0.5) values
  a(5, 5) = 0;
  BOOST_CHECK_EQUAL(m.getzvl(a, ImageCoordinate(5.5, 5.5), 3, 0), -9999.0);
  BOOST_CHECK(m.getzvl(a, ImageCoordinate(5.5, 5.5), 3, 1) != -9999.0);
  // Same for the vector version
  std::vector<double> v(100, 4.0);
  BOOST_CHECK_CLOSE(m.getzvl(v, 10, ImageCoordinate(5.5, 5.5), 3, 0), 4.0,
                    1e-8);
  BOOST_CHECK_EQUAL(m.getzvl(v, 10, ImageCoordinate(0.5, 5.5), 3, 0), 0.0);
  BOOST_CHECK_EQUAL(m.getzvl(v, 10, ImageCoordinate(5.5, 0.5), 3, 0), 0.0);
  v[5 * 10 + 5] = 0;
  BOOST_CHECK_EQUAL(m.getzvl(v, 10, ImageCoordinate(5.5, 5.5), 3, 0), -9999.0);
  BOOST_CHECK(m.getzvl(v, 10, ImageCoordinate(5.5, 5.5), 3, 1) != -9999.0);
}

BOOST_AUTO_TEST_CASE(lsqfit_test)
{
  PhaseCorrelationMatcher m(32, 32);
  // Overdetermined linear fit y = 2 + 3 x, column major a (m x n)
  std::array<double, std::size_t{5} * 2> a{};
  std::array<double, 5> r{};
  std::array<double, 2> x{};
  for(std::size_t i = 0; i < 5; i++) {
    a[i] = 1;
    a[i + 5] = static_cast<double>(i);
    r[i] = 2 + 3 * static_cast<double>(i);
  }
  int err = 99;
  m.lsqfit(a.data(), r.data(), 5, 2, x.data(), 1e-7, &err);
  BOOST_CHECK_EQUAL(err, 0);
  BOOST_CHECK_CLOSE(x[0], 2.0, 1e-6);
  BOOST_CHECK_CLOSE(x[1], 3.0, 1e-6);
}

BOOST_AUTO_TEST_CASE(serialization)
{
  if(!have_serialize_supported())
    return;
  std::shared_ptr<ImageMatcher> m(new PhaseCorrelationMatcher(32, 96));
  std::string d = serialize_write_string(m);
  if(false)
    std::cerr << d;
  std::shared_ptr<PhaseCorrelationMatcher> mr =
      serialize_read_string<PhaseCorrelationMatcher>(d);

  std::shared_ptr<RasterImage> img1(
      new VicarLiteRasterImage(test_data_dir() + "phase_correlation/xxim1"));
  std::shared_ptr<RasterImage> img2(
      new VicarLiteRasterImage(test_data_dir() + "phase_correlation/xxim2"));
  ImageCoordinate ref_ic(150.0, 150.0);
  ImageCoordinate new_ic;
  new_ic.line = ref_ic.line;
  new_ic.sample = ref_ic.sample;
  ImageCoordinate new_ic_expected(ref_ic.line - 4, ref_ic.sample - 5);
  ImageCoordinate new_res;
  double line_sigma, sample_sigma;
  bool success;
  mr->match(*img1, *img2, ref_ic, new_ic, new_res, line_sigma, sample_sigma,
            success);
  BOOST_CHECK(success);
  BOOST_CHECK(fabs(new_res.line - new_ic_expected.line) < line_sigma);
  BOOST_CHECK(fabs(new_res.sample - new_ic_expected.sample) < sample_sigma);
  BOOST_CHECK_CLOSE(mr->correlation_last_match(), 0.128168, 1e-2);
}

// Matching in several threads at once, one matcher per task, gives the
// same results as matching in one thread (FFTW's planner, which this used
// before pocketfft, wasn't thread safe; Phase 7a.2).
BOOST_AUTO_TEST_CASE(parallel_match)
{
  // In memory, so the test is of the matcher, not of reading the file.
  MemoryRasterImage img1(
      VicarLiteRasterImage(test_data_dir() + "phase_correlation/xxim1"));
  MemoryRasterImage img2(
      VicarLiteRasterImage(test_data_dir() + "phase_correlation/xxim2"));
  std::vector<ImageCoordinate> pts;
  for(int ln = 50; ln <= 250; ln += 20)
    for(int smp = 50; smp <= 250; smp += 20)
      pts.emplace_back(ln, smp);
  int npt = static_cast<int>(pts.size());
  struct Result {
    ImageCoordinate res;
    double line_sigma = 0, sample_sigma = 0, corr = 0;
    bool success = false;
  };
  auto match_block = [&](std::vector<Result>& R, int Start, int End) {
    PhaseCorrelationMatcher m(32, 64);
    for(int i = Start; i < End; ++i) {
      auto& r = R[static_cast<std::size_t>(i)];
      const ImageCoordinate& ic = pts[static_cast<std::size_t>(i)];
      m.match(img1, img2, ic, ImageCoordinate(ic.line - 4, ic.sample - 5),
              r.res, r.line_sigma, r.sample_sigma, r.success);
      r.corr = m.correlation_last_match();
    }
  };
  std::vector<Result> serial(pts.size()), parallel(pts.size());
  match_block(serial, 0, npt);
  ThreadPool& tp = ThreadPool::thread_pool();
  int nthread_save = tp.number_thread();
  tp.number_thread(4);
  parallel_row_blocks(npt, 16, [&](int, int Start, int End) {
    match_block(parallel, Start, End);
  });
  tp.number_thread(nthread_save);
  int nsuccess = 0;
  for(std::size_t i = 0; i < pts.size(); ++i) {
    BOOST_CHECK_EQUAL(parallel[i].success, serial[i].success);
    BOOST_CHECK_EQUAL(parallel[i].res.line, serial[i].res.line);
    BOOST_CHECK_EQUAL(parallel[i].res.sample, serial[i].res.sample);
    BOOST_CHECK_EQUAL(parallel[i].corr, serial[i].corr);
    if(serial[i].success)
      ++nsuccess;
  }
  // Most points match the known shift, so this compares real results.
  BOOST_CHECK(nsuccess > npt / 2);
}

BOOST_AUTO_TEST_SUITE_END()
