#include "unit_test_support.h"
#include "dem_match.h"
#include "surface_image_to_image_match.h"
#include "simple_dem.h"
#include "vicar_lite_file.h"
#include "gdal_raster_image.h"
#include "rpc_image_ground_connection.h"
#include "ccorr_lsm_matcher.h"
#include "memory_raster_image.h"
#include "igc_image_to_image_match.h"
#include <memory>
#include <sstream>

using namespace GeoCal;

namespace {
// ImageToImageMatch that always fails by throwing
class ThrowingMatch : public ImageToImageMatch {
public:
  explicit ThrowingMatch(bool Gc_failed) : gc_failed(Gc_failed) {}
  void match([[maybe_unused]] const ImageCoordinate& Ic1,
             [[maybe_unused]] ImageCoordinate& Ic2,
             [[maybe_unused]] double& Line_sigma,
             [[maybe_unused]] double& Sample_sigma,
             [[maybe_unused]] bool& Success,
             [[maybe_unused]] int* Diagnostic = nullptr) const override
  {
    if(gc_failed)
      throw ImageGroundConnectionFailed();
    throw Exception("Some other failure");
  }
  void print(std::ostream& Os) const override { Os << "ThrowingMatch"; }
private:
  bool gc_failed;
};

struct StereoDemSetup {
  explicit StereoDemSetup(const std::string& Dir)
  {
    dem = std::make_shared<VicarLiteDem>(Dir + "nevada_elv_aoi.img", true);
    img1 = std::make_shared<VicarLiteRasterImage>(Dir + "10MAY21-1.img");
    img2 = std::make_shared<VicarLiteRasterImage>(Dir + "10MAY21-2.img");
    igc1 = std::make_shared<RpcImageGroundConnection>(img1->rpc(), dem, img1);
    igc2 = std::make_shared<RpcImageGroundConnection>(img2->rpc(), dem, img2);
    // See with_surface_image: correct the RPC to coregister the raw data.
    igc2->rpc().line_offset -= -0.949821385786;
    igc2->rpc().sample_offset -= -0.97417620076;
    ri = std::make_shared<RayIntersect>(igc1, igc2);
  }
  std::shared_ptr<Dem> dem;
  std::shared_ptr<RasterImage> img1, img2;
  std::shared_ptr<ImageGroundConnection> igc1;
  std::shared_ptr<RpcImageGroundConnection> igc2;
  std::shared_ptr<RayIntersect> ri;
};
}

BOOST_FIXTURE_TEST_SUITE(dem_match, GlobalFixture)
BOOST_AUTO_TEST_CASE(with_surface_image)
{
  std::shared_ptr<Dem> dem(
      new VicarLiteDem(stereo_test_data_dir() + "nevada_elv_aoi.img", true));
  std::shared_ptr<RasterImage> img1(
      new VicarLiteRasterImage(stereo_test_data_dir() + "10MAY21-1.img"));
  std::shared_ptr<RasterImage> img2(
      new VicarLiteRasterImage(stereo_test_data_dir() + "10MAY21-2.img"));
  std::shared_ptr<ImageGroundConnection> igc1(
      new RpcImageGroundConnection(img1->rpc(), dem, img1));
  std::shared_ptr<RpcImageGroundConnection> igc2(
      new RpcImageGroundConnection(img2->rpc(), dem, img2));
  // We are working with raw WV2 data which hasn't been corrected yet for
  // misregistration. We'll eventually code and test an SBA, but for the
  // purpose of these tests just correct the RPC to coregister the data.
  igc2->rpc().line_offset -= -0.949821385786;
  igc2->rpc().sample_offset -= -0.97417620076;
  std::shared_ptr<ImageMatcher> im(new CcorrLsmMatcher());
  GdalRasterImage simg1_raw(stereo_test_data_dir() + "10MAY21-1_projected.tif");
  GdalRasterImage simg2_raw(stereo_test_data_dir() + "10MAY21-2_projected.tif");
  std::shared_ptr<RasterImage> simg1(new MemoryRasterImage(simg1_raw));
  std::shared_ptr<RasterImage> simg2(new MemoryRasterImage(simg2_raw));
  std::shared_ptr<ImageToImageMatch> imgtoimg(
      new SurfaceImageToImageMatch(igc1, simg1, igc2, simg2, im));
  std::shared_ptr<RayIntersect> ri(new RayIntersect(igc1, igc2));
  DemMatch dm(imgtoimg, ri, 0.5);
  MapInfo mi = simg1->map_info().subset(0, 0, 100, 100);
  blitz::Array<double, 2> res = dm.surface_point(mi);
}
BOOST_AUTO_TEST_CASE(igc_match_points)
{
  StereoDemSetup t(stereo_test_data_dir());
  std::shared_ptr<ImageMatcher> im(new CcorrLsmMatcher());
  std::shared_ptr<ImageToImageMatch> m(
      new IgcImageToImageMatch(t.igc1, t.igc2, im));
  DemMatch dm(m, t.ri, 5.0);
  BOOST_CHECK(dm.match() == m);
  BOOST_CHECK(dm.ray_intersect() == t.ri);
  BOOST_CHECK_CLOSE(dm.max_distance(), 5.0, 1e-8);
  std::ostringstream os;
  os << dm;
  BOOST_CHECK(os.str().contains("DemMatch"));
  // 3 x 3 grid of points around the middle of the image
  blitz::Array<double, 2> res =
      dm.surface_point(900, 900, 1200, 1200, 100, 100);
  BOOST_CHECK_EQUAL(dm.number_point(), 9);
  BOOST_CHECK(dm.number_match() <= 9);
  BOOST_CHECK(dm.number_success() <= dm.number_match());
  BOOST_CHECK_EQUAL(res.rows(), dm.number_success());
  BOOST_CHECK_EQUAL(res.cols(), 3);
  BOOST_CHECK(dm.number_success() >= 6);
  // The accounting is consistent: every point either matched or has a
  // diagnostic count.
  blitz::Array<int, 1> diag = dm.diagnostic();
  BOOST_CHECK_EQUAL(diag.rows(), DemMatch::MAX_DIAGNOSTIC_VALUE + 2);
  int ndiag = 0;
  for(int i = 0; i < diag.rows(); ++i)
    ndiag += diag(i);
  BOOST_CHECK_EQUAL(ndiag + dm.number_match(), dm.number_point());
  BOOST_CHECK_EQUAL(dm.good_distance_stat()->count(), dm.number_success());
  BOOST_CHECK(dm.good_distance_stat()->max() < 5.0);
  // The Dem is generated from the same terrain, so the heights agree with the
  // Dem that the igc uses to within a few meters (observed values are used for
  // the tolerance).
  for(int i = 0; i < res.rows(); ++i) {
    Geodetic g(res(i, 0), res(i, 1), 0);
    BOOST_CHECK_SMALL(res(i, 2) - t.dem->height_reference_surface(g), 50.0);
  }
  // With the image coordinates included
  blitz::Array<double, 2> res2 =
      dm.surface_point(900, 900, 1200, 1200, 100, 100, true);
  BOOST_CHECK_EQUAL(res2.cols(), 7);
  BOOST_CHECK_EQUAL(res2.rows(), res.rows());
  for(int i = 0; i < res2.rows(); ++i) {
    // First image coordinates are on the requested grid
    BOOST_CHECK_SMALL(fmod(res2(i, 3) - 900, 100.0), 1e-8);
    BOOST_CHECK_SMALL(fmod(res2(i, 4) - 900, 100.0), 1e-8);
    // Same offset between the images as the match test (about 32, 22)
    BOOST_CHECK_SMALL(res2(i, 5) - res2(i, 3) - 32, 30.0);
    BOOST_CHECK_SMALL(res2(i, 6) - res2(i, 4) - 22, 30.0);
    // The latitude/longitude columns agree with the first call
    BOOST_CHECK_CLOSE(res2(i, 0), res(i, 0), 1e-8);
  }
  // Strictness of max distance: nothing is good with a zero tolerance, but
  // the matches are still counted.
  DemMatch dm0(m, t.ri, 0.0);
  blitz::Array<double, 2> res0 =
      dm0.surface_point(900, 900, 1200, 1200, 100, 100);
  BOOST_CHECK_EQUAL(res0.rows(), 0);
  BOOST_CHECK_EQUAL(dm0.number_success(), 0);
  BOOST_CHECK_EQUAL(dm0.number_match(), dm.number_match());
}

BOOST_AUTO_TEST_CASE(failure_paths)
{
  StereoDemSetup t(stereo_test_data_dir());
  // Matcher throws ImageGroundConnectionFailed: counted with a diagnostic
  std::shared_ptr<ImageToImageMatch> mgc(new ThrowingMatch(true));
  DemMatch dm(mgc, t.ri, 5.0);
  blitz::Array<double, 2> res = dm.surface_point(0, 0, 40, 40, 10, 10);
  BOOST_CHECK_EQUAL(res.rows(), 0);
  BOOST_CHECK_EQUAL(dm.number_point(), 16);
  BOOST_CHECK_EQUAL(dm.number_match(), 0);
  BOOST_CHECK_EQUAL(dm.diagnostic()(DemMatch::IMAGE_GROUND_CONNECTION_FAILED),
                    16);
  // Other exceptions propagate (with added information)
  std::shared_ptr<ImageToImageMatch> mex(new ThrowingMatch(false));
  DemMatch dm2(mex, t.ri, 5.0);
  BOOST_CHECK_THROW(dm2.surface_point(0, 0, 10, 10), Exception);
  // The surface version needs a SurfaceImageToImageMatch
  MapInfo mi =
      MapInfo(std::shared_ptr<CoordinateConverter>(new GeodeticConverter), 0, 0,
              1, 1, 10, 10);
  BOOST_CHECK_THROW(dm.surface_point(mi), Exception);
}
BOOST_AUTO_TEST_CASE(diagnostic_zero_before_match)
{
  // P16 E5: the diagnostic counts were uninitialized until a match ran.
  {
    blitz::Array<int, 1> junk(DemMatch::MAX_DIAGNOSTIC_VALUE + 2);
    junk = -1479396128;
  }
  DemMatch dm(nullptr, nullptr, 1.0);
  BOOST_CHECK_EQUAL(blitz::count(dm.diagnostic() != 0), 0);
}

BOOST_AUTO_TEST_SUITE_END()
