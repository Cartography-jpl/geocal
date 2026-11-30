#include "unit_test_support.h"
#include "magnify_bilinear.h"
#include "memory_raster_image.h"
#include "sub_raster_image.h"
#include "orbit_data_image_ground_connection.h"
#include "simple_dem.h"
#include "ecr.h"
#include "geodetic.h"
#include <memory>
#include <sstream>

using namespace GeoCal;
using namespace blitz;

BOOST_FIXTURE_TEST_SUITE(magnify_bilinear, GlobalFixture)

BOOST_AUTO_TEST_CASE(basic)
{
  std::shared_ptr<RasterImage> data(new MemoryRasterImage(11, 10));
  for(int i = 0; i < data->number_line(); ++i)
    for(int j = 0; j < data->number_sample(); ++j)
      data->write(i, j, i * 10 + j);
  // Magnified pixel k is centered at raw (k + 0.5) / 2 - 0.5. The data is
  // linear, so bilinear interpolation (and linear extrapolation at the
  // edges) is exact.
  auto expect = [](int i, int j) {
    return 10 * ((i + 0.5) / 2 - 0.5) + ((j + 0.5) / 2 - 0.5);
  };
  std::shared_ptr<RasterImage> ra(new MagnifyBilinear(data, 2));
  BOOST_CHECK_EQUAL(ra->number_line(), 22);
  BOOST_CHECK_EQUAL(ra->number_sample(), 20);
  Array<double, 2> rav =
      ra->read_double(0, 0, ra->number_line(), ra->number_sample());
  for(int i = 0; i < ra->number_line(); ++i)
    for(int j = 0; j < ra->number_sample(); ++j) {
      BOOST_CHECK_SMALL(rav(i, j) - expect(i, j), 1e-8);
      Array<double, 2> t = ra->read_double(i, j, 1, 1);
      BOOST_CHECK_SMALL(t(0, 0) - expect(i, j), 1e-8);
      BOOST_CHECK_EQUAL((*ra)(i, j), static_cast<int>(t(0, 0)));
    }
  // Pixels 2 k and 2 k + 1 straddle raw pixel k, so their average is the
  // raw value
  for(int i = 0; i < data->number_line(); ++i)
    for(int j = 0; j < data->number_sample(); ++j)
      BOOST_CHECK_SMALL((rav(2 * i, 2 * j) + rav(2 * i + 1, 2 * j) +
                         rav(2 * i, 2 * j + 1) + rav(2 * i + 1, 2 * j + 1)) /
                                4 -
                            (*data)(i, j),
                        1e-8);

  SubRasterImage rasub(ra, 5, 6, 10, 8);
  BOOST_CHECK_EQUAL(rasub.number_line(), 10);
  BOOST_CHECK_EQUAL(rasub.number_sample(), 8);
  Array<double, 2> rasubv =
      rasub.read_double(0, 0, rasub.number_line(), rasub.number_sample());
  for(int i = 0; i < rasub.number_line(); ++i)
    for(int j = 0; j < rasub.number_sample(); ++j) {
      BOOST_CHECK_SMALL(rasubv(i, j) - expect(i + 5, j + 6), 1e-8);
      Array<double, 2> t = rasub.read_double(i, j, 1, 1);
      BOOST_CHECK_SMALL(t(0, 0) - expect(i + 5, j + 6), 1e-8);
    }
}

// A nonlinear image, compared with bilinear interpolation done directly,
// for a magnification factor of 3 and tiles that don't line up with the raw
// pixels.
BOOST_AUTO_TEST_CASE(nonlinear_mag3)
{
  int nl = 7, ns = 9;
  std::shared_ptr<RasterImage> data(new MemoryRasterImage(nl, ns));
  for(int i = 0; i < nl; ++i)
    for(int j = 0; j < ns; ++j)
      data->write(i, j, (i * i * 3 + j * j * 7 + i * j) % 101);
  auto raw = [&](double l, double s) {
    int l0 = std::min(std::max(static_cast<int>(floor(l)), 0), nl - 2);
    int s0 = std::min(std::max(static_cast<int>(floor(s)), 0), ns - 2);
    double tl = l - l0, ts = s - s0;
    return (*data)(l0, s0) * (1 - tl) * (1 - ts) +
           (*data)(l0, s0 + 1) * (1 - tl) * ts +
           (*data)(l0 + 1, s0) * tl * (1 - ts) +
           (*data)(l0 + 1, s0 + 1) * tl * ts;
  };
  MagnifyBilinear m(data, 3, 2);
  BOOST_CHECK_EQUAL(m.number_line(), 21);
  BOOST_CHECK_EQUAL(m.number_sample(), 27);
  for(int lstart : {0, 4, 13})
    for(int sstart : {0, 5, 20}) {
      Array<double, 2> d = m.read_double(lstart, sstart, 8, 7);
      for(int i = 0; i < 8; ++i)
        for(int j = 0; j < 7; ++j)
          BOOST_CHECK_SMALL(d(i, j) - raw((lstart + i + 0.5) / 3 - 0.5,
                                          (sstart + j + 0.5) / 3 - 0.5),
                            1e-8);
    }
  // Magnification 1 is the original data
  MagnifyBilinear m1(data, 1);
  BOOST_CHECK_EQUAL(m1.number_line(), nl);
  BOOST_CHECK_EQUAL(m1.number_sample(), ns);
  for(int i = 0; i < nl; ++i)
    for(int j = 0; j < ns; ++j)
      BOOST_CHECK_EQUAL(m1(i, j), (*data)(i, j));
}

// The magnified MapInfo and RPC agree with the data
BOOST_AUTO_TEST_CASE(map_info_and_rpc)
{
  MapInfo mi(std::shared_ptr<CoordinateConverter>(new GeodeticConverter), 50,
             60, 50 + 0.25 * 10, 60 - 0.5 * 11, 10, 11);
  std::shared_ptr<RasterImage> data(new MemoryRasterImage(mi));
  MagnifyBilinear m(data, 2);
  BOOST_CHECK_EQUAL(m.map_info().number_x_pixel(), 20);
  BOOST_CHECK_EQUAL(m.map_info().number_y_pixel(), 22);
  BOOST_CHECK_CLOSE(m.map_info().ulc_x(), mi.ulc_x(), 1e-8);
  BOOST_CHECK_CLOSE(m.map_info().lrc_y(), mi.lrc_y(), 1e-8);
  for(int k : {0, 1, 7, 19}) {
    double x, y, xraw, yraw;
    m.map_info().index_to_coordinate(k, k, x, y);
    mi.index_to_coordinate((k + 0.5) / 2 - 0.5, (k + 0.5) / 2 - 0.5, xraw,
                           yraw);
    BOOST_CHECK_CLOSE(x, xraw, 1e-8);
    BOOST_CHECK_CLOSE(y, yraw, 1e-8);
  }
}

BOOST_AUTO_TEST_CASE(accessors_and_print)
{
  std::shared_ptr<RasterImage> data(new MemoryRasterImage(4, 5, 3));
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
    std::shared_ptr<OrbitData> od = orb.orbit_data(tmin);
    std::shared_ptr<Camera> cam(new SimpleCamera);
    std::shared_ptr<Dem> dem(new SimpleDem(100));
    std::shared_ptr<RasterImage> img(new MemoryRasterImage(30, 1504, 7));
    igc = std::make_shared<OrbitDataImageGroundConnection>(od, cam, dem, img);
    mag = std::make_shared<MagnifyBilinearImageGroundConnection>(igc, 2);
  }
  std::shared_ptr<ImageGroundConnection> igc;
  std::shared_ptr<MagnifyBilinearImageGroundConnection> mag;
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
  std::shared_ptr<GroundCoordinate> gc = t.mag->ground_coordinate(ic);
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
  std::shared_ptr<CartesianFixed> p, p2;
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
  std::shared_ptr<CartesianFixed> cf =
      t.mag->ground_coordinate(ic)->convert_to_cf();
  blitz::Array<double, 2> jac = t.mag->image_coordinate_jac_cf(*cf);
  BOOST_REQUIRE_EQUAL(jac.cols(), 3);
  for(int i = 0; i < 3; ++i) {
    std::array<double, 3> pp = cf->position, pm = cf->position;
    pp[static_cast<std::size_t>(i)] += 1.0;
    pm[static_cast<std::size_t>(i)] -= 1.0;
    ImageCoordinate icp = t.mag->image_coordinate(Ecr(pp[0], pp[1], pp[2]));
    ImageCoordinate icm = t.mag->image_coordinate(Ecr(pm[0], pm[1], pm[2]));
    BOOST_CHECK_SMALL(jac(0, i) - (icp.line - icm.line) / 2, 1e-5);
    BOOST_CHECK_SMALL(jac(1, i) - (icp.sample - icm.sample) / 2, 1e-5);
  }
}

// MagnifyBilinear gives the value at magnified pixel (i, j) from the original
// image at ((i + 0.5) / n - 0.5, ...), the same as
// MagnifyBilinearImageGroundConnection, so they line up.
BOOST_AUTO_TEST_CASE(igc_consistent_with_image)
{
  MagIgcSetup t;
  ImageCoordinate ic(11, 301);
  ImageCoordinate ic_image((11 + 0.5) / 2.0 - 0.5, (301 + 0.5) / 2.0 - 0.5);
  std::shared_ptr<GroundCoordinate> gc = t.mag->ground_coordinate(ic);
  ImageCoordinate ic2 = t.igc->image_coordinate(*gc);
  BOOST_CHECK_SMALL(ic2.line - ic_image.line, 1e-5);
  BOOST_CHECK_SMALL(ic2.sample - ic_image.sample, 1e-5);
  // The magnified image value at ic is the original image at the point the
  // igc maps it to (linear data, so interpolation is exact)
  std::shared_ptr<RasterImage> img(new MemoryRasterImage(30, 1504));
  for(int i = 0; i < img->number_line(); ++i)
    for(int j = 0; j < img->number_sample(); ++j)
      img->write(i, j, i * 10 + j);
  MagnifyBilinear m(img, 2);
  BOOST_CHECK_SMALL(
      m.read_double(11, 301, 1, 1)(0, 0) - (10 * ic2.line + ic2.sample), 1e-4);
}

BOOST_AUTO_TEST_CASE(input_map_unchanged)
{
  // Phase 11 finding 119
  MapInfo mi(std::make_shared<GeodeticConverter>(), 10.0, 20.0, 10.013, 19.989,
             13, 11);
  auto raw = std::make_shared<MemoryRasterImage>(mi);
  blitz::Array<double, 1> t0 = mi.transform().copy();
  MagnifyBilinear img(raw, 2);
  BOOST_CHECK(blitz::all(raw->map_info().transform() == t0));
}

BOOST_AUTO_TEST_CASE(igc_dem_serialization)
{
  // A DEM set on the magnified igc survives a round trip (finding 31)
  if(!have_serialize_supported())
    return;
  MagIgcSetup t;
  t.mag->dem(std::make_shared<SimpleDem>(500));
  std::string d = serialize_write_string(t.mag);
  auto r = serialize_read_string<MagnifyBilinearImageGroundConnection>(d);
  BOOST_CHECK_CLOSE(dynamic_cast<const SimpleDem&>(r->dem()).h(), 500.0, 1e-8);
  BOOST_CHECK_CLOSE(dynamic_cast<const SimpleDem&>(
                        r->original_image_ground_connection()->dem())
                        .h(),
                    100.0, 1e-8);
  BOOST_CHECK_EQUAL(r->magnification_factor(), 2);
  ImageCoordinate ic(11, 301);
  BOOST_CHECK(GeoCal::distance(*r->ground_coordinate(ic),
                               *t.mag->ground_coordinate(ic)) < 1e-6);
}

BOOST_AUTO_TEST_SUITE_END()
