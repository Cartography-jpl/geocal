#include "unit_test_support.h"
#include "igc_image_to_image_match.h"
#include "simple_dem.h"
#include "vicar_lite_file.h"
#include "rpc_image_ground_connection.h"
#include "ccorr_lsm_matcher.h"
#include "pyramid_image_matcher.h"
#include "geocal_thread_pool.h"
#include <memory>
#include <sstream>
#include <cmath>

using namespace GeoCal;

namespace {
// Mask a rectangle of the image
class RectMask : public ImageMask {
public:
  RectMask(int L0, int S0, int L1, int S1) : l0(L0), s0(S0), l1(L1), s1(S1) {}
  bool mask(int Line, int Sample) const override
  {
    return Line >= l0 && Line < l1 && Sample >= s0 && Sample < s1;
  }
  void print(std::ostream& Os) const override { Os << "RectMask"; }
private:
  int l0, s0, l1, s1;
};

// Igc where the ground to image calculation always fails
class FailingIgc : public RpcImageGroundConnection {
public:
  FailingIgc(const Rpc& R, const std::shared_ptr<Dem>& D,
             const std::shared_ptr<RasterImage>& I)
    : RpcImageGroundConnection(R, D, I)
  {
  }
  ImageCoordinate
  image_coordinate([[maybe_unused]] const GroundCoordinate& Gc) const override
  {
    throw ImageGroundConnectionFailed();
  }
};

struct StereoSetup {
  explicit StereoSetup(const std::string& Dir)
  {
    dem = std::make_shared<SimpleDem>(1291);
    img1 = std::make_shared<VicarLiteRasterImage>(Dir + "10MAY21-1.img");
    img2 = std::make_shared<VicarLiteRasterImage>(Dir + "10MAY21-2.img");
    igc1 = std::make_shared<RpcImageGroundConnection>(img1->rpc(), dem, img1);
    igc2 = std::make_shared<RpcImageGroundConnection>(img2->rpc(), dem, img2);
    im = std::make_shared<CcorrLsmMatcher>();
  }
  std::shared_ptr<Dem> dem;
  std::shared_ptr<RasterImage> img1, img2;
  std::shared_ptr<ImageGroundConnection> igc1, igc2;
  std::shared_ptr<ImageMatcher> im;
};
}

BOOST_FIXTURE_TEST_SUITE(igc_image_to_image_match, GlobalFixture)
BOOST_AUTO_TEST_CASE(basic)
{
  double initial_height = 1291;
  std::shared_ptr<Dem> dem(new SimpleDem(initial_height));
  std::shared_ptr<RasterImage> img1(
      new VicarLiteRasterImage(stereo_test_data_dir() + "10MAY21-1.img"));
  std::shared_ptr<RasterImage> img2(
      new VicarLiteRasterImage(stereo_test_data_dir() + "10MAY21-2.img"));
  std::shared_ptr<ImageGroundConnection> igc1(
      new RpcImageGroundConnection(img1->rpc(), dem, img1));
  std::shared_ptr<ImageGroundConnection> igc2(
      new RpcImageGroundConnection(img2->rpc(), dem, img2));
  std::shared_ptr<ImageMatcher> im(new CcorrLsmMatcher());
  IgcImageToImageMatch imgtoimg(igc1, igc2, im);
  ImageCoordinate ic2;
  double line_sigma, sample_sigma;
  bool success;
  imgtoimg.match(ImageCoordinate(1000, 1000), ic2, line_sigma, sample_sigma,
                 success);
  BOOST_CHECK(success);
  BOOST_CHECK_CLOSE(ic2.line, 1032.52, 1e-3);
  BOOST_CHECK_CLOSE(ic2.sample, 1022.16, 1e-3);
}
BOOST_AUTO_TEST_CASE(same_image)
{
  // Matching an image against itself gives back the same point, with small
  // sigmas, independent of the details of the matcher.
  StereoSetup t(stereo_test_data_dir());
  IgcImageToImageMatch m(t.igc1, t.igc1, t.im);
  ImageCoordinate ic2;
  double ls, ss;
  bool success;
  m.match(ImageCoordinate(1000, 1000), ic2, ls, ss, success);
  BOOST_CHECK(success);
  BOOST_CHECK_SMALL(ic2.line - 1000, 1e-2);
  BOOST_CHECK_SMALL(ic2.sample - 1000, 1e-2);
  BOOST_CHECK(ls < 0.1);
  BOOST_CHECK(ss < 0.1);
  BOOST_CHECK(m.image_ground_connection1() == t.igc1);
  BOOST_CHECK(m.image_ground_connection2() == t.igc1);
  BOOST_CHECK(m.matcher() == t.im);
  std::ostringstream os;
  os << m;
  BOOST_CHECK(os.str().contains("IgcImageToImageMatcher"));
}

BOOST_AUTO_TEST_CASE(failure_diagnostics)
{
  StereoSetup t(stereo_test_data_dir());
  ImageCoordinate ic2;
  double ls, ss;
  bool success = true;
  int diag = 0;
  // Point masked in the first image
  t.igc1->image_mask(std::make_shared<RectMask>(900, 900, 1100, 1100));
  IgcImageToImageMatch m(t.igc1, t.igc2, t.im);
  m.match(ImageCoordinate(1000, 1000), ic2, ls, ss, success, &diag);
  BOOST_CHECK(!success);
  BOOST_CHECK_EQUAL(diag, IgcImageToImageMatch::IMAGE_MASKED);
  // No diagnostic pointer is fine too
  success = true;
  m.match(ImageCoordinate(1000, 1000), ic2, ls, ss, success);
  BOOST_CHECK(!success);
  // Predicted point masked in the second image. Image 2 is offset from
  // image 1 by about (32, 22) pixels at this point.
  t.igc1->image_mask(std::make_shared<RectMask>(0, 0, 0, 0));
  t.igc2->image_mask(std::make_shared<RectMask>(1000, 1000, 1100, 1100));
  success = true;
  diag = 0;
  m.match(ImageCoordinate(1000, 1000), ic2, ls, ss, success, &diag);
  BOOST_CHECK(!success);
  BOOST_CHECK_EQUAL(diag, IgcImageToImageMatch::IMAGE_MASKED);
  // The ground to image calculation fails for the second image
  std::shared_ptr<ImageGroundConnection> igc_fail(
      new FailingIgc(t.img2->rpc(), t.dem, t.img2));
  IgcImageToImageMatch m2(t.igc1, igc_fail, t.im);
  success = true;
  diag = 0;
  m2.match(ImageCoordinate(1000, 1000), ic2, ls, ss, success, &diag);
  BOOST_CHECK(!success);
  BOOST_CHECK_EQUAL(diag, IgcImageToImageMatch::IMAGE_COOR_FAILED);
  success = true;
  m2.match(ImageCoordinate(1000, 1000), ic2, ls, ss, success);
  BOOST_CHECK(!success);
}
// Equal, counting NaN (left by a failed match) as equal to NaN.
bool same(const blitz::Array<double, 3>& A, const blitz::Array<double, 3>& B)
{
  if(A.extent(0) != B.extent(0) || A.extent(1) != B.extent(1) ||
     A.extent(2) != B.extent(2))
    return false;
  for(int i = 0; i < A.extent(0); ++i)
    for(int j = 0; j < A.extent(1); ++j)
      for(int k = 0; k < A.extent(2); ++k)
        if(!(A(i, j, k) == B(i, j, k) ||
             (std::isnan(A(i, j, k)) && std::isnan(B(i, j, k)))))
          return false;
  return true;
}

BOOST_AUTO_TEST_CASE(match_all)
{
  StereoSetup t(stereo_test_data_dir());
  std::vector<std::shared_ptr<ImageToImageMatch>> itoim{
      std::make_shared<IgcImageToImageMatch>(t.igc1, t.igc2, t.im),
      std::make_shared<IgcImageToImageMatch>(
          t.igc1, t.igc2, std::make_shared<PyramidImageMatcher>(t.im, 2))};
  for(const auto& m : itoim)
    BOOST_CHECK(m->thread_safety() == ThreadSafety::THREAD_SAFE);
  // IgcImageToImageMatch isn't serialized, so check its parts.
  check_thread_safety_members(t.igc1);
  check_thread_safety_members(t.im);
  check_thread_safety_members(std::make_shared<PyramidImageMatcher>(t.im, 2));
  // Points near the edge fail, the rest match.
  std::vector<ImageCoordinate> ic1;
  ic1.emplace_back(5, 5);
  for(int i = 0; i < 6; ++i)
    for(int j = 0; j < 5; ++j)
      ic1.emplace_back(700 + 120 * i, 700 + 130 * j);
  blitz::Array<double, 3> expect(static_cast<int>(ic1.size()), 2, 5);
  blitz::Array<int, 2> diag_expect(static_cast<int>(ic1.size()), 2);
  for(int i = 0; i < expect.extent(0); ++i)
    for(int k = 0; k < 2; ++k) {
      ImageCoordinate ic2;
      double ls = 0, ss = 0;
      bool success = false;
      int diag = 0;
      itoim[static_cast<std::size_t>(k)]->match(
          ic1[static_cast<std::size_t>(i)], ic2, ls, ss, success, &diag);
      expect(i, k, 0) = ic2.line;
      expect(i, k, 1) = ic2.sample;
      expect(i, k, 2) = ls;
      expect(i, k, 3) = ss;
      expect(i, k, 4) = success ? 1 : 0;
      diag_expect(i, k) = diag;
    }
  BOOST_CHECK(blitz::sum(expect(blitz::Range::all(), 0, 4)) > 10);
  BOOST_CHECK(blitz::sum(expect(blitz::Range::all(), 0, 4)) < expect.extent(0));
  ThreadPool::thread_pool().number_thread(4);
  std::uint64_t nserial = ThreadPool::serial_run_count();
  for(int ntask : {1, 3, -1}) {
    BOOST_TEST_MESSAGE("Number_task " << ntask);
    blitz::Array<int, 2> diag;
    blitz::Array<double, 3> res =
        image_to_image_match_all(itoim, ic1, diag, ntask);
    BOOST_CHECK(same(res, expect));
    BOOST_CHECK(blitz::all(diag == diag_expect));
  }
  BOOST_CHECK_EQUAL(ThreadPool::serial_run_count(), nserial);
  // A connection that isn't marked thread safe runs serially, counted.
  std::shared_ptr<ImageGroundConnection> igc_fail(
      new FailingIgc(t.img2->rpc(), t.dem, t.img2));
  itoim.push_back(
      std::make_shared<IgcImageToImageMatch>(t.igc1, igc_fail, t.im));
  blitz::Array<int, 2> diag;
  blitz::Array<double, 3> res = image_to_image_match_all(itoim, ic1, diag, 3);
  BOOST_CHECK_EQUAL(ThreadPool::serial_run_count(), nserial + 1);
  blitz::Array<double, 3> res01 =
      res(blitz::Range::all(), blitz::Range(0, 1), blitz::Range::all());
  BOOST_CHECK(same(res01, expect));
  BOOST_CHECK(blitz::all(res(blitz::Range::all(), 2, 4) == 0));
  BOOST_CHECK(blitz::all(
      diag(blitz::Range::all(), 2) == IgcImageToImageMatch::IMAGE_COOR_FAILED ||
      diag(blitz::Range::all(), 2) == IgcImageToImageMatch::IMAGE_MASKED));
  // A match that throws is flagged -1, and the others still run.
  class ThrowMatch : public ImageToImageMatch {
  public:
    void match(const ImageCoordinate& Ic1, ImageCoordinate&, double&, double&,
               bool&, int*) const override
    {
      if(Ic1.line < 100)
        throw Exception("no intersection");
    }
  };
  itoim.push_back(std::make_shared<ThrowMatch>());
  res.reference(image_to_image_match_all(itoim, ic1, diag, 3));
  BOOST_CHECK_EQUAL(res(0, 3, 4), -1.0);
  BOOST_CHECK_EQUAL(res(1, 3, 4), 0.0);
  BOOST_CHECK(res(1, 0, 4) == expect(1, 0, 4));
  itoim.push_back(std::shared_ptr<ImageToImageMatch>());
  BOOST_CHECK_THROW(image_to_image_match_all(itoim, ic1, diag), Exception);
  ThreadPool::thread_pool().number_thread(ThreadPool::default_number_thread);
}

BOOST_AUTO_TEST_SUITE_END()
