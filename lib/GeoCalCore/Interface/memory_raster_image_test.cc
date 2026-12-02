#include "unit_test_support.h"
#include "memory_raster_image.h"
#include "raster_image_multi_band_variable.h"
#include "memory_multi_band.h"
#include <boost/make_shared.hpp>

using namespace GeoCal;
using namespace blitz;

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
  boost::multi_array<int, 2> sub = im.read_array(1, 4, 2, 5);
  blitz::Array<int, 2> sub2 = im.read(1, 4, 2, 5);
  for(int i = 1; i < 3; ++i) 
    for(int j = 4; j < 9; ++j) {
      BOOST_CHECK_EQUAL(im(i, j), sub[i - 1][j - 4]);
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
  MapInfo mi(boost::shared_ptr<CoordinateConverter>(new GeodeticConverter), 
	     ulc_x, ulc_y, 
	     ulc_x + x_pixel_res * number_x_pixel, 
	     ulc_y + y_pixel_res * number_y_pixel, 
	     number_x_pixel, number_y_pixel);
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
  boost::multi_array<int, 2> sub = im.read_array(1, 4, 2, 5);
  blitz::Array<int, 2> sub2 = im.read(1, 4, 2, 5);
  for(int i = 1; i < 3; ++i) 
    for(int j = 4; j < 9; ++j) {
      BOOST_CHECK_EQUAL(im(i, j), sub[i - 1][j - 4]);
      BOOST_CHECK_EQUAL(im(i, j), sub2(i - 1, j - 4));
    }
  blitz::Array<double, 2> res = im.interpolate(2.3, 3.4, 2, 3);
  for(int i = 0; i < res.extent(0); ++i)
    for(int j = 0; j < res.extent(1); ++j)
      BOOST_CHECK_CLOSE(res(i, j), im.interpolate(2.3 + i, 3.4 + j), 1e-4);
  boost::array<double, 2> ind = im.interpolate_derivative(2.3, 3.4);
  BOOST_CHECK_CLOSE(ind[0], (im.interpolate(2.3 + 0.1, 3.4) - 
			     im.interpolate(2.3, 3.4)) / 0.1, 1e-2);
  BOOST_CHECK_CLOSE(ind[1], (im.interpolate(2.3, 3.4 + 0.1) - 
			     im.interpolate(2.3, 3.4)) / 0.1, 1e-2);
  Geodetic ptexpect(ulc_y + (1.5) * y_pixel_res, ulc_x + 2.5 * x_pixel_res, 0);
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


  std::vector<boost::shared_ptr<GroundCoordinate> > gp;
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
  boost::shared_ptr<RasterImageMultiBandVariable> mb(
      new RasterImageMultiBandVariable);
  mb->add_raster_image(boost::make_shared<MemoryRasterImage>(10, 10));
  BOOST_CHECK_THROW(mb->read(1, 1, -2, 2), Exception);
  BOOST_CHECK_THROW(mb->read_double(1, 1, 2, -2), Exception);
}

BOOST_AUTO_TEST_CASE(serialization)
{
  if(!have_serialize_supported())
    return;
  std::string fname = test_data_dir() + "cib_sample.img";
  boost::shared_ptr<RasterImage> img(new MemoryRasterImage(5, 10));
  int val = 0;
  for(int i = 0; i < img->number_line(); ++i)
    for(int j = 0; j < img->number_sample(); ++j, ++val)
      img->write(i, j, val);
  std::string d = serialize_write_string(img);
  if(false)
    std::cerr << d;
  boost::shared_ptr<RasterImage> imgr = serialize_read_string<RasterImage>(d);
  BOOST_CHECK_EQUAL(imgr->number_line(), 5);
  BOOST_CHECK_EQUAL(imgr->number_sample(), 10);
  val = 0;
  for(int i = 0; i < imgr->number_line(); ++i)
    for(int j = 0; j < imgr->number_sample(); ++j, ++val)
      BOOST_CHECK_EQUAL((*imgr)(i, j), val);
}

BOOST_AUTO_TEST_CASE(write_non_contiguous)
{
  // RasterImage::write of a non contiguous array (e.g. transposed) used
  // to write the original array's memory order rather than the copy.
  MemoryRasterImage im(5, 6);
  Array<int, 2> z(5, 6);
  z = 0;
  im.write(0, 0, z);
  Array<int, 2> b(2, 3);
  for(int i = 0; i < 2; ++i)
    for(int j = 0; j < 3; ++j)
      b(i, j) = 200 + 11 * i + j;
  Array<int, 2> bt(b.transpose(secondDim, firstDim)); // 3 x 2 view
  im.write(0, 0, bt);
  for(int i = 0; i < 3; ++i)
    for(int j = 0; j < 2; ++j)
      BOOST_CHECK_EQUAL(im(i, j), b(j, i));
  Array<double, 2> ad(2, 2);
  ad = 3.0, 4.0, 5.0, 6.0;
  Array<double, 2> adt(ad.transpose(secondDim, firstDim));
  im.write(0, 4, adt);
  BOOST_CHECK_EQUAL(im(0, 4), 3);
  BOOST_CHECK_EQUAL(im(0, 5), 5);
  BOOST_CHECK_EQUAL(im(1, 4), 4);
  BOOST_CHECK_EQUAL(im(1, 5), 6);
}

BOOST_AUTO_TEST_CASE(filled_with_zero)
{
  // These constructors left the pixels uninitialized (backport of the
  // develop_2_0 fix found by the sanitizer build).
  MemoryRasterImage im(7, 8);
  BOOST_CHECK(blitz::all(im.data() == 0));
  MapInfo mi(boost::shared_ptr<CoordinateConverter>(new GeodeticConverter),
	     10, 20, 12, 18, 8, 6);
  MemoryRasterImage im2(mi);
  BOOST_CHECK(blitz::all(im2.data() == 0));
}

// A raster with no MapInfo isn't Geodetic360 (this used to dereference
// null, a segfault from python).
BOOST_AUTO_TEST_CASE(is_geodetic_360_no_map_info)
{
  MemoryRasterImage img(4, 5);
  BOOST_CHECK(!img.has_map_info());
  BOOST_CHECK(!img.is_geodetic_360());
}

BOOST_AUTO_TEST_CASE(memory_multi_band_band_outlives_parent)
{
  // Finding 32: a band of a MemoryMultiBand pointed into the
  // MemoryMultiBand's array, so it read freed memory once the
  // MemoryMultiBand was gone. It shares the array now.
  std::vector<boost::shared_ptr<RasterImage> > rlist;
  for(int b = 0; b < 2; ++b) {
    boost::shared_ptr<MemoryRasterImage> m(new MemoryRasterImage(20, 30));
    for(int i = 0; i < 20; ++i)
      for(int j = 0; j < 30; ++j)
        m->write(i, j, 100 * b + i + j);
    rlist.push_back(m);
  }
  boost::shared_ptr<RasterImage> band;
  {
    boost::shared_ptr<MemoryMultiBand> mb
      (new MemoryMultiBand(RasterImageMultiBandVariable(rlist)));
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

BOOST_AUTO_TEST_SUITE_END()

