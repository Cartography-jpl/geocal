// Table entries for images, masks, image ground connections, matchers
#include "serialize_all_instances.h"
#include "ccorr_matcher.h"
#include "constant_raster_image.h"
#include "dem_to_raster.h"
#include "forstner_feature_detector.h"
#include "geometric_model_image.h"
#include "ground_mask_image.h"
#include "image_mask_image.h"
#include "igc_map_projected.h"
#include "igc_ray_caster.h"
#include "igc_rolling_shutter.h"
#include "magnify_bilinear.h"
#include "map_info.h"
#include "memory_multi_band.h"
#include "memory_raster_image.h"
#include "memory_raster_image_float.h"
#include "orbit.h"
#include "orbit_data_image_ground_connection.h"
#include "pyramid_image_matcher.h"
#include "quadratic_geometric_model.h"
#include "raster_averaged.h"
#include "raster_image_multi_band_variable.h"
#include "ray_caster_resampler.h"
#include "rolling_shutter_constant_time_table.h"
#include "rsm_direct_covariance.h"
#include "rsm_direct_covariance_a.h"
#include "scale_image.h"
#include "simple_dem.h"
#include "sub_raster_image.h"
#include "sub_raster_image_multi_band.h"
#include "surface_image_to_image_match.h"
#include "coordinate_converter.h"
#include "ecr.h"

using namespace GeoCal;
using namespace blitz;

namespace {
std::shared_ptr<RasterImage> mem_img(int nl = 12, int ns = 10, int off = 0)
{
  auto img = std::make_shared<MemoryRasterImage>(nl, ns);
  for(int i = 0; i < nl; ++i)
    for(int j = 0; j < ns; ++j)
      img->write(i, j, off + i * ns + j);
  return img;
}

std::shared_ptr<RasterImageMultiBandVariable> mem_mb()
{
  auto mb = std::make_shared<RasterImageMultiBandVariable>();
  mb->add_raster_image(mem_img(12, 10, 0));
  mb->add_raster_image(mem_img(12, 10, 5));
  return mb;
}

MapInfo map_info()
{
  std::shared_ptr<CoordinateConverter> cc(new GeodeticConverter());
  return MapInfo(cc, -120.0, 35.0, -119.9, 34.9, 10, 12);
}

std::shared_ptr<ImageGroundConnection> igc()
{
  KeplerOrbit orb;
  Time tmin = Time::parse_time("2003-01-01T11:11:00Z");
  std::shared_ptr<OrbitData> od = orb.orbit_data(tmin);
  std::shared_ptr<Camera> cam(new SimpleCamera);
  std::shared_ptr<Dem> dem(new SimpleDem(100));
  std::shared_ptr<RasterImage> img(
      new ConstantRasterImage(cam->number_line(0), cam->number_sample(0), 10));
  return std::make_shared<OrbitDataImageGroundConnection>(od, cam, dem, img);
}

std::shared_ptr<ImageMask> image_mask()
{
  // ImageMaskImage has no serialization, so use an (empty) CombinedImageMask
  return std::make_shared<CombinedImageMask>();
}

void check_image(const RasterImage& a, const RasterImage& b)
{
  BOOST_CHECK_EQUAL(a.number_line(), b.number_line());
  BOOST_CHECK_EQUAL(a.number_sample(), b.number_sample());
  BOOST_CHECK_EQUAL(a(2, 3), b(2, 3));
  BOOST_CHECK_EQUAL(a(a.number_line() - 1, a.number_sample() - 1),
                    b(b.number_line() - 1, b.number_sample() - 1));
}

void check_mb(const RasterImageMultiBand& a, const RasterImageMultiBand& b)
{
  BOOST_CHECK_EQUAL(a.number_band(), b.number_band());
  for(int i = 0; i < a.number_band(); ++i)
    check_image(a.raster_image(i), b.raster_image(i));
}

void check_igc(const ImageGroundConnection& a, const ImageGroundConnection& b)
{
  BOOST_CHECK_EQUAL(a.number_line(), b.number_line());
  BOOST_CHECK_EQUAL(a.number_sample(), b.number_sample());
  ImageCoordinate ic(0.0, 1504 / 2);
  Geodetic ga(*a.ground_coordinate(ic));
  Geodetic gb(*b.ground_coordinate(ic));
  BOOST_CHECK_CLOSE(ga.latitude(), gb.latitude(), 1e-6);
  BOOST_CHECK_CLOSE(ga.longitude(), gb.longitude(), 1e-6);
}

void check_image_mask(const ImageMask& a, const ImageMask& b)
{
  for(int i = 0; i < 3; ++i)
    BOOST_CHECK_EQUAL(a.mask(i, 3), b.mask(i, 3));
  BOOST_CHECK_EQUAL(a.mask(2, 1), b.mask(2, 1));
}
}

void GeoCal::add_serialize_instances_image(SerializeInstanceTable& t)
{
  add_object<ArrayRasterImage>(
      t, "ArrayRasterImage",
      []() {
        auto a = std::make_shared<ArrayRasterImage>();
        a->push_back(mem_img());
        a->push_back(mem_img(5, 6, 3));
        return a;
      },
      [](const ArrayRasterImage& a, const ArrayRasterImage& b) {
        BOOST_CHECK_EQUAL(a.size(), b.size());
        BOOST_CHECK_EQUAL(a.size(), 2);
      });
  add_object<MemoryRasterImageFloat>(
      t, "MemoryRasterImageFloat",
      []() {
        auto img = std::make_shared<MemoryRasterImageFloat>(5, 6, 1.5);
        img->data()(1, 2) = 7.25;
        return img;
      },
      [](const MemoryRasterImageFloat& a, const MemoryRasterImageFloat& b) {
        BOOST_CHECK_EQUAL(a.number_line(), b.number_line());
        BOOST_CHECK_CLOSE(a.read_double(1, 2, 1, 1)(0, 0),
                          b.read_double(1, 2, 1, 1)(0, 0), 1e-8);
      });
  add_object<SubRasterImage>(
      t, "SubRasterImage",
      []() { return std::make_shared<SubRasterImage>(mem_img(), 2, 3, 5, 4); },
      [](const SubRasterImage& a, const SubRasterImage& b) {
        check_image(a, b);
        BOOST_CHECK_EQUAL(a(1, 1), mem_img()->operator()(3, 4));
      });
  add_object<SubRasterImageMultiBand>(
      t, "SubRasterImageMultiBand",
      []() {
        return std::make_shared<SubRasterImageMultiBand>(mem_mb(), 2, 3, 5, 4);
      },
      [](const SubRasterImageMultiBand& a, const SubRasterImageMultiBand& b) {
        check_mb(a, b);
      });
  add_object<ScaleImage>(
      t, "ScaleImage",
      []() { return std::make_shared<ScaleImage>(mem_img(), 2.0); },
      check_image);
  add_object<ScaleImageMultiBand>(
      t, "ScaleImageMultiBand",
      []() { return std::make_shared<ScaleImageMultiBand>(mem_mb(), 2.0); },
      [](const ScaleImageMultiBand& a, const ScaleImageMultiBand& b) {
        check_mb(a, b);
      });
  add_object<ScaleImageGroundConnection>(
      t, "ScaleImageGroundConnection",
      []() { return std::make_shared<ScaleImageGroundConnection>(igc(), 2.0); },
      check_igc);
  add_object<GroundMaskImage>(
      t, "GroundMaskImage",
      []() {
        std::shared_ptr<RasterImage> img(new MemoryRasterImage(map_info()));
        return std::make_shared<GroundMaskImage>(img, 3, true);
      },
      [](const GroundMaskImage& a, const GroundMaskImage& b) {
        Geodetic g(1, 2);
        BOOST_CHECK_EQUAL(a.mask(g), b.mask(g));
      });
  add_object<ImageMaskAveraged>(
      t, "ImageMaskAveraged",
      []() { return std::make_shared<ImageMaskAveraged>(image_mask(), 2, 2); },
      check_image_mask);
  add_object<OffsetImageMask>(
      t, "OffsetImageMask",
      []() {
        return std::make_shared<OffsetImageMask>(image_mask(), 1.0, 2.0);
      },
      check_image_mask);
  add_object<ImageMaskImage>(
      t, "ImageMaskImage",
      []() {
        return std::make_shared<ImageMaskImage>(
            mem_img(), 5, ImageMaskImage::OUTSIDE_NOT_MASKED);
      },
      [](const ImageMaskImage& a, const ImageMaskImage& b) {
        BOOST_CHECK_EQUAL(a.masked_value(), b.masked_value());
        BOOST_CHECK(a.outside_handling() == b.outside_handling());
        BOOST_CHECK(b.mask(0, 5));
        BOOST_CHECK(!b.mask(0, 4));
        BOOST_CHECK(!b.mask(-1, 0));
      });
  add_object<MemoryMultiBand>(
      t, "MemoryMultiBand",
      []() { return std::make_shared<MemoryMultiBand>(*mem_mb()); }, check_mb);
  add_object<AveragedImageGroundConnection>(
      t, "AveragedImageGroundConnection",
      []() {
        return std::make_shared<AveragedImageGroundConnection>(igc(), 2, 3);
      },
      check_igc);
  add_object<OffsetImageGroundConnection>(
      t, "OffsetImageGroundConnection",
      []() {
        return std::make_shared<OffsetImageGroundConnection>(igc(), 1.0, 2.0);
      },
      check_igc);
  add_object<MagnifyBilinearImageGroundConnection>(
      t, "MagnifyBilinearImageGroundConnection",
      []() {
        return std::make_shared<MagnifyBilinearImageGroundConnection>(igc(), 2);
      },
      check_igc);
  add_object<ImageGroundConnectionCopy>(
      t, "ImageGroundConnectionCopy",
      []() { return std::make_shared<ImageGroundConnectionCopy>(igc()); },
      check_igc);
  add_object<GeometricModelImage>(
      t, "GeometricModelImage",
      []() {
        std::shared_ptr<GeometricModel> gm(new QuadraticGeometricModel());
        return std::make_shared<GeometricModelImage>(mem_img(), gm, 12, 10);
      },
      [](const GeometricModelImage& a, const GeometricModelImage& b) {
        BOOST_CHECK_EQUAL(a.number_line(), b.number_line());
        BOOST_CHECK_EQUAL(a.number_sample(), b.number_sample());
      });
  add_object<DemToRaster>(
      t, "DemToRaster",
      []() {
        std::shared_ptr<Dem> dem(new SimpleDem(100));
        return std::make_shared<DemToRaster>(dem, map_info());
      },
      [](const DemToRaster& a, const DemToRaster& b) {
        BOOST_CHECK_EQUAL(a.number_line(), b.number_line());
        BOOST_CHECK_EQUAL(a(1, 1), b(1, 1));
      });
  add_object<ForstnerFeatureDetector>(t, "ForstnerFeatureDetector", []() {
    return std::make_shared<ForstnerFeatureDetector>(500);
  });
  add_object<PyramidImageMatcher>(t, "PyramidImageMatcher", []() {
    std::shared_ptr<ImageMatcher> m(new CcorrMatcher());
    return std::make_shared<PyramidImageMatcher>(m, 2, true);
  });
  add_object<SurfaceImageToImageMatch>(t, "SurfaceImageToImageMatch", []() {
    std::shared_ptr<ImageMatcher> m(new CcorrMatcher());
    return std::make_shared<SurfaceImageToImageMatch>(igc(), igc(), map_info(),
                                                      m);
  });
  add_object<IgcMapProjected>(
      t, "IgcMapProjected",
      []() {
        return std::make_shared<IgcMapProjected>(map_info(), igc(), 1, -1,
                                                 false);
      },
      [](const IgcMapProjected& a, const IgcMapProjected& b) {
        BOOST_CHECK_EQUAL(a.number_line(), b.number_line());
        BOOST_CHECK_EQUAL(a.number_sample(), b.number_sample());
      });
  add_object<IgcMapProjectedMultiBand>(
      t, "IgcMapProjectedMultiBand",
      []() {
        // Need an igc with a multi band image
        auto ig = igc();
        std::shared_ptr<ImageGroundConnection> igmb(
            new ImageGroundConnectionCopy(ig, ig->dem_ptr(), ig->image(),
                                          mem_mb(), "", ig->image_mask(),
                                          ig->ground_mask()));
        return std::make_shared<IgcMapProjectedMultiBand>(map_info(), igmb, 1,
                                                          -1, false);
      },
      [](const IgcMapProjectedMultiBand& a, const IgcMapProjectedMultiBand& b) {
        BOOST_CHECK_EQUAL(a.number_band(), b.number_band());
        BOOST_CHECK_EQUAL(a.raster_image(0).number_line(),
                          b.raster_image(0).number_line());
      });
  add_object<RayCasterResampler>(t, "RayCasterResampler", []() {
    std::shared_ptr<RayCaster> rc(new IgcRayCaster(igc()));
    return std::make_shared<RayCasterResampler>(
        rc, std::make_shared<MapInfo>(map_info()));
  });
  add_object<RsmDirectCovarianceA>(
      t, "RsmDirectCovarianceA",
      []() {
        // Test data from one of the sample files found at
        // http://www.gwg.nga.mil/ntb/baseline/software/testfile/rsm/index.htm
        // (same as rsm_direct_covariance_a_test.cc)
        std::string tre_in =
            "2_8                                                              "
            "       "
            "        1101222272-2                            1101222272-1     "
            "       "
            "                06001000062_8                                    "
            "       "
            "                                  "
            "06-2.42965895449297E+06-4.76049894293300E+06+3.46898407315533E+06+"
            "8."
            "90698769551156E-01+2.48664813021570E-01-3.80554217799520E-01-4."
            "54593996792805E-01+4.87215943350720E-01-7.45630553709282E-01+0."
            "00000000000000E+00+8.37129879594448E-01+5.47004172461403E-01     "
            "       "
            "                            010203040506                    "
            "+5.77388827727787E+04+2.60049315375747E+03+3.19928338117848E+03-1."
            "31174811541913E+00+2.20596677933116E+01-2.84031890108660E+00+5."
            "11824419774739E+04+1.11777635517993E+03-1.93235228164728E+01+1."
            "74818259318562E+00+7.06800879909857E+00+1.75094830424667E+04-1."
            "51827591855326E+00+2.88288601417383E+00-3.57854210117485E-01+9."
            "21252244533737E-03-1.05784554995790E-03-3.62502042683891E-03+1."
            "04702372207584E-02-1.05046419207449E-03+1.14369570920252E-02";
        return RsmDirectCovarianceA::read_tre_string(tre_in);
      },
      [](const RsmDirectCovarianceA& a, const RsmDirectCovarianceA& b) {
        BOOST_CHECK_EQUAL(a.image_identifier(), b.image_identifier());
        BOOST_CHECK_EQUAL(a.triangulation_id(), b.triangulation_id());
        BOOST_CHECK_EQUAL(a.number_image(), b.number_image());
        BOOST_CHECK_MATRIX_CLOSE(a.covariance(), b.covariance());
      });
}
