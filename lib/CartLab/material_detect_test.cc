#include <memory>
#include "geocal_build_config.h"
#include "unit_test_support.h"
#include "material_detect.h"
#include "vicar_lite_file.h"
#include "gdal_multi_band.h"
#include "ibis_file.h"
#include "memory_raster_image.h"
#include "raster_image_multi_band_variable.h"
#include <array>
using namespace GeoCal;
using namespace blitz;

BOOST_FIXTURE_TEST_SUITE(material_detect, GlobalFixture)
// Compare with test data from a previous Shiva run.
BOOST_AUTO_TEST_CASE(shiva)
{
#ifndef HAVE_VICAR_GDALPLUGIN
  // We can perhaps set this up to work without the VICAR gdalplugin
  // at some point, but for now just punt if we don't have this.
  return;
#endif
#ifndef HAVE_VICAR_RTL
  return;
#endif
  std::shared_ptr<GdalMultiBand> mul(
      new GdalMultiBand(shiva_test_data_dir() + "post_b1:8.img"));
  std::shared_ptr<VicarLiteRasterImage> pandata(
      new VicarLiteRasterImage(shiva_test_data_dir() + "pre_pan_sub.img"));
  std::shared_ptr<VicarLiteRasterImage> pandif(
      new VicarLiteRasterImage(shiva_test_data_dir() + "pandif_sub.img"));
  blitz::Array<double, 1> pdiff_thresh(11), sdiff_thresh(11);
  blitz::Array<int, 1> priority(11);
  pdiff_thresh = 2900, 3700, 3700, 3700, 3700, 3700, 3700, 3700, 3700, 3700,
  3700;
  sdiff_thresh = 40, 20, 20, 20, 20, 20, 20, 20, 20, 20, 20;
  priority = 2, 2, 2, 1, 1, 1, 2, 2, 1, 2, 1;
  double pan_shadow_threshold = 80;
  MaterialDetect md(pandata, pandif, mul, pdiff_thresh, sdiff_thresh, priority,
                    shiva_test_data_dir() + "portgaston_bk.int",
                    pan_shadow_threshold);
  VicarLiteRasterImage md_expect(shiva_test_data_dir() + "material_sub.img");
  Array<int, 2> md1 = md.read(0, 0, md.number_line(), md.number_sample());
  Array<int, 2> md2 =
      md_expect.read(0, 0, md_expect.number_line(), md_expect.number_sample());
  for(int i = 0; i < md1.rows(); ++i)
    for(int j = 0; j < md1.cols(); ++j)
      if(md1(i, j) != md2(i, j)) {
        std::cerr << "(" << i << ", " << j << "): " << md1(i, j) << " "
                  << md2(i, j) << "\n";
      }
  BOOST_CHECK_MATRIX_CLOSE(
      md.read(0, 0, md.number_line(), md.number_sample()),
      md_expect.read(0, 0, md_expect.number_line(), md_expect.number_sample()));
}

namespace {
// Gratio is 100 * ((v1 - v2) / (v1 + v2 + 0.0000037) + 1), see the
// comments in MaterialDetect. This is the same expression.
double gratio(double v1, double v2)
{
  return 100.0 * ((v1 - v2) / (v1 + v2 + 0.0000037) + 1.0);
}

// Build a small IBIS material file. Columns are band index 1, band index 2
// (both 1 based), class id, mean, sigma.
void write_material_file(const std::string& fname, const std::vector<int>& cls,
                         const std::vector<double>& mean,
                         const std::vector<double>& sigma)
{
  std::vector<std::string> fmt = {"FULL", "FULL", "DOUB", "DOUB", "DOUB"};
  IbisFile f(fname, static_cast<int>(cls.size()), fmt);
  for(int i = 0; i < static_cast<int>(cls.size()); ++i) {
    f.data<VicarFull>(i, 0) = 1;
    f.data<VicarFull>(i, 1) = 2;
    f.data<VicarDouble>(i, 2) = cls[static_cast<std::size_t>(i)];
    f.data<VicarDouble>(i, 3) = mean[static_cast<std::size_t>(i)];
    f.data<VicarDouble>(i, 4) = sigma[static_cast<std::size_t>(i)];
  }
}
}

BOOST_AUTO_TEST_CASE(synthetic)
{
  if(!VicarFile::vicar_available())
    return;
  // Class 1 is gratio 150, class 2 and 3 are gratio 50. Class 3 has a
  // lower priority number, which sorts first and wins over class 2.
  write_material_file("test_out/material_detect.ibis", {1, 2, 3},
                      {150.0, 50.0, 50.0}, {10.0, 10.0, 10.0});
  // Five pixels in one line. Two bands (v1, v2) for the multispectral.
  const std::array<double, 5> v1 = {3, 1, 1, 3, 3};
  const std::array<double, 5> v2 = {1, 3, 1, 1, 1};
  std::shared_ptr<MemoryRasterImage> b1 =
      std::make_shared<MemoryRasterImage>(1, 5);
  std::shared_ptr<MemoryRasterImage> b2 =
      std::make_shared<MemoryRasterImage>(1, 5);
  std::shared_ptr<MemoryRasterImage> pan =
      std::make_shared<MemoryRasterImage>(1, 5);
  std::shared_ptr<MemoryRasterImage> pdif =
      std::make_shared<MemoryRasterImage>(1, 5);
  for(int j = 0; j < 5; ++j) {
    b1->write(0, j, static_cast<int>(v1[static_cast<std::size_t>(j)]));
    b2->write(0, j, static_cast<int>(v2[static_cast<std::size_t>(j)]));
    pan->write(0, j, j == 3 ? 10 : 100);  // pixel 3 is shadow
    pdif->write(0, j, j == 4 ? 0 : 2000); // pixel 4 has no pan difference
  }
  std::shared_ptr<RasterImageMultiBandVariable> mul =
      std::make_shared<RasterImageMultiBandVariable>();
  mul->add_raster_image(b1);
  mul->add_raster_image(b2);
  blitz::Array<double, 1> pthresh(3), sthresh(3);
  blitz::Array<int, 1> prio(3);
  pthresh = 1000, 1000, 1000;
  sthresh = 100, 100, 100; // 1 sigma, after the 0.01 factor
  prio = 2, 1, 0;
  MaterialDetect md(pan, pdif, mul, pthresh, sthresh, prio,
                    "test_out/material_detect.ibis", 50.0);
  BOOST_CHECK_EQUAL(md.number_line(), 1);
  BOOST_CHECK_EQUAL(md.number_sample(), 5);
  blitz::Array<int, 2> r = md.read(0, 0, 1, 5);
  BOOST_CHECK_EQUAL(r(0, 0), 1); // Matches class 1
  BOOST_CHECK_EQUAL(r(0, 1), 3); // Matches 2 and 3, 3 has priority
  BOOST_CHECK_EQUAL(r(0, 2), 0); // Too far from anything
  BOOST_CHECK_EQUAL(r(0, 3), 0); // Shadow
  BOOST_CHECK_EQUAL(r(0, 4), 0); // Pan difference below threshold
  // Distance images. These are 100 * mean over bands of |gratio - mean| /
  // sigma.
  std::shared_ptr<RasterImage> closest = md.closest_material_raster_image();
  blitz::Array<double, 2> cd = closest->read_double(0, 0, 1, 5);
  std::shared_ptr<RasterImageMultiBand> all = md.material_raster_image();
  BOOST_CHECK_EQUAL(all->number_band(), 3);
  const std::array<double, 3> mean = {150, 50, 50};
  for(int j = 0; j < 5; ++j) {
    double best = 1e20;
    for(int c = 0; c < 3; ++c) {
      double expect = 100.0 *
                      fabs(gratio(v1[static_cast<std::size_t>(j)],
                                  v2[static_cast<std::size_t>(j)]) -
                           mean[static_cast<std::size_t>(c)]) /
                      10.0;
      best = std::min(best, expect);
      blitz::Array<double, 2> md_c =
          md.material_raster_image(c + 1)->read_double(0, 0, 1, 5);
      BOOST_CHECK_SMALL(md_c(0, j) - expect, 1e-6);
      blitz::Array<double, 3> all_d = all->read_double(0, 0, 1, 5);
      BOOST_CHECK_SMALL(all_d(c, 0, j) - expect, 1e-6);
    }
    BOOST_CHECK_SMALL(cd(0, j) - best, 1e-6);
  }
  // Pixel 2 is half way between the two groups
  BOOST_CHECK_SMALL(cd(0, 2) - 500.0, 1e-6);
  // The distance images also work when the classification itself has
  // never been calculated
  MaterialDetect md2(pan, pdif, mul, pthresh, sthresh, prio,
                     "test_out/material_detect.ibis", 50.0);
  blitz::Array<double, 2> cd2 =
      md2.closest_material_raster_image()->read_double(0, 0, 1, 5);
  BOOST_CHECK_SMALL(cd2(0, 0) - 0.0004625, 1e-5);
  BOOST_CHECK_SMALL(cd2(0, 2) - 500.0, 1e-6);
  blitz::Array<double, 2> cd3 =
      md2.material_raster_image(1)->read_double(0, 0, 1, 5);
  BOOST_CHECK_SMALL(cd3(0, 0) - 0.0004625, 1e-5);
  BOOST_CHECK_SMALL(cd3(0, 1) - 999.9995375, 1e-4);
  // A class not in the file is an error (it was an image of zeros, Phase
  // 10 finding 28)
  BOOST_CHECK_THROW(md.material_raster_image(99), Exception);
  BOOST_CHECK_THROW(md.material_dif(0, 0, 1, 5, 99), Exception);
  // Class ids outside what the threshold arrays cover are an error
  blitz::Array<double, 1> pshort(2), sshort(2);
  blitz::Array<int, 1> prshort(2);
  pshort = 1000, 1000;
  sshort = 100, 100;
  prshort = 2, 1;
  BOOST_CHECK_THROW(MaterialDetect(pan, pdif, mul, pshort, sshort, prshort,
                                   "test_out/material_detect.ibis", 50.0),
                    Exception);
}

BOOST_AUTO_TEST_CASE(distance_image_keeps_owner)
{
  // Phase 10 finding 1: the distance images held a reference to the
  // MaterialDetect, so they read a freed object once it was gone (the
  // sanitizer build reports a use after free if this comes back).
  if(!VicarFile::vicar_available())
    return;
  write_material_file("test_out/material_detect.ibis", {1, 2, 3},
                      {150.0, 50.0, 50.0}, {10.0, 10.0, 10.0});
  auto mk = [](const std::array<int, 5>& V) {
    auto r = std::make_shared<MemoryRasterImage>(1, 5);
    for(int j = 0; j < 5; ++j)
      r->write(0, j, V[static_cast<std::size_t>(j)]);
    return r;
  };
  auto mul = std::make_shared<RasterImageMultiBandVariable>();
  mul->add_raster_image(mk({3, 1, 1, 3, 3}));
  mul->add_raster_image(mk({1, 3, 1, 1, 1}));
  auto pan = mk({100, 100, 100, 100, 100});
  auto pdif = mk({2000, 2000, 2000, 2000, 2000});
  blitz::Array<double, 1> pthresh(3), sthresh(3);
  blitz::Array<int, 1> prio(3);
  pthresh = 1000, 1000, 1000;
  sthresh = 100, 100, 100;
  prio = 2, 1, 0;
  std::weak_ptr<MaterialDetect> w;
  std::shared_ptr<RasterImage> closest, one;
  {
    auto md =
        std::make_shared<MaterialDetect>(pan, pdif, mul, pthresh, sthresh, prio,
                                         "test_out/material_detect.ibis", 50.0);
    w = md;
    closest = md->closest_material_raster_image();
    one = md->material_raster_image(1);
  }
  BOOST_CHECK(!w.expired());
  // Pixel 2 is half way between the two groups (see the synthetic test)
  BOOST_CHECK_SMALL(closest->read_double(0, 0, 1, 5)(0, 2) - 500.0, 1e-6);
  BOOST_CHECK_SMALL(one->read_double(0, 0, 1, 5)(0, 1) - 999.9995375, 1e-4);
  closest.reset();
  one.reset();
  BOOST_CHECK(w.expired());
  // Band numbers in the IBIS file are checked against the multispectral
  // image (bands 1 and 2 here)
  {
    IbisFile f("test_out/material_detect_bad.ibis", 1,
               {"FULL", "FULL", "DOUB", "DOUB", "DOUB"});
    f.data<VicarFull>(0, 0) = 1;
    f.data<VicarFull>(0, 1) = 5;
    f.data<VicarDouble>(0, 2) = 1;
    f.data<VicarDouble>(0, 3) = 150;
    f.data<VicarDouble>(0, 4) = 10;
  }
  BOOST_CHECK_THROW(MaterialDetect(pan, pdif, mul, pthresh, sthresh, prio,
                                   "test_out/material_detect_bad.ibis", 50.0),
                    Exception);
}

BOOST_AUTO_TEST_CASE(array_sizes)
{
  // Bug hunt finding 186: the class id range came from the largest of
  // the three arrays, so a shorter one was read past its end.
  if(!VicarFile::vicar_available())
    return;
  write_material_file("test_out/material_detect_sizes.ibis", {1, 2},
                      {150.0, 50.0}, {10.0, 10.0});
  auto mk = [] {
    auto r = std::make_shared<MemoryRasterImage>(1, 5);
    for(int j = 0; j < 5; ++j)
      r->write(0, j, j + 1);
    return r;
  };
  auto mul = std::make_shared<RasterImageMultiBandVariable>();
  mul->add_raster_image(mk());
  mul->add_raster_image(mk());
  blitz::Array<double, 1> t2(2), t1(1);
  t2 = 1000, 1000;
  t1 = 1000;
  blitz::Array<int, 1> p2(2), p1(1);
  p2 = 2, 1;
  p1 = 1;
  const std::string f = "test_out/material_detect_sizes.ibis";
  BOOST_CHECK_NO_THROW(MaterialDetect(mk(), mk(), mul, t2, t2, p2, f, 50.0));
  BOOST_CHECK_THROW(MaterialDetect(mk(), mk(), mul, t2, t2, p1, f, 50.0),
                    Exception);
  BOOST_CHECK_THROW(MaterialDetect(mk(), mk(), mul, t1, t2, p2, f, 50.0),
                    Exception);
  BOOST_CHECK_THROW(MaterialDetect(mk(), mk(), mul, t2, t1, p2, f, 50.0),
                    Exception);
}

BOOST_AUTO_TEST_SUITE_END()
