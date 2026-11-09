#include "unit_test_support.h"
#include "ground_mask_image.h"
#include "geodetic.h"
#include "memory_raster_image.h"
#include "coordinate_converter.h"
#include "map_info.h"
#include <sstream>
#ifdef FALSE
#include "vicar_lite_file.h"
#endif
using namespace GeoCal;

BOOST_FIXTURE_TEST_SUITE(ground_mask_image, GlobalFixture)

BOOST_AUTO_TEST_CASE(basic_test)
{
  // Don't run this normally, since we don't want to depend on the
  // rather large water mask file in the unit tests. But we do want to
  // test out this functionality at least the first time
#ifdef FALSE
  boost::shared_ptr<RasterImage> lw(new VicarLiteMapProjectedImage(
      "/Users/smyth/AlStuff/world_30as_lwm.img"));
  GroundMaskImage mi(lw);
  // Looking through the data, we find 1000, 10573 is land, with
  // points to the left and below water.
  BOOST_CHECK(!mi.mask(Geodetic(81.6667, -91.8333)));
  BOOST_CHECK(mi.mask(Geodetic(81.6583, -91.8917)));
  BOOST_CHECK(mi.region_masked(Geodetic(81.6583, -91.8917),
                               Geodetic(81.6667, -91.8333)));
#endif
}

namespace {
// 20 x 20 map projected image, 0.1 degree pixels, upper left at longitude 10,
// latitude 50. All 1 except for one masked pixel (value 0) at line 5, sample 5.
boost::shared_ptr<MemoryRasterImage> make_img()
{
  boost::shared_ptr<CoordinateConverter> conv(new GeodeticConverter());
  MapInfo mi(conv, 10, 50, 12, 48, 20, 20);
  boost::shared_ptr<MemoryRasterImage> img(new MemoryRasterImage(mi));
  for(int i = 0; i < 20; ++i)
    for(int j = 0; j < 20; ++j)
      img->write(i, j, 1);
  img->write(5, 5, 0);
  return img;
}
// Point at given image coordinate
Geodetic pt(const MemoryRasterImage& img, double line, double sample)
{
  Geodetic g(*img.ground_coordinate(ImageCoordinate(line, sample)));
  return g;
}
}

BOOST_AUTO_TEST_CASE(mask_and_region)
{
  boost::shared_ptr<MemoryRasterImage> img = make_img();
  GroundMaskImage gm(img);
  BOOST_CHECK_EQUAL(gm.masked_value(), 0);
  BOOST_CHECK(!gm.outside_is_masked());
  BOOST_CHECK(gm.raster_image_ptr() == img);
  BOOST_CHECK_EQUAL(&gm.raster_image(), img.get());
  // The coordinate we make is where we think it is.
  ImageCoordinate ic = img->coordinate(pt(*img, 4.5, 4.5));
  BOOST_CHECK_CLOSE(ic.line, 4.5, 1e-6);
  BOOST_CHECK_CLOSE(ic.sample, 4.5, 1e-6);
  // The mask looks at the pixel that the point is in, and the one to the right,
  // below and diagonal. So any point with floor line and sample in 4..5 sees
  // the masked pixel at 5, 5.
  BOOST_CHECK(gm.mask(pt(*img, 5.5, 5.5)));
  BOOST_CHECK(gm.mask(pt(*img, 4.5, 4.5)));
  BOOST_CHECK(gm.mask(pt(*img, 4.1, 5.9)));
  BOOST_CHECK(gm.mask(pt(*img, 5.9, 4.1)));
  // Further away isn't affected
  BOOST_CHECK(!gm.mask(pt(*img, 3.5, 4.5)));
  BOOST_CHECK(!gm.mask(pt(*img, 4.5, 3.5)));
  BOOST_CHECK(!gm.mask(pt(*img, 6.5, 5.5)));
  BOOST_CHECK(!gm.mask(pt(*img, 5.5, 6.5)));
  BOOST_CHECK(!gm.mask(pt(*img, 10.5, 10.5)));
  // Region is masked if the box, rounded out to whole pixels, has a masked
  // pixel in it. The corners can be in any order.
  BOOST_CHECK(gm.region_masked(pt(*img, 3.2, 3.2), pt(*img, 6.5, 6.5)));
  BOOST_CHECK(gm.region_masked(pt(*img, 6.5, 6.5), pt(*img, 3.2, 3.2)));
  BOOST_CHECK(gm.region_masked(pt(*img, 5.2, 5.2), pt(*img, 5.3, 5.3)));
  BOOST_CHECK(!gm.region_masked(pt(*img, 1.5, 1.5), pt(*img, 3.5, 3.5)));
  BOOST_CHECK(!gm.region_masked(pt(*img, 7.5, 7.5), pt(*img, 15.5, 15.5)));
  BOOST_CHECK(!gm.region_masked(pt(*img, 1.5, 7.5), pt(*img, 3.5, 15.5)));
}

BOOST_AUTO_TEST_CASE(outside_image)
{
  boost::shared_ptr<MemoryRasterImage> img = make_img();
  GroundMaskImage not_masked(img, 0, false);
  GroundMaskImage masked(img, 0, true);
  BOOST_CHECK(masked.outside_is_masked());
  Geodetic out1(55, 11); // North of image
  Geodetic out2(49, 20); // East of image
  Geodetic out3(40, 0);  // Far away
  for(const Geodetic& g : {out1, out2, out3}) {
    BOOST_CHECK(!not_masked.mask(g));
    BOOST_CHECK(masked.mask(g));
  }
  // Regions partly outside are outside
  BOOST_CHECK(!not_masked.region_masked(pt(*img, 1.5, 1.5), out1));
  BOOST_CHECK(masked.region_masked(pt(*img, 1.5, 1.5), out1));
  // The last pixels count as outside (need a pixel after for the 4 neighbors)
  BOOST_CHECK(masked.mask(pt(*img, 19.5, 5.5)));
  BOOST_CHECK(masked.mask(pt(*img, 5.5, 19.5)));
  BOOST_CHECK(!masked.mask(pt(*img, 18.5, 10.5)));
  // A different masked value
  GroundMaskImage m1(img, 1);
  BOOST_CHECK(m1.mask(pt(*img, 10.5, 10.5)));
  BOOST_CHECK(m1.mask(pt(*img, 5.9, 5.9)));
}

BOOST_AUTO_TEST_CASE(print_and_serialization)
{
  boost::shared_ptr<MemoryRasterImage> img = make_img();
  boost::shared_ptr<GroundMaskImage> gm(new GroundMaskImage(img, 0, true));
  std::ostringstream os;
  os << *gm;
  BOOST_CHECK(os.str().find("Ground Mask image") != std::string::npos);
  BOOST_CHECK(os.str().find("Outside is masked: true") != std::string::npos);
  if(!have_serialize_supported())
    return;
  std::string d = serialize_write_string(gm);
  boost::shared_ptr<GroundMaskImage> gmr =
      serialize_read_string<GroundMaskImage>(d);
  BOOST_CHECK(gmr->outside_is_masked());
  BOOST_CHECK_EQUAL(gmr->masked_value(), 0);
  BOOST_CHECK(gmr->mask(pt(*img, 5.5, 5.5)));
  BOOST_CHECK(!gmr->mask(pt(*img, 10.5, 10.5)));
  BOOST_CHECK(gmr->mask(Geodetic(40, 0)));
}

BOOST_AUTO_TEST_SUITE_END()
