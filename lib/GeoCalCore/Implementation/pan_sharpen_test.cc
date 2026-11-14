#include "unit_test_support.h"
#include "pan_sharpen.h"
#include "gdal_raster_image.h"
#include "gdal_multi_band.h"
#include "sub_raster_image.h"
#include "simple_dem.h"
#include "memory_raster_image.h"
#include "raster_image_multi_band_variable.h"
#include <sstream>

using namespace GeoCal;
using namespace blitz;

BOOST_FIXTURE_TEST_SUITE(pan_sharpen, GlobalFixture)

BOOST_AUTO_TEST_CASE(basic)
{
  // We need to subset this data and store in test area.
  boost::shared_ptr<RasterImage> pan(
      new GdalRasterImage(test_data_dir() + "pan.tif"));
  boost::shared_ptr<RasterImageMultiBand> mul(
      new GdalMultiBand(test_data_dir() + "mul.tif"));
  PanSharpen ps(pan, mul, false, false);

  // Check that the various raster image objects we will be using are
  // the same size and overlap on the ground.

  BOOST_CHECK_EQUAL(ps.psmooth->number_line(), ps.pansub->number_line());
  BOOST_CHECK_EQUAL(ps.psmooth->number_sample(), ps.pansub->number_sample());
  BOOST_CHECK_EQUAL(ps.mag->number_band(), mul->number_band());
  for(int i = 0; i < ps.mag->number_band(); ++i) {
    BOOST_CHECK_EQUAL(ps.psmooth->number_line(),
                      ps.mag->raster_image(i).number_line());
    BOOST_CHECK_EQUAL(ps.psmooth->number_sample(),
                      ps.mag->raster_image(i).number_sample());
  }
  SimpleDem d;
  ImageCoordinate ulc(-0.5, -0.5);
  ImageCoordinate lrc(ps.psmooth->number_line() - 0.5,
                      ps.psmooth->number_sample() - 0.5);
  BOOST_CHECK(GeoCal::distance(*ps.psmooth->rpc().ground_coordinate(ulc, d),
                               *ps.pansub->rpc().ground_coordinate(ulc, d)) <
              0.2);
  BOOST_CHECK(GeoCal::distance(*ps.psmooth->rpc().ground_coordinate(lrc, d),
                               *ps.pansub->rpc().ground_coordinate(lrc, d)) <
              0.2);
  for(int i = 0; i < ps.mag->number_band(); ++i) {
    BOOST_CHECK(GeoCal::distance(
                    *ps.psmooth->rpc().ground_coordinate(ulc, d),
                    *ps.mag->raster_image(i).rpc().ground_coordinate(ulc, d)) <
                0.2);
    BOOST_CHECK(GeoCal::distance(
                    *ps.psmooth->rpc().ground_coordinate(lrc, d),
                    *ps.mag->raster_image(i).rpc().ground_coordinate(lrc, d)) <
                0.2);
  }

  // Check set up of ps itself.
  BOOST_CHECK_EQUAL(ps.number_band(), mul->number_band());
  for(int i = 0; i < ps.mag->number_band(); ++i) {
    BOOST_CHECK_EQUAL(ps.raster_image(i).number_line(),
                      ps.psmooth->number_line());
    BOOST_CHECK_EQUAL(ps.raster_image(i).number_sample(),
                      ps.psmooth->number_sample());
    BOOST_CHECK(GeoCal::distance(
                    *ps.psmooth->rpc().ground_coordinate(ulc, d),
                    *ps.raster_image(i).rpc().ground_coordinate(ulc, d)) < 0.2);
    BOOST_CHECK(GeoCal::distance(
                    *ps.psmooth->rpc().ground_coordinate(lrc, d),
                    *ps.raster_image(i).rpc().ground_coordinate(lrc, d)) < 0.2);
  }

  BOOST_CHECK_EQUAL(ps.psq_stat.count(),
                    ps.psmooth->number_line() * ps.psmooth->number_sample());
  BOOST_CHECK_EQUAL(ps.isq_stat.count(),
                    ps.mulsub->raster_image(0).number_line() *
                        ps.mulsub->raster_image(0).number_sample());

  Array<double, 3> pan_sharp =
      ps.read_double(0, 0, ps.raster_image(0).number_line(),
                     ps.raster_image(0).number_sample());

  // There is no easy way to know what the answer should be, but I've
  // visually analyzed the results and they look good. Check a point
  // just to make sure that nothing has broken due to changes.

  // These changed in GeoCal 2.0 when MagnifyBilinear became centered on the
  // raw pixels (the magnified multispectral data moved by 1.5 pixels).
  BOOST_CHECK_CLOSE(pan_sharp(0, 10, 10), 380.13, 1e-1);
  BOOST_CHECK_CLOSE(pan_sharp(1, 10, 10), 322.34, 1e-1);
  BOOST_CHECK_CLOSE(pan_sharp(2, 10, 10), 322.17, 1e-1);
  BOOST_CHECK_CLOSE(pan_sharp(3, 10, 10), 271.23, 1e-1);
  BOOST_CHECK_CLOSE(pan_sharp(4, 10, 10), 166.01, 1e-1);
  BOOST_CHECK_CLOSE(pan_sharp(5, 10, 10), 246.62, 1e-1);
  BOOST_CHECK_CLOSE(pan_sharp(6, 10, 10), 193.62, 1e-1);
  BOOST_CHECK_CLOSE(pan_sharp(7, 10, 10), 203.74, 1e-1);
}

BOOST_AUTO_TEST_CASE(missing_geometry)
{
  // Neither RPC nor map info, so we can't relate the images
  boost::shared_ptr<RasterImage> pan(new MemoryRasterImage(20, 20));
  boost::shared_ptr<RasterImage> mul0(new MemoryRasterImage(10, 10));
  std::vector<boost::shared_ptr<RasterImage>> bands;
  bands.push_back(mul0);
  boost::shared_ptr<RasterImageMultiBand> mul(
      new RasterImageMultiBandVariable(bands));
  BOOST_CHECK_THROW(PanSharpen(pan, mul, false, false), Exception);
  BOOST_CHECK_THROW(PanSharpen(pan, mul, true, false), Exception);
}

BOOST_AUTO_TEST_CASE(log_progress)
{
  // Same as the basic test, but with progress logging on. The log goes to
  // stdout; capture it, and check we got the statistics messages and the
  // same answer.
  boost::shared_ptr<RasterImage> pan(
      new GdalRasterImage(test_data_dir() + "pan.tif"));
  boost::shared_ptr<RasterImageMultiBand> mul(
      new GdalMultiBand(test_data_dir() + "mul.tif"));
  std::ostringstream captured;
  std::streambuf* old = std::cout.rdbuf(captured.rdbuf());
  try {
    PanSharpen ps(pan, mul, false, true);
    std::cout.rdbuf(old);
    Array<double, 3> pan_sharp = ps.read_double(0, 0, 20, 20);
    BOOST_CHECK_CLOSE(pan_sharp(0, 10, 10), 380.13, 1e-1);
  } catch(...) {
    std::cout.rdbuf(old);
    throw;
  }
  BOOST_CHECK(
      captured.str().contains("Calculating statistics on multispectral"));
  BOOST_CHECK(captured.str().contains("Calculating statistics on pan"));
}

BOOST_AUTO_TEST_CASE(timing)
{
  return; // Don't normally run this
  // For timing we depend on a full size image, which is much too
  // large to put into our source tree.
  boost::shared_ptr<RasterImage> pan(
      new GdalRasterImage("/Users/smyth/Cloudy/12MAR_Pan.NTF"));
  boost::shared_ptr<RasterImageMultiBand> mul(
      new GdalMultiBand("/Users/smyth/Cloudy/12MAR.NTF"));
  PanSharpen ps(pan, mul, false, true);
  int count = 0;
  for(RasterImageTileIterator i(ps.raster_image(0)); !i.end(); ++i)
    ++count;
  BOOST_TEST_MESSAGE("Number of tiles: " << count);
  for(RasterImageTileIterator i(ps.raster_image(0)); !i.end(); ++i) {
    Array<double, 3> d(ps.read_double(i.istart(), i.jstart(), i.number_line(),
                                      i.number_sample()));
  }
}

BOOST_AUTO_TEST_SUITE_END()
