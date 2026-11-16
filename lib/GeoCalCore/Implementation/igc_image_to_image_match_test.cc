#include "unit_test_support.h"
#include "igc_image_to_image_match.h"
#include "simple_dem.h"
#include "vicar_lite_file.h"
#include "rpc_image_ground_connection.h"
#include "ccorr_lsm_matcher.h"
#include <memory>
#include <sstream>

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
BOOST_AUTO_TEST_SUITE_END()
