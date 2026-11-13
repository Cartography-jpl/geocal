#include "unit_test_support.h"
#include "image_mask.h"
#include "image_mask_image.h"
#include "memory_raster_image.h"
#include "geodetic.h"

using namespace GeoCal;

BOOST_FIXTURE_TEST_SUITE(image_mask, GlobalFixture)

class EmptyMask : public ImageMask {
public:
  EmptyMask() {}
  virtual ~EmptyMask() {}
  virtual bool mask(int Line, int Sample) const {return false;}
  virtual bool area_any_masked(int Line, int Sample, int Number_line,
			       int Number_sample) const
  {return false;}
  virtual void print(std::ostream& Os) const
  {Os << "Empty mask\n";}
};
class AlwaysMask : public ImageMask {
public:
  AlwaysMask() {}
  virtual ~AlwaysMask() {}
  virtual bool mask(int Line, int Sample) const {return true;}
  virtual bool area_any_masked(int Line, int Sample, int Number_line,
			       int Number_sample) const
  {return true;}
  virtual void print(std::ostream& Os) const
  {Os << "Always mask\n";}
};

BOOST_AUTO_TEST_CASE(combine_image_mask)
{
  boost::shared_ptr<ImageMask> empty(new EmptyMask);
  boost::shared_ptr<ImageMask> always(new AlwaysMask);
  CombinedImageMask cmask;
  BOOST_CHECK(!cmask.mask(10, 20));
  BOOST_CHECK(!cmask.area_any_masked(10, 20, 100, 100));
  BOOST_CHECK_EQUAL(cmask.print_to_string(), "Empty CombinedImageMask\n");
  cmask.mask_list.push_back(empty);
  BOOST_CHECK(!cmask.mask(10, 20));
  BOOST_CHECK(!cmask.area_any_masked(10, 20, 100, 100));
  BOOST_CHECK_EQUAL(cmask.print_to_string(), "CombinedImageMask: \n  Mask 1:\nEmpty mask\n");
  cmask.mask_list.push_back(always);
  BOOST_CHECK(cmask.mask(10, 20));
  BOOST_CHECK(cmask.area_any_masked(10, 20, 100, 100));
  BOOST_CHECK_EQUAL(cmask.print_to_string(), "CombinedImageMask: \n  Mask 1:\nEmpty mask\n  Mask 2:\nAlways mask\n");
}

namespace {
// Masks just the one pixel (5, 7)
class PixelMask : public ImageMask {
public:
  virtual bool mask(int Line, int Sample) const
  {
    return Line == 5 && Sample == 7;
  }
  virtual void print(std::ostream& Os) const { Os << "Pixel mask\n"; }
};
}

BOOST_AUTO_TEST_CASE(offset_image_mask)
{
  // An offset mask is the original moved by the offsets: pixel (5, 7)
  // of the original is (5 + 2, 7 + 3) here. mask() used to use the
  // sample offset as the sample (backport of the develop_2_0 fix).
  boost::shared_ptr<ImageMask> pm(new PixelMask);
  OffsetImageMask om(pm, 2, 3);
  BOOST_CHECK(om.mask(7, 10));
  BOOST_CHECK(!om.mask(5, 7));
  BOOST_CHECK(!om.mask(7, 9));
  BOOST_CHECK(!om.mask(6, 10));
  BOOST_CHECK(om.mask_ic(ImageCoordinate(7, 10)));
  BOOST_CHECK(om.area_any_masked(6, 9, 2, 2));
  BOOST_CHECK(!om.area_any_masked(8, 11, 2, 2));
  // A fractional offset: pixel 7 of the original is between 9 and 10
  // here, so both are masked (mask_ic's rule)
  OffsetImageMask omf(pm, 2, 2.5);
  BOOST_CHECK(omf.mask(7, 9));
  BOOST_CHECK(omf.mask(7, 10));
  BOOST_CHECK(!omf.mask(7, 11));
  BOOST_CHECK(!omf.mask(7, 8));
  BOOST_CHECK(omf.area_any_masked(7, 9, 1, 1));
  BOOST_CHECK(!omf.area_any_masked(7, 11, 1, 3));
}

// An area that ends exactly at the edge of the image is inside the image (it
// used to be treated as outside).
BOOST_AUTO_TEST_CASE(image_mask_image_area_at_edge)
{
  boost::shared_ptr<MemoryRasterImage> img(new MemoryRasterImage(10, 20, 1));
  img->write(2, 3, 0);
  ImageMaskImage err(img, 0, ImageMaskImage::OUTSIDE_ERROR);
  BOOST_CHECK(!err.area_any_masked(8, 0, 2, 2));
  BOOST_CHECK(!err.area_any_masked(0, 18, 2, 2));
  BOOST_CHECK(!err.area_any_masked(8, 18, 2, 2));
  BOOST_CHECK(err.area_any_masked(1, 2, 3, 3));
  // One past the edge is still outside
  BOOST_CHECK_THROW(err.area_any_masked(8, 18, 3, 2), Exception);
  BOOST_CHECK_THROW(err.area_any_masked(8, 18, 2, 3), Exception);
}

BOOST_AUTO_TEST_SUITE_END()
