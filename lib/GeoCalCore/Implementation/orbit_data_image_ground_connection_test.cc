#include "unit_test_support.h"
#include "orbit_data_image_ground_connection.h"
#include "orbit_offset_correction.h"
#include "simple_dem.h"
#include "memory_raster_image.h"
#include "constant_raster_image.h"
#include "ecr.h"
#include "refraction_sdp.h"
#include "quaternion_camera.h"
#include <sstream>
using namespace GeoCal;

BOOST_FIXTURE_TEST_SUITE(orbit_data_image_ground_connection, GlobalFixture)
BOOST_AUTO_TEST_CASE(basic)
{
  Time tmin = Time::parse_time("2003-01-01T11:11:00Z");
  KeplerOrbit orb;
  std::shared_ptr<OrbitData> od = orb.orbit_data(tmin);
  std::shared_ptr<Camera> cam(new SimpleCamera);
  std::shared_ptr<Dem> dem(new SimpleDem(100));
  std::shared_ptr<RasterImage> img(
      new ConstantRasterImage(cam->number_line(0), cam->number_sample(0), 10));
  OrbitDataImageGroundConnection igc(od, cam, dem, img);
  ImageCoordinate ic(1.0, 1504 / 2);
  Geodetic g(*igc.ground_coordinate(ic));
  BOOST_CHECK_CLOSE(g.latitude(), -4.8406639328445964, 1e-2);
  BOOST_CHECK_CLOSE(g.longitude(), 165.5531678459437, 1e-2);
  BOOST_CHECK_CLOSE(g.height_reference_surface(), 100, 1e-2);
  Geodetic g2(*igc.ground_coordinate_approx_height(ic, 100.0));
  BOOST_CHECK_CLOSE(g2.latitude(), -4.8406639329424825, 1e-2);
  BOOST_CHECK_CLOSE(g2.longitude(), 165.55316784592461, 1e-2);
  BOOST_CHECK_CLOSE(g2.height_reference_surface(), 100, 1e-2);
  ImageCoordinate ic_calc = igc.image_coordinate(g);
  BOOST_CHECK_CLOSE(ic_calc.line, ic.line, 1e-2);
  BOOST_CHECK_CLOSE(ic_calc.sample, ic.sample, 1e-2);
  Ecr ecr(g);
  blitz::Array<double, 2> jac = igc.image_coordinate_jac_cf(ecr);
  ImageCoordinate ic0 = igc.image_coordinate(ecr);
  double eps = 10;
  ImageCoordinate ic2;
  for(int i = 0; i < 3; ++i) {
    ecr.position[static_cast<std::size_t>(i)] += eps;
    ic2 = igc.image_coordinate(ecr);
    ecr.position[static_cast<std::size_t>(i)] -= eps;
    BOOST_CHECK_CLOSE((ic2.line - ic0.line) / eps, jac(0, i), 1e-1);
    BOOST_CHECK_CLOSE((ic2.sample - ic0.sample) / eps, jac(1, i), 1e-1);
  }
}

BOOST_AUTO_TEST_CASE(jacobian)
{
  Time tmin = Time::parse_time("2003-01-01T11:11:00Z");
  std::shared_ptr<OrbitOffsetCorrection> orb =
      std::make_shared<OrbitOffsetCorrection>(std::make_shared<KeplerOrbit>());
  orb->insert_attitude_time_point(tmin);
  orb->insert_position_time_point(tmin);
  std::shared_ptr<Camera> cam(new SimpleCamera);
  std::shared_ptr<Dem> dem(new SimpleDem(100));
  std::shared_ptr<RasterImage> img(
      new ConstantRasterImage(cam->number_line(0), cam->number_sample(0), 10));
  OrbitDataImageGroundConnection igc(orb, tmin, cam, dem, img);
  ImageCoordinate ic(1.0, 1504 / 2);
  Geodetic g(*igc.ground_coordinate(ic));
  blitz::Array<double, 2> jac1 =
      igc.image_coordinate_jac_cf(*g.convert_to_cf());
  BOOST_CHECK_EQUAL(jac1.rows(), 2);
  BOOST_CHECK_EQUAL(jac1.cols(), 3);
  orb->add_identity_gradient();
  blitz::Array<double, 2> jac2 = igc.image_coordinate_jac_parm(g);
  BOOST_CHECK_EQUAL(jac2.rows(), 2);
  BOOST_CHECK_EQUAL(jac2.cols(), 6);
}

BOOST_AUTO_TEST_CASE(properties_and_print)
{
  Time tmin = Time::parse_time("2003-01-01T11:11:00Z");
  KeplerOrbit orb;
  std::shared_ptr<OrbitData> od = orb.orbit_data(tmin);
  std::shared_ptr<Camera> cam(new SimpleCamera);
  std::shared_ptr<Dem> dem(new SimpleDem(100));
  std::shared_ptr<RasterImage> img;
  OrbitDataImageGroundConnection igc(od, cam, dem, img, "My title");
  BOOST_CHECK(igc.has_time());
  BOOST_CHECK(fabs(igc.pixel_time(ImageCoordinate(3, 4)) - tmin) < 1e-9);
  BOOST_CHECK_EQUAL(igc.title(), "My title");
  BOOST_CHECK_EQUAL(igc.number_line(), cam->number_line(0));
  BOOST_CHECK_EQUAL(igc.number_sample(), cam->number_sample(0));
  BOOST_CHECK_CLOSE(igc.resolution(), 30.0, 1e-8);
  BOOST_CHECK_CLOSE(igc.max_height(), 9000.0, 1e-8);
  BOOST_CHECK_EQUAL(igc.band(), 0);
  BOOST_CHECK(igc.camera() == cam);
  BOOST_CHECK(igc.orbit_data() == od);
  BOOST_CHECK(!igc.orbit());
  BOOST_CHECK(!igc.refraction());
  BOOST_CHECK(!igc.velocity_aberration());
  igc.resolution(10);
  igc.max_height(5000);
  igc.band(0);
  BOOST_CHECK_CLOSE(igc.resolution(), 10.0, 1e-8);
  BOOST_CHECK_CLOSE(igc.max_height(), 5000.0, 1e-8);
  std::shared_ptr<Refraction> ref(new RefractionSdp(1000.0, 30.0));
  igc.refraction(ref);
  BOOST_CHECK(igc.refraction() == ref);
  std::ostringstream os;
  os << igc;
  BOOST_CHECK(os.str().contains("OrbitDataImageGroundConnection"));
  BOOST_CHECK(os.str().contains("My title"));
  BOOST_CHECK(os.str().contains("No image"));
  BOOST_CHECK(os.str().contains("No velocity_aberration"));
  // Not implemented
  BOOST_CHECK_THROW(igc.cf_look_vector_arr(0, 0, 1, 1), Exception);
  // Replace the orbit data with a later one, the ground point changes
  ImageCoordinate ic(1.0, 700);
  igc.refraction(std::shared_ptr<Refraction>());
  std::shared_ptr<GroundCoordinate> g1 = igc.ground_coordinate(ic);
  igc.orbit_data(orb.orbit_data(tmin + 10.0));
  std::shared_ptr<GroundCoordinate> g2 = igc.ground_coordinate(ic);
  // Kepler orbit moves at about 7 km/s
  BOOST_CHECK_CLOSE(GeoCal::distance(*g1, *g2), 70000.0, 15.0);
  // New camera object
  igc.camera(cam);
}

BOOST_AUTO_TEST_CASE(cf_look_vector)
{
  Time tmin = Time::parse_time("2003-01-01T11:11:00Z");
  KeplerOrbit orb;
  std::shared_ptr<OrbitData> od = orb.orbit_data(tmin);
  std::shared_ptr<Camera> cam(new SimpleCamera);
  std::shared_ptr<Dem> dem(new SimpleDem(100));
  std::shared_ptr<RasterImage> img;
  OrbitDataImageGroundConnection igc(od, cam, dem, img);
  ImageCoordinate ic(1.0, 200);
  CartesianFixedLookVector lv;
  std::shared_ptr<CartesianFixed> p;
  igc.cf_look_vector(ic, lv, p);
  CartesianFixedLookVector lv2 =
      od->cf_look_vector(cam->sc_look_vector(FrameCoordinate(1.0, 200), 0));
  for(std::size_t i = 0; i < 3; ++i)
    BOOST_CHECK_CLOSE(lv.look_vector[i], lv2.look_vector[i], 1e-8);
  BOOST_CHECK(GeoCal::distance(*p, *od->position_cf()) < 1e-6);
  // The ground coordinate is on the ray from p along lv, at height 100: move
  // along the ray and check that the ground coordinate is the nearest point.
  std::shared_ptr<GroundCoordinate> gc = igc.ground_coordinate(ic);
  Ecr g(*gc);
  double d = GeoCal::distance(*p, g);
  Ecr on_ray(p->position[0] + lv.look_vector[0] * d / lv.length(),
             p->position[1] + lv.look_vector[1] * d / lv.length(),
             p->position[2] + lv.look_vector[2] * d / lv.length());
  BOOST_CHECK(GeoCal::distance(on_ray, g) < 1e-2);
}

BOOST_AUTO_TEST_CASE(jacobian_parameters)
{
  Time tmin = Time::parse_time("2003-01-01T11:11:00Z");
  std::shared_ptr<OrbitOffsetCorrection> orb =
      std::make_shared<OrbitOffsetCorrection>(std::make_shared<KeplerOrbit>());
  orb->insert_attitude_time_point(tmin);
  orb->insert_position_time_point(tmin);
  std::shared_ptr<Camera> cam(new SimpleCamera);
  std::shared_ptr<Dem> dem(new SimpleDem(100));
  std::shared_ptr<RasterImage> img;
  OrbitDataImageGroundConnection igc(orb, tmin, cam, dem, img);
  ImageCoordinate ic(1.0, 700);
  std::shared_ptr<GroundCoordinate> g = igc.ground_coordinate(ic);
  orb->add_identity_gradient();
  blitz::Array<double, 2> jac = igc.image_coordinate_jac_parm(*g);
  ImageCoordinateWithDerivative icd = igc.image_coordinate_with_derivative(*g);
  ImageCoordinate ic0 = igc.image_coordinate(*g);
  BOOST_CHECK_SMALL(icd.line.value() - ic0.line, 1e-8);
  BOOST_CHECK_SMALL(icd.sample.value() - ic0.sample, 1e-8);
  blitz::Array<double, 1> p0(orb->parameter_subset());
  BOOST_REQUIRE_EQUAL(p0.rows(), jac.cols());
  BOOST_REQUIRE_EQUAL(icd.line.gradient().rows(), jac.cols());
  for(int i = 0; i < p0.rows(); ++i) {
    BOOST_CHECK_CLOSE(icd.line.gradient()(i), jac(0, i), 1e-8);
    BOOST_CHECK_CLOSE(icd.sample.gradient()(i), jac(1, i), 1e-8);
    // Position offsets are meters, attitude ones are (small) angles.
    double eps = i < 3 ? 1e-3 : 1e-8;
    // Finite difference. notify_update propagates the orbit change to the
    // igc's orbit data.
    blitz::Array<double, 1> p(p0.copy());
    p(i) += eps;
    orb->parameter_subset(p);
    ImageCoordinate icp = igc.image_coordinate(*g);
    p(i) -= 2 * eps;
    orb->parameter_subset(p);
    ImageCoordinate icm = igc.image_coordinate(*g);
    orb->parameter_subset(p0);
    double fdl = (icp.line - icm.line) / (2 * eps);
    double fds = (icp.sample - icm.sample) / (2 * eps);
    double scale = std::max(fabs(jac(0, i)), fabs(jac(1, i)));
    BOOST_CHECK_SMALL(jac(0, i) - fdl, 1e-2 * scale + 1e-8);
    BOOST_CHECK_SMALL(jac(1, i) - fds, 1e-2 * scale + 1e-8);
  }
}

BOOST_AUTO_TEST_CASE(serialize)
{
  if(!have_serialize_supported())
    return;
  Time tmin = Time::parse_time("2003-01-01T11:11:00Z");
  KeplerOrbit orb;
  std::shared_ptr<OrbitData> od = orb.orbit_data(tmin);
  std::shared_ptr<Camera> cam(new SimpleCamera);
  std::shared_ptr<Dem> dem(new SimpleDem(100));
  std::shared_ptr<RasterImage> img(
      new ConstantRasterImage(cam->number_line(0), cam->number_sample(0), 10));
  std::shared_ptr<ImageGroundConnection> igc(
      new OrbitDataImageGroundConnection(od, cam, dem, img));
  // The GLAS/GFM ids are saved (finding 54)
  igc->platform_id("MRO");
  igc->payload_id("MRO-P");
  igc->sensor_id("CTX");
  std::string d = serialize_write_string(igc);
  if(false)
    std::cerr << d;
  std::shared_ptr<OrbitDataImageGroundConnection> igcr =
      serialize_read_string<OrbitDataImageGroundConnection>(d);
  BOOST_CHECK_EQUAL(igcr->platform_id(), "MRO");
  BOOST_CHECK_EQUAL(igcr->payload_id(), "MRO-P");
  BOOST_CHECK_EQUAL(igcr->sensor_id(), "CTX");
  ImageCoordinate ic(1.0, 1504 / 2);
  Geodetic g(*igcr->ground_coordinate(ic));
  BOOST_CHECK_CLOSE(g.latitude(), -4.8406639328445964, 1e-2);
  BOOST_CHECK_CLOSE(g.longitude(), 165.5531678459437, 1e-2);
  BOOST_CHECK_CLOSE(g.height_reference_surface(), 100, 1e-2);
  Geodetic g2(*igcr->ground_coordinate_approx_height(ic, 100.0));
  BOOST_CHECK_CLOSE(g2.latitude(), -4.8406639329424825, 1e-2);
  BOOST_CHECK_CLOSE(g2.longitude(), 165.55316784592461, 1e-2);
  BOOST_CHECK_CLOSE(g2.height_reference_surface(), 100, 1e-2);
  ImageCoordinate ic_calc = igcr->image_coordinate(g);
  BOOST_CHECK_CLOSE(ic_calc.line, ic.line, 1e-2);
  BOOST_CHECK_CLOSE(ic_calc.sample, ic.sample, 1e-2);
  Ecr ecr(g);
  blitz::Array<double, 2> jac = igcr->image_coordinate_jac_cf(ecr);
  ImageCoordinate ic0 = igcr->image_coordinate(ecr);
  double eps = 10;
  ImageCoordinate ic2;
  for(int i = 0; i < 3; ++i) {
    ecr.position[static_cast<std::size_t>(i)] += eps;
    ic2 = igcr->image_coordinate(ecr);
    ecr.position[static_cast<std::size_t>(i)] -= eps;
    BOOST_CHECK_CLOSE((ic2.line - ic0.line) / eps, jac(0, i), 1e-1);
    BOOST_CHECK_CLOSE((ic2.sample - ic0.sample) / eps, jac(1, i), 1e-1);
  }
}

BOOST_AUTO_TEST_CASE(include_refraction)
{
  Time tmin = Time::parse_time("2003-01-01T11:11:00Z");
  KeplerOrbit orb;
  std::shared_ptr<OrbitData> od = orb.orbit_data(tmin);
  std::shared_ptr<Camera> cam(new SimpleCamera);
  std::shared_ptr<Dem> dem(new SimpleDem(100));
  std::shared_ptr<RasterImage> img(
      new MemoryRasterImage(cam->number_line(0), cam->number_sample(0)));
  std::shared_ptr<Refraction> ref(new RefractionSdp(0, 0));
  OrbitDataImageGroundConnection igc(od, cam, dem, img, "Image", ref);
  ImageCoordinate ic(1.0, 1504 / 2);
  Geodetic g(*igc.ground_coordinate(ic));
  BOOST_CHECK_CLOSE(g.latitude(), -4.8400987761922023, 1e-2);
  BOOST_CHECK_CLOSE(g.longitude(), 165.55328228878236, 1e-2);
  BOOST_CHECK_CLOSE(g.height_reference_surface(), 100, 1e-2);
  Geodetic g2(*igc.ground_coordinate_approx_height(ic, 100));
  BOOST_CHECK_CLOSE(g2.latitude(), -4.840098776208313, 1e-2);
  BOOST_CHECK_CLOSE(g2.longitude(), 165.55328228878048, 1e-2);
  BOOST_CHECK_CLOSE(g2.height_reference_surface(), 100, 1e-2);
  ImageCoordinate ic_calc = igc.image_coordinate(g);
  BOOST_CHECK_CLOSE(ic_calc.line, ic.line, 1e-2);
  BOOST_CHECK_CLOSE(ic_calc.sample, ic.sample, 1e-2);
  Ecr ecr(g);
  blitz::Array<double, 2> jac = igc.image_coordinate_jac_cf(ecr);
  ImageCoordinate ic0 = igc.image_coordinate(ecr);
  double eps = 0.1;
  ImageCoordinate ic2;
  for(int i = 0; i < 3; ++i) {
    ecr.position[static_cast<std::size_t>(i)] += eps;
    ic2 = igc.image_coordinate(ecr);
    ecr.position[static_cast<std::size_t>(i)] -= eps;
    BOOST_CHECK_CLOSE((ic2.line - ic0.line) / eps, jac(0, i), 1e-1);
    BOOST_CHECK_CLOSE((ic2.sample - ic0.sample) / eps, jac(1, i), 1e-1);
  }
}

// The setters notify the observers, as do a change of the orbit and the
// camera (following a replaced camera), also after a serialization round
// trip (finding 124)
BOOST_AUTO_TEST_CASE(setters_notify)
{
  Time tmin = Time::parse_time("2003-01-01T11:11:00Z");
  auto orb = std::make_shared<KeplerOrbit>();
  auto cam = std::make_shared<QuaternionCamera>(
      boost::math::quaternion<double>(1, 0, 0, 0), 100, 100, 0.01, 0.01, 100.0,
      FrameCoordinate(49.5, 49.5));
  auto igc0 = std::make_shared<OrbitDataImageGroundConnection>(
      orb, tmin, cam, std::make_shared<SimpleDem>(100),
      std::make_shared<MemoryRasterImage>(100, 100));
  std::vector<std::shared_ptr<OrbitDataImageGroundConnection>> igcs{igc0};
  if(have_serialize_supported())
    igcs.push_back(serialize_read_string<OrbitDataImageGroundConnection>(
        serialize_write_string(igc0)));
  for(const auto& igc : igcs) {
    CountObserver<ImageGroundConnection> c;
    igc->add_observer(c);
    int n = 0;
    igc->dem(std::make_shared<SimpleDem>(10.0));
    BOOST_CHECK_EQUAL(c.count, ++n);
    igc->resolution(20);
    BOOST_CHECK_EQUAL(c.count, ++n);
    igc->band(0);
    BOOST_CHECK_EQUAL(c.count, ++n);
    igc->max_height(5000);
    BOOST_CHECK_EQUAL(c.count, ++n);
    igc->refraction(std::shared_ptr<Refraction>());
    BOOST_CHECK_EQUAL(c.count, ++n);
    igc->velocity_aberration(std::shared_ptr<VelocityAberration>());
    BOOST_CHECK_EQUAL(c.count, ++n);
    auto o = std::dynamic_pointer_cast<KeplerOrbit>(igc->orbit());
    BOOST_REQUIRE(o);
    o->inclination(o->inclination() + 1e-3);
    BOOST_CHECK_EQUAL(c.count, ++n);
    igc->orbit_data(igc->orbit_data());
    BOOST_CHECK_EQUAL(c.count, ++n);
    auto cm = std::dynamic_pointer_cast<QuaternionCamera>(igc->camera());
    cm->focal_length(90.0);
    BOOST_CHECK(c.count > n);
    n = c.count;
    auto cam2 = std::make_shared<QuaternionCamera>(
        boost::math::quaternion<double>(1, 0, 0, 0), 100, 100, 0.01, 0.01,
        100.0, FrameCoordinate(49.5, 49.5));
    igc->camera(cam2);
    BOOST_CHECK_EQUAL(c.count, ++n);
    cm->focal_length(80.0);
    BOOST_CHECK_EQUAL(c.count, n);
    cam2->focal_length(80.0);
    BOOST_CHECK(c.count > n);
  }
}

BOOST_AUTO_TEST_SUITE_END()
