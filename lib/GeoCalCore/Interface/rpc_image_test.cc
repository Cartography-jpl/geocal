#include "unit_test_support.h"
#include "rpc_image.h"
#include "geodetic.h"
#include "memory_raster_image.h"
#include "simple_dem.h"
#include "dir_change.h"
#include "ccorr_matcher.h"
#include "forstner_feature_detector.h"
#include "ccorr_lsm_matcher.h"
#include "ground_mask.h"
#include <fstream>
using namespace GeoCal;

BOOST_FIXTURE_TEST_SUITE(rpc_image, GlobalFixture)

BOOST_AUTO_TEST_CASE(basic_test)
{
  Rpc rpc;
  rpc.error_bias = 0;
  rpc.error_random = 0;
  rpc.rpc_type = Rpc::RPC_B;
  rpc.line_offset = 2881;
  rpc.line_scale = 2921;
  rpc.sample_offset = 13763;
  rpc.sample_scale = 14238;
  rpc.latitude_offset = 35.8606;
  rpc.latitude_scale = 0.0209;
  rpc.longitude_offset = 44.9534;
  rpc.longitude_scale = 0.1239;
  rpc.height_offset = 1017;
  rpc.height_scale = 634;
  boost::array<double, 20> t1 = 
    {{ 0.0132748, -0.14751, -1.13465, -0.0138959, 0.0020018,
      6.35242e-05, 0.000115861, -0.00286551, -0.00778726, 
      3.88308e-06, -1.26487e-06, 7.881069999999999e-06, 
      3.65929e-05, 2.32154e-06, -2.25421e-05, -2.08933e-05, 
       1.8091e-05, 3.6393e-07, -9.39815e-07, -4.31269e-08 }};
  rpc.line_numerator = t1;
  boost::array<double, 20> t2 = 
    {{ 1, 0.00380256, 0.00643151, 0.00031479,
      1.84958e-05, -1.98243e-06, -1.16422e-06,
      -1.92637e-05, 7.224010000000001e-05, -1.61779e-05,
      4.95049e-06, 1.26794e-06, 0.000190771, -1.57429e-07,
      2.46815e-05, 0.00049166, -5.41022e-07, 3.209e-07,
       1.81401e-05, 1.43592e-07}};
  rpc.line_denominator = t2;
  boost::array<double, 20> t3 = 
    {{ -0.0104025, 0.96885, -0.000487887, -0.0325142,
      -0.000710444, 0.000217572, -6.549690000000001e-05,
      0.0107384, -5.19453e-06, -1.76761e-05, -1.21058e-06,
      0.000106017, 5.41226e-06, -3.8968e-06, 1.03307e-05,
      5.84016e-05, 3.80777e-08, 9.01765e-06, 1.65988e-06,
       -1.19374e-07}};
  rpc.sample_numerator = t3;
  boost::array<double, 20> t4 = 
    {{1, -0.000319831, 0.000681092, -0.000549762,
     -2.67977e-06, -6.19388e-06, 2.67975e-08, 4.76371e-06,
     -1.47985e-05, -4.23457e-06, 1.44009e-08, -1.07213e-06,
     1.1059e-07, 4.10217e-08, -1.69482e-07, 1.08104e-06,
      0, -2.33038e-07, 1.86413e-08, -1.35637e-08}};
  rpc.sample_denominator = t4;
  boost::shared_ptr<RasterImage> img(new MemoryRasterImage(200, 100));
  int v = 0;
  for(int i = 0; i < img->number_line(); ++i)
    for(int j = 0; j < img->number_sample(); ++j, ++v)
      img->write(i, j, v);
  boost::shared_ptr<Dem> dem(new SimpleDem);
  double ulc_x = 44.829624277520701;
  double ulc_y = 35.881509259259623;
  double x_pixel_res = 0.000057803468200;
  double y_pixel_res = -0.000046296296296;
  ulc_x -= 150 * x_pixel_res;	// Empirical, this gives us data.
  int number_x_pixel = 100;
  int number_y_pixel = 200;
  MapInfo mi(boost::shared_ptr<CoordinateConverter>(new GeodeticConverter), 
	     ulc_x, ulc_y, 
	     ulc_x + x_pixel_res * number_x_pixel, 
	     ulc_y + y_pixel_res * number_y_pixel, 
	     number_x_pixel, number_y_pixel);
  RpcImage ri(img, rpc, dem, mi);
  BOOST_CHECK_CLOSE(ri.rpc().line_offset, rpc.line_offset, 1e-4);
  BOOST_CHECK_EQUAL(&ri.raw_image(), &(*img));
  BOOST_CHECK_EQUAL(&ri.dem(), &(*dem));
  BOOST_CHECK_EQUAL(ri(0, 29), 9756);
  BOOST_CHECK_CLOSE(ri.value(0, 29), 9756.62411, 1e-4);
  BOOST_CHECK_CLOSE(ri.value(10, 29, 1), 17144.41856, 1e-4);
  blitz::Array<int, 2> rexp(2, 3);
  for(int i = 0; i < 2; ++i)
    for(int j = 0; j < 3; ++j)
      rexp(i, j) = ri(i, 28 + j);
  BOOST_CHECK(blitz::all(rexp == ri.read(0, 28, 2, 3)));
  MapInfo mi2 = ri.map_info_bounding();
  BOOST_CHECK_EQUAL(mi2.number_x_pixel(), 19);
  BOOST_CHECK_EQUAL(mi2.number_y_pixel(), 30);
  ImageCoordinate iexpect(-14.5, 25.5);
  BOOST_CHECK_EQUAL(ri.coordinate(Geodetic(mi2.ulc_y(), mi2.ulc_x())),
		    iexpect);
}

namespace {
Rpc test_rpc()
{
  Rpc rpc;
  rpc.error_bias = 0;
  rpc.error_random = 0;
  rpc.rpc_type = Rpc::RPC_B;
  rpc.line_offset = 2881;
  rpc.line_scale = 2921;
  rpc.sample_offset = 13763;
  rpc.sample_scale = 14238;
  rpc.latitude_offset = 35.8606;
  rpc.latitude_scale = 0.0209;
  rpc.longitude_offset = 44.9534;
  rpc.longitude_scale = 0.1239;
  rpc.height_offset = 1017;
  rpc.height_scale = 634;
  boost::array<double, 20> t1 = {
      {0.0132748,   -0.14751,    -1.13465,     -0.0138959,
       0.0020018,   6.35242e-05, 0.000115861,  -0.00286551,
       -0.00778726, 3.88308e-06, -1.26487e-06, 7.881069999999999e-06,
       3.65929e-05, 2.32154e-06, -2.25421e-05, -2.08933e-05,
       1.8091e-05,  3.6393e-07,  -9.39815e-07, -4.31269e-08}};
  rpc.line_numerator = t1;
  boost::array<double, 20> t2 = {{1,
                                  0.00380256,
                                  0.00643151,
                                  0.00031479,
                                  1.84958e-05,
                                  -1.98243e-06,
                                  -1.16422e-06,
                                  -1.92637e-05,
                                  7.224010000000001e-05,
                                  -1.61779e-05,
                                  4.95049e-06,
                                  1.26794e-06,
                                  0.000190771,
                                  -1.57429e-07,
                                  2.46815e-05,
                                  0.00049166,
                                  -5.41022e-07,
                                  3.209e-07,
                                  1.81401e-05,
                                  1.43592e-07}};
  rpc.line_denominator = t2;
  boost::array<double, 20> t3 = {{-0.0104025,
                                  0.96885,
                                  -0.000487887,
                                  -0.0325142,
                                  -0.000710444,
                                  0.000217572,
                                  -6.549690000000001e-05,
                                  0.0107384,
                                  -5.19453e-06,
                                  -1.76761e-05,
                                  -1.21058e-06,
                                  0.000106017,
                                  5.41226e-06,
                                  -3.8968e-06,
                                  1.03307e-05,
                                  5.84016e-05,
                                  3.80777e-08,
                                  9.01765e-06,
                                  1.65988e-06,
                                  -1.19374e-07}};
  rpc.sample_numerator = t3;
  boost::array<double, 20> t4 = {{1,
                                  -0.000319831,
                                  0.000681092,
                                  -0.000549762,
                                  -2.67977e-06,
                                  -6.19388e-06,
                                  2.67975e-08,
                                  4.76371e-06,
                                  -1.47985e-05,
                                  -4.23457e-06,
                                  1.44009e-08,
                                  -1.07213e-06,
                                  1.1059e-07,
                                  4.10217e-08,
                                  -1.69482e-07,
                                  1.08104e-06,
                                  0,
                                  -2.33038e-07,
                                  1.86413e-08,
                                  -1.35637e-08}};
  rpc.sample_denominator = t4;
  return rpc;
}

// Map info where the image has data (see basic_test)
MapInfo test_map_info()
{
  double ulc_x = 44.829624277520701;
  double ulc_y = 35.881509259259623;
  double x_pixel_res = 0.000057803468200;
  double y_pixel_res = -0.000046296296296;
  ulc_x -= 150 * x_pixel_res;
  return MapInfo(boost::shared_ptr<CoordinateConverter>(new GeodeticConverter),
                 ulc_x, ulc_y, ulc_x + x_pixel_res * 100,
                 ulc_y + y_pixel_res * 200, 100, 200);
}
}

// RpcImage::fit (fit_coarse, fit_fine) fitted a temporary copy of the Rpc,
// so the image's Rpc never changed (backport of the develop_2_0 fix and test).
BOOST_AUTO_TEST_CASE(rpc_fit)
{
  // Smooth random texture (two octaves of bilinearly interpolated random
  // values), so the feature detector and matchers have something to find.
  const int nl = 700, ns = 700;
  boost::shared_ptr<MemoryRasterImage> img(new MemoryRasterImage(nl, ns));
  {
    unsigned int seed = 12345;
    auto rnd = [&seed]() {
      seed = seed * 1664525u + 1013904223u;
      return static_cast<double>((seed >> 8) & 0xffff) / 65535.0;
    };
    const int f1 = 25, f2 = 6;
    int n1 = nl / f1 + 2, n2 = nl / f2 + 2;
    blitz::Array<double, 2> c1(n1, n1), c2(n2, n2);
    for(int i = 0; i < n1; ++i)
      for(int j = 0; j < n1; ++j)
        c1(i, j) = rnd();
    for(int i = 0; i < n2; ++i)
      for(int j = 0; j < n2; ++j)
        c2(i, j) = rnd();
    auto interp = [](const blitz::Array<double, 2>& c, double l, double s) {
      int i = static_cast<int>(l), j = static_cast<int>(s);
      double a = l - i, b = s - j;
      return (1 - a) * ((1 - b) * c(i, j) + b * c(i, j + 1)) +
             a * ((1 - b) * c(i + 1, j) + b * c(i + 1, j + 1));
    };
    for(int i = 0; i < nl; ++i)
      for(int j = 0; j < ns; ++j)
        img->write(
            i, j,
            static_cast<int>(1000 +
                             1500 * interp(c1, static_cast<double>(i) / f1,
                                           static_cast<double>(j) / f1) +
                             500 * interp(c2, static_cast<double>(i) / f2,
                                          static_cast<double>(j) / f2)));
  }
  boost::shared_ptr<Dem> dem(new SimpleDem(30.0));
  Rpc rpc_true = test_rpc();
  // Reference image: projection of the raw data with the true Rpc.
  RpcImage truth(img, rpc_true, dem, test_map_info(), 5);
  truth.map_info_bounding_update();
  MemoryRasterImage ref(truth);
  BOOST_CHECK(ref.has_map_info());
  BOOST_CHECK_EQUAL(ref.number_line(), truth.number_line());
  // Image to fit has an Rpc that is shifted by a few raw pixels.
  Rpc rpc_bad = rpc_true;
  rpc_bad.line_offset += 4;
  rpc_bad.sample_offset -= 3;
  for(std::size_t i = 0; i < 4; ++i) {
    rpc_bad.fit_line_numerator[i] = true;
    rpc_bad.fit_sample_numerator[i] = true;
  }
  RpcImage ri(img, rpc_bad, dem, test_map_info(), 5);
  ri.map_info_bounding_update();
  MapInfo mi_before = ri.map_info();
  double err_before = 0;
  {
    // Distance on the ground between where the true and shifted Rpc put
    // the center of the raw image.
    ImageCoordinate c(nl / 2, ns / 2);
    err_before = distance(*rpc_true.ground_coordinate(c, *dem),
                          *rpc_bad.ground_coordinate(c, *dem));
  }
  BOOST_CHECK(err_before > 2.0);
  {
    // fit writes dist.img, line.img, samp.img and dump.txt to the working
    // directory
    DirChange dc("test_out");
    ri.fit(ref, 50.0, CombinedGroundMask(), ForstnerFeatureDetector(),
           CcorrMatcher(), CcorrLsmMatcher(true), 5, 20);
  }
  // fit restores the map info
  BOOST_CHECK_EQUAL(ri.map_info().number_x_pixel(), mi_before.number_x_pixel());
  BOOST_CHECK_EQUAL(ri.map_info().number_y_pixel(), mi_before.number_y_pixel());
  BOOST_CHECK_EQUAL(ri.number_line(), mi_before.number_y_pixel());
  BOOST_CHECK(ri.reference_image_ground_point().size() > 5);
  BOOST_CHECK_EQUAL(ri.reference_image_ground_point().size(),
                    ri.new_image_ground_point().size());
  BOOST_CHECK_EQUAL(ri.reference_image_ground_point().size(),
                    ri.distance_new_and_reference().size());
  BOOST_CHECK_EQUAL(ri.reference_image_ground_point().size(),
                    ri.image_match_succesful_diagnostic().size());
  // The fit should have moved the Rpc to agree with the truth: the
  // ground location of the center of the raw image is now where the true
  // Rpc puts it (the reference image was made with the true Rpc).
  ImageCoordinate cen(nl / 2, ns / 2);
  double err_after = distance(*ri.rpc().ground_coordinate(cen, *dem),
                              *rpc_true.ground_coordinate(cen, *dem));
  BOOST_CHECK(err_after < 0.1);
  BOOST_CHECK(err_after < err_before / 20);
  // After the last fit the new and reference points agree
  for(double d : ri.distance_new_and_reference())
    BOOST_CHECK(d < 0.5);
  // Diagnostic files. dump.txt has one line per non blunder point.
  std::ifstream dump("test_out/dump.txt");
  BOOST_CHECK(dump.good());
  std::string line;
  size_t ndump = 0;
  while(std::getline(dump, line))
    if(!line.empty() && line[0] != '#')
      ++ndump;
  BOOST_CHECK_EQUAL(ndump, ri.reference_image_ground_point().size() -
                               ri.blunder().size());
  for(const char* f : {"dist.img", "line.img", "samp.img"}) {
    std::ifstream fin(std::string("test_out/") + f);
    BOOST_CHECK_MESSAGE(fin.good(), f << " was not written");
  }
}

BOOST_AUTO_TEST_SUITE_END()



