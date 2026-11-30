#include "unit_test_support.h"
#include "scale_image.h"
#include "orbit_data_image_ground_connection.h"
#include "memory_raster_image.h"
#include "raster_image_multi_band_variable.h"
#include "simple_dem.h"
#include "orbit.h"
#include <memory>
#include <sstream>

using namespace GeoCal;
using namespace blitz;

class ScaleImageFixture : public GlobalFixture {
public:
  ScaleImageFixture() : img(new MemoryRasterImage(10, 12))
  {
    for(int i = 0; i < 10; ++i)
      for(int j = 0; j < 12; ++j)
        img->write(i, j, 100 * i + j);
  }
  std::shared_ptr<MemoryRasterImage> img;
};

BOOST_FIXTURE_TEST_SUITE(scale_image, ScaleImageFixture)

BOOST_AUTO_TEST_CASE(scale_image)
{
  ScaleImage s(img, 0.25);
  BOOST_CHECK_EQUAL(s.number_line(), 10);
  BOOST_CHECK_EQUAL(s.number_sample(), 12);
  BOOST_CHECK_CLOSE(s.scale_factor(), 0.25, 1e-10);
  BOOST_CHECK(s.raw_data() == img);
  for(int i = 0; i < 10; ++i)
    for(int j = 0; j < 12; ++j)
      BOOST_CHECK_CLOSE(s.read_double(i, j, 1, 1)(0, 0), 0.25 * (100 * i + j),
                        1e-10);
  // Bigger block
  Array<double, 2> a = s.read_double(2, 3, 4, 5);
  BOOST_REQUIRE_EQUAL(a.rows(), 4);
  BOOST_REQUIRE_EQUAL(a.cols(), 5);
  for(int i = 0; i < 4; ++i)
    for(int j = 0; j < 5; ++j)
      BOOST_CHECK_CLOSE(a(i, j), 0.25 * (100 * (i + 2) + (j + 3)), 1e-10);
  // Integer read truncates (it is a CalcRaster, the data is double)
  BOOST_CHECK_EQUAL(s(4, 0), 100);
  // Changing the underlying data is seen (here, the cache is only valid for
  // the tile, so a read after changing a different tile sees the new value).
  img->write(9, 11, 0);
  BOOST_CHECK_SMALL(s.read_double(9, 11, 1, 1)(0, 0), 1e-10);
  // A scale of 1 and 0
  ScaleImage s1(img, 1.0);
  BOOST_CHECK_CLOSE(s1.read_double(3, 4, 1, 1)(0, 0), 304.0, 1e-10);
  ScaleImage s0(img, 0.0);
  BOOST_CHECK_SMALL(s0.read_double(3, 4, 1, 1)(0, 0), 1e-10);
  std::ostringstream os;
  os << s;
  BOOST_CHECK(os.str().contains("ScaleImage"));
  BOOST_CHECK(os.str().contains("scale factor: 0.25"));
  BOOST_CHECK_THROW(s.read_double(0, 0, 11, 1), Exception);
}

BOOST_AUTO_TEST_CASE(scale_image_serialization)
{
  if(!have_serialize_supported())
    return;
  std::shared_ptr<ScaleImage> s = std::make_shared<ScaleImage>(img, 0.5);
  std::string d = serialize_write_string(s);
  std::shared_ptr<ScaleImage> sr = serialize_read_string<ScaleImage>(d);
  BOOST_CHECK_CLOSE(sr->scale_factor(), 0.5, 1e-10);
  BOOST_CHECK_EQUAL(sr->number_line(), 10);
  BOOST_CHECK_CLOSE(sr->read_double(5, 6, 1, 1)(0, 0), 0.5 * 506, 1e-10);
}

BOOST_AUTO_TEST_CASE(scale_image_multi_band)
{
  std::shared_ptr<MemoryRasterImage> img2 =
      std::make_shared<MemoryRasterImage>(10, 12);
  for(int i = 0; i < 10; ++i)
    for(int j = 0; j < 12; ++j)
      img2->write(i, j, -(j + 7 * i));
  std::shared_ptr<RasterImageMultiBandVariable> mb =
      std::make_shared<RasterImageMultiBandVariable>();
  mb->add_raster_image(img);
  mb->add_raster_image(img2);
  ScaleImageMultiBand s(mb, 2.0);
  BOOST_CHECK_EQUAL(s.number_band(), 2);
  BOOST_CHECK_CLOSE(s.scale_factor(), 2.0, 1e-10);
  BOOST_CHECK(s.raw_data() == mb);
  Array<double, 3> a = s.read_double(1, 2, 3, 4);
  BOOST_REQUIRE_EQUAL(a.extent(0), 2);
  BOOST_REQUIRE_EQUAL(a.extent(1), 3);
  BOOST_REQUIRE_EQUAL(a.extent(2), 4);
  for(int i = 0; i < 3; ++i)
    for(int j = 0; j < 4; ++j) {
      BOOST_CHECK_CLOSE(a(0, i, j), 2.0 * (100 * (i + 1) + (j + 2)), 1e-10);
      BOOST_CHECK_CLOSE(a(1, i, j), -2.0 * ((j + 2) + 7 * (i + 1)), 1e-10);
    }
  std::ostringstream os;
  os << s;
  BOOST_CHECK(os.str().contains("ScaleImageMultiBand"));
  if(!have_serialize_supported())
    return;
  std::shared_ptr<ScaleImageMultiBand> ss =
      std::make_shared<ScaleImageMultiBand>(mb, 2.0);
  std::string d = serialize_write_string(ss);
  std::shared_ptr<ScaleImageMultiBand> sr =
      serialize_read_string<ScaleImageMultiBand>(d);
  BOOST_CHECK_EQUAL(sr->number_band(), 2);
  Array<double, 3> a2 = sr->read_double(1, 2, 3, 4);
  BOOST_CHECK_MATRIX_CLOSE_TOL(a2, a, 1e-10);
}

BOOST_AUTO_TEST_CASE(scale_image_ground_connection)
{
  Time tmin = Time::parse_time("2003-01-01T11:11:00Z");
  KeplerOrbit orb;
  std::shared_ptr<OrbitData> od = orb.orbit_data(tmin);
  std::shared_ptr<Camera> cam(new SimpleCamera);
  std::shared_ptr<Dem> dem(new SimpleDem(100));
  std::shared_ptr<MemoryRasterImage> cimg = std::make_shared<MemoryRasterImage>(
      cam->number_line(0), cam->number_sample(0), 8);
  std::shared_ptr<OrbitDataImageGroundConnection> igc(
      new OrbitDataImageGroundConnection(od, cam, dem, cimg));
  ScaleImageGroundConnection sigc(igc, 1.5);
  // The geometry is unchanged
  ImageCoordinate ic(1.0, 1504 / 2);
  Geodetic g1(*igc->ground_coordinate(ic));
  Geodetic g2(*sigc.ground_coordinate(ic));
  BOOST_CHECK_SMALL(distance(g1, g2), 1e-6);
  ImageCoordinate ic2 = sigc.image_coordinate(g1);
  BOOST_CHECK_SMALL(ic2.line - ic.line, 1e-4);
  BOOST_CHECK_SMALL(ic2.sample - ic.sample, 1e-4);
  // The data is scaled
  BOOST_REQUIRE(sigc.image());
  BOOST_CHECK_CLOSE(sigc.image()->read_double(0, 4, 1, 1)(0, 0), 12.0, 1e-10);
  BOOST_CHECK_CLOSE(igc->image()->read_double(0, 4, 1, 1)(0, 0), 8.0, 1e-10);
  std::ostringstream os;
  os << sigc;
  BOOST_CHECK(os.str().contains("ScaleImageGroundConnection"));
  // Without a multiband image, we have none
  BOOST_CHECK(!sigc.image_multi_band());
  // Serialization
  if(!have_serialize_supported())
    return;
  std::shared_ptr<ScaleImageGroundConnection> ps =
      std::make_shared<ScaleImageGroundConnection>(igc, 1.5);
  std::string d = serialize_write_string(ps);
  std::shared_ptr<ScaleImageGroundConnection> psr =
      serialize_read_string<ScaleImageGroundConnection>(d);
  BOOST_CHECK_CLOSE(psr->image()->read_double(0, 4, 1, 1)(0, 0), 12.0, 1e-10);
  BOOST_CHECK_SMALL(
      distance(*psr->ground_coordinate(ic), *igc->ground_coordinate(ic)), 1e-6);
}

BOOST_AUTO_TEST_CASE(calc_raster_multi_band_out_of_range)
{
  // Bug hunt finding 102 (K10): a new CalcRasterMultiBand returned an
  // empty array for read_double(-1, -1, 0, 0), its cache's initial start.
  std::shared_ptr<RasterImageMultiBandVariable> mb =
      std::make_shared<RasterImageMultiBandVariable>();
  mb->add_raster_image(img);
  mb->add_raster_image(img);
  ScaleImageMultiBand s(mb, 2.0);
  BOOST_CHECK_THROW(s.read_double(-1, -1, 0, 0), Exception);
  s.read_double(1, 2, 3, 4);
  BOOST_CHECK_THROW(s.read_double(-1, -1, 0, 0), Exception);
  BOOST_CHECK_THROW(s.read_double(1, 2, 30, 4), Exception);
}

BOOST_AUTO_TEST_SUITE_END()
