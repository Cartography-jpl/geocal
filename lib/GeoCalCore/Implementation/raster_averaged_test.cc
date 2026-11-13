#include "unit_test_support.h"
#include "raster_averaged.h"
#include "vicar_lite_file.h"
#include "geodetic.h"
#include "memory_raster_image.h"
#include "orbit_data_image_ground_connection.h"
#include "simple_dem.h"
#include "ecr.h"

using namespace GeoCal;

BOOST_FIXTURE_TEST_SUITE(raster_averaged, GlobalFixture)

BOOST_AUTO_TEST_CASE(basic_test)
{
  boost::shared_ptr<RasterImage> data(new MemoryRasterImage(11, 10));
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
  BOOST_CHECK_EQUAL(ra(1, 2) , expected);
  boost::multi_array<int, 2> rarr = ra.read_array(1, 1, 1, 2);
  BOOST_CHECK_EQUAL(rarr[0][1], expected);
}

BOOST_AUTO_TEST_CASE(basic_mb_test)
{
  boost::shared_ptr<RasterImage> data(new MemoryRasterImage(11, 10));
  int val = 0;
  for(int i = 0; i < data->number_line(); ++i)
    for(int j = 0; j < data->number_sample(); ++j, ++val)
      data->write(i, j, val);
  boost::shared_ptr<RasterImage> data2(new MemoryRasterImage(11, 10));
  for(int i = 0; i < data2->number_line(); ++i)
    for(int j = 0; j < data2->number_sample(); ++j, ++val)
      data2->write(i, j, val);
  boost::shared_ptr<RasterImageMultiBandVariable> 
    mb(new RasterImageMultiBandVariable());
  mb->add_raster_image(data);
  mb->add_raster_image(data2);
  RasterAveragedMultiBand ra(mb, 2, 3);
  BOOST_CHECK_EQUAL(ra.raster_image(0).number_line(), 5);
  BOOST_CHECK_EQUAL(ra.raster_image(0).number_sample(), 3);
  BOOST_CHECK_EQUAL(ra.number_band(), 2);
  BOOST_CHECK_EQUAL(ra.raster_image(1).number_line(), 5);
  BOOST_CHECK_EQUAL(ra.raster_image(1).number_sample(), 3);
  BOOST_CHECK_EQUAL(ra.high_resolution_image().raster_image(0).number_line(), 11);
  BOOST_CHECK_EQUAL(ra.number_line_per_pixel(), 2);
  BOOST_CHECK_EQUAL(ra.number_sample_per_pixel(), 3);
  double expected = 0;
  for(int i = 0; i < 2; ++i)
    for(int j = 0; j < 3; ++j)
      expected += (*data)(2 + i, 6 + j);
  expected /= 6;
  BOOST_CHECK_CLOSE(ra.read_double(1, 2, 1, 1)(0,0,0) , expected, 1e-4);
  double expected2 = 0;
  for(int i = 0; i < 2; ++i)
    for(int j = 0; j < 3; ++j)
      expected2 += (*data2)(2 + i, 6 + j);
  expected2 /= 6;
  BOOST_CHECK_CLOSE(ra.read_double(1, 2, 1, 1)(1,0,0) , expected2, 1e-4);
}

BOOST_AUTO_TEST_CASE(map_projected_averaged_test)
{
  double ulc_x = 50;
  double ulc_y = 60;
  double x_pixel_res = 0.25;
  double y_pixel_res = -0.50;
  int number_x_pixel = 10;
  int number_y_pixel = 11;
  MapInfo mi(boost::shared_ptr<CoordinateConverter>(new GeodeticConverter), 
	     ulc_x, ulc_y, 
	     ulc_x + x_pixel_res * number_x_pixel, 
	     ulc_y + y_pixel_res * number_y_pixel, 
	     number_x_pixel, number_y_pixel);
  boost::shared_ptr<RasterImage> data(new MemoryRasterImage(mi));
  int val = 0;
  for(int i = 0; i < data->number_line(); ++i)
    for(int j = 0; j < data->number_sample(); ++j, ++val)
      data->write(i, j, val);
  RasterAveraged ra(data, 2, 3);
  BOOST_CHECK_EQUAL(ra.map_info().number_x_pixel(), 3);
  BOOST_CHECK_EQUAL(ra.map_info().number_y_pixel(), 5);
  BOOST_CHECK_CLOSE(ra.map_info().ulc_x(), ulc_x, 1e-4);
  BOOST_CHECK_CLOSE(ra.map_info().ulc_y(), ulc_y, 1e-4);
  BOOST_CHECK_CLOSE(ra.map_info().lrc_x(), ulc_x + 3 * x_pixel_res * 3, 
		    1e-4);
  BOOST_CHECK_CLOSE(ra.map_info().lrc_y(), ulc_y + 5 * y_pixel_res * 2, 
		    1e-4);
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
  BOOST_CHECK_EQUAL(ra(1, 2) , expected);
  boost::multi_array<int, 2> rarr = ra.read_array(1, 1, 1, 2);
  BOOST_CHECK_EQUAL(rarr[0][1], expected);
}

BOOST_AUTO_TEST_CASE(serialization_raster_averaged)
{
  if(!have_serialize_supported())
    return;
  boost::shared_ptr<RasterImage> data(new MemoryRasterImage(11, 10));
  int val = 0;
  for(int i = 0; i < data->number_line(); ++i)
    for(int j = 0; j < data->number_sample(); ++j, ++val)
      data->write(i, j, val);
  boost::shared_ptr<RasterImage> img(new RasterAveraged(data, 2, 3));
  std::string d = serialize_write_string(img);
  if(false)
    std::cerr << d;
  boost::shared_ptr<RasterAveraged> imgr = 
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
  BOOST_CHECK_EQUAL((*imgr)(1, 2) , expected);
}

BOOST_AUTO_TEST_CASE(serialization_raster_averaged_mb)
{
  if(!have_serialize_supported())
    return;
  boost::shared_ptr<RasterImage> data(new MemoryRasterImage(11, 10));
  int val = 0;
  for(int i = 0; i < data->number_line(); ++i)
    for(int j = 0; j < data->number_sample(); ++j, ++val)
      data->write(i, j, val);
  boost::shared_ptr<RasterImage> data2(new MemoryRasterImage(11, 10));
  for(int i = 0; i < data2->number_line(); ++i)
    for(int j = 0; j < data2->number_sample(); ++j, ++val)
      data2->write(i, j, val);
  boost::shared_ptr<RasterImageMultiBandVariable> 
    mb(new RasterImageMultiBandVariable());
  mb->add_raster_image(data);
  mb->add_raster_image(data2);
  boost::shared_ptr<RasterImageMultiBand> img(new RasterAveragedMultiBand(mb, 2, 3));
  std::string d = serialize_write_string(img);
  if(false)
    std::cerr << d;
  boost::shared_ptr<RasterAveragedMultiBand> imgr = 
    serialize_read_string<RasterAveragedMultiBand>(d);
  BOOST_CHECK_EQUAL(imgr->raster_image(0).number_line(), 5);
  BOOST_CHECK_EQUAL(imgr->raster_image(0).number_sample(), 3);
  BOOST_CHECK_EQUAL(imgr->number_band(), 2);
  BOOST_CHECK_EQUAL(imgr->raster_image(1).number_line(), 5);
  BOOST_CHECK_EQUAL(imgr->raster_image(1).number_sample(), 3);
  BOOST_CHECK_EQUAL(imgr->high_resolution_image().raster_image(0).number_line(), 11);
  BOOST_CHECK_EQUAL(imgr->number_line_per_pixel(), 2);
  BOOST_CHECK_EQUAL(imgr->number_sample_per_pixel(), 3);
  int expected = 0;
  for(int i = 0; i < 2; ++i)
    for(int j = 0; j < 3; ++j)
      expected += (*data)(2 + i, 6 + j);
  expected /= 6;
  BOOST_CHECK_CLOSE(imgr->read_double(1, 2, 1, 1)(0,0,0) , expected, 1e-4);
  double expected2 = 0;
  for(int i = 0; i < 2; ++i)
    for(int j = 0; j < 3; ++j)
      expected2 += (*data2)(2 + i, 6 + j);
  expected2 /= 6;
  BOOST_CHECK_CLOSE(imgr->read_double(1, 2, 1, 1)(1,0,0) , expected2, 1e-4);
}

BOOST_AUTO_TEST_CASE(bad_factor)
{
  // A factor of 0 gave an integer divide by zero rather than an exception.
  boost::shared_ptr<RasterImage> data(new MemoryRasterImage(11, 10));
  BOOST_CHECK_THROW(RasterAveraged(data, 0, 3), Exception);
  BOOST_CHECK_THROW(RasterAveraged(data, 2, 0), Exception);
}

BOOST_AUTO_TEST_CASE(averaged_igc_jacobian)
{
  // image_coordinate_jac_cf only scaled the first column. Compare with
  // finite differences in the averaged image coordinates.
  Time tmin = Time::parse_time("2003-01-01T11:11:00Z");
  KeplerOrbit orb;
  boost::shared_ptr<OrbitData> od = orb.orbit_data(tmin);
  boost::shared_ptr<Camera> cam(new SimpleCamera);
  boost::shared_ptr<Dem> dem(new SimpleDem(100));
  boost::shared_ptr<RasterImage> img(new MemoryRasterImage(30, 1504, 7));
  boost::shared_ptr<ImageGroundConnection> igc
    (new OrbitDataImageGroundConnection(od, cam, dem, img, "Orig"));
  AveragedImageGroundConnection aigc(igc, 2, 4);
  ImageCoordinate ic(3, 100);
  boost::shared_ptr<GroundCoordinate> gc = aigc.ground_coordinate(ic);
  boost::shared_ptr<CartesianFixed> cf = gc->convert_to_cf();
  blitz::Array<double, 2> jac = aigc.image_coordinate_jac_cf(*cf);
  for(int i = 0; i < 3; ++i) {
    boost::array<double, 3> pp = cf->position, pm = cf->position;
    pp[i] += 1.0;
    pm[i] -= 1.0;
    ImageCoordinate icp = aigc.image_coordinate(Ecr(pp[0], pp[1], pp[2]));
    ImageCoordinate icm = aigc.image_coordinate(Ecr(pm[0], pm[1], pm[2]));
    BOOST_CHECK_SMALL(jac(0, i) - (icp.line - icm.line) / 2, 1e-5);
    BOOST_CHECK_SMALL(jac(1, i) - (icp.sample - icm.sample) / 2, 1e-5);
  }
}

// The RPC offsets are scaled too (it used to scale only the line and sample
// scale), so the RPC gives the averaged image coordinate, pixel k
// centered on the high resolution (k + 0.5) * n - 0.5.
BOOST_AUTO_TEST_CASE(rpc_averaged_coordinate)
{
  boost::shared_ptr<RasterImage> img
    (new VicarLiteRasterImage(stereo_test_data_dir() + "10MAY21-1.img"));
  RasterAveraged ra(img, 2, 3);
  const Rpc& r = img->rpc();
  Geodetic g(r.latitude_offset + 0.3 * r.latitude_scale,
             r.longitude_offset - 0.2 * r.longitude_scale, r.height_offset);
  ImageCoordinate ic = r.image_coordinate(g);
  ImageCoordinate ica = ra.rpc().image_coordinate(g);
  BOOST_CHECK_SMALL(ica.line - ((ic.line + 0.5) / 2 - 0.5), 1e-3);
  BOOST_CHECK_SMALL(ica.sample - ((ic.sample + 0.5) / 3 - 0.5), 1e-3);
}

BOOST_AUTO_TEST_SUITE_END()
