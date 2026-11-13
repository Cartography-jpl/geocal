// Table entries for the basic classes: coordinates, cameras, simple images,
// matchers, time tables, simple orbits and ground connections. These all
// have synthetic data, and most were already round tripped by the test for
// the class itself.
#include "serialize_all_instances.h"
#include "aircraft_orbit_data.h"
#include "camera_radial_distortion.h"
#include "ccorr_lsm_matcher.h"
#include "ccorr_matcher.h"
#include "combine_orbit.h"
#include "constant_raster_image.h"
#include "memory_dem.h"
#include "geocal_datum.h"
#include "coordinate_converter.h"
#include "covariance.h"
#include "ecr.h"
#include "eci.h"
#include "geodetic.h"
#include "igc_array.h"
#include "image_coordinate.h"
#include "ipi.h"
#include "ipi_image_ground_connection.h"
#include "lsm_matcher.h"
#include "map_info.h"
#include "memory_raster_image.h"
#include "orbit.h"
#include "orbit_array.h"
#include "orbit_data_image_ground_connection.h"
#include "orbit_quaternion_list_offset.h"
#include "phase_correlation_matcher.h"
#include "piecewise_linear.h"
#include "planet_coordinate.h"
#include "quaternion_camera.h"
#include "quick_mosaic.h"
#include "raster_averaged.h"
#include "magnify_replicate.h"
#include "raster_image_multi_band_variable.h"
#include "refraction_sdp.h"
#include "rolling_shutter_constant_time_table.h"
#include "simple_dem.h"
#include "spice_helper.h"
#include "statistic.h"
#include "tle_orbit.h"
#include "velocity_aberration_exact.h"
#include "ypr_orbit_data.h"

using namespace GeoCal;
using namespace blitz;

namespace {
Time t0()
{
  return Time::time_pgs(215077459.472);
}

boost::shared_ptr<RasterImage> mem_img(int nl = 12, int ns = 10, int off = 0)
{
  auto img = boost::make_shared<MemoryRasterImage>(nl, ns);
  for(int i = 0; i < nl; ++i)
    for(int j = 0; j < ns; ++j)
      img->write(i, j, off + i * ns + j);
  return img;
}

boost::shared_ptr<RasterImageMultiBandVariable> mem_mb()
{
  auto mb = boost::make_shared<RasterImageMultiBandVariable>();
  mb->add_raster_image(mem_img(12, 10, 0));
  mb->add_raster_image(mem_img(12, 10, 5));
  return mb;
}

MapInfo map_info()
{
  boost::shared_ptr<CoordinateConverter> cc(new GeodeticConverter());
  return MapInfo(cc, -120.0, 35.0, -119.9, 34.9, 10, 12);
}

void check_image(const RasterImage& a, const RasterImage& b)
{
  BOOST_CHECK_EQUAL(a.number_line(), b.number_line());
  BOOST_CHECK_EQUAL(a.number_sample(), b.number_sample());
  BOOST_CHECK_EQUAL(a(1, 2), b(1, 2));
}

template<class T> void check_gc(const T& a, const T& b)
{
  BOOST_CHECK_CLOSE(a.position[0], b.position[0], 1e-8);
  BOOST_CHECK_CLOSE(a.position[1], b.position[1], 1e-8);
  BOOST_CHECK_CLOSE(a.position[2], b.position[2], 1e-8);
}

template<class T> void check_geo(const T& a, const T& b)
{
  BOOST_CHECK_CLOSE(a.latitude(), b.latitude(), 1e-8);
  BOOST_CHECK_CLOSE(a.longitude(), b.longitude(), 1e-8);
  BOOST_CHECK_CLOSE(a.height_reference_surface(), b.height_reference_surface(),
                    1e-8);
}

template<class T> void check_camera(const T& a, const T& b)
{
  BOOST_CHECK_EQUAL(a.number_line(0), b.number_line(0));
  BOOST_CHECK_EQUAL(a.number_sample(0), b.number_sample(0));
  FrameCoordinate fc(0.5, 4.5);
  ScLookVector la = a.sc_look_vector(fc, 0);
  ScLookVector lb = b.sc_look_vector(fc, 0);
  for(std::size_t i = 0; i < 3; ++i)
    BOOST_CHECK_CLOSE(la.look_vector[i], lb.look_vector[i], 1e-8);
}

boost::shared_ptr<Orbit> kepler()
{
  return boost::make_shared<KeplerOrbit>(t0(), t0() + 1000);
}

void check_orbit(const Orbit& a, const Orbit& b)
{
  Time t = t0() + 100;
  auto oa = a.orbit_data(t);
  auto ob = b.orbit_data(t);
  for(std::size_t i = 0; i < 3; ++i)
    BOOST_CHECK_CLOSE(oa->position_ci()->position[i],
                      ob->position_ci()->position[i], 1e-6);
}

boost::shared_ptr<ImageGroundConnection> igc()
{
  boost::shared_ptr<Orbit> orb = kepler();
  boost::shared_ptr<OrbitData> od = orb->orbit_data(t0() + 100);
  boost::shared_ptr<Camera> cam(new SimpleCamera);
  boost::shared_ptr<Dem> dem(new SimpleDem(100));
  boost::shared_ptr<RasterImage> img(
      new ConstantRasterImage(cam->number_line(0), cam->number_sample(0), 10));
  return boost::make_shared<OrbitDataImageGroundConnection>(od, cam, dem, img);
}

void check_igc(const ImageGroundConnection& a, const ImageGroundConnection& b)
{
  ImageCoordinate ic(0.0, 1504 / 2);
  Geodetic ga(*a.ground_coordinate(ic));
  Geodetic gb(*b.ground_coordinate(ic));
  BOOST_CHECK_CLOSE(ga.latitude(), gb.latitude(), 1e-6);
  BOOST_CHECK_CLOSE(ga.longitude(), gb.longitude(), 1e-6);
}

const std::string test_tle =
    "1 25544U 98067A   15299.90708094  .00011146  00000-0  17215-3 0  9995\n"
    "2 25544  51.6444 146.6664 0006740  82.5539   7.0440 15.54629204968532\n";
}

void GeoCal::add_serialize_instances_basic(SerializeInstanceTable& t)
{
  // Coordinates
  add_object<Geodetic>(
      t, "Geodetic",
      []() { return boost::make_shared<Geodetic>(10.5, -20.25, 30.0); },
      check_geo<Geodetic>);
  add_object<Geocentric>(
      t, "Geocentric",
      []() { return boost::make_shared<Geocentric>(10.5, -20.25, 30.0); },
      check_geo<Geocentric>);
  add_object<Ecr>(
      t, "Ecr", []() { return boost::make_shared<Ecr>(6.4e6, 1.0e5, -2.0e5); },
      check_gc<Ecr>);
  add_object<Eci>(
      t, "Eci", []() { return boost::make_shared<Eci>(7.0e6, 1.0e5, -2.0e5); },
      check_gc<Eci>);
  add_object<PlanetFixed>(
      t, "PlanetFixed",
      []() {
        return boost::make_shared<PlanetFixed>(3.4e6, 1.0e5, -2.0e5,
                                               PlanetConstant::MARS_NAIF_CODE);
      },
      [](const PlanetFixed& a, const PlanetFixed& b) {
        check_gc(a, b);
        BOOST_CHECK_EQUAL(a.naif_code(), b.naif_code());
      });
  add_object<PlanetInertial>(
      t, "PlanetInertial",
      []() {
        return boost::make_shared<PlanetInertial>(
            3.4e6, 1.0e5, -2.0e5, PlanetConstant::MARS_NAIF_CODE);
      },
      [](const PlanetInertial& a, const PlanetInertial& b) {
        check_gc(a, b);
        BOOST_CHECK_EQUAL(a.naif_code(), b.naif_code());
      });
  add_object<Planetocentric>(
      t, "Planetocentric",
      []() {
        return boost::make_shared<Planetocentric>(
            10.5, -20.25, 30.0, PlanetConstant::MARS_NAIF_CODE);
      },
      [](const Planetocentric& a, const Planetocentric& b) {
        BOOST_CHECK_CLOSE(a.latitude(), b.latitude(), 1e-8);
        BOOST_CHECK_CLOSE(a.longitude(), b.longitude(), 1e-8);
        BOOST_CHECK_EQUAL(a.naif_code(), b.naif_code());
      });
  add_object<PlanetocentricConverter>(
      t, "PlanetocentricConverter",
      []() {
        return boost::make_shared<PlanetocentricConverter>(
            PlanetConstant::MARS_NAIF_CODE);
      },
      [](const PlanetocentricConverter& a, const PlanetocentricConverter& b) {
        BOOST_CHECK_EQUAL(a.naif_code(), b.naif_code());
        BOOST_CHECK(a.is_same(b));
      });
  add_object<GeodeticConverter>(
      t, "GeodeticConverter",
      []() { return boost::make_shared<GeodeticConverter>(); },
      [](const GeodeticConverter& a, const GeodeticConverter& b) {
        BOOST_CHECK(a.is_same(b));
      });
  add_object<ImageCoordinate>(
      t, "ImageCoordinate",
      []() { return boost::make_shared<ImageCoordinate>(1.5, 2.5); },
      [](const ImageCoordinate& a, const ImageCoordinate& b) {
        BOOST_CHECK(a == b);
      });
  add_object<MapInfo>(
      t, "MapInfo", []() { return boost::make_shared<MapInfo>(map_info()); },
      [](const MapInfo& a, const MapInfo& b) {
        BOOST_CHECK_EQUAL(a.number_x_pixel(), b.number_x_pixel());
        BOOST_CHECK_EQUAL(a.number_y_pixel(), b.number_y_pixel());
        BOOST_CHECK_CLOSE(a.ulc_x(), b.ulc_x(), 1e-8);
        BOOST_CHECK_CLOSE(a.lrc_y(), b.lrc_y(), 1e-8);
        BOOST_CHECK(a.coordinate_converter().is_same(b.coordinate_converter()));
      });

  // Statistics
  add_object<Covariance>(
      t, "Covariance",
      []() {
        auto c = boost::make_shared<Covariance>();
        c->add(1, 2);
        c->add(2, 5);
        c->add(3, 5);
        return c;
      },
      [](const Covariance& a, const Covariance& b) {
        BOOST_CHECK_EQUAL(a.count(), b.count());
        BOOST_CHECK_CLOSE(a.covariance(), b.covariance(), 1e-8);
      });
  add_object<Statistic>(
      t, "Statistic",
      []() {
        auto s = boost::make_shared<Statistic>();
        s->add(1.5);
        s->add(2.5);
        s->add(7.0);
        return s;
      },
      [](const Statistic& a, const Statistic& b) {
        BOOST_CHECK_EQUAL(a.count(), b.count());
        BOOST_CHECK_CLOSE(a.mean(), b.mean(), 1e-8);
        BOOST_CHECK_CLOSE(a.max(), b.max(), 1e-8);
      });

  // Cameras
  add_object<SimpleCamera>(
      t, "SimpleCamera", []() { return boost::make_shared<SimpleCamera>(); },
      check_camera<SimpleCamera>);
  add_object<QuaternionCamera>(
      t, "QuaternionCamera",
      []() {
        return boost::make_shared<QuaternionCamera>(
            quat_rot("zyx", 0.1, 0.2, 0.3), 3375, 3648, 1.0 / 2500000,
            1.0 / 2500000, 1.0, FrameCoordinate(1688.0, 1824.5),
            QuaternionCamera::LINE_IS_Y);
      },
      check_camera<QuaternionCamera>);
  add_object<CameraRadialDistortion>(
      t, "CameraRadialDistortion",
      []() {
        Array<double, 1> k(3);
        k = 0.00734339259200545, -0.0000283758786362417,
        -0.0000000128419891240271;
        return boost::make_shared<CameraRadialDistortion>(
            boost::math::quaternion<double>(1, 0, 0, 0), k, 1, 5000, 7e-3, 7e-3,
            352.9271664, FrameCoordinate(-0.07, 2580.0));
      },
      check_camera<CameraRadialDistortion>);
  add_object<SubCamera>(
      t, "SubCamera",
      []() {
        boost::shared_ptr<Camera> cam(new SimpleCamera);
        return boost::make_shared<SubCamera>(cam, 0, 100, 1, 200);
      },
      check_camera<SubCamera>);

  // Images
  add_object<MemoryRasterImage>(
      t, "MemoryRasterImage",
      []() { return boost::make_shared<MemoryRasterImage>(12, 10, 4); },
      check_image);
  add_object<ConstantRasterImage>(
      t, "ConstantRasterImage",
      []() { return boost::make_shared<ConstantRasterImage>(12, 10, 7); },
      check_image);
  add_object<RasterAveraged>(
      t, "RasterAveraged",
      []() { return boost::make_shared<RasterAveraged>(mem_img(), 2, 3); },
      check_image);
  add_object<MagnifyReplicate>(
      t, "MagnifyReplicate",
      []() { return boost::make_shared<MagnifyReplicate>(mem_img(), 3); },
      [](const MagnifyReplicate& a, const MagnifyReplicate& b) {
        check_image(a, b);
        BOOST_CHECK_EQUAL(a.magfactor(), b.magfactor());
        BOOST_CHECK_EQUAL(b.number_line(), 36);
        BOOST_CHECK_EQUAL(b.number_sample(), 30);
      });
  add_object<RasterAveragedMultiBand>(
      t, "RasterAveragedMultiBand",
      []() {
        return boost::make_shared<RasterAveragedMultiBand>(mem_mb(), 2, 3);
      },
      [](const RasterAveragedMultiBand& a, const RasterAveragedMultiBand& b) {
        BOOST_CHECK_EQUAL(a.number_band(), b.number_band());
        check_image(a.raster_image(1), b.raster_image(1));
      });
  add_object<RasterImageMultiBandVariable>(
      t, "RasterImageMultiBandVariable", []() { return mem_mb(); },
      [](const RasterImageMultiBandVariable& a,
         const RasterImageMultiBandVariable& b) {
        BOOST_CHECK_EQUAL(a.number_band(), b.number_band());
        check_image(a.raster_image(1), b.raster_image(1));
      });
  add_object<QuickMosaic>(
      t, "QuickMosaic",
      []() {
        std::vector<boost::shared_ptr<RasterImage>> ilist;
        auto img = boost::make_shared<MemoryRasterImage>(map_info());
        img->data()(1, 1) = 5;
        ilist.push_back(img);
        return boost::make_shared<QuickMosaic>(map_info(), ilist);
      },
      check_image);

  // Matchers
  add_object<CcorrMatcher>(t, "CcorrMatcher",
                           []() { return boost::make_shared<CcorrMatcher>(); });
  add_object<LsmMatcher>(t, "LsmMatcher",
                         []() { return boost::make_shared<LsmMatcher>(); });
  add_object<CcorrLsmMatcher>(t, "CcorrLsmMatcher", []() {
    return boost::make_shared<CcorrLsmMatcher>();
  });
  add_object<PhaseCorrelationMatcher>(t, "PhaseCorrelationMatcher", []() {
    return boost::make_shared<PhaseCorrelationMatcher>();
  });

  // Time tables
  add_object<ConstantSpacingTimeTable>(
      t, "ConstantSpacingTimeTable",
      []() {
        return boost::make_shared<ConstantSpacingTimeTable>(t0(), t0() + 10,
                                                            0.1);
      },
      [](const ConstantSpacingTimeTable& a, const ConstantSpacingTimeTable& b) {
        BOOST_CHECK_EQUAL(a.max_line(), b.max_line());
        BOOST_CHECK_CLOSE(a.time_space(), b.time_space(), 1e-8);
      });
  add_object<MeasuredTimeTable>(
      t, "MeasuredTimeTable",
      []() {
        std::vector<Time> tlist;
        tlist.reserve(5);
        for(int i = 0; i < 5; ++i)
          tlist.push_back(t0() + i * 0.5);
        return boost::make_shared<MeasuredTimeTable>(tlist, 2);
      },
      [](const MeasuredTimeTable& a, const MeasuredTimeTable& b) {
        BOOST_CHECK_EQUAL(a.min_line(), b.min_line());
        BOOST_CHECK_EQUAL(a.max_line(), b.max_line());
        BOOST_CHECK_CLOSE(a.min_time() - t0() + 1, b.min_time() - t0() + 1,
                          1e-8);
        BOOST_CHECK_CLOSE(a.max_time() - t0() + 1, b.max_time() - t0() + 1,
                          1e-8);
      });
  add_object<RollingShutterConstantTimeTable>(
      t, "RollingShutterConstantTimeTable", []() {
        return boost::make_shared<RollingShutterConstantTimeTable>(
            t0(), t0() + 10, 1e-3);
      });
  add_object<PiecewiseLinear>(
      t, "PiecewiseLinear",
      []() {
        Array<Time, 1> x(3);
        Array<int, 1> tp(2);
        x = t0(), t0() + 10, t0() + 20;
        tp = PiecewiseLinear::LINEAR, PiecewiseLinear::LINEAR_TO_ZERO;
        Array<double, 1> y(2);
        y = 1.5, 2.5;
        return boost::make_shared<PiecewiseLinear>(x, y, tp);
      },
      [](const PiecewiseLinear& a, const PiecewiseLinear& b) {
        BOOST_CHECK_CLOSE(a.value(t0() + 5), b.value(t0() + 5), 1e-8);
        BOOST_CHECK_CLOSE(a.value(t0() + 15), b.value(t0() + 15), 1e-8);
      });

  // Orbits and orbit data
  add_object<CombineOrbit>(
      t, "CombineOrbit",
      []() {
        auto c = boost::make_shared<CombineOrbit>();
        c->add_orbit(kepler());
        return c;
      },
      [](const CombineOrbit& a, const CombineOrbit& b) { check_orbit(a, b); });
  add_object<TleOrbit>(
      t, "TleOrbit", []() { return boost::make_shared<TleOrbit>(test_tle); },
      [](const TleOrbit& a, const TleOrbit& b) {
        BOOST_CHECK_EQUAL(a.tle(), b.tle());
      });
  add_object<OrbitScCoorOffset>(
      t, "OrbitScCoorOffset",
      []() {
        Array<double, 1> off(3);
        off = 1.0, 2.0, 3.0;
        return boost::make_shared<OrbitScCoorOffset>(kepler(), off);
      },
      [](const OrbitScCoorOffset& a, const OrbitScCoorOffset& b) {
        check_orbit(a, b);
      });
  add_object<YprOrbitData>(
      t, "YprOrbitData",
      []() {
        boost::array<double, 3> vel = {{0, 7000, 0}};
        boost::shared_ptr<CartesianFixed> pos(new Ecr(7.0e6, 0, 0));
        return boost::make_shared<YprOrbitData>(t0(), pos, vel, 0.1, 0.2, 0.3);
      },
      [](const YprOrbitData& a, const YprOrbitData& b) {
        BOOST_CHECK_CLOSE(a.yaw(), b.yaw(), 1e-8);
        BOOST_CHECK_CLOSE(a.roll(), b.roll(), 1e-8);
      });
  add_object<AircraftOrbitData>(
      t, "AircraftOrbitData",
      []() {
        boost::array<double, 3> vel = {{100, 0, 0}};
        return boost::make_shared<AircraftOrbitData>(
            t0(), Geodetic(34.2, -118.0, 5000.0), vel, 0.1, 0.2, 0.3);
      },
      [](const AircraftOrbitData& a, const AircraftOrbitData& b) {
        BOOST_CHECK_CLOSE(a.roll(), b.roll(), 1e-8);
        BOOST_CHECK_CLOSE(a.heading(), b.heading(), 1e-8);
      });
  add_object<VelocityAberrationExact>(t, "VelocityAberrationExact", []() {
    return boost::make_shared<VelocityAberrationExact>();
  });
  add_object<RefractionSdp>(t, "RefractionSdp", []() {
    return boost::make_shared<RefractionSdp>(1000.0, 34.0);
  });

  // DEMs and ground connections
  add_object<SimpleDem>(
      t, "SimpleDem", []() { return boost::make_shared<SimpleDem>(123.5); },
      [](const SimpleDem& a, const SimpleDem& b) {
        BOOST_CHECK_CLOSE(a.height_reference_surface(Geodetic(1, 2)),
                          b.height_reference_surface(Geodetic(1, 2)), 1e-8);
      });
  add_object<MemoryDem>(
      t, "MemoryDem",
      []() {
        boost::shared_ptr<CoordinateConverter> cc(new GeodeticConverter());
        auto d = boost::make_shared<MemoryDem>(
            boost::make_shared<SimpleDatum>(10.0),
            MapInfo(cc, -120.0, 35.0, -119.9, 34.9, 10, 12), true);
        for(int i = 0; i < 12; ++i)
          for(int j = 0; j < 10; ++j)
            d->elevation_data[i][j] = 100 + 3 * i + j;
        return d;
      },
      [](const MemoryDem& a, const MemoryDem& b) {
        BOOST_CHECK_EQUAL(b.elevation_data.shape()[0], 12u);
        BOOST_CHECK_EQUAL(b.elevation_data.shape()[1], 10u);
        BOOST_CHECK_CLOSE(a.elevation(7, 3), b.elevation(7, 3), 1e-12);
        BOOST_CHECK(b.outside_dem_is_error());
      });
  add_object<OrbitDataImageGroundConnection>(
      t, "OrbitDataImageGroundConnection",
      []() {
        auto ig = igc();
        return boost::dynamic_pointer_cast<OrbitDataImageGroundConnection>(ig);
      },
      check_igc);
  add_object<IgcArray>(
      t, "IgcArray",
      []() {
        std::vector<boost::shared_ptr<ImageGroundConnection>> l;
        l.push_back(igc());
        l.push_back(igc());
        return boost::make_shared<IgcArray>(l);
      },
      [](const IgcArray& a, const IgcArray& b) {
        BOOST_CHECK_EQUAL(a.number_image(), b.number_image());
      });
  add_object<IpiImageGroundConnection>(
      t, "IpiImageGroundConnection",
      []() {
        boost::shared_ptr<Camera> cam(new SimpleCamera(
            -58 * Constant::deg_to_rad, -2.7 * Constant::deg_to_rad, 0,
            123.8e-3, 18e-6, 21e-6, 1, 10));
        boost::shared_ptr<TimeTable> tt(
            new ConstantSpacingTimeTable(t0(), t0() + 10));
        boost::shared_ptr<Ipi> ipi(
            new Ipi(kepler(), cam, 0, t0(), t0() + 10, tt));
        boost::shared_ptr<Dem> dem(new SimpleDem());
        boost::shared_ptr<RasterImage> img(
            new ConstantRasterImage(100, cam->number_sample(0), 10));
        return boost::make_shared<IpiImageGroundConnection>(ipi, dem, img);
      },
      [](const IpiImageGroundConnection& a, const IpiImageGroundConnection& b) {
        BOOST_CHECK_EQUAL(a.number_line(), b.number_line());
        BOOST_CHECK_EQUAL(a.number_sample(), b.number_sample());
      });
}
