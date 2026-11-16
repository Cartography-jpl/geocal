#include <memory>
#include "unit_test_support.h"
#include "doughnut_average.h"
#include "memory_raster_image.h"
#include "vicar_lite_file.h"
using namespace GeoCal;
using namespace blitz;

BOOST_FIXTURE_TEST_SUITE(doughnut_average, GlobalFixture)

// Full, slower calculation of doughnut average.
double calc(const RasterImage& Ri, int ln, int smp)
{
  int cnt = 0;
  double sum = 0;
  const int whs = (11 - 1) / 2;
  const int dhs = (5 - 1) / 2;
  for(int i = ln - whs; i <= ln + whs; ++i)
    for(int j = smp - whs; j <= smp + whs; ++j)
      if(i >= 0 && i < Ri.number_line() && j >= 0 && j < Ri.number_sample() &&
         !(i >= ln - dhs && i <= ln + dhs && j >= smp - dhs && j <= smp + dhs))
        if(Ri(i, j) != 0) {
          cnt += 1;
          sum += Ri(i, j);
        }
  return sum / cnt;
}
BOOST_AUTO_TEST_CASE(basic)
{
  std::shared_ptr<MemoryRasterImage> mi =
      std::make_shared<MemoryRasterImage>(100, 200);
  int val = 0;
  for(int i = 0; i < mi->number_line(); ++i)
    for(int j = 0; j < mi->number_sample(); ++j)
      mi->write(i, j, ++val);
  std::shared_ptr<RasterImageMultiBandVariable> mb =
      std::make_shared<RasterImageMultiBandVariable>();
  mb->add_raster_image(mi);
  DoughnutAverage davg(mb, 11, 5);
  BOOST_CHECK_EQUAL(davg.window_size(), 11);
  BOOST_CHECK_EQUAL(davg.doughnut_size(), 5);
  // Compare to explicit calculation.
  Array<double, 3> dall = davg.read_double(0, 0, 100, 200);
  for(int i = 0; i < dall.cols(); ++i)
    for(int j = 0; j < dall.depth(); ++j)
      BOOST_CHECK_CLOSE(dall(0, i, j), calc(*mi, i, j), 1e-8);

  // Check proper handling of subsetting
  Range ra(Range::all());
  Array<double, 3> d1 = davg.read_double(10, 15, 20, 25);
  BOOST_CHECK_MATRIX_CLOSE(d1, dall(ra, Range(10, 29), Range(15, 39)));
  // Check processing near edges
  Array<double, 3> d2 = davg.read_double(0, 0, 20, 25);
  BOOST_CHECK_MATRIX_CLOSE(d2, dall(ra, Range(0, 19), Range(0, 24)));
  Array<double, 3> d3 = davg.read_double(80, 0, 20, 25);
  BOOST_CHECK_MATRIX_CLOSE(d3, dall(ra, Range(80, 99), Range(0, 24)));
  Array<double, 3> d4 = davg.read_double(0, 175, 20, 25);
  BOOST_CHECK_MATRIX_CLOSE(d4, dall(ra, Range(0, 19), Range(175, 199)));
}
// Compare with test data from a previous Shiva run.
BOOST_AUTO_TEST_CASE(constructor_and_errors)
{
  std::shared_ptr<MemoryRasterImage> mi =
      std::make_shared<MemoryRasterImage>(20, 20, 10);
  std::shared_ptr<RasterImageMultiBandVariable> mb =
      std::make_shared<RasterImageMultiBandVariable>();
  mb->add_raster_image(mi);
  BOOST_CHECK_THROW(DoughnutAverage(mb, 10, 5), Exception);
  BOOST_CHECK_THROW(DoughnutAverage(mb, 11, 4), Exception);
  BOOST_CHECK_THROW(DoughnutAverage(mb, 11, 11), Exception);
  BOOST_CHECK_THROW(DoughnutAverage(mb, 5, 7), Exception);
  BOOST_CHECK_THROW(DoughnutAverage(mb, -3, 1), Exception);
  DoughnutAverage d(mb, 11, 5, false);
  BOOST_CHECK(!d.allow_gore());
  BOOST_CHECK(d.underlying_image() == mb);
  BOOST_CHECK_EQUAL(d.print_to_string(), "DoughnutAverage");
  DoughnutAverage d2(mb);
  BOOST_CHECK(d2.allow_gore());
  BOOST_CHECK_EQUAL(d2.window_size(), 11);
  BOOST_CHECK_EQUAL(d2.doughnut_size(), 5);
  // cvdnorm needs exactly 2 bands, and band is range checked
  BOOST_CHECK_THROW(d.cvdnorm(1, 0, 0, 5, 5), Exception);
  BOOST_CHECK_THROW(d.cvdnorm(0, 0, 0, 5, 5), Exception);
  BOOST_CHECK_THROW(d.cvdnorm(3, 0, 0, 5, 5), Exception);
}

BOOST_AUTO_TEST_CASE(gore_handling)
{
  // Image of all 10, with a block of gore (0) in one place, and a pixel
  // with 0 in only one band. The average of constant data with some points
  // left out is still 10, so we can easily tell what is zero and what is not.
  const int n = 40;
  std::shared_ptr<MemoryRasterImage> b1 =
      std::make_shared<MemoryRasterImage>(n, n, 10);
  std::shared_ptr<MemoryRasterImage> b2 =
      std::make_shared<MemoryRasterImage>(n, n, 10);
  for(int i = 20; i < 24; ++i)
    for(int j = 20; j < 24; ++j) {
      b1->write(i, j, 0);
      b2->write(i, j, 0);
    }
  b2->write(5, 5, 0); // Gore in just one band
  std::shared_ptr<RasterImageMultiBandVariable> mb =
      std::make_shared<RasterImageMultiBandVariable>();
  mb->add_raster_image(b1);
  mb->add_raster_image(b2);
  DoughnutAverage allow(mb, 11, 5, true);
  DoughnutAverage noallow(mb, 11, 5, false);
  Array<double, 3> a = allow.read_double(0, 0, n, n);
  Array<double, 3> na = noallow.read_double(0, 0, n, n);
  // Center is gore: 0 in both cases, and in all bands
  for(int i = 20; i < 24; ++i)
    for(int j = 20; j < 24; ++j)
      for(int b = 0; b < 2; ++b) {
        BOOST_CHECK_EQUAL(a(b, i, j), 0.0);
        BOOST_CHECK_EQUAL(na(b, i, j), 0.0);
      }
  // Gore in one band makes the pixel 0 in all bands
  BOOST_CHECK_EQUAL(a(0, 5, 5), 0.0);
  BOOST_CHECK_EQUAL(a(1, 5, 5), 0.0);
  // Far from the gore, the average is the constant
  BOOST_CHECK_CLOSE(a(0, 35, 35), 10.0, 1e-8);
  // A pixel with gore in the outer part of its window (but not in the
  // doughnut or center): allowed it just leaves out the gore so we still
  // get 10, otherwise it is 0. Pixel (28, 28) has window 23 to 33, and
  // the gore is at 20-23, with 23 in the window's corner, outside the
  // doughnut (26 to 30).
  BOOST_CHECK_CLOSE(a(0, 28, 28), 10.0, 1e-8);
  BOOST_CHECK_EQUAL(na(0, 28, 28), 0.0);
  // Gore completely inside the doughnut doesn't zero the center, and is
  // just not part of the average. Pixel (22, 27) has its doughnut cover
  // the gore columns, center is not gore.
  BOOST_CHECK_CLOSE(a(0, 22, 27), 10.0, 1e-8);
  // A window that has no valid points outside the doughnut gives 0: for
  // the center pixel of a tiny image the window minus doughnut is entirely
  // outside the image. Other pixels see some of the data.
  std::shared_ptr<MemoryRasterImage> small =
      std::make_shared<MemoryRasterImage>(3, 3, 10);
  std::shared_ptr<RasterImageMultiBandVariable> mbs =
      std::make_shared<RasterImageMultiBandVariable>();
  mbs->add_raster_image(small);
  DoughnutAverage ds(mbs, 5, 3);
  Array<double, 3> as = ds.read_double(0, 0, 3, 3);
  BOOST_CHECK_EQUAL(as(0, 1, 1), 0.0);
  BOOST_CHECK_CLOSE(as(0, 0, 0), 10.0, 1e-8);
  BOOST_CHECK_CLOSE(as(0, 2, 1), 10.0, 1e-8);
}

// With Allow_gore false a value is set to 0 if any value of the image in
// the window is 0. This used to test the whole tile of input data,
// including the zero padding outside the image, so it zeroed every pixel
// in any tile that touched an image edge or any gore.
BOOST_AUTO_TEST_CASE(no_gore_is_window_based)
{
  const int n = 40;
  std::shared_ptr<MemoryRasterImage> b1 =
      std::make_shared<MemoryRasterImage>(n, n, 10);
  for(int i = 20; i < 24; ++i)
    for(int j = 20; j < 24; ++j)
      b1->write(i, j, 0);
  std::shared_ptr<RasterImageMultiBandVariable> mb =
      std::make_shared<RasterImageMultiBandVariable>();
  mb->add_raster_image(b1);
  DoughnutAverage noallow(mb, 11, 5, false);
  Array<double, 3> na = noallow.read_double(0, 0, n, n);
  // Window around (35, 35) and (5, 5) has no gore (window is 11 wide)
  BOOST_CHECK_CLOSE(na(0, 35, 35), 10.0, 1e-8);
  BOOST_CHECK_CLOSE(na(0, 5, 5), 10.0, 1e-8);
  // Next to the image edge, the window goes past it. That isn't gore.
  BOOST_CHECK_CLOSE(na(0, 0, 0), 10.0, 1e-8);
  BOOST_CHECK_CLOSE(na(0, 39, 2), 10.0, 1e-8);
  // The window of (14, 14) is 9 to 19, just missing the gore at 20; that
  // of (15, 15) has it in the corner.
  BOOST_CHECK_CLOSE(na(0, 14, 14), 10.0, 1e-8);
  BOOST_CHECK_EQUAL(na(0, 15, 15), 0.0);
  // The same reading the image in small tiles, where the windows cross
  // the tile edges.
  DoughnutAverage noallow_tile(mb, 11, 5, false, 7, 9);
  Array<double, 3> nat = noallow_tile.read_double(0, 0, n, n);
  BOOST_CHECK_MATRIX_CLOSE(nat, na);
}

BOOST_AUTO_TEST_CASE(shiva)
{
  std::shared_ptr<RasterImageMultiBandVariable> mb =
      std::make_shared<RasterImageMultiBandVariable>();
  mb->add_raster_image(std::shared_ptr<RasterImage>(
      new VicarLiteRasterImage(shiva_test_data_dir() + "pre_pan_sub.img")));
  mb->add_raster_image(std::shared_ptr<RasterImage>(
      new VicarLiteRasterImage(shiva_test_data_dir() + "post_pan_sub.img")));
  std::shared_ptr<DoughnutAverage> davg(new DoughnutAverage(mb, 11, 5));
  VicarLiteRasterImage cvd_expect(shiva_test_data_dir() + "cvdnorm_sub.img");
  // Expect edges to be different because we aren't calculating
  // outside the window. So only compare middle part of image.
  int ls = 6;
  int ss = 6;
  int nl = cvd_expect.number_line() - 12;
  int ns = cvd_expect.number_sample() - 12;
  // Round off allows us to have up to a difference of 1.
  BOOST_CHECK(max(abs(cvd_expect.read_double(ls, ss, nl, ns) -
                      davg->cvdnorm(1, ls, ss, nl, ns))) < 1.01);

  VicarLiteRasterImage pandif_expect(shiva_test_data_dir() + "pandif_sub.img");
  // Note, we removed the abs after shiva. Add back in here so we can
  // do comparison.
  BOOST_CHECK(max(abs(pandif_expect.read_double(ls, ss, nl, ns) -
                      abs(davg->pandif(ls, ss, nl, ns)))) < 1.01);
  std::shared_ptr<RasterImage> cvdnorm_img(new RasterImageWrapCvdNorm(davg, 1));
  std::shared_ptr<RasterImage> pandif_img(new RasterImageWrapPandif(davg));
  BOOST_CHECK(max(abs(cvd_expect.read(ls, ss, nl, ns) -
                      cvdnorm_img->read(ls, ss, nl, ns))) <= 2);
  BOOST_CHECK(max(abs(pandif_expect.read(ls, ss, nl, ns) -
                      abs(pandif_img->read(ls, ss, nl, ns)))) <= 2);
}

BOOST_AUTO_TEST_CASE(serialization_doughnut_average)
{
  if(!have_serialize_supported())
    return;
  std::shared_ptr<RasterImageMultiBandVariable> mb =
      std::make_shared<RasterImageMultiBandVariable>();
  mb->add_raster_image(std::shared_ptr<RasterImage>(
      new VicarLiteRasterImage(shiva_test_data_dir() + "pre_pan_sub.img")));
  mb->add_raster_image(std::shared_ptr<RasterImage>(
      new VicarLiteRasterImage(shiva_test_data_dir() + "post_pan_sub.img")));
  std::shared_ptr<DoughnutAverage> davg(new DoughnutAverage(mb, 11, 5));
  std::string d = serialize_write_string(davg);
  if(false)
    std::cerr << d;
  std::shared_ptr<DoughnutAverage> davgr =
      serialize_read_string<DoughnutAverage>(d);

  VicarLiteRasterImage cvd_expect(shiva_test_data_dir() + "cvdnorm_sub.img");
  // Expect edges to be different because we aren't calculating
  // outside the window. So only compare middle part of image.
  int ls = 6;
  int ss = 6;
  int nl = cvd_expect.number_line() - 12;
  int ns = cvd_expect.number_sample() - 12;
  // Round off allows us to have up to a difference of 1.
  BOOST_CHECK(max(abs(cvd_expect.read_double(ls, ss, nl, ns) -
                      davgr->cvdnorm(1, ls, ss, nl, ns))) < 1.01);

  VicarLiteRasterImage pandif_expect(shiva_test_data_dir() + "pandif_sub.img");
  // Note, we removed the abs after shiva. Add back in here so we can
  // do comparison.
  BOOST_CHECK(max(abs(pandif_expect.read_double(ls, ss, nl, ns) -
                      abs(davgr->pandif(ls, ss, nl, ns)))) < 1.01);
  std::shared_ptr<RasterImage> cvdnorm_img(
      new RasterImageWrapCvdNorm(davgr, 1));
  std::shared_ptr<RasterImage> pandif_img(new RasterImageWrapPandif(davgr));
  BOOST_CHECK(max(abs(cvd_expect.read(ls, ss, nl, ns) -
                      cvdnorm_img->read(ls, ss, nl, ns))) <= 2);
  BOOST_CHECK(max(abs(pandif_expect.read(ls, ss, nl, ns) -
                      abs(pandif_img->read(ls, ss, nl, ns)))) <= 2);
}

BOOST_AUTO_TEST_CASE(serialization_cvdnorm)
{
  if(!have_serialize_supported())
    return;
  std::shared_ptr<RasterImageMultiBandVariable> mb =
      std::make_shared<RasterImageMultiBandVariable>();
  mb->add_raster_image(std::shared_ptr<RasterImage>(
      new VicarLiteRasterImage(shiva_test_data_dir() + "pre_pan_sub.img")));
  mb->add_raster_image(std::shared_ptr<RasterImage>(
      new VicarLiteRasterImage(shiva_test_data_dir() + "post_pan_sub.img")));
  std::shared_ptr<DoughnutAverage> davg(new DoughnutAverage(mb, 11, 5));
  std::shared_ptr<RasterImage> cvdnorm_img(new RasterImageWrapCvdNorm(davg, 1));
  std::string d = serialize_write_string(cvdnorm_img);
  if(false)
    std::cerr << d;
  std::shared_ptr<RasterImage> cvdnorm_imgr =
      serialize_read_string<RasterImage>(d);

  VicarLiteRasterImage cvd_expect(shiva_test_data_dir() + "cvdnorm_sub.img");
  // Expect edges to be different because we aren't calculating
  // outside the window. So only compare middle part of image.
  int ls = 6;
  int ss = 6;
  int nl = cvd_expect.number_line() - 12;
  int ns = cvd_expect.number_sample() - 12;

  BOOST_CHECK(max(abs(cvd_expect.read(ls, ss, nl, ns) -
                      cvdnorm_imgr->read(ls, ss, nl, ns))) <= 2);
}

BOOST_AUTO_TEST_CASE(serialization_pandif)
{
  if(!have_serialize_supported())
    return;
  std::shared_ptr<RasterImageMultiBandVariable> mb =
      std::make_shared<RasterImageMultiBandVariable>();
  mb->add_raster_image(std::shared_ptr<RasterImage>(
      new VicarLiteRasterImage(shiva_test_data_dir() + "pre_pan_sub.img")));
  mb->add_raster_image(std::shared_ptr<RasterImage>(
      new VicarLiteRasterImage(shiva_test_data_dir() + "post_pan_sub.img")));
  std::shared_ptr<DoughnutAverage> davg(new DoughnutAverage(mb, 11, 5));
  std::shared_ptr<RasterImage> pandif_img(new RasterImageWrapPandif(davg));
  std::string d = serialize_write_string(pandif_img);
  if(false)
    std::cerr << d;
  std::shared_ptr<RasterImage> pandif_imgr =
      serialize_read_string<RasterImage>(d);

  VicarLiteRasterImage pandif_expect(shiva_test_data_dir() + "pandif_sub.img");
  // Expect edges to be different because we aren't calculating
  // outside the window. So only compare middle part of image.
  int ls = 6;
  int ss = 6;
  int nl = pandif_expect.number_line() - 12;
  int ns = pandif_expect.number_sample() - 12;

  BOOST_CHECK(max(abs(pandif_expect.read(ls, ss, nl, ns) -
                      abs(pandif_imgr->read(ls, ss, nl, ns)))) <= 2);
}

BOOST_AUTO_TEST_SUITE_END()
