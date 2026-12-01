#include "unit_test_support.h"
#include "sub_raster_image.h"
#include "sub_raster_image_multi_band.h"
#include "raster_image_multi_band_variable.h"
#include "memory_raster_image.h"
#include "gdal_raster_image.h"
#include "rpc_fixture.h"
#include "geodetic.h"
#include "coordinate_converter.h"
#include "geocal_exception.h"
#include <memory>
#include <sstream>
#include <utility>
#include <array>

using namespace GeoCal;

BOOST_FIXTURE_TEST_SUITE(sub_raster_image, GlobalFixture)

BOOST_AUTO_TEST_CASE(basic)
{
  std::shared_ptr<RasterImage> ri(new MemoryRasterImage(5, 10));
  SubRasterImage im(ri, 1, 3, 2, 4);
  BOOST_CHECK_EQUAL(im.number_line(), 2);
  BOOST_CHECK_EQUAL(im.number_sample(), 4);
  int val = 0;
  for(int i = 0; i < ri->number_line(); ++i)
    for(int j = 0; j < ri->number_sample(); ++j, ++val)
      ri->write(i, j, val);
  for(int i = 0; i < im.number_line(); ++i)
    for(int j = 0; j < im.number_sample(); ++j, ++val)
      BOOST_CHECK_EQUAL(im(i, j), (*ri)(i + 1, j + 3));
  val = 0;
  for(int i = 0; i < im.number_line(); ++i)
    for(int j = 0; j < im.number_sample(); ++j, ++val)
      im.write(i, j, val);
  val = 0;
  for(int i = 0; i < im.number_line(); ++i)
    for(int j = 0; j < im.number_sample(); ++j, ++val)
      BOOST_CHECK_EQUAL(im(i, j), val);
}

BOOST_AUTO_TEST_CASE(basic_map)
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
  std::shared_ptr<RasterImage> ri(new MemoryRasterImage(mi));
  SubRasterImage im(ri, 1, 3, 2, 4);
  BOOST_CHECK_EQUAL(im.number_line(), 2);
  BOOST_CHECK_EQUAL(im.number_sample(), 4);
  int val = 0;
  for(int i = 0; i < ri->number_line(); ++i)
    for(int j = 0; j < ri->number_sample(); ++j, ++val)
      ri->write(i, j, val);
  for(int i = 0; i < im.number_line(); ++i)
    for(int j = 0; j < im.number_sample(); ++j, ++val)
      BOOST_CHECK_EQUAL(im(i, j), (*ri)(i + 1, j + 3));
  val = 0;
  for(int i = 0; i < im.number_line(); ++i)
    for(int j = 0; j < im.number_sample(); ++j, ++val)
      im.write(i, j, val);
  val = 0;
  for(int i = 0; i < im.number_line(); ++i)
    for(int j = 0; j < im.number_sample(); ++j, ++val)
      BOOST_CHECK_EQUAL(im(i, j), val);
}

namespace {
// MemoryRasterImage with a MapInfo, and optionally an Rpc
class RpcMemoryImage : public MemoryRasterImage {
public:
  RpcMemoryImage(const MapInfo& Mi, Rpc R)
    : MemoryRasterImage(Mi), r(std::move(R))
  {
  }
  bool has_rpc() const override { return true; }
  Rpc rpc() const override { return r; }
private:
  Rpc r;
};

MapInfo test_map_info()
{
  // 10 samples x 8 lines, 0.25 degree in x and -0.5 in y
  return MapInfo(std::shared_ptr<CoordinateConverter>(new GeodeticConverter),
                 50, 60, 52.5, 56, 10, 8);
}

void fill(RasterImage& ri)
{
  for(int i = 0; i < ri.number_line(); ++i)
    for(int j = 0; j < ri.number_sample(); ++j)
      ri.write(i, j, 100 * i + j);
}
}

BOOST_AUTO_TEST_CASE(reader)
{
  // SubRasterImage::reader gives the sub image's values, over an image
  // with its own reader (a GDAL file, read only so with shared tiles)
  // and one with the default reader.
  {
    GdalRasterImage out("test_out/sub_reader.tif", "GTiff", 30, 40, 1,
                        GdalRasterImage::Int16, "", 4, 8, 16);
    for(int i = 0; i < 30; ++i)
      for(int j = 0; j < 40; ++j)
        out.write(i, j, (i * i + 3 * j) % 97);
  }
  auto gimg = std::make_shared<GdalRasterImage>("test_out/sub_reader.tif", 1, 4,
                                                false, 8, 16);
  auto mimg = std::make_shared<MemoryRasterImage>(*gimg);
  for(const std::shared_ptr<RasterImage>& img :
      {std::static_pointer_cast<RasterImage>(gimg),
       std::static_pointer_cast<RasterImage>(mimg)}) {
    SubRasterImage sub(img, 5, 7, 20, 25);
    auto rd = sub.reader();
    int nbad = 0;
    for(int i = 0; i < 19; ++i)
      for(int j = 0; j < 24; ++j) {
        if(rd->unchecked_read_double(i, j) != sub.unchecked_read_double(i, j))
          ++nbad;
        if(rd->unchecked_interpolate(i + 0.3, j + 0.7) !=
           sub.unchecked_interpolate(i + 0.3, j + 0.7))
          ++nbad;
      }
    BOOST_CHECK_EQUAL(nbad, 0);
  }
}

BOOST_AUTO_TEST_CASE(range_errors)
{
  std::shared_ptr<RasterImage> ri(new MemoryRasterImage(5, 10, 0));
  // Subset has to be inside the underlying image
  BOOST_CHECK_THROW(SubRasterImage(ri, -1, 0, 2, 2), Exception);
  BOOST_CHECK_THROW(SubRasterImage(ri, 0, -1, 2, 2), Exception);
  BOOST_CHECK_THROW(SubRasterImage(ri, 4, 0, 2, 2), Exception);
  BOOST_CHECK_THROW(SubRasterImage(ri, 0, 9, 2, 2), Exception);
  // Exactly fitting is fine
  BOOST_CHECK_NO_THROW(SubRasterImage(ri, 3, 8, 2, 2));
  SubRasterImage im(ri, 1, 2, 3, 4);
  std::array<int, 4> buf{};
  BOOST_CHECK_THROW(im.read_ptr(-1, 0, 1, 1, buf.data()), Exception);
  BOOST_CHECK_THROW(im.read_ptr(0, 0, 4, 1, buf.data()), Exception);
  BOOST_CHECK_THROW(im.read_ptr(0, 3, 1, 2, buf.data()), Exception);
}

BOOST_AUTO_TEST_CASE(read_write_variants)
{
  std::shared_ptr<RasterImage> ri(new MemoryRasterImage(5, 10, 0));
  fill(*ri);
  SubRasterImage im(ri, 1, 2, 3, 4);
  BOOST_CHECK_EQUAL(im.start_line(), 1);
  BOOST_CHECK_EQUAL(im.start_sample(), 2);
  BOOST_CHECK(im.full_raster_image_ptr() == ri);
  // read_ptr
  std::array<int, 4> buf{};
  im.read_ptr(1, 1, 2, 2, buf.data());
  BOOST_CHECK_EQUAL(buf[0], 100 * 2 + 3);
  BOOST_CHECK_EQUAL(buf[1], 100 * 2 + 4);
  BOOST_CHECK_EQUAL(buf[2], 100 * 3 + 3);
  BOOST_CHECK_EQUAL(buf[3], 100 * 3 + 4);
  // read_double
  blitz::Array<double, 2> d = im.read_double(0, 1, 2, 3);
  BOOST_CHECK_EQUAL(d.extent(0), 2);
  BOOST_CHECK_EQUAL(d.extent(1), 3);
  BOOST_CHECK_CLOSE(d(0, 0), 103.0, 1e-8);
  BOOST_CHECK_CLOSE(d(1, 2), 205.0, 1e-8);
  BOOST_CHECK_CLOSE(im.unchecked_read_double(2, 3), 305.0, 1e-8);
  // Writes go to underlying image, double and int.
  im.write(0, 0, 7.0);
  BOOST_CHECK_EQUAL((*ri)(1, 2), 7);
  im.write(2, 3, 9);
  BOOST_CHECK_EQUAL((*ri)(3, 5), 9);
  // Writing through the underlying image shows up in the subset
  ri->write(2, 4, 55);
  BOOST_CHECK_EQUAL(im(1, 2), 55);
  BOOST_CHECK_EQUAL(im.copy_needs_double(), ri->copy_needs_double());
  // Non const full_raster_image
  im.full_raster_image().write(0, 0, 1234);
  BOOST_CHECK_EQUAL((*ri)(0, 0), 1234);
  std::ostringstream os;
  os << im;
  BOOST_CHECK(os.str().contains("SubRasterImage from (1, 2) to (3, 5)"));
}

BOOST_AUTO_TEST_CASE(map_info_and_rpc_subset)
{
  MapInfo mi = test_map_info();
  Rpc rpc = RpcFixture().rpc;
  std::shared_ptr<RasterImage> ri(new RpcMemoryImage(mi, rpc));
  SubRasterImage im(ri, 2, 3, 4, 5);
  // Map info: same ground location for the same pixel
  BOOST_REQUIRE(im.has_map_info());
  BOOST_CHECK_EQUAL(im.map_info().number_x_pixel(), 5);
  BOOST_CHECK_EQUAL(im.map_info().number_y_pixel(), 4);
  for(int l = 0; l < 4; ++l)
    for(int s = 0; s < 5; ++s) {
      std::shared_ptr<GroundCoordinate> g1 = im.ground_coordinate(l, s);
      std::shared_ptr<GroundCoordinate> g2 =
          ri->ground_coordinate(l + 2, s + 3);
      BOOST_CHECK(distance(*g1, *g2) < 1e-3);
    }
  // Rpc: offsets shifted, so same ground point is at shifted pixel
  BOOST_REQUIRE(im.has_rpc());
  BOOST_CHECK_CLOSE(im.rpc().line_offset, rpc.line_offset - 2, 1e-10);
  BOOST_CHECK_CLOSE(im.rpc().sample_offset, rpc.sample_offset - 3, 1e-10);
  Geodetic g(rpc.latitude_offset, rpc.longitude_offset, rpc.height_offset);
  ImageCoordinate ic_full = rpc.image_coordinate(g);
  ImageCoordinate ic_sub = im.rpc().image_coordinate(g);
  BOOST_CHECK_CLOSE(ic_sub.line, ic_full.line - 2, 1e-8);
  BOOST_CHECK_CLOSE(ic_sub.sample, ic_full.sample - 3, 1e-8);
}

BOOST_AUTO_TEST_CASE(subset_by_ground_points)
{
  MapInfo mi = test_map_info();
  Rpc rpc = RpcFixture().rpc;
  std::shared_ptr<RasterImage> ri(new RpcMemoryImage(mi, rpc));
  fill(*ri);
  // Points at the centers of pixels (line 2, sample 3) and (line 4, sample 6)
  std::vector<std::shared_ptr<GroundCoordinate>> pt;
  pt.push_back(ri->ground_coordinate(2, 3));
  pt.push_back(ri->ground_coordinate(4, 6));
  SubRasterImage im(ri, pt);
  BOOST_CHECK_EQUAL(im.start_line(), 2);
  BOOST_CHECK_EQUAL(im.start_sample(), 3);
  BOOST_CHECK_EQUAL(im.number_line(), 3);
  BOOST_CHECK_EQUAL(im.number_sample(), 4);
  BOOST_CHECK_EQUAL(im(0, 0), 203);
  BOOST_CHECK(im.has_rpc());
  BOOST_CHECK_CLOSE(im.rpc().line_offset, rpc.line_offset - 2, 1e-10);
  // With a boundary, the subset grows by it on each side
  SubRasterImage imb(ri, pt, 1);
  BOOST_CHECK_EQUAL(imb.start_line(), 1);
  BOOST_CHECK_EQUAL(imb.start_sample(), 2);
  BOOST_CHECK_EQUAL(imb.number_line(), 5);
  BOOST_CHECK_EQUAL(imb.number_sample(), 6);
  // A boundary past the edge is clipped to the image.
  SubRasterImage imc(ri, pt, 3);
  BOOST_CHECK_EQUAL(imc.start_line(), 0);
  BOOST_CHECK_EQUAL(imc.start_sample(), 0);
  BOOST_CHECK_EQUAL(imc.number_line(), 8);
  BOOST_CHECK_EQUAL(imc.number_sample(), 10);
  // Points entirely outside the image gives NoCoverage
  std::vector<std::shared_ptr<GroundCoordinate>> bad;
  bad.push_back(std::shared_ptr<GroundCoordinate>(new Geodetic(10, 10)));
  bad.push_back(std::shared_ptr<GroundCoordinate>(new Geodetic(11, 11)));
  BOOST_CHECK_THROW(SubRasterImage(ri, bad), NoCoverage);
}

BOOST_AUTO_TEST_CASE(subset_by_map_info)
{
  MapInfo mi = test_map_info();
  std::shared_ptr<RasterImage> ri(new MemoryRasterImage(mi));
  fill(*ri);
  // Region covering lines 1-3 and samples 2-6 of the image
  MapInfo sub = mi.subset(2, 1, 5, 3);
  SubRasterImage im(ri, sub);
  BOOST_CHECK_EQUAL(im.start_line(), 1);
  BOOST_CHECK_EQUAL(im.start_sample(), 2);
  BOOST_CHECK_EQUAL(im.number_line(), 3);
  BOOST_CHECK_EQUAL(im.number_sample(), 5);
  BOOST_CHECK_EQUAL(im(0, 0), 102);
  BOOST_CHECK_EQUAL(im(2, 4), 306);
  // Region that extends past the image gets clipped
  MapInfo big = mi.subset(-3, -3, 20, 20);
  SubRasterImage imbig(ri, big);
  BOOST_CHECK_EQUAL(imbig.start_line(), 0);
  BOOST_CHECK_EQUAL(imbig.number_line(), 8);
  BOOST_CHECK_EQUAL(imbig.number_sample(), 10);
  // Region on the other side of the world has no coverage
  MapInfo far(std::shared_ptr<CoordinateConverter>(new GeodeticConverter), -100,
              -20, -98, -22, 4, 4);
  BOOST_CHECK_THROW(SubRasterImage(ri, far), NoCoverage);
}

BOOST_AUTO_TEST_CASE(serialization)
{
  if(!have_serialize_supported())
    return;
  std::shared_ptr<RasterImage> ri(new MemoryRasterImage(5, 10, 0));
  fill(*ri);
  std::shared_ptr<RasterImage> im(new SubRasterImage(ri, 1, 2, 3, 4));
  std::string d = serialize_write_string(im);
  std::shared_ptr<RasterImage> imr = serialize_read_string<RasterImage>(d);
  std::shared_ptr<SubRasterImage> sr =
      std::dynamic_pointer_cast<SubRasterImage>(imr);
  BOOST_REQUIRE(sr);
  BOOST_CHECK_EQUAL(sr->start_line(), 1);
  BOOST_CHECK_EQUAL(sr->start_sample(), 2);
  BOOST_CHECK_EQUAL(sr->number_line(), 3);
  BOOST_CHECK_EQUAL(sr->number_sample(), 4);
  for(int i = 0; i < 3; ++i)
    for(int j = 0; j < 4; ++j)
      BOOST_CHECK_EQUAL((*sr)(i, j), 100 * (i + 1) + j + 2);
}

BOOST_AUTO_TEST_CASE(multi_band)
{
  std::shared_ptr<RasterImageMultiBandVariable> mb =
      std::make_shared<RasterImageMultiBandVariable>();
  mb->add_raster_image(std::make_shared<MemoryRasterImage>(5, 10));
  mb->add_raster_image(std::make_shared<MemoryRasterImage>(5, 10));
  for(int b = 0; b < 2; ++b)
    for(int i = 0; i < 5; ++i)
      for(int j = 0; j < 10; ++j)
        mb->raster_image(b).write(i, j, 1000 * b + 100 * i + j);
  SubRasterImageMultiBand sub(mb, 1, 3, 3, 4);
  BOOST_CHECK_EQUAL(sub.number_band(), 2);
  BOOST_CHECK_EQUAL(sub.raster_image(0).number_line(), 3);
  BOOST_CHECK_EQUAL(sub.raster_image(0).number_sample(), 4);
  blitz::Array<int, 3> d = sub.read(1, 2, 2, 2);
  blitz::Array<double, 3> dd = sub.read_double(1, 2, 2, 2);
  for(int b = 0; b < 2; ++b)
    for(int i = 0; i < 2; ++i)
      for(int j = 0; j < 2; ++j) {
        BOOST_CHECK_EQUAL(d(b, i, j), 1000 * b + 100 * (i + 2) + j + 5);
        BOOST_CHECK_CLOSE(dd(b, i, j), 1000 * b + 100 * (i + 2) + j + 5, 1e-12);
      }
  // Writing, int or double data, goes to the same place in the full
  // image.
  blitz::Array<int, 3> w(2, 1, 2);
  w = -1;
  sub.write(2, 1, w);
  blitz::Array<double, 3> wd(2, 1, 2);
  wd = -2;
  sub.write(0, 0, wd);
  for(int b = 0; b < 2; ++b) {
    BOOST_CHECK_EQUAL(mb->raster_image(b)(3, 4), -1);
    BOOST_CHECK_EQUAL(mb->raster_image(b)(3, 5), -1);
    BOOST_CHECK_EQUAL(mb->raster_image(b)(3, 6), 1000 * b + 306);
    BOOST_CHECK_EQUAL(mb->raster_image(b)(1, 3), -2);
    BOOST_CHECK_EQUAL(mb->raster_image(b)(1, 4), -2);
    BOOST_CHECK_EQUAL(mb->raster_image(b)(1, 5), 1000 * b + 105);
  }
  // Outside the subset
  BOOST_CHECK_THROW(sub.read(2, 0, 2, 1), Exception);
  BOOST_CHECK_THROW(sub.write(0, 3, w), Exception);
}

BOOST_AUTO_TEST_CASE(read_double_outside)
{
  // Bug hunt finding 45: read_double wasn't checked against the
  // subset's size, so it returned the underlying image's pixels.
  auto m = std::make_shared<MemoryRasterImage>(20, 20);
  for(int i = 0; i < 20; ++i)
    for(int j = 0; j < 20; ++j)
      m->write(i, j, i * 20 + j);
  SubRasterImage s(m, 5, 5, 4, 4);
  BOOST_CHECK_EQUAL(s.read_double(3, 3, 1, 1)(0, 0), 8 * 20 + 8);
  BOOST_CHECK_EQUAL(s.read_double(0, 0, 4, 4).rows(), 4);
  BOOST_CHECK_THROW(s.read_double(4, 0, 1, 1), Exception);
  BOOST_CHECK_THROW(s.read_double(-1, -1, 1, 1), Exception);
  BOOST_CHECK_THROW(s.read_double(0, 4, 1, 1), Exception);
  BOOST_CHECK_THROW(s.read_double(0, 0, 5, 1), Exception);
  BOOST_CHECK_THROW(s.read_double(0, 0, -1, 1), Exception);
  BOOST_CHECK_THROW(s.read(4, 0, 1, 1), Exception);
}

BOOST_AUTO_TEST_CASE(negative_size)
{
  // Bug hunt finding 56: a negative size only widened the start's range,
  // and made an image with a negative number of lines.
  auto m = std::make_shared<MemoryRasterImage>(20, 20);
  BOOST_CHECK_THROW(SubRasterImage(m, 5, 5, -3, 4), Exception);
  BOOST_CHECK_THROW(SubRasterImage(m, 5, 5, 4, -3), Exception);
  BOOST_CHECK_NO_THROW(SubRasterImage(m, 5, 5, 0, 4));
}

BOOST_AUTO_TEST_SUITE_END()
