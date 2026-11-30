#include "unit_test_support.h"
#include "surface_image_to_image_match.h"
#include "simple_dem.h"
#include "vicar_lite_file.h"
#include "gdal_raster_image.h"
#include "rpc_image_ground_connection.h"
#include "ccorr_lsm_matcher.h"
#include <sstream>

using namespace GeoCal;

BOOST_FIXTURE_TEST_SUITE(surface_image_to_image_match, GlobalFixture)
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
  std::shared_ptr<RpcImageGroundConnection> igc2(
      new RpcImageGroundConnection(img2->rpc(), dem, img2));
  std::shared_ptr<ImageMatcher> im(new CcorrLsmMatcher());
  std::shared_ptr<RasterImage> aoi(
      new VicarLiteRasterImage(stereo_test_data_dir() + "aoi.img"));
  SurfaceImageToImageMatch imgtoimg(igc1, igc2, aoi->map_info(), im);
  ImageCoordinate ic2;
  double line_sigma, sample_sigma;
  bool success;
  imgtoimg.match(ImageCoordinate(1000, 1000), ic2, line_sigma, sample_sigma,
                 success);
  BOOST_CHECK(success);
  // CcorrMatcher matches at the fractional reference location since
  // Phase 11 (finding 90); the sample was 1022.133 before.
  BOOST_CHECK_CLOSE(ic2.line, 1032.539, 1e-3);
  BOOST_CHECK_CLOSE(ic2.sample, 1022.150, 1e-3);
  ImageCoordinate ic1;
  std::shared_ptr<GroundCoordinate> gc =
      igc1->ground_coordinate(ImageCoordinate(1000, 1000));
  imgtoimg.match_surf(*gc, ic1, ic2, line_sigma, sample_sigma, success);
  BOOST_CHECK(success);
  BOOST_CHECK_CLOSE(ic2.line, 1032.539, 1e-3);
  BOOST_CHECK_CLOSE(ic2.sample, 1022.150, 1e-3);
  BOOST_CHECK_CLOSE(ic1.line, 1000.0, 1e-3);
  BOOST_CHECK_CLOSE(ic1.sample, 1000.0, 1e-3);
}

BOOST_AUTO_TEST_CASE(with_surface_image)
{
  double initial_height = 1291;
  std::shared_ptr<Dem> dem(new SimpleDem(initial_height));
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
  std::shared_ptr<RasterImage> simg1(
      new GdalRasterImage(stereo_test_data_dir() + "10MAY21-1_projected.tif"));
  std::shared_ptr<RasterImage> simg2(
      new GdalRasterImage(stereo_test_data_dir() + "10MAY21-2_projected.tif"));
  SurfaceImageToImageMatch imgtoimg(igc1, simg1, igc2, simg2, im);
  ImageCoordinate ic2;
  double line_sigma, sample_sigma;
  bool success;
  imgtoimg.match(ImageCoordinate(1000, 1000), ic2, line_sigma, sample_sigma,
                 success);
  BOOST_CHECK(success);
  // 1032.539 before Phase 11 (finding 90, see above)
  BOOST_CHECK_CLOSE(ic2.line, 1032.432, 1e-2);
  BOOST_CHECK_CLOSE(ic2.sample, 1022.133, 1e-2);
}
BOOST_AUTO_TEST_CASE(same_image_and_accessors)
{
  // Matching an image against itself should return the original point,
  // independent of the matcher details.
  std::shared_ptr<Dem> dem(new SimpleDem(1291));
  std::shared_ptr<RasterImage> img1(
      new VicarLiteRasterImage(stereo_test_data_dir() + "10MAY21-1.img"));
  std::shared_ptr<ImageGroundConnection> igc1(
      new RpcImageGroundConnection(img1->rpc(), dem, img1));
  std::shared_ptr<ImageMatcher> im(new CcorrLsmMatcher());
  std::shared_ptr<RasterImage> aoi(
      new VicarLiteRasterImage(stereo_test_data_dir() + "aoi.img"));
  SurfaceImageToImageMatch m(igc1, igc1, aoi->map_info(), im);
  BOOST_CHECK(m.map_project_on_demand());
  BOOST_CHECK(m.image_ground_connection1() == igc1);
  BOOST_CHECK(m.image_ground_connection2() == igc1);
  BOOST_CHECK(m.matcher() == im);
  BOOST_CHECK(m.surface_image1());
  BOOST_CHECK(m.surface_image2());
  ImageCoordinate ic2;
  double ls, ss;
  bool success;
  m.match(ImageCoordinate(1000, 1000), ic2, ls, ss, success);
  BOOST_CHECK(success);
  BOOST_CHECK_SMALL(ic2.line - 1000, 0.05);
  BOOST_CHECK_SMALL(ic2.sample - 1000, 0.05);
  // Sigmas are reported the same in line and sample, scaled to image pixels
  BOOST_CHECK_CLOSE(ls, ss, 1e-8);
  BOOST_CHECK(ls < 0.5);
  std::ostringstream os;
  os << m;
  BOOST_CHECK(os.str().contains("SurfaceImageToImageMatch"));
  // Using already projected surface images
  std::shared_ptr<RasterImage> simg1(
      new GdalRasterImage(stereo_test_data_dir() + "10MAY21-1_projected.tif"));
  SurfaceImageToImageMatch m2(igc1, simg1, igc1, simg1, im);
  BOOST_CHECK(!m2.map_project_on_demand());
  BOOST_CHECK(m2.surface_image1() == simg1);
  BOOST_CHECK(m2.surface_image2() == simg1);
  m2.match(ImageCoordinate(1000, 1000), ic2, ls, ss, success);
  BOOST_CHECK(success);
  BOOST_CHECK_SMALL(ic2.line - 1000, 0.05);
  BOOST_CHECK_SMALL(ic2.sample - 1000, 0.05);
  BOOST_CHECK_CLOSE(ls, ss, 1e-8);
}
BOOST_AUTO_TEST_SUITE_END()
