#include "unit_test_support.h"
#include "image_mask.h"
#include "geodetic.h"

using namespace GeoCal;

BOOST_FIXTURE_TEST_SUITE(image_mask, GlobalFixture)

class EmptyMask : public ImageMask {
public:
  EmptyMask() = default;
  ~EmptyMask() override = default;
  bool mask([[maybe_unused]] int Line,
            [[maybe_unused]] int Sample) const override
  {
    return false;
  }
  bool area_any_masked([[maybe_unused]] int Line, [[maybe_unused]] int Sample,
                       [[maybe_unused]] int Number_line,
                       [[maybe_unused]] int Number_sample) const override
  {
    return false;
  }
  void print(std::ostream& Os) const override { Os << "Empty mask\n"; }
};
class AlwaysMask : public ImageMask {
public:
  AlwaysMask() = default;
  ~AlwaysMask() override = default;
  bool mask([[maybe_unused]] int Line,
            [[maybe_unused]] int Sample) const override
  {
    return true;
  }
  bool area_any_masked([[maybe_unused]] int Line, [[maybe_unused]] int Sample,
                       [[maybe_unused]] int Number_line,
                       [[maybe_unused]] int Number_sample) const override
  {
    return true;
  }
  void print(std::ostream& Os) const override { Os << "Always mask\n"; }
};

// Masks just the one pixel (5, 7)
class PixelMask : public ImageMask {
public:
  bool mask(int Line, int Sample) const override
  {
    return Line == 5 && Sample == 7;
  }
  void print(std::ostream& Os) const override { Os << "Pixel mask\n"; }
};

BOOST_AUTO_TEST_CASE(offset_image_mask)
{
  // An offset mask is the original moved by the offsets: pixel (5, 7)
  // of the original is (5 + 2, 7 + 3) here. mask() used to use the
  // sample offset as the sample.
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
  BOOST_CHECK_EQUAL(cmask.print_to_string(),
                    "CombinedImageMask: \n  Mask 1:\nEmpty mask\n");
  cmask.mask_list.push_back(always);
  BOOST_CHECK(cmask.mask(10, 20));
  BOOST_CHECK(cmask.area_any_masked(10, 20, 100, 100));
  BOOST_CHECK_EQUAL(
      cmask.print_to_string(),
      "CombinedImageMask: \n  Mask 1:\nEmpty mask\n  Mask 2:\nAlways mask\n");
}

BOOST_AUTO_TEST_SUITE_END()
