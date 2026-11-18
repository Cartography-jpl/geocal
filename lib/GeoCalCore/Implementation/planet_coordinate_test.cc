#include "unit_test_support.h"
#include <array>
#include "planet_coordinate.h"
#include "geocal_time.h"
#include "spice_helper.h"
#include "vicar_lite_file.h"
#include "quaternion_camera.h"
#include "orbit_data_image_ground_connection.h"
#include "galileo_camera.h"
#include "geodetic.h"
#include "ecr.h"
#include <memory>
#include <sstream>

using namespace GeoCal;

BOOST_FIXTURE_TEST_SUITE(mars_coordinate, GlobalFixture)

BOOST_AUTO_TEST_CASE(mars_constant)
{
  if(!SpiceHelper::spice_available()) {
    BOOST_WARN_MESSAGE(
        false, "Not configured to use SPICE library, so skipping Spice tests.");
    return;
  }
  int ncode = PlanetConstant::MARS_NAIF_CODE;
  BOOST_CHECK_CLOSE(PlanetConstant::a(ncode), 3396190.0, 1e-8);
  BOOST_CHECK_CLOSE(PlanetConstant::b(ncode), 3376200.0, 1e-8);
  BOOST_CHECK_CLOSE(PlanetConstant::esq(ncode), 0.0117373700261, 1e-8);
  BOOST_CHECK_CLOSE(PlanetConstant::flattening(ncode), 0.005886007555525457,
                    1e-8);
  BOOST_CHECK_CLOSE(PlanetConstant::inverse_flattening(ncode),
                    169.8944472236118, 1e-8);
  BOOST_CHECK_EQUAL(PlanetConstant::name(ncode), "MARS");
}

BOOST_AUTO_TEST_CASE(mars_fixed)
{
  if(!SpiceHelper::spice_available()) {
    BOOST_WARN_MESSAGE(
        false, "Not configured to use SPICE library, so skipping Spice tests.");
    return;
  }
  PlanetFixed mf(10, 20, 30, PlanetConstant::MARS_NAIF_CODE);
  BOOST_CHECK_CLOSE(mf.position[0], 10.0, 1e-8);
  BOOST_CHECK_CLOSE(mf.position[1], 20.0, 1e-8);
  BOOST_CHECK_CLOSE(mf.position[2], 30.0, 1e-8);
  std::shared_ptr<GroundCoordinate> gc = mf.convert_to_cf();
  PlanetFixed mf2(*gc);
  BOOST_CHECK_CLOSE(mf2.position[0], 10.0, 1e-8);
  BOOST_CHECK_CLOSE(mf2.position[1], 20.0, 1e-8);
  BOOST_CHECK_CLOSE(mf2.position[2], 30.0, 1e-8);
  BOOST_CHECK_CLOSE(mf.min_radius_reference_surface(), 3376200.0, 1e-8);

  // Results from an old unit test in the old version of GeoCal.
  PlanetFixed e3mf(0.5, 0.75, 0.90, PlanetConstant::MARS_NAIF_CODE);
  Time t = Time::parse_time("1991-01-01T11:29:30.123211Z") + 3600.0;
  std::shared_ptr<CartesianInertial> m3mi = e3mf.convert_to_ci(t);
  BOOST_CHECK(std::dynamic_pointer_cast<PlanetInertial>(m3mi));
  BOOST_CHECK_CLOSE(m3mi->position[0], 1.1578655, 1e-4);
  BOOST_CHECK_CLOSE(m3mi->position[1], -0.4738199, 1e-4);
  BOOST_CHECK_CLOSE(m3mi->position[2], 0.23946256, 1e-4);
  BOOST_CHECK_EQUAL(m3mi->naif_code(),
                    static_cast<int>(PlanetConstant::MARS_NAIF_CODE));
  Planetocentric mp(10, 20, 30, PlanetConstant::MARS_NAIF_CODE);
  PlanetFixed mf4(mp);
  BOOST_CHECK_CLOSE(mf4.latitude(), 10, 1e-8);
  BOOST_CHECK_CLOSE(mf4.longitude(), 20, 1e-8);
  BOOST_CHECK_CLOSE(mf4.height_reference_surface(), 30, 1e-8);
}

BOOST_AUTO_TEST_CASE(mars_inertial)
{
  if(!SpiceHelper::spice_available()) {
    BOOST_WARN_MESSAGE(
        false, "Not configured to use SPICE library, so skipping Spice tests.");
    return;
  }
  PlanetInertial mi(10, 20, 30, PlanetConstant::MARS_NAIF_CODE);
  BOOST_CHECK_CLOSE(mi.position[0], 10.0, 1e-8);
  BOOST_CHECK_CLOSE(mi.position[1], 20.0, 1e-8);
  BOOST_CHECK_CLOSE(mi.position[2], 30.0, 1e-8);

  // Results from an old unit test in the old version of GeoCal.
  PlanetInertial m3mi(0.5, 0.75, 0.90, PlanetConstant::MARS_NAIF_CODE);
  Time t = Time::parse_time("1991-01-01T11:29:30.123211Z") + 3600.0;
  std::shared_ptr<CartesianFixed> m3mf = m3mi.convert_to_cf(t);
  BOOST_CHECK(std::dynamic_pointer_cast<PlanetFixed>(m3mf));
  BOOST_CHECK_CLOSE(m3mf->position[0], -0.992024, 1e-4);
  BOOST_CHECK_CLOSE(m3mf->position[1], 0.48329419, 1e-4);
  BOOST_CHECK_CLOSE(m3mf->position[2], 0.636251, 1e-4);
  BOOST_CHECK_EQUAL(m3mf->naif_code(),
                    static_cast<int>(PlanetConstant::MARS_NAIF_CODE));
}

BOOST_AUTO_TEST_CASE(mars_planetocentric)
{
  if(!SpiceHelper::spice_available()) {
    BOOST_WARN_MESSAGE(
        false, "Not configured to use SPICE library, so skipping Spice tests.");
    return;
  }
  Planetocentric mp(10, 20, 30, PlanetConstant::MARS_NAIF_CODE);
  BOOST_CHECK_CLOSE(mp.height_reference_surface(), 30, 1e-8);
  BOOST_CHECK_CLOSE(mp.latitude(), 10, 1e-8);
  BOOST_CHECK_CLOSE(mp.longitude(), 20, 1e-8);
  PlanetFixed mf(mp);
  Planetocentric mp2(mf);
  PlanetFixed mf2(mp2);
  BOOST_CHECK(distance(mp, mp2) < 1e-8);
  BOOST_CHECK(distance(mf, mf2) < 1e-8);
  // A Mars coordinate isn't an Earth one: the wrong type (python TypeError)
  BOOST_CHECK_THROW(Ecr{mp}, TypeError);
}

BOOST_AUTO_TEST_CASE(other_bodies_constants)
{
  if(!SpiceHelper::spice_available()) {
    BOOST_WARN_MESSAGE(
        false, "Not configured to use SPICE library, so skipping Spice tests.");
    return;
  }
  // Radii are within tolerance of published values, and the derived
  // quantities are consistent with a and b.
  struct Body {
    int code;
    double a_expect;
    double tol_pct;
  };
  const auto bodies =
      std::to_array<Body>({{.code = PlanetConstant::MARS_NAIF_CODE,
                            .a_expect = 3396190.0,
                            .tol_pct = 0.1},
                           {.code = PlanetConstant::MOON_NAIF_CODE,
                            .a_expect = 1737400.0,
                            .tol_pct = 0.1},
                           {.code = PlanetConstant::EUROPA_NAIF_CODE,
                            .a_expect = 1562600.0,
                            .tol_pct = 1.0},
                           {.code = PlanetConstant::CERES_NAIF_CODE,
                            .a_expect = 482000.0,
                            .tol_pct = 3.0}});
  for(auto& b : bodies) {
    double a = PlanetConstant::a(b.code);
    double bb = PlanetConstant::b(b.code);
    BOOST_CHECK_CLOSE(a, b.a_expect, b.tol_pct);
    BOOST_CHECK(bb > 0 && bb <= a);
    BOOST_CHECK_CLOSE(PlanetConstant::esq(b.code), 1.0 - bb * bb / (a * a),
                      1e-6);
    BOOST_CHECK_CLOSE(PlanetConstant::flattening(b.code), (a - bb) / a, 1e-8);
    if(bb < a)
      BOOST_CHECK_CLOSE(PlanetConstant::inverse_flattening(b.code),
                        a / (a - bb), 1e-8);
    BOOST_CHECK(!PlanetConstant::name(b.code).empty());
  }
  BOOST_CHECK_EQUAL(PlanetConstant::name(PlanetConstant::MOON_NAIF_CODE),
                    "MOON");
}

BOOST_AUTO_TEST_CASE(surface_intersect_hand_calculation)
{
  if(!SpiceHelper::spice_available())
    return;
  int nc = PlanetConstant::MARS_NAIF_CODE;
  double a = PlanetConstant::a(nc);
  double b = PlanetConstant::b(nc);
  // Look straight down at the pole from above, and along the equator
  PlanetFixed above(0, 0, b + 2e5, nc);
  std::array<double, 3> d = {{0, 0, -1}};
  std::shared_ptr<CartesianFixed> p =
      above.reference_surface_intersect_approximate(CartesianFixedLookVector(d),
                                                    1000.0);
  BOOST_CHECK_SMALL(p->position[0], 1e-6);
  BOOST_CHECK_CLOSE(p->position[2], b + 1000.0, 1e-9);
  BOOST_CHECK_EQUAL(p->naif_code(), nc);
  PlanetFixed eq(a + 3e5, 0, 0, nc);
  d[0] = -1;
  d[2] = 0;
  p = eq.reference_surface_intersect_approximate(CartesianFixedLookVector(d));
  BOOST_CHECK_CLOSE(p->position[0], a, 1e-9);
  // Same for inertial coordinates
  PlanetInertial ai(0, 0, b + 2e5, nc);
  d[0] = 0;
  d[2] = -1;
  std::shared_ptr<CartesianInertial> pi =
      ai.reference_surface_intersect_approximate(CartesianInertialLookVector(d),
                                                 1000.0);
  BOOST_CHECK_CLOSE(pi->position[2], b + 1000.0, 1e-9);
  BOOST_CHECK_EQUAL(pi->naif_code(), nc);
  std::ostringstream os;
  os << above << " " << ai;
  BOOST_CHECK(os.str().contains("MARS Fixed"));
  BOOST_CHECK(os.str().contains("MARS Inertial"));
}

BOOST_AUTO_TEST_CASE(planetocentric_checks)
{
  if(!SpiceHelper::spice_available())
    return;
  int nc = PlanetConstant::MARS_NAIF_CODE;
  BOOST_CHECK_THROW(Planetocentric(91, 0, 0, nc), Exception);
  BOOST_CHECK_THROW(Planetocentric(-91, 0, 0, nc), Exception);
  BOOST_CHECK_THROW(Planetocentric(0, 181, 0, nc), Exception);
  BOOST_CHECK_THROW(Planetocentric(0, -181, 0, nc), Exception);
  // By hand, a point on the equator and the pole is at the radius a and b
  Planetocentric e(0, 0, 100, nc);
  std::shared_ptr<CartesianFixed> cf = e.convert_to_cf();
  BOOST_CHECK_CLOSE(cf->position[0], PlanetConstant::a(nc) + 100, 1e-9);
  Planetocentric pole(90, 0, 100, nc);
  BOOST_CHECK_CLOSE(pole.convert_to_cf()->position[2],
                    PlanetConstant::b(nc) + 100, 1e-9);
  BOOST_CHECK_CLOSE(pole.planet_radius(), PlanetConstant::b(nc), 1e-9);
  std::ostringstream os;
  os << e;
  BOOST_CHECK(os.str().contains("MARS Planetocentric"));
  // Copy construction from another Planetocentric keeps values
  // NOLINTNEXTLINE(performance-unnecessary-copy-initialization): tests the copy
  Planetocentric e2(e);
  BOOST_CHECK_CLOSE(e2.height_reference_surface(), 100, 1e-9);
  // Converter to Planetocentric from a PlanetFixed at a known place
  PlanetFixed pf(PlanetConstant::a(nc) + 100, 0, 0, nc);
  Planetocentric from_pf = pf.convert_to_planetocentric();
  BOOST_CHECK_SMALL(from_pf.latitude(), 1e-9);
  BOOST_CHECK_SMALL(from_pf.longitude(), 1e-9);
  BOOST_CHECK_CLOSE(from_pf.height_reference_surface(), 100, 1e-6);
}

BOOST_AUTO_TEST_CASE(planetocentric_converter)
{
  if(!SpiceHelper::spice_available())
    return;
  int nc = PlanetConstant::MARS_NAIF_CODE;
  PlanetocentricConverter conv(nc);
  BOOST_CHECK_EQUAL(conv.naif_code(), nc);
  std::shared_ptr<GroundCoordinate> gc =
      conv.convert_from_coordinate(20, 10, 30);
  double x, y, h;
  conv.convert_to_coordinate(*gc, x, y, h);
  BOOST_CHECK_CLOSE(x, 20.0, 1e-9);
  BOOST_CHECK_CLOSE(y, 10.0, 1e-9);
  BOOST_CHECK_CLOSE(h, 30.0, 1e-9);
  BOOST_CHECK(conv.is_same(PlanetocentricConverter(nc)));
  BOOST_CHECK(
      !conv.is_same(PlanetocentricConverter(PlanetConstant::MOON_NAIF_CODE)));
  BOOST_CHECK(!conv.is_same(GeodeticConverter()));
  // Coordinates from another body are an error
  Geodetic earth(10, 20, 30);
  BOOST_CHECK_THROW(conv.convert_to_coordinate(earth, x, y, h), Exception);
  PlanetFixed moon(1e6, 0, 0, PlanetConstant::MOON_NAIF_CODE);
  BOOST_CHECK_THROW(conv.convert_to_coordinate(moon, x, y, h), Exception);
  std::ostringstream os;
  os << conv;
  BOOST_CHECK(os.str().contains("MARSPlanetocentric Converter"));
}

BOOST_AUTO_TEST_CASE(planet_simple_dem)
{
  if(!SpiceHelper::spice_available())
    return;
  int nc = PlanetConstant::MARS_NAIF_CODE;
  PlanetSimpleDem dem(150.0, nc);
  BOOST_CHECK_CLOSE(dem.h(), 150.0, 1e-9);
  BOOST_CHECK_EQUAL(dem.naif_code(), nc);
  Planetocentric p(10, 20, 400, nc);
  BOOST_CHECK_CLOSE(dem.height_reference_surface(p), 150.0, 1e-9);
  BOOST_CHECK_CLOSE(dem.distance_to_surface(p), 250.0, 1e-9);
  std::shared_ptr<GroundCoordinate> sp = dem.surface_point(p);
  BOOST_CHECK_CLOSE(sp->height_reference_surface(), 150.0, 1e-9);
  BOOST_CHECK_CLOSE(sp->latitude(), 10.0, 1e-9);
  BOOST_CHECK_CLOSE(sp->longitude(), 20.0, 1e-9);
  double hmin, hmax;
  dem.height_range(p, p, hmin, hmax);
  BOOST_CHECK_CLOSE(hmin, 140.0, 1e-9);
  BOOST_CHECK_CLOSE(hmax, 160.0, 1e-9);
  dem.height_range(p, p, hmin, hmax, 5.0);
  BOOST_CHECK_CLOSE(hmin, 145.0, 1e-9);
  dem.h(-20.0);
  BOOST_CHECK_CLOSE(dem.height_reference_surface(p), -20.0, 1e-9);
  PlanetSimpleDem dflt;
  BOOST_CHECK_SMALL(dflt.h(), 1e-12);
  dflt.naif_code(nc);
  BOOST_CHECK_EQUAL(dflt.naif_code(), nc);
  // Wrong body for each function
  Geodetic earth(10, 20, 30);
  BOOST_CHECK_THROW(dem.height_reference_surface(earth), Exception);
  BOOST_CHECK_THROW(dem.distance_to_surface(earth), Exception);
  BOOST_CHECK_THROW(dem.surface_point(earth), Exception);
  BOOST_CHECK_THROW(dem.height_range(earth, p, hmin, hmax), Exception);
  BOOST_CHECK_THROW(dem.height_range(p, earth, hmin, hmax), Exception);
  std::ostringstream os;
  os << dem;
  BOOST_CHECK(os.str().contains("Planet Simple Dem"));
  BOOST_CHECK(os.str().contains("MARS"));
}

BOOST_AUTO_TEST_CASE(serialization_mars_fixed)
{
  if(!have_serialize_supported())
    return;
  std::shared_ptr<PlanetFixed> mf = std::make_shared<PlanetFixed>(
      100, 200, 300, PlanetConstant::MARS_NAIF_CODE);
  std::string d = serialize_write_string(mf);
  if(false)
    std::cerr << d;
  std::shared_ptr<PlanetFixed> mfr = serialize_read_string<PlanetFixed>(d);
  for(std::size_t i = 0; i < 3; ++i)
    BOOST_CHECK_CLOSE(mf->position[i], mfr->position[i], 1e-4);
  BOOST_CHECK_EQUAL(mfr->naif_code(),
                    static_cast<int>(PlanetConstant::MARS_NAIF_CODE));
}

BOOST_AUTO_TEST_CASE(serialization_mars_inertial)
{
  if(!have_serialize_supported())
    return;
  std::shared_ptr<PlanetInertial> mi = std::make_shared<PlanetInertial>(
      100, 200, 300, PlanetConstant::MARS_NAIF_CODE);
  std::string d = serialize_write_string(mi);
  if(false)
    std::cerr << d;
  std::shared_ptr<PlanetInertial> mir =
      serialize_read_string<PlanetInertial>(d);
  for(std::size_t i = 0; i < 3; ++i)
    BOOST_CHECK_CLOSE(mi->position[i], mir->position[i], 1e-4);
  BOOST_CHECK_EQUAL(mir->naif_code(),
                    static_cast<int>(PlanetConstant::MARS_NAIF_CODE));
}

BOOST_AUTO_TEST_CASE(serialization_mars_planetocentric)
{
  if(!have_serialize_supported())
    return;
  std::shared_ptr<Planetocentric> gp = std::make_shared<Planetocentric>(
      10, 20, 100, PlanetConstant::MARS_NAIF_CODE);
  std::string d = serialize_write_string(gp);
  if(false)
    std::cerr << d;
  std::shared_ptr<Planetocentric> gpr =
      serialize_read_string<Planetocentric>(d);
  BOOST_CHECK_CLOSE(gp->latitude(), gpr->latitude(), 1e-4);
  BOOST_CHECK_CLOSE(gp->longitude(), gpr->longitude(), 1e-4);
  BOOST_CHECK_CLOSE(gp->height_reference_surface(),
                    gpr->height_reference_surface(), 1e-4);
  BOOST_CHECK_EQUAL(gpr->naif_code(),
                    static_cast<int>(PlanetConstant::MARS_NAIF_CODE));
}

BOOST_AUTO_TEST_CASE(serialization_planetocentric_converter)
{
  if(!have_serialize_supported())
    return;
  std::shared_ptr<PlanetocentricConverter> conv =
      std::make_shared<PlanetocentricConverter>(PlanetConstant::MARS_NAIF_CODE);
  std::string d = serialize_write_string(conv);
  if(false)
    std::cerr << d;
  std::shared_ptr<PlanetocentricConverter> convr =
      serialize_read_string<PlanetocentricConverter>(d);
  BOOST_CHECK(convr->is_same(*conv));
}

BOOST_AUTO_TEST_SUITE_END()

class GalileoFixture : public GlobalFixture {
public:
  GalileoFixture() : galileo_name("GLL"), sc_frame_name("GLL_SCAN_PLANE")
  {
    SpiceHelper::add_kernel(test_data_dir() + "/galileo_kernel/" +
                            std::string("galileo.ker"));
    double day_to_sec = 24 * 60 * 60;
    // We can write a general conversion from the time given in VICAR
    // to time. But this is "day 350". The -1 is because we start with
    // day 1 (not 0), and the +1 is because we had a leapsecond in
    // 1997.
    tm3800 = Time::parse_time("1997-01-01T12:18:20.130Z") +
             (350 - 1) * day_to_sec + 1;
    tm2828 = Time::parse_time("1997-01-01T12:08:31.202Z") +
             (350 - 1) * day_to_sec + 1;
    // Don't have +1 because no leapsecond in 1996
    tm9400 =
        Time::parse_time("1996-01-01T19:50:52.696Z") + (311 - 1) * day_to_sec;
  }
  // Note that 3800, 2828, 9400 refer to some VICAR data that we
  // acquired at one point. This just provides some test data, we know
  // what the range, latitude, and longitude should be for this data.
  Time tm3800, tm2828, tm9400;
  std::string galileo_name;
  std::string sc_frame_name;
};

BOOST_FIXTURE_TEST_SUITE(galileo, GalileoFixture)
BOOST_AUTO_TEST_CASE(target_position)
{
  PlanetFixed p3800 = PlanetFixed::target_position(
      galileo_name, tm3800, PlanetConstant::EUROPA_NAIF_CODE);
  PlanetFixed p2828 = PlanetFixed::target_position(
      galileo_name, tm2828, PlanetConstant::EUROPA_NAIF_CODE);
  PlanetFixed p9400 = PlanetFixed::target_position(
      galileo_name, tm9400, PlanetConstant::EUROPA_NAIF_CODE);
  BOOST_CHECK_CLOSE(norm(p3800.position), 5.79122e+06, 1e-4);
  BOOST_CHECK_CLOSE(norm(p2828.position), 2.60614e+06, 1e-4);
  BOOST_CHECK_CLOSE(norm(p9400.position), 4.29518e+07, 1e-4);
  BOOST_CHECK_CLOSE(p3800.latitude(), -2.61439, 5e-4);
  BOOST_CHECK_CLOSE(p3800.longitude(), -152.651, 5e-4);
  BOOST_CHECK_CLOSE(p2828.latitude(), -5.94665, 5e-4);
  BOOST_CHECK_CLOSE(p2828.longitude(), -177.516, 5e-4);
  BOOST_CHECK_CLOSE(p9400.latitude(), 0.638369, 5e-4);
  BOOST_CHECK_CLOSE(p9400.longitude(), 153.444, 5e-4);
}

BOOST_AUTO_TEST_CASE(orbit_data)
{
  std::shared_ptr<QuaternionOrbitData> od = PlanetFixed::orbit_data(
      galileo_name, sc_frame_name, tm3800, PlanetConstant::EUROPA_NAIF_CODE);
  BOOST_CHECK_CLOSE(od->position_cf()->latitude(), -2.61439, 5e-4);
  BOOST_CHECK_CLOSE(od->position_cf()->longitude(), -152.651, 5e-4);
  std::shared_ptr<Dem> dem(
      new PlanetSimpleDem(PlanetConstant::EUROPA_NAIF_CODE));
  std::shared_ptr<RasterImage> img(
      new VicarLiteRasterImage(test_data_dir() + "3800r.img"));
  // We include rotation about the z axis, called "twist" angle. This
  // is -0.0022797905 radians (from gll360001.ti). We have an extra
  // "-" sign here since the definition of twist goes from what we
  // call spacecraft to frame. The camera constructor takes the
  // quaternion for the other direction.
  //
  // We also have a small distortion, which we aren't including yet.
  // A quick calculation shows that at the edges the distortion gives
  // about 0.4 pixel correction, so we probably want to include this.
  // Pixel size and focal length are in mm, and come from gll360001.ti
  // file. We don't bother getting this through spice, instead I just
  // manually read the file.
  //
  // Note that the camera definition file uses 1 based indexing, where we
  // use 0 based. So things are off by a pixel
  // std::shared_ptr<Camera> cam(
  //   cam(new QuaternionCamera(quat_rot("z", -(-0.0022797905)),
  // 			     800, 800, 15.24e-3, 15.24e-3, 1501.039,
  // 			     FrameCoordinate(399,399),
  // 			     QuaternionCamera::LINE_IS_Y));
  std::shared_ptr<Camera> cam(new GalileoCamera());
  OrbitDataImageGroundConnection igc(od, cam, dem, img);
  Planetocentric gp(*igc.ground_coordinate(ImageCoordinate(399, 399)));
  BOOST_CHECK_CLOSE(gp.latitude(), -15.8989, 1e-3);
  BOOST_CHECK_CLOSE(gp.longitude(), 164.426, 1e-3);
  BOOST_CHECK_EQUAL(gp.naif_code(),
                    static_cast<int>(PlanetConstant::EUROPA_NAIF_CODE));

  // This is close to what we get from MIPL, which is -7904.05,  21811.58
  // (1 based, so expect to be 1 off from what we would get if we had the
  // idential calculation).
  //
  // Difference is much larger when we put the nonlinearity correction
  // in for the GalileoCamera (I think MIPL wasn't including this).

  VicarImageCoordinate ic_planet_center(
      igc.image_coordinate(*dem->surface_point(*od->position_cf())));
  // Convert to VicarImageCoordinate, so can
  // more directly compare
  BOOST_CHECK_CLOSE(ic_planet_center.line, -3932.85756, 1e-4);
  BOOST_CHECK_CLOSE(ic_planet_center.sample, 11478.387, 1e-4);
}

BOOST_AUTO_TEST_SUITE_END()
