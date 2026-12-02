#include "unit_test_support.h"
#include "memory_raster_image.h"
#include "raster_image_multi_band_variable.h"
#include "memory_multi_band.h"
#include "memory_raster_image_float.h"
#include <memory>

using namespace GeoCal;

BOOST_FIXTURE_TEST_SUITE(memory_raster, GlobalFixture)

BOOST_AUTO_TEST_CASE(memory_raster_image)
{
  MemoryRasterImage im(5, 10);
  BOOST_CHECK_EQUAL(im.number_line(), 5);
  BOOST_CHECK_EQUAL(im.number_sample(), 10);
  int val = 0;
  for(int i = 0; i < im.number_line(); ++i)
    for(int j = 0; j < im.number_sample(); ++j, ++val)
      im.write(i, j, val);
  val = 0;
  for(int i = 0; i < im.number_line(); ++i)
    for(int j = 0; j < im.number_sample(); ++j, ++val)
      BOOST_CHECK_EQUAL(im(i, j), val);
  blitz::Array<int, 2> sub = im.read(1, 4, 2, 5);
  blitz::Array<int, 2> sub2 = im.read(1, 4, 2, 5);
  for(int i = 1; i < 3; ++i)
    for(int j = 4; j < 9; ++j) {
      BOOST_CHECK_EQUAL(im(i, j), sub(i - 1, j - 4));
      BOOST_CHECK_EQUAL(im(i, j), sub2(i - 1, j - 4));
    }
  blitz::Array<double, 2> res = im.interpolate(2.3, 3.4, 2, 3);
  for(int i = 0; i < res.extent(0); ++i)
    for(int j = 0; j < res.extent(1); ++j)
      BOOST_CHECK_CLOSE(res(i, j), im.interpolate(2.3 + i, 3.4 + j), 1e-4);
  MemoryRasterImage im2(im, 2);
  BOOST_CHECK_EQUAL(im2.number_line(), 5);
  BOOST_CHECK_EQUAL(im2.number_sample(), 10);
  val = 0;
  for(int i = 0; i < im2.number_line(); ++i)
    for(int j = 0; j < im2.number_sample(); ++j, ++val)
      BOOST_CHECK_EQUAL(im2(i, j), val);

  MemoryRasterImage im3(5, 10);
  copy(im, im3);
  for(int i = 0; i < im3.number_line(); ++i)
    for(int j = 0; j < im3.number_sample(); ++j, ++val)
      BOOST_CHECK_EQUAL(im3(i, j), im(i, j));
}

BOOST_AUTO_TEST_CASE(memory_map_projected_image)
{
  double ulc_x = 50;
  double ulc_y = 60;
  double x_pixel_res = 0.25;
  double y_pixel_res = -0.50;
  int number_x_pixel = 10;
  int number_y_pixel = 5;
  MapInfo mi(std::shared_ptr<CoordinateConverter>(new GeodeticConverter), ulc_x,
             ulc_y, ulc_x + x_pixel_res * number_x_pixel,
             ulc_y + y_pixel_res * number_y_pixel, number_x_pixel,
             number_y_pixel);
  MemoryRasterImage im(mi);
  BOOST_CHECK_EQUAL(im.number_line(), 5);
  BOOST_CHECK_EQUAL(im.number_sample(), 10);
  int val = 0;
  for(int i = 0; i < im.number_line(); ++i)
    for(int j = 0; j < im.number_sample(); ++j, ++val)
      im.write(i, j, val);
  val = 0;
  for(int i = 0; i < im.number_line(); ++i)
    for(int j = 0; j < im.number_sample(); ++j, ++val)
      BOOST_CHECK_EQUAL(im(i, j), val);
  blitz::Array<int, 2> sub = im.read(1, 4, 2, 5);
  blitz::Array<int, 2> sub2 = im.read(1, 4, 2, 5);
  for(int i = 1; i < 3; ++i)
    for(int j = 4; j < 9; ++j) {
      BOOST_CHECK_EQUAL(im(i, j), sub(i - 1, j - 4));
      BOOST_CHECK_EQUAL(im(i, j), sub2(i - 1, j - 4));
    }
  blitz::Array<double, 2> res = im.interpolate(2.3, 3.4, 2, 3);
  for(int i = 0; i < res.extent(0); ++i)
    for(int j = 0; j < res.extent(1); ++j)
      BOOST_CHECK_CLOSE(res(i, j), im.interpolate(2.3 + i, 3.4 + j), 1e-4);
  std::array<double, 2> ind = im.interpolate_derivative(2.3, 3.4);
  BOOST_CHECK_CLOSE(
      ind[0], (im.interpolate(2.3 + 0.1, 3.4) - im.interpolate(2.3, 3.4)) / 0.1,
      1e-2);
  BOOST_CHECK_CLOSE(
      ind[1], (im.interpolate(2.3, 3.4 + 0.1) - im.interpolate(2.3, 3.4)) / 0.1,
      1e-2);
  Geodetic ptexpect(ulc_y + 1.5 * y_pixel_res, ulc_x + 2.5 * x_pixel_res, 0);
  ImageCoordinate ic_expect(1, 2);
  BOOST_CHECK_EQUAL(im.coordinate(ptexpect), ic_expect);
  BOOST_CHECK(distance(ptexpect, *im.ground_coordinate(ic_expect)) < 1e-4);
  BOOST_CHECK_CLOSE(im.grid_center_line_resolution(), 55693.0, 1.0);
  BOOST_CHECK_CLOSE(im.grid_center_sample_resolution(), 14472.0, 1.0);

  MemoryRasterImage im2(im);
  BOOST_CHECK_EQUAL(im2.number_line(), 5);
  BOOST_CHECK_EQUAL(im2.number_sample(), 10);
  val = 0;
  for(int i = 0; i < im2.number_line(); ++i)
    for(int j = 0; j < im2.number_sample(); ++j, ++val)
      BOOST_CHECK_EQUAL(im2(i, j), val);
  BOOST_CHECK_EQUAL(im2.coordinate(ptexpect), ic_expect);
  BOOST_CHECK(distance(ptexpect, *im2.ground_coordinate(ic_expect)) < 1e-4);

  std::vector<std::shared_ptr<GroundCoordinate>> gp;
  gp.push_back(im.ground_coordinate(ImageCoordinate(2.1, 3.1)));
  gp.push_back(im.ground_coordinate(ImageCoordinate(2 + 1.9, 3 + 3.9)));
  // SubMapProjectedImage im3 = im.cover(gp);
  // BOOST_CHECK_EQUAL(im3.number_line(), 3);
  // BOOST_CHECK_EQUAL(im3.number_sample(), 5);
  // for(int i = 0; i < im3.number_line(); ++i)
  //   for(int j = 0; j < im3.number_sample(); ++j) {
  //     BOOST_CHECK_EQUAL(im3(i, j), im(i + 2, j + 3));
  //     BOOST_CHECK(distance(*im3.ground_coordinate(ImageCoordinate(i, j)),
  //  	          *im.ground_coordinate(ImageCoordinate(i + 2, j + 3))) < 1e-4);
  //   }
}

BOOST_AUTO_TEST_CASE(negative_size)
{
  // A negative size used to make a blitz array with a negative extent,
  // which crashed. A size of 0 is fine.
  MemoryRasterImage m(10, 10);
  BOOST_CHECK_THROW(m.read(1, 1, -2, -2), Exception);
  BOOST_CHECK_THROW(m.read(1, 1, 2, -1), Exception);
  BOOST_CHECK_THROW(m.read_double(1, 1, -2, 2), Exception);
  BOOST_CHECK_EQUAL(m.read(1, 1, 0, 0).size(), 0);
  BOOST_CHECK_EQUAL(m.read_double(1, 1, 0, 3).size(), 0);
  BOOST_CHECK_THROW(MemoryRasterImage(-5, 10), Exception);
  BOOST_CHECK_THROW(MemoryRasterImage(5, -1, 3), Exception);
  BOOST_CHECK_EQUAL(MemoryRasterImage(0, 0).number_line(), 0);
  std::shared_ptr<RasterImageMultiBandVariable> mb =
      std::make_shared<RasterImageMultiBandVariable>();
  mb->add_raster_image(std::make_shared<MemoryRasterImage>(10, 10));
  BOOST_CHECK_THROW(mb->read(1, 1, -2, 2), Exception);
  BOOST_CHECK_THROW(mb->read_double(1, 1, 2, -2), Exception);
}

BOOST_AUTO_TEST_CASE(serialization)
{
  if(!have_serialize_supported())
    return;
  std::shared_ptr<RasterImage> img(new MemoryRasterImage(5, 10));
  int val = 0;
  for(int i = 0; i < img->number_line(); ++i)
    for(int j = 0; j < img->number_sample(); ++j, ++val)
      img->write(i, j, val);
  std::string d = serialize_write_string(img);
  if(false)
    std::cerr << d;
  std::shared_ptr<RasterImage> imgr = serialize_read_string<RasterImage>(d);
  BOOST_CHECK_EQUAL(imgr->number_line(), 5);
  BOOST_CHECK_EQUAL(imgr->number_sample(), 10);
  val = 0;
  for(int i = 0; i < imgr->number_line(); ++i)
    for(int j = 0; j < imgr->number_sample(); ++j, ++val)
      BOOST_CHECK_EQUAL((*imgr)(i, j), val);
}

BOOST_AUTO_TEST_CASE(memory_multi_band_band_outlives_parent)
{
  // Finding 32: a band of a MemoryMultiBand pointed into the
  // MemoryMultiBand's array, so it read freed memory once the
  // MemoryMultiBand was gone. It shares the array now.
  std::vector<std::shared_ptr<RasterImage>> rlist;
  for(int b = 0; b < 2; ++b) {
    auto m = std::make_shared<MemoryRasterImage>(20, 30);
    for(int i = 0; i < 20; ++i)
      for(int j = 0; j < 30; ++j)
        m->write(i, j, 100 * b + i + j);
    rlist.push_back(m);
  }
  std::shared_ptr<RasterImage> band;
  {
    auto mb =
        std::make_shared<MemoryMultiBand>(RasterImageMultiBandVariable(rlist));
    band = mb->raster_image_ptr(1);
    // The band and the MemoryMultiBand see the same data
    band->write(0, 0, 7);
    BOOST_CHECK_EQUAL(mb->data()(1, 0, 0), 7);
  }
  rlist.clear();
  BOOST_CHECK_EQUAL(band->number_line(), 20);
  BOOST_CHECK_EQUAL(band->number_sample(), 30);
  BOOST_CHECK_EQUAL(band->read(0, 0), 7);
  BOOST_CHECK_EQUAL(band->read(19, 29), 100 + 19 + 29);
}

BOOST_AUTO_TEST_CASE(memory_multi_band_real_source)
{
  // P16 S1: MemoryMultiBand kept every source as int, truncating real
  // values. The storage now follows the source.
  std::vector<std::shared_ptr<RasterImage>> rlist, ilist;
  for(int b = 0; b < 2; ++b) {
    auto m = std::make_shared<MemoryRasterImageFloat>(4, 5);
    m->data() = 1.25 + b;
    rlist.push_back(m);
    ilist.push_back(std::make_shared<MemoryRasterImage>(4, 5, 3));
  }
  MemoryMultiBand mb{RasterImageMultiBandVariable(rlist)};
  BOOST_CHECK(mb.is_real());
  BOOST_CHECK(mb.copy_needs_double());
  BOOST_CHECK_CLOSE(mb.raster_image(1).read_double(2, 3, 1, 1)(0, 0), 2.25,
                    1e-12);
  BOOST_CHECK_CLOSE(mb.data_double()(0, 3, 4), 1.25, 1e-12);
  BOOST_CHECK_THROW(mb.data(), Exception);
  MemoryMultiBand mbi{RasterImageMultiBandVariable(ilist)};
  BOOST_CHECK(!mbi.is_real());
  BOOST_CHECK_EQUAL(mbi.data()(1, 2, 2), 3);
  BOOST_CHECK_CLOSE(mbi.data_double()(1, 2, 2), 3.0, 1e-12);
  if(!have_serialize_supported())
    return;
  auto mbp =
      std::make_shared<MemoryMultiBand>(RasterImageMultiBandVariable(rlist));
  std::shared_ptr<MemoryMultiBand> mbr =
      serialize_read_string<MemoryMultiBand>(serialize_write_string(mbp));
  BOOST_CHECK(mbr->is_real());
  BOOST_CHECK_CLOSE(mbr->raster_image(0).read_double(0, 0, 1, 1)(0, 0), 1.25,
                    1e-12);
}

BOOST_AUTO_TEST_SUITE_END()
