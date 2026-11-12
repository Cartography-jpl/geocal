#include "unit_test_support.h"
#include "magnify_bilinear.h"
#include "memory_raster_image.h"
#include "sub_raster_image.h"
#include "orbit_data_image_ground_connection.h"
#include "simple_dem.h"
#include "ecr.h"
#include <sstream>

using namespace GeoCal;
using namespace blitz;

BOOST_FIXTURE_TEST_SUITE(magnify_bilinear, GlobalFixture)

BOOST_AUTO_TEST_CASE(basic)
{
  boost::shared_ptr<RasterImage> data(new MemoryRasterImage(11, 10));
  int val = 0;
  for(int i = 0; i < data->number_line(); ++i)
    for(int j = 0; j < data->number_sample(); ++j, ++val)
      data->write(i, j, val);
  boost::shared_ptr<RasterImage> ra(new MagnifyBilinear(data, 2.0));
  BOOST_CHECK_EQUAL(ra->number_line(), 20);
  BOOST_CHECK_EQUAL(ra->number_sample(), 18);
  for(int i = 0; i < ra->number_line(); ++i)
    for(int j = 0; j < ra->number_sample(); ++j)
      BOOST_CHECK_EQUAL((*ra)(i, j),
                        static_cast<int>(data->interpolate(i / 2.0, j / 2.0)));
  Array<double, 2> rav =
      ra->read_double(0, 0, ra->number_line(), ra->number_sample());
  for(int i = 0; i < ra->number_line(); ++i)
    for(int j = 0; j < ra->number_sample(); ++j)
      BOOST_CHECK_CLOSE(rav(i, j), data->interpolate(i / 2.0, j / 2.0), 1e-8);
  for(int i = 0; i < ra->number_line(); ++i)
    for(int j = 0; j < ra->number_sample(); ++j) {
      Array<double, 2> t = ra->read_double(i, j, 1, 1);
      BOOST_CHECK_CLOSE(t(0, 0), data->interpolate(i / 2.0, j / 2.0), 1e-8);
    }

  SubRasterImage rasub(ra, 5, 6, 10, 8);
  BOOST_CHECK_EQUAL(rasub.number_line(), 10);
  BOOST_CHECK_EQUAL(rasub.number_sample(), 8);
  for(int i = 0; i < rasub.number_line(); ++i)
    for(int j = 0; j < rasub.number_sample(); ++j)
      BOOST_CHECK_EQUAL(rasub(i, j), static_cast<int>(data->interpolate(
                                         (i + 5) / 2.0, (j + 6) / 2.0)));
  Array<double, 2> rasubv =
      rasub.read_double(0, 0, rasub.number_line(), rasub.number_sample());
  for(int i = 0; i < rasub.number_line(); ++i)
    for(int j = 0; j < rasub.number_sample(); ++j)
      BOOST_CHECK_CLOSE(rasubv(i, j),
                        data->interpolate((i + 5) / 2.0, (j + 6) / 2.0), 1e-8);
  for(int i = 0; i < rasub.number_line(); ++i)
    for(int j = 0; j < rasub.number_sample(); ++j) {
      Array<double, 2> t = rasub.read_double(i, j, 1, 1);
      BOOST_CHECK_CLOSE(t(0, 0),
                        data->interpolate((i + 5) / 2.0, (j + 6) / 2.0), 1e-8);
    }
}

BOOST_AUTO_TEST_CASE(accessors_and_print)
{
  boost::shared_ptr<RasterImage> data(new MemoryRasterImage(4, 5, 3));
  MagnifyBilinear m(data, 3);
  BOOST_CHECK_EQUAL(m.magnification_factor(), 3);
  BOOST_CHECK(m.underlying_data() == data);
  std::ostringstream os;
  os << m;
  BOOST_CHECK(os.str().contains("magfactor: 3"));
}

namespace {
struct MagIgcSetup {
  MagIgcSetup()
  {
    Time tmin = Time::parse_time("2003-01-01T11:11:00Z");
    KeplerOrbit orb;
    boost::shared_ptr<OrbitData> od = orb.orbit_data(tmin);
    boost::shared_ptr<Camera> cam(new SimpleCamera);
    boost::shared_ptr<Dem> dem(new SimpleDem(100));
    boost::shared_ptr<RasterImage> img(new MemoryRasterImage(30, 1504, 7));
    igc.reset(new OrbitDataImageGroundConnection(od, cam, dem, img));
    mag.reset(new MagnifyBilinearImageGroundConnection(igc, 2));
  }
  boost::shared_ptr<ImageGroundConnection> igc;
  boost::shared_ptr<MagnifyBilinearImageGroundConnection> mag;
};
}

BOOST_AUTO_TEST_CASE(igc_basic)
{
  MagIgcSetup t;
  BOOST_CHECK_EQUAL(t.mag->magnification_factor(), 2);
  BOOST_CHECK(t.mag->original_image_ground_connection() == t.igc);
  BOOST_CHECK_EQUAL(t.mag->number_line(), t.igc->number_line() * 2);
  BOOST_CHECK_EQUAL(t.mag->number_sample(), t.igc->number_sample() * 2);
  // Round trip through the magnified igc
  ImageCoordinate ic(11, 301);
  boost::shared_ptr<GroundCoordinate> gc = t.mag->ground_coordinate(ic);
  ImageCoordinate ic2 = t.mag->image_coordinate(*gc);
  BOOST_CHECK_SMALL(ic2.line - ic.line, 1e-4);
  BOOST_CHECK_SMALL(ic2.sample - ic.sample, 1e-4);
  ImageCoordinate ic3;
  bool success;
  t.mag->image_coordinate_with_status(*gc, ic3, success);
  BOOST_CHECK(success);
  BOOST_CHECK_SMALL(ic3.line - ic.line, 1e-4);
  // Magnified pixel (l, s) is at ((l + 0.5) / 2 - 0.5, ...) of the original
  ImageCoordinate ic_orig((11 + 0.5) / 2 - 0.5, (301 + 0.5) / 2 - 0.5);
  BOOST_CHECK(GeoCal::distance(*gc, *t.igc->ground_coordinate(ic_orig)) < 1e-6);
  BOOST_CHECK(GeoCal::distance(
                  *t.mag->ground_coordinate_approx_height(ic, 50),
                  *t.igc->ground_coordinate_approx_height(ic_orig, 50)) < 1e-6);
  CartesianFixedLookVector lv, lv2;
  boost::shared_ptr<CartesianFixed> p, p2;
  t.mag->cf_look_vector(ic, lv, p);
  t.igc->cf_look_vector(ic_orig, lv2, p2);
  for(std::size_t i = 0; i < 3; ++i)
    BOOST_CHECK_CLOSE(lv.look_vector[i], lv2.look_vector[i], 1e-8);
  std::ostringstream os;
  os << *t.mag;
  BOOST_CHECK(os.str().contains("MagnifyBilinearImageGroundConnection"));
  BOOST_CHECK_EQUAL(t.mag->parameter().rows(), 0);
}

BOOST_AUTO_TEST_CASE(igc_jacobian)
{
  // The magnified image coordinate changes by the magnification factor
  // times as fast as the original. Compare with finite differences.
  MagIgcSetup t;
  ImageCoordinate ic(11, 301);
  boost::shared_ptr<CartesianFixed> cf =
      t.mag->ground_coordinate(ic)->convert_to_cf();
  blitz::Array<double, 2> jac = t.mag->image_coordinate_jac_cf(*cf);
  BOOST_REQUIRE_EQUAL(jac.cols(), 3);
  for(int i = 0; i < 3; ++i) {
    boost::array<double, 3> pp = cf->position, pm = cf->position;
    pp[static_cast<std::size_t>(i)] += 1.0;
    pm[static_cast<std::size_t>(i)] -= 1.0;
    ImageCoordinate icp = t.mag->image_coordinate(Ecr(pp[0], pp[1], pp[2]));
    ImageCoordinate icm = t.mag->image_coordinate(Ecr(pm[0], pm[1], pm[2]));
    BOOST_CHECK_SMALL(jac(0, i) - (icp.line - icm.line) / 2, 1e-5);
    BOOST_CHECK_SMALL(jac(1, i) - (icp.sample - icm.sample) / 2, 1e-5);
  }
}

// MagnifyBilinear gives the value at magnified pixel (i, j) from the original
// image at (i / n, j / n), but MagnifyBilinearImageGroundConnection uses
// ((i + 0.5) / n - 0.5, ...) for the same pixel (like RasterAveraged). These
// are inconsistent by a quarter pixel for n = 2, so an image and igc magnified
// the same way don't line up. Left as an expected failure, reported as a
// possible bug.
BOOST_AUTO_TEST_CASE(igc_consistent_with_image,
                     *boost::unit_test::expected_failures(2))
{
  MagIgcSetup t;
  ImageCoordinate ic(11, 301);
  ImageCoordinate ic_image(11 / 2.0, 301 / 2.0);
  boost::shared_ptr<GroundCoordinate> gc = t.mag->ground_coordinate(ic);
  ImageCoordinate ic2 = t.igc->image_coordinate(*gc);
  BOOST_CHECK_SMALL(ic2.line - ic_image.line, 1e-6);
  BOOST_CHECK_SMALL(ic2.sample - ic_image.sample, 1e-6);
}

BOOST_AUTO_TEST_SUITE_END()
