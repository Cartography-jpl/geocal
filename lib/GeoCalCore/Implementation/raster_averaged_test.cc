#include "unit_test_support.h"
#include "raster_averaged.h"
#include "memory_raster_image.h"
#include "orbit_data_image_ground_connection.h"
#include "simple_dem.h"
#include "geocal_rpc.h"
#include "vicar_lite_file.h"
#include "ecr.h"
#include "geodetic.h"
#include <memory>
#include <sstream>

using namespace GeoCal;

namespace {
class RectMask : public ImageMask {
public:
  RectMask(int L0, int S0, int L1, int S1) : l0(L0), s0(S0), l1(L1), s1(S1) {}
  bool mask(int Line, int Sample) const override
  {
    return Line >= l0 && Line < l1 && Sample >= s0 && Sample < s1;
  }
  void print(std::ostream& Os) const override { Os << "RectMask"; }
private:
  int l0, s0, l1, s1;
};
}

BOOST_FIXTURE_TEST_SUITE(raster_averaged, GlobalFixture)

BOOST_AUTO_TEST_CASE(basic_test)
{
  std::shared_ptr<RasterImage> data(new MemoryRasterImage(11, 10));
  int val = 0;
  for(int i = 0; i < data->number_line(); ++i)
    for(int j = 0; j < data->number_sample(); ++j, ++val)
      data->write(i, j, val);
  RasterAveraged ra(data, 2, 3);
  BOOST_CHECK_EQUAL(ra.number_line(), 5);
  BOOST_CHECK_EQUAL(ra.number_sample(), 3);
  BOOST_CHECK_EQUAL(ra.high_resolution_image().number_line(), 11);
  BOOST_CHECK_EQUAL(ra.high_resolution_image_ptr()->number_line(), 11);
  BOOST_CHECK_EQUAL(ra.number_line_per_pixel(), 2);
  BOOST_CHECK_EQUAL(ra.number_sample_per_pixel(), 3);
  int expected = 0;
  for(int i = 0; i < 2; ++i)
    for(int j = 0; j < 3; ++j)
      expected += (*data)(2 + i, 6 + j);
  expected /= 6;
  BOOST_CHECK_EQUAL(ra(1, 2), expected);
  blitz::Array<int, 2> rarr = ra.read(1, 1, 1, 2);
  BOOST_CHECK_EQUAL(rarr(0, 1), expected);
}

// The image isn't observed: a pixel read after the image is written
// keeps the old value until clear_cache() (finding 124's documented
// case), for the single and multiband versions
BOOST_AUTO_TEST_CASE(clear_cache)
{
  auto data = std::make_shared<MemoryRasterImage>(20, 20, 10);
  RasterAveraged ra(data, 2, 2);
  BOOST_CHECK_EQUAL(ra.read(3, 4), 10);
  for(int i = 0; i < 20; ++i)
    for(int j = 0; j < 20; ++j)
      data->write(i, j, 50);
  BOOST_CHECK_EQUAL(ra.read(3, 4), 10);
  BOOST_CHECK_CLOSE(ra.read_double(3, 4, 1, 1)(0, 0), 50.0, 1e-10);
  ra.clear_cache();
  BOOST_CHECK_EQUAL(ra.read(3, 4), 50);
  // Clearing before any read, or twice, is fine
  RasterAveraged ra2(data, 2, 2);
  ra2.clear_cache();
  ra2.clear_cache();
  BOOST_CHECK_EQUAL(ra2.read(3, 4), 50);

  auto mb = std::make_shared<RasterImageMultiBandVariable>();
  mb->add_raster_image(data);
  mb->add_raster_image(data);
  RasterAveragedMultiBand ramb(mb, 2, 2);
  BOOST_CHECK_EQUAL(ramb.raster_image(1).read(3, 4), 50);
  BOOST_CHECK_CLOSE(ramb.read_double(3, 4, 1, 1)(1, 0, 0), 50.0, 1e-10);
  for(int i = 0; i < 20; ++i)
    for(int j = 0; j < 20; ++j)
      data->write(i, j, 70);
  BOOST_CHECK_EQUAL(ramb.raster_image(1).read(3, 4), 50);
  ramb.clear_cache();
  BOOST_CHECK_EQUAL(ramb.raster_image(1).read(3, 4), 70);
  BOOST_CHECK_CLOSE(ramb.read_double(3, 4, 1, 1)(1, 0, 0), 70.0, 1e-10);
}

BOOST_AUTO_TEST_CASE(basic_mb_test)
{
  std::shared_ptr<RasterImage> data(new MemoryRasterImage(11, 10));
  int val = 0;
  for(int i = 0; i < data->number_line(); ++i)
    for(int j = 0; j < data->number_sample(); ++j, ++val)
      data->write(i, j, val);
  std::shared_ptr<RasterImage> data2(new MemoryRasterImage(11, 10));
  for(int i = 0; i < data2->number_line(); ++i)
    for(int j = 0; j < data2->number_sample(); ++j, ++val)
      data2->write(i, j, val);
  std::shared_ptr<RasterImageMultiBandVariable> mb =
      std::make_shared<RasterImageMultiBandVariable>();
  mb->add_raster_image(data);
  mb->add_raster_image(data2);
  RasterAveragedMultiBand ra(mb, 2, 3);
  BOOST_CHECK_EQUAL(ra.raster_image(0).number_line(), 5);
  BOOST_CHECK_EQUAL(ra.raster_image(0).number_sample(), 3);
  BOOST_CHECK_EQUAL(ra.number_band(), 2);
  BOOST_CHECK_EQUAL(ra.raster_image(1).number_line(), 5);
  BOOST_CHECK_EQUAL(ra.raster_image(1).number_sample(), 3);
  BOOST_CHECK_EQUAL(ra.high_resolution_image().raster_image(0).number_line(),
                    11);
  BOOST_CHECK_EQUAL(ra.number_line_per_pixel(), 2);
  BOOST_CHECK_EQUAL(ra.number_sample_per_pixel(), 3);
  double expected = 0;
  for(int i = 0; i < 2; ++i)
    for(int j = 0; j < 3; ++j)
      expected += (*data)(2 + i, 6 + j);
  expected /= 6;
  BOOST_CHECK_CLOSE(ra.read_double(1, 2, 1, 1)(0, 0, 0), expected, 1e-4);
  double expected2 = 0;
  for(int i = 0; i < 2; ++i)
    for(int j = 0; j < 3; ++j)
      expected2 += (*data2)(2 + i, 6 + j);
  expected2 /= 6;
  BOOST_CHECK_CLOSE(ra.read_double(1, 2, 1, 1)(1, 0, 0), expected2, 1e-4);
}

BOOST_AUTO_TEST_CASE(map_projected_averaged_test)
{
  double ulc_x = 50;
  double ulc_y = 60;
  double x_pixel_res = 0.25;
  double y_pixel_res = -0.50;
  int number_x_pixel = 10;
  int number_y_pixel = 11;
  MapInfo mi(std::shared_ptr<CoordinateConverter>(new GeodeticConverter), ulc_x,
             ulc_y, ulc_x + x_pixel_res * number_x_pixel,
             ulc_y + y_pixel_res * number_y_pixel, number_x_pixel,
             number_y_pixel);
  std::shared_ptr<RasterImage> data(new MemoryRasterImage(mi));
  int val = 0;
  for(int i = 0; i < data->number_line(); ++i)
    for(int j = 0; j < data->number_sample(); ++j, ++val)
      data->write(i, j, val);
  RasterAveraged ra(data, 2, 3);
  BOOST_CHECK_EQUAL(ra.map_info().number_x_pixel(), 3);
  BOOST_CHECK_EQUAL(ra.map_info().number_y_pixel(), 5);
  BOOST_CHECK_CLOSE(ra.map_info().ulc_x(), ulc_x, 1e-4);
  BOOST_CHECK_CLOSE(ra.map_info().ulc_y(), ulc_y, 1e-4);
  BOOST_CHECK_CLOSE(ra.map_info().lrc_x(), ulc_x + 3 * x_pixel_res * 3, 1e-4);
  BOOST_CHECK_CLOSE(ra.map_info().lrc_y(), ulc_y + 5 * y_pixel_res * 2, 1e-4);
  BOOST_CHECK_EQUAL(ra.number_line(), 5);
  BOOST_CHECK_EQUAL(ra.number_sample(), 3);
  BOOST_CHECK_EQUAL(ra.high_resolution_image().number_line(), 11);
  BOOST_CHECK_EQUAL(ra.high_resolution_image_ptr()->number_line(), 11);
  BOOST_CHECK_EQUAL(ra.number_line_per_pixel(), 2);
  BOOST_CHECK_EQUAL(ra.number_sample_per_pixel(), 3);
  int expected = 0;
  for(int i = 0; i < 2; ++i)
    for(int j = 0; j < 3; ++j)
      expected += (*data)(2 + i, 6 + j);
  expected /= 6;
  BOOST_CHECK_EQUAL(ra(1, 2), expected);
  blitz::Array<int, 2> rarr = ra.read(1, 1, 1, 2);
  BOOST_CHECK_EQUAL(rarr(0, 1), expected);
}

BOOST_AUTO_TEST_CASE(ignore_zero)
{
  std::shared_ptr<RasterImage> data(new MemoryRasterImage(4, 6, 0));
  // First 2x3 block: values 3, 6 and zeros
  data->write(0, 0, 3);
  data->write(1, 2, 6);
  // Second block all zero. Third block has no zeros
  for(int i = 0; i < 2; ++i)
    for(int j = 3; j < 6; ++j)
      data->write(2 + i, j, 10);
  RasterAveraged plain(data, 2, 3, false);
  RasterAveraged nz(data, 2, 3, true);
  BOOST_CHECK(!plain.ignore_zero());
  BOOST_CHECK(nz.ignore_zero());
  // Straight average is 9 / 6 = 1.5 (integer image so reads as 1 or 2),
  // ignoring zero it is (3 + 6) / 2 = 4.5
  BOOST_CHECK_CLOSE(plain.read_double(0, 0, 1, 1)(0, 0), 1.5, 1e-8);
  BOOST_CHECK_CLOSE(nz.read_double(0, 0, 1, 1)(0, 0), 4.5, 1e-8);
  // All zero block: no division by zero, just 0
  BOOST_CHECK_SMALL(nz.read_double(1, 0, 1, 1)(0, 0), 1e-12);
  BOOST_CHECK_SMALL(plain.read_double(1, 0, 1, 1)(0, 0), 1e-12);
  BOOST_CHECK_CLOSE(nz.read_double(1, 1, 1, 1)(0, 0), 10.0, 1e-8);
  // Bad averaging factors
  BOOST_CHECK_THROW(RasterAveraged(data, 0, 3), Exception);
  BOOST_CHECK_THROW(RasterAveraged(data, 2, 0), Exception);
  std::ostringstream os;
  os << plain;
  BOOST_CHECK(os.str().contains("Number line per pixel: 2"));
}

BOOST_AUTO_TEST_CASE(multiband_ignore_zero_and_failure)
{
  std::shared_ptr<RasterImage> d1(new MemoryRasterImage(4, 6, 0));
  std::shared_ptr<RasterImage> d2(new MemoryRasterImage(4, 6, 8));
  d1->write(0, 0, 3);
  d1->write(1, 2, 6);
  std::shared_ptr<RasterImageMultiBandVariable> mb =
      std::make_shared<RasterImageMultiBandVariable>();
  mb->add_raster_image(d1);
  mb->add_raster_image(d2);
  RasterAveragedMultiBand ra(mb, 2, 3, true);
  BOOST_CHECK(ra.ignore_zero());
  BOOST_CHECK_EQUAL(ra.high_resolution_image_ptr(), mb);
  BOOST_CHECK_CLOSE(ra.read_double(0, 0, 1, 1)(0, 0, 0), 4.5, 1e-8);
  BOOST_CHECK_SMALL(ra.read_double(0, 1, 1, 1)(0, 0, 0), 1e-12);
  BOOST_CHECK_CLOSE(ra.read_double(0, 1, 1, 1)(1, 0, 0), 8.0, 1e-8);
  BOOST_CHECK_THROW(RasterAveragedMultiBand(mb, 0, 1), Exception);
  std::ostringstream os;
  os << ra;
  BOOST_CHECK(os.str().contains("RasterAverageMultiBand"));
}

// The averaged image keeps an RPC, with the line and sample scaled so pixel
// k is centered on the high resolution (k + 0.5) * n - 0.5 (see
// rpc_averaged_coordinate).
BOOST_AUTO_TEST_CASE(rpc_scale)
{
  std::shared_ptr<RasterImage> img(
      new VicarLiteRasterImage(stereo_test_data_dir() + "10MAY21-1.img"));
  RasterAveraged ra(img, 2, 3);
  BOOST_REQUIRE(ra.has_rpc());
  BOOST_CHECK_CLOSE(ra.rpc().line_scale, img->rpc().line_scale / 2, 1e-8);
  BOOST_CHECK_CLOSE(ra.rpc().sample_scale, img->rpc().sample_scale / 3, 1e-8);
}

BOOST_AUTO_TEST_CASE(rpc_averaged_coordinate)
{
  std::shared_ptr<RasterImage> img(
      new VicarLiteRasterImage(stereo_test_data_dir() + "10MAY21-1.img"));
  RasterAveraged ra(img, 2, 3);
  const Rpc& r = img->rpc();
  Geodetic g(r.latitude_offset + 0.3 * r.latitude_scale,
             r.longitude_offset - 0.2 * r.longitude_scale, r.height_offset);
  ImageCoordinate ic = r.image_coordinate(g);
  ImageCoordinate ica = ra.rpc().image_coordinate(g);
  BOOST_CHECK_SMALL(ica.line - ((ic.line + 0.5) / 2 - 0.5), 1e-3);
  BOOST_CHECK_SMALL(ica.sample - ((ic.sample + 0.5) / 3 - 0.5), 1e-3);
}

BOOST_AUTO_TEST_CASE(image_mask_averaged)
{
  std::shared_ptr<ImageMask> m(new RectMask(4, 6, 5, 7));
  ImageMaskAveraged ma(m, 2, 3);
  BOOST_CHECK_EQUAL(ma.number_line_per_pixel(), 2);
  BOOST_CHECK_EQUAL(ma.number_sample_per_pixel(), 3);
  BOOST_CHECK(ma.high_resolution_image_mask_ptr() == m);
  BOOST_CHECK(&ma.high_resolution_image_mask() == m.get());
  // Averaged pixel (2, 2) covers lines 4-5, samples 6-8, which includes the
  // single masked pixel. A pixel is masked if any part of it is.
  BOOST_CHECK(ma.mask(2, 2));
  BOOST_CHECK(!ma.mask(2, 1));
  BOOST_CHECK(!ma.mask(1, 2));
  BOOST_CHECK(!ma.mask(3, 2));
  BOOST_CHECK(!ma.mask(2, 3));
  // Area version
  BOOST_CHECK(ma.area_any_masked(1, 1, 2, 2));
  BOOST_CHECK(ma.area_any_masked(2, 2, 1, 1));
  BOOST_CHECK(!ma.area_any_masked(0, 0, 2, 2));
  BOOST_CHECK(!ma.area_any_masked(3, 0, 3, 5));
  std::ostringstream os;
  os << ma;
  BOOST_CHECK(os.str().contains("ImageMaskAverage"));
}

BOOST_AUTO_TEST_CASE(averaged_igc)
{
  Time tmin = Time::parse_time("2003-01-01T11:11:00Z");
  KeplerOrbit orb;
  std::shared_ptr<OrbitData> od = orb.orbit_data(tmin);
  std::shared_ptr<Camera> cam(new SimpleCamera);
  std::shared_ptr<Dem> dem(new SimpleDem(100));
  std::shared_ptr<RasterImage> img(new MemoryRasterImage(30, 1504, 7));
  std::shared_ptr<ImageGroundConnection> igc(
      new OrbitDataImageGroundConnection(od, cam, dem, img, "Orig"));
  igc->image_mask(std::make_shared<RectMask>(10, 0, 12, 1504));
  for(int in_mem = 0; in_mem < 2; ++in_mem) {
    AveragedImageGroundConnection aigc(igc, 2, 4, in_mem == 1, true);
    BOOST_CHECK_EQUAL(aigc.number_line_per_pixel(), 2);
    BOOST_CHECK_EQUAL(aigc.number_sample_per_pixel(), 4);
    BOOST_CHECK(aigc.ignore_zero());
    BOOST_CHECK_EQUAL(aigc.in_memory(), in_mem == 1);
    BOOST_CHECK(aigc.original_image_ground_connection() == igc);
    BOOST_CHECK_EQUAL(aigc.number_line(), 15);
    BOOST_CHECK_EQUAL(aigc.number_sample(), 376);
    BOOST_CHECK_CLOSE(aigc.image()->read_double(3, 3, 1, 1)(0, 0), 7.0, 1e-8);
    BOOST_CHECK(aigc.image_mask()->mask(5, 10));
    BOOST_CHECK(!aigc.image_mask()->mask(7, 10));
    // Averaged pixel (l, s) is centered on the original coordinate
    // ((l + 0.5) * nl - 0.5, (s + 0.5) * ns - 0.5)
    ImageCoordinate ic(3, 100);
    ImageCoordinate ic_orig(3.5 * 2 - 0.5, 100.5 * 4 - 0.5);
    BOOST_CHECK(GeoCal::distance(*aigc.ground_coordinate(ic),
                                 *igc->ground_coordinate(ic_orig)) < 1e-6);
    BOOST_CHECK(
        GeoCal::distance(*aigc.ground_coordinate_approx_height(ic, 50.0),
                         *igc->ground_coordinate_approx_height(ic_orig, 50.0)) <
        1e-6);
    CartesianFixedLookVector lv, lv2;
    std::shared_ptr<CartesianFixed> p, p2;
    aigc.cf_look_vector(ic, lv, p);
    igc->cf_look_vector(ic_orig, lv2, p2);
    for(std::size_t i = 0; i < 3; ++i)
      BOOST_CHECK_CLOSE(lv.look_vector[i], lv2.look_vector[i], 1e-8);
    // Round trip
    std::shared_ptr<GroundCoordinate> gc = aigc.ground_coordinate(ic);
    ImageCoordinate ic2 = aigc.image_coordinate(*gc);
    BOOST_CHECK_SMALL(ic2.line - ic.line, 1e-6);
    BOOST_CHECK_SMALL(ic2.sample - ic.sample, 1e-6);
    ImageCoordinate ic3;
    bool success;
    aigc.image_coordinate_with_status(*gc, ic3, success);
    BOOST_CHECK(success);
    BOOST_CHECK_SMALL(ic3.line - ic.line, 1e-6);
    BOOST_CHECK_SMALL(ic3.sample - ic.sample, 1e-6);
    // Jacobian is the original one divided by the averaging factor. Compare
    // with finite difference in the averaged image coordinates.
    blitz::Array<double, 2> jac =
        aigc.image_coordinate_jac_cf(*gc->convert_to_cf());
    std::shared_ptr<CartesianFixed> cf = gc->convert_to_cf();
    for(int i = 0; i < 3; ++i) {
      std::array<double, 3> pp = cf->position, pm = cf->position;
      pp[static_cast<std::size_t>(i)] += 1.0;
      pm[static_cast<std::size_t>(i)] -= 1.0;
      ImageCoordinate icp = aigc.image_coordinate(Ecr(pp[0], pp[1], pp[2]));
      ImageCoordinate icm = aigc.image_coordinate(Ecr(pm[0], pm[1], pm[2]));
      BOOST_CHECK_SMALL(jac(0, i) - (icp.line - icm.line) / 2, 1e-5);
      BOOST_CHECK_SMALL(jac(1, i) - (icp.sample - icm.sample) / 2, 1e-5);
    }
    // No parameters in this igc, so none in the averaged one
    BOOST_CHECK_EQUAL(aigc.parameter().rows(), 0);
    BOOST_CHECK_EQUAL(aigc.parameter_name().size(), 0u);
    std::ostringstream os;
    os << aigc;
    BOOST_CHECK(os.str().contains("AveragedImageGroundConnection"));
    BOOST_CHECK(os.str().contains("Ignore zero:             1"));
  }
}

BOOST_AUTO_TEST_CASE(serialization_raster_averaged)
{
  if(!have_serialize_supported())
    return;
  std::shared_ptr<RasterImage> data(new MemoryRasterImage(11, 10));
  int val = 0;
  for(int i = 0; i < data->number_line(); ++i)
    for(int j = 0; j < data->number_sample(); ++j, ++val)
      data->write(i, j, val);
  std::shared_ptr<RasterImage> img(new RasterAveraged(data, 2, 3));
  std::string d = serialize_write_string(img);
  if(false)
    std::cerr << d;
  std::shared_ptr<RasterAveraged> imgr =
      serialize_read_string<RasterAveraged>(d);
  BOOST_CHECK_EQUAL(imgr->number_line(), 5);
  BOOST_CHECK_EQUAL(imgr->number_sample(), 3);
  BOOST_CHECK_EQUAL(imgr->high_resolution_image().number_line(), 11);
  BOOST_CHECK_EQUAL(imgr->high_resolution_image_ptr()->number_line(), 11);
  BOOST_CHECK_EQUAL(imgr->number_line_per_pixel(), 2);
  BOOST_CHECK_EQUAL(imgr->number_sample_per_pixel(), 3);
  int expected = 0;
  for(int i = 0; i < 2; ++i)
    for(int j = 0; j < 3; ++j)
      expected += (*data)(2 + i, 6 + j);
  expected /= 6;
  BOOST_CHECK_EQUAL((*imgr)(1, 2), expected);
}

BOOST_AUTO_TEST_CASE(serialization_raster_averaged_mb)
{
  if(!have_serialize_supported())
    return;
  std::shared_ptr<RasterImage> data(new MemoryRasterImage(11, 10));
  int val = 0;
  for(int i = 0; i < data->number_line(); ++i)
    for(int j = 0; j < data->number_sample(); ++j, ++val)
      data->write(i, j, val);
  std::shared_ptr<RasterImage> data2(new MemoryRasterImage(11, 10));
  for(int i = 0; i < data2->number_line(); ++i)
    for(int j = 0; j < data2->number_sample(); ++j, ++val)
      data2->write(i, j, val);
  std::shared_ptr<RasterImageMultiBandVariable> mb =
      std::make_shared<RasterImageMultiBandVariable>();
  mb->add_raster_image(data);
  mb->add_raster_image(data2);
  std::shared_ptr<RasterImageMultiBand> img(
      new RasterAveragedMultiBand(mb, 2, 3));
  std::string d = serialize_write_string(img);
  if(false)
    std::cerr << d;
  std::shared_ptr<RasterAveragedMultiBand> imgr =
      serialize_read_string<RasterAveragedMultiBand>(d);
  BOOST_CHECK_EQUAL(imgr->raster_image(0).number_line(), 5);
  BOOST_CHECK_EQUAL(imgr->raster_image(0).number_sample(), 3);
  BOOST_CHECK_EQUAL(imgr->number_band(), 2);
  BOOST_CHECK_EQUAL(imgr->raster_image(1).number_line(), 5);
  BOOST_CHECK_EQUAL(imgr->raster_image(1).number_sample(), 3);
  BOOST_CHECK_EQUAL(imgr->high_resolution_image().raster_image(0).number_line(),
                    11);
  BOOST_CHECK_EQUAL(imgr->number_line_per_pixel(), 2);
  BOOST_CHECK_EQUAL(imgr->number_sample_per_pixel(), 3);
  int expected = 0;
  for(int i = 0; i < 2; ++i)
    for(int j = 0; j < 3; ++j)
      expected += (*data)(2 + i, 6 + j);
  expected /= 6;
  BOOST_CHECK_CLOSE(imgr->read_double(1, 2, 1, 1)(0, 0, 0), expected, 1e-4);
  double expected2 = 0;
  for(int i = 0; i < 2; ++i)
    for(int j = 0; j < 3; ++j)
      expected2 += (*data2)(2 + i, 6 + j);
  expected2 /= 6;
  BOOST_CHECK_CLOSE(imgr->read_double(1, 2, 1, 1)(1, 0, 0), expected2, 1e-4);
}

BOOST_AUTO_TEST_CASE(serialization_averaged_igc_dem)
{
  // A DEM set on the averaged igc survives a round trip (finding 31)
  if(!have_serialize_supported())
    return;
  Time tmin = Time::parse_time("2003-01-01T11:11:00Z");
  KeplerOrbit orb;
  std::shared_ptr<ImageGroundConnection> igc(new OrbitDataImageGroundConnection(
      orb.orbit_data(tmin), std::make_shared<SimpleCamera>(),
      std::make_shared<SimpleDem>(100),
      std::make_shared<MemoryRasterImage>(30, 1504, 7), "Orig"));
  auto aigc = std::make_shared<AveragedImageGroundConnection>(igc, 2, 4);
  aigc->dem(std::make_shared<SimpleDem>(500));
  std::string d = serialize_write_string(aigc);
  auto r = serialize_read_string<AveragedImageGroundConnection>(d);
  BOOST_CHECK_CLOSE(dynamic_cast<const SimpleDem&>(r->dem()).h(), 500.0, 1e-8);
  BOOST_CHECK_CLOSE(dynamic_cast<const SimpleDem&>(
                        r->original_image_ground_connection()->dem())
                        .h(),
                    100.0, 1e-8);
  ImageCoordinate ic(3, 100);
  BOOST_CHECK(GeoCal::distance(*r->ground_coordinate(ic),
                               *aigc->ground_coordinate(ic)) < 1e-6);
}

BOOST_AUTO_TEST_SUITE_END()
