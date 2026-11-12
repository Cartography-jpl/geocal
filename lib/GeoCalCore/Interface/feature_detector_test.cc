#include "geocal_build_config.h"
#include "unit_test_support.h"
#include "feature_detector.h"
#include "forstner_feature_detector.h"
#include <algorithm>
#include <boost/foreach.hpp>
#include "gdal_raster_image.h"
#include "memory_raster_image.h"
#include "geodetic.h"

using namespace GeoCal;

BOOST_FIXTURE_TEST_SUITE(feature_detector, GlobalFixture)

BOOST_AUTO_TEST_CASE(interest_point)
{
  InterestPoint ip(ImageCoordinate(1, 2), 3);
  BOOST_CHECK_EQUAL(ip.image_coordinate, ImageCoordinate(1, 2));
  BOOST_CHECK_CLOSE(ip.weight, 3.0, 1e-4);
  InterestPoint ip2(ImageCoordinate(1, 2), 4);
  BOOST_CHECK(ip <= ip);
  BOOST_CHECK(ip >= ip);
  BOOST_CHECK(ip < ip2);
  BOOST_CHECK(ip2 > ip);
  BOOST_CHECK_EQUAL(ip.print_to_string(), "Interest Point: (1, 2) Weight: 3");
}

namespace {
// Simple detector that returns every pixel in the image as an interest
// point, with the pixel value as the weight.
class AllPixelDetector : public FeatureDetector {
public:
  ~AllPixelDetector() override = default;
  std::vector<InterestPoint>
  interest_point_detect(const RasterImage& Img) const override
  {
    std::vector<InterestPoint> res;
    for(int i = 0; i < Img.number_line(); ++i)
      for(int j = 0; j < Img.number_sample(); ++j)
        res.push_back(InterestPoint(ImageCoordinate(i, j), Img(i, j)));
    return res;
  }
  void print(std::ostream& Os) const override { Os << "AllPixelDetector"; }
};

// Mask the area with longitude >= Lon0, plus optionally one specific
// point.
class TestMask : public GroundMask {
public:
  TestMask(double Lon0, const Geodetic& Pt) : lon0(Lon0), pt(Pt) {}
  ~TestMask() override = default;
  bool mask(const GroundCoordinate& Gc) const override
  {
    return Gc.longitude() >= lon0 ||
           (fabs(Gc.longitude() - pt.longitude()) < 1e-9 &&
            fabs(Gc.latitude() - pt.latitude()) < 1e-9);
  }
  bool region_masked(const GroundCoordinate& Ulc,
                     const GroundCoordinate& Lrc) const override
  {
    return Ulc.longitude() >= lon0 && Lrc.longitude() >= lon0;
  }
  void print(std::ostream& Os) const override { Os << "TestMask"; }
private:
  double lon0;
  Geodetic pt;
};
}

BOOST_AUTO_TEST_CASE(interest_point_grid_synthetic)
{
  // 40 lines x 60 samples. 1 degree pixels, so the ground coordinate of
  // pixel (i, j) is latitude 50 - i - 0.5, longitude 10 + j + 0.5
  MapInfo mi(boost::shared_ptr<CoordinateConverter>(new GeodeticConverter), 10,
             50, 70, 10, 60, 40);
  MemoryRasterImage img(mi);
  for(int i = 0; i < 40; ++i)
    for(int j = 0; j < 60; ++j)
      img.write(i, j, 100 * i + j);
  AllPixelDetector fd;
  // Image is divided into a 2 x 3 grid of 20 x 20 cells. The weight
  // increases with line and sample, so the best point in each cell is the
  // last pixel.
  std::vector<ImageCoordinate> g = fd.interest_point_grid(img, 2, 3);
  BOOST_REQUIRE_EQUAL(g.size(), 6u);
  for(int i = 0; i < 2; ++i)
    for(int j = 0; j < 3; ++j)
      BOOST_CHECK_EQUAL(g[i * 3 + j],
                        ImageCoordinate(20 * i + 19, 20 * j + 19));
  // Border excludes the area near the edge. 40 - 2 * 4 = 32 lines, so 16
  // lines per cell starting at line 4; 60 - 2 * 4 = 52 samples, so 17 per
  // cell (rounded) starting at sample 4. Cells are [start, start + n), so
  // the last pixel is start + n - 1.
  std::vector<ImageCoordinate> gb = fd.interest_point_grid(img, 2, 3, 4);
  BOOST_REQUIRE_EQUAL(gb.size(), 6u);
  BOOST_CHECK_EQUAL(gb[0], ImageCoordinate(19, 20));
  BOOST_CHECK_EQUAL(gb[1], ImageCoordinate(19, 37));
  BOOST_CHECK_EQUAL(gb[3], ImageCoordinate(35, 20));
  BOOST_CHECK_EQUAL(gb[5], ImageCoordinate(35, 54));
  // Now with a mask. The right third of the image (longitude >= 50) is
  // masked, so those cells are skipped.
  TestMask m(50.0, Geodetic(0, 0, 0));
  std::vector<ImageCoordinate> gm = fd.interest_point_grid(img, m, 2, 3);
  BOOST_REQUIRE_EQUAL(gm.size(), 4u);
  BOOST_CHECK_EQUAL(gm[0], ImageCoordinate(19, 19));
  BOOST_CHECK_EQUAL(gm[1], ImageCoordinate(19, 39));
  BOOST_CHECK_EQUAL(gm[2], ImageCoordinate(39, 19));
  BOOST_CHECK_EQUAL(gm[3], ImageCoordinate(39, 39));
  // Mask only the best point in cell (0, 0). We should get the next best
  // one, which is the previous pixel in the same line (weight 100 * 19 +
  // 18).
  boost::shared_ptr<GroundCoordinate> best =
      img.ground_coordinate(ImageCoordinate(19, 19));
  TestMask m2(1000.0, Geodetic(*best));
  std::vector<ImageCoordinate> gm2 = fd.interest_point_grid(img, m2, 2, 3);
  BOOST_REQUIRE_EQUAL(gm2.size(), 6u);
  BOOST_CHECK_EQUAL(gm2[0], ImageCoordinate(19, 18));
  BOOST_CHECK_EQUAL(gm2[1], ImageCoordinate(19, 39));
  // If every point is masked we get nothing in a cell
  TestMask m3(0.0, Geodetic(0, 0, 0));
  BOOST_CHECK_EQUAL(fd.interest_point_grid(img, m3, 2, 3).size(), 0u);
  // Pointer versions give one cell at a time
  boost::shared_ptr<ImageCoordinate> p =
      fd.interest_point_grid_ptr(img, 1, 2, 2, 3);
  BOOST_REQUIRE(p);
  BOOST_CHECK_EQUAL(*p, ImageCoordinate(39, 59));
  boost::shared_ptr<ImageCoordinate> p2 =
      fd.interest_point_grid_ptr(img, m, 0, 1, 2, 3);
  BOOST_REQUIRE(p2);
  BOOST_CHECK_EQUAL(*p2, ImageCoordinate(19, 39));
  boost::shared_ptr<ImageCoordinate> p3 =
      fd.interest_point_grid_ptr(img, m, 0, 2, 2, 3);
  BOOST_CHECK(!p3);
  BOOST_CHECK_THROW(fd.interest_point_grid_ptr(img, 2, 0, 2, 3), Exception);
  BOOST_CHECK_THROW(fd.interest_point_grid_ptr(img, 0, 3, 2, 3), Exception);
  BOOST_CHECK_THROW(fd.interest_point_grid_ptr(img, m, -1, 0, 2, 3), Exception);
  BOOST_CHECK_THROW(fd.interest_point_grid_ptr(img, m, 0, 3, 2, 3), Exception);
}

#ifdef HAVE_GDAL
BOOST_AUTO_TEST_CASE(forstner_feature_detector)
{
  std::string fname = test_data_dir() + "cib_sample.img";
  ForstnerFeatureDetector fd;
  GdalRasterImage img(fname);
  std::vector<InterestPoint> res = fd.interest_point_detect(img);
  BOOST_CHECK_EQUAL(res.size(),
                    static_cast<std::vector<InterestPoint>::size_type>(184));
  // NOLINTBEGIN(modernize-use-ranges): only operator< is defined
  InterestPoint& ip_max = *std::max_element(res.begin(), res.end());
  // NOLINTEND(modernize-use-ranges)
  BOOST_CHECK_EQUAL(ip_max.image_coordinate, ImageCoordinate(55.7685, 51.705));
  BOOST_CHECK_CLOSE(ip_max.weight, 9.71407806, 1e-4);
  CombinedGroundMask m;
  std::vector<ImageCoordinate> g = fd.interest_point_grid(img, m, 3, 3, 2);
  BOOST_CHECK_EQUAL(g.size(), std::vector<ImageCoordinate>::size_type(9));
  BOOST_CHECK_EQUAL(g[0], ImageCoordinate(42.2927, 7.52101));
}

BOOST_AUTO_TEST_CASE(serialization_fd)
{
  if(!have_serialize_supported())
    return;
  boost::shared_ptr<FeatureDetector> fd(new ForstnerFeatureDetector());
  std::string d = serialize_write_string(fd);
  if(false)
    std::cerr << d;
  boost::shared_ptr<ForstnerFeatureDetector> fdr =
      serialize_read_string<ForstnerFeatureDetector>(d);

  std::string fname = test_data_dir() + "cib_sample.img";
  GdalRasterImage img(fname);
  std::vector<InterestPoint> res = fdr->interest_point_detect(img);
  BOOST_CHECK_EQUAL(res.size(),
                    static_cast<std::vector<InterestPoint>::size_type>(184));
  // NOLINTBEGIN(modernize-use-ranges): only operator< is defined
  InterestPoint& ip_max = *std::max_element(res.begin(), res.end());
  // NOLINTEND(modernize-use-ranges)
  BOOST_CHECK_EQUAL(ip_max.image_coordinate, ImageCoordinate(55.7685, 51.705));
  BOOST_CHECK_CLOSE(ip_max.weight, 9.71407806, 1e-4);
  CombinedGroundMask m;
  std::vector<ImageCoordinate> g = fdr->interest_point_grid(img, m, 3, 3, 2);
  BOOST_CHECK_EQUAL(g.size(), std::vector<ImageCoordinate>::size_type(9));
  BOOST_CHECK_EQUAL(g[0], ImageCoordinate(42.2927, 7.52101));
}

#endif

BOOST_AUTO_TEST_CASE(serialization_ip)
{
  if(!have_serialize_supported())
    return;
  boost::shared_ptr<InterestPoint> ip(
      new InterestPoint(ImageCoordinate(1, 2), 3));
  std::string d = serialize_write_string(ip);
  if(false)
    std::cerr << d;
  boost::shared_ptr<InterestPoint> ipr =
      serialize_read_string<InterestPoint>(d);
  BOOST_CHECK_EQUAL(ipr->image_coordinate, ImageCoordinate(1, 2));
  BOOST_CHECK_CLOSE(ip->weight, 3.0, 1e-4);
}

BOOST_AUTO_TEST_SUITE_END()
