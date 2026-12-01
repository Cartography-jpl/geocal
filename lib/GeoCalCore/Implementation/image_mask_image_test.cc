#include "unit_test_support.h"
#include "image_mask_image.h"
#include "memory_raster_image.h"
#include <memory>
#include <sstream>

using namespace GeoCal;
using namespace blitz;

class ImageMaskImageFixture : public GlobalFixture {
public:
  // 10 line x 20 sample image with 1 everywhere, except a few 0 which are the
  // masked values
  ImageMaskImageFixture() : img(new MemoryRasterImage(10, 20, 1))
  {
    img->write(2, 3, 0);
    img->write(5, 15, 0);
    img->write(7, 7, 0);
  }
  std::shared_ptr<MemoryRasterImage> img;
};

BOOST_FIXTURE_TEST_SUITE(image_mask_image, ImageMaskImageFixture)

BOOST_AUTO_TEST_CASE(mask_inside)
{
  ImageMaskImage m(img);
  BOOST_CHECK_EQUAL(m.masked_value(), 0);
  BOOST_CHECK(m.outside_handling() == ImageMaskImage::OUTSIDE_MASKED);
  BOOST_CHECK(m.mask(2, 3));
  BOOST_CHECK(m.mask(5, 15));
  BOOST_CHECK(m.mask(7, 7));
  BOOST_CHECK(!m.mask(2, 4));
  BOOST_CHECK(!m.mask(3, 3));
  BOOST_CHECK(!m.mask(0, 0));
  BOOST_CHECK(!m.mask(9, 19));
  BOOST_CHECK_EQUAL(&m.raster_image(), img.get());
  BOOST_CHECK(m.raster_image_ptr() == img);
  // A different masked value
  ImageMaskImage m1(img, 1);
  BOOST_CHECK(!m1.mask(2, 3));
  BOOST_CHECK(m1.mask(2, 4));
  BOOST_CHECK_EQUAL(m1.masked_value(), 1);
}

BOOST_AUTO_TEST_CASE(mask_outside)
{
  ImageMaskImage masked(img, 0, ImageMaskImage::OUTSIDE_MASKED);
  ImageMaskImage not_masked(img, 0, ImageMaskImage::OUTSIDE_NOT_MASKED);
  ImageMaskImage err(img, 0, ImageMaskImage::OUTSIDE_ERROR);
  for(int ln : {-1, 10})
    for(int smp : {0, 5}) {
      BOOST_CHECK(masked.mask(ln, smp));
      BOOST_CHECK(!not_masked.mask(ln, smp));
      BOOST_CHECK_THROW(err.mask(ln, smp), Exception);
    }
  for(int smp : {-1, 20}) {
    BOOST_CHECK(masked.mask(0, smp));
    BOOST_CHECK(!not_masked.mask(0, smp));
    BOOST_CHECK_THROW(err.mask(0, smp), Exception);
  }
  // Inside is fine for all of them
  BOOST_CHECK(!err.mask(0, 0));
  BOOST_CHECK(err.mask(2, 3));
  BOOST_CHECK(!not_masked.mask(9, 19));
  BOOST_CHECK(!masked.mask(9, 19));
}

BOOST_AUTO_TEST_CASE(area_any_masked)
{
  ImageMaskImage m(img);
  // Area covering a masked point
  BOOST_CHECK(m.area_any_masked(1, 2, 3, 3));
  BOOST_CHECK(m.area_any_masked(2, 3, 1, 1));
  // Area not covering a masked point. The masked points are at 2,3, 5,15, 7,7
  BOOST_CHECK(!m.area_any_masked(0, 0, 2, 2));
  BOOST_CHECK(!m.area_any_masked(3, 3, 2, 2));
  // Area on the edge of the masked point (area is Number_line x Number_sample
  // starting at Line, Sample, so does not include Line + Number_line)
  BOOST_CHECK(!m.area_any_masked(0, 0, 2, 3));
  BOOST_CHECK(!m.area_any_masked(3, 4, 2, 2));
  BOOST_CHECK(m.area_any_masked(0, 0, 3, 4));
  // Outside the image
  ImageMaskImage masked(img, 0, ImageMaskImage::OUTSIDE_MASKED);
  ImageMaskImage not_masked(img, 0, ImageMaskImage::OUTSIDE_NOT_MASKED);
  ImageMaskImage err(img, 0, ImageMaskImage::OUTSIDE_ERROR);
  BOOST_CHECK(masked.area_any_masked(-1, 0, 2, 2));
  BOOST_CHECK(masked.area_any_masked(8, 18, 5, 5));
  BOOST_CHECK(!not_masked.area_any_masked(-1, 0, 2, 2));
  BOOST_CHECK_THROW(err.area_any_masked(-1, 0, 2, 2), Exception);
  BOOST_CHECK_THROW(err.area_any_masked(0, -1, 2, 2), Exception);
  BOOST_CHECK_THROW(err.area_any_masked(8, 18, 5, 5), Exception);
}

// An area that ends exactly at the edge of the image is inside the image.
BOOST_AUTO_TEST_CASE(area_any_masked_at_last_line_and_sample)
{
  ImageMaskImage err(img, 0, ImageMaskImage::OUTSIDE_ERROR);
  // Rows 8 and 9 and samples 18 and 19 are the last 2 of the image, and are
  // not masked
  BOOST_CHECK(!err.area_any_masked(8, 0, 2, 2));
  BOOST_CHECK(!err.area_any_masked(0, 18, 2, 2));
  BOOST_CHECK(!err.area_any_masked(8, 18, 2, 2));
  // One past the edge is still outside
  BOOST_CHECK_THROW(err.area_any_masked(8, 18, 3, 2), Exception);
  BOOST_CHECK_THROW(err.area_any_masked(8, 18, 2, 3), Exception);
}

BOOST_AUTO_TEST_CASE(unmasked_bounding_box)
{
  // Everything is unmasked (nonzero) except the 3 points, so the bounding
  // box is the whole image.
  ImageMaskImage m(img);
  int minl, mins, nl, ns;
  m.unmasked_bounding_box(minl, mins, nl, ns);
  BOOST_CHECK_EQUAL(minl, 0);
  BOOST_CHECK_EQUAL(mins, 0);
  BOOST_CHECK_EQUAL(nl, 10);
  BOOST_CHECK_EQUAL(ns, 20);
  // Image that is masked (0) except for a block
  std::shared_ptr<MemoryRasterImage> img2 =
      std::make_shared<MemoryRasterImage>(10, 20, 0);
  img2->write(3, 4, 1);
  img2->write(6, 9, 1);
  img2->write(5, 4, 1);
  ImageMaskImage m2(img2);
  m2.unmasked_bounding_box(minl, mins, nl, ns);
  BOOST_CHECK_EQUAL(minl, 3);
  BOOST_CHECK_EQUAL(mins, 4);
  BOOST_CHECK_EQUAL(nl, 4);
  BOOST_CHECK_EQUAL(ns, 6);
  // Nothing unmasked: empty bounding box
  std::shared_ptr<MemoryRasterImage> img3 =
      std::make_shared<MemoryRasterImage>(4, 4, 0);
  ImageMaskImage m3(img3);
  m3.unmasked_bounding_box(minl, mins, nl, ns);
  BOOST_CHECK_EQUAL(nl, 0);
  BOOST_CHECK_EQUAL(ns, 0);
}

BOOST_AUTO_TEST_CASE(print)
{
  ImageMaskImage m(img);
  std::ostringstream os;
  os << m;
  BOOST_CHECK(os.str().contains("Image Mask image"));
  BOOST_CHECK(os.str().contains("Mask value: 0"));
}

BOOST_AUTO_TEST_CASE(area_any_masked_empty)
{
  // Bug hunt finding 33: an area with no lines (and some samples) was a
  // segmentation fault (blitz::any of an empty read).
  ImageMaskImage m(img);
  BOOST_CHECK(!m.area_any_masked(2, 3, 0, 1));
  BOOST_CHECK(!m.area_any_masked(2, 3, 1, 0));
  BOOST_CHECK(!m.area_any_masked(0, 0, 0, 0));
  BOOST_CHECK(m.area_any_masked(2, 3, 1, 1));
  BOOST_CHECK_THROW(m.area_any_masked(2, 3, -1, 1), Exception);
  BOOST_CHECK_THROW(m.area_any_masked(2, 3, 1, -1), Exception);
}

BOOST_AUTO_TEST_SUITE_END()
