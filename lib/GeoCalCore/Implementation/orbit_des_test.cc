#include "unit_test_support.h"
#include "orbit_des.h"
#include "orbit_data_image_ground_connection.h"
#include "simple_dem.h"
#include "memory_raster_image.h"
#include "constant_raster_image.h"
#include "nitf_support.h"
#include <sstream>

using namespace GeoCal;
using namespace blitz;

BOOST_FIXTURE_TEST_SUITE(orbit_des, GlobalFixture)

BOOST_AUTO_TEST_CASE(pos_csephb)
{
  Time t = Time::parse_time("1998-06-30T10:51:28.32Z");
  KeplerOrbit korb(t, t + 100.0);
  PosCsephb p(korb, 1.0);
  BOOST_CHECK_CLOSE(p.min_time() - t, 0.0, 1e-4);
  BOOST_CHECK_CLOSE(p.max_time() - t, 100.0, 1e-4);
  BOOST_CHECK_CLOSE(p.pos_vel(t)(0), -1788501.0, 1e-4);
  BOOST_CHECK_CLOSE(p.pos_vel(t)(1), -6854177.0, 1e-4);
  BOOST_CHECK_CLOSE(p.pos_vel(t)(2), -16811.0, 1e-3);
  std::ostringstream os;
  p.des_write(os);
  if(false)
    std::cerr << os.str() << "\n";
  std::istringstream is(os.str());
  std::shared_ptr<PosCsephb> p2 = PosCsephb::des_read(is);
  BOOST_CHECK(fabs(p2->min_time() - t) < 1e-6);
  BOOST_CHECK_CLOSE(p2->max_time() - t, 100.0, 1e-4);
  BOOST_CHECK_CLOSE(p2->pos_vel(t)(0), -1788501.0, 1e-4);
  BOOST_CHECK_CLOSE(p2->pos_vel(t)(1), -6854177.0, 1e-4);
  BOOST_CHECK_CLOSE(p2->pos_vel(t)(2), -16811.0, 1e-3);
  BOOST_CHECK_EQUAL(p2->is_cf(), p.is_cf());
  BOOST_CHECK_CLOSE(p2->time_step(), p.time_step(), 1e-4);
  if(false)
    std::cerr << p << "\n" << *p2 << "\n";
}

BOOST_AUTO_TEST_CASE(att_csattb)
{
  Time t = Time::parse_time("1998-06-30T10:51:28.32Z");
  KeplerOrbit korb(t, t + 100.0);
  AttCsattb att(korb, 1.0);
  BOOST_CHECK_CLOSE(att.min_time() - t, 0.0, 1e-4);
  BOOST_CHECK_CLOSE(att.max_time() - t, 100.0, 1e-4);
  std::ostringstream os;
  att.des_write(os);
  if(false)
    std::cerr << os.str() << "\n";
  std::istringstream is(os.str());
  std::shared_ptr<AttCsattb> att2 = AttCsattb::des_read(is);
  BOOST_CHECK(fabs(att2->min_time() - t) < 1e-6);
  BOOST_CHECK_CLOSE(att2->max_time() - t, 100.0, 1e-4);
  BOOST_CHECK_EQUAL(att2->is_cf(), att.is_cf());
  BOOST_CHECK_CLOSE(att2->time_step(), att.time_step(), 1e-4);
  if(false)
    std::cerr << att << "\n" << *att2 << "\n";
}

BOOST_AUTO_TEST_CASE(att_csattb_sign_change)
{
  blitz::Range ra = blitz::Range::all();
  boost::math::quaternion<double> q1(0.0007963267107332633, 0.0, 0.0,
                                     0.9999996829318346);
  boost::math::quaternion<double> q2(0.009203543268808336, 0.0, 0.0,
                                     -0.9999576464987401);
  blitz::Array<double, 2> att(10, 4);
  att(0, ra) = quaternion_to_nitf(q1);
  att(1, ra) = quaternion_to_nitf(q1);
  att(2, ra) = quaternion_to_nitf(q1);
  att(3, ra) = quaternion_to_nitf(q1);
  att(4, ra) = quaternion_to_nitf(q1);
  att(5, ra) = quaternion_to_nitf(q2);
  att(6, ra) = quaternion_to_nitf(q2);
  att(7, ra) = quaternion_to_nitf(q2);
  att(8, ra) = quaternion_to_nitf(q2);
  att(9, ra) = quaternion_to_nitf(q2);
  Time t = Time::parse_time("1998-06-30T10:51:28.32Z");
  AttCsattb a2(att, t, 1.0, true, AttCsattb::LINEAR);
  AttCsattb a3(att, t, 1.0, true, AttCsattb::LAGRANGE, AttCsattb::LAGRANGE_3);
  AttCsattb a5(att, t, 1.0, true, AttCsattb::LAGRANGE, AttCsattb::LAGRANGE_5);
  for(Time it = t + 3.0; it < t + 7.0; it += 0.25) {
    BOOST_CHECK(quaternion_delta_angle(a2.att_q(it - 0.25), a2.att_q(it)) <
                0.02);
    BOOST_CHECK(quaternion_delta_angle(a3.att_q(it - 0.25), a3.att_q(it)) <
                0.02);
    BOOST_CHECK(quaternion_delta_angle(a5.att_q(it - 0.25), a5.att_q(it)) <
                0.02);
    if(false)
      std::cerr << "it: " << it << "\n"
                << "  " << a2.att_q(it) << "\n"
                << "  " << a3.att_q(it) << "\n"
                << "  " << a5.att_q(it) << "\n";
  }
}
BOOST_AUTO_TEST_CASE(orbit_des)
{
  Time t = Time::parse_time("1998-06-30T10:51:28.32Z");
  KeplerOrbit korb(t, t + 100.0);
  OrbitDes orb(std::make_shared<PosCsephb>(korb, 1.0, PosCsephb::LAGRANGE,
                                           PosCsephb::LAGRANGE_5),
               std::make_shared<AttCsattb>(korb, 1.0, AttCsattb::LAGRANGE,
                                           AttCsattb::LAGRANGE_3));
  std::shared_ptr<Camera> cam(new SimpleCamera);
  std::shared_ptr<Dem> dem(new SimpleDem(100));
  std::shared_ptr<RasterImage> img(
      new ConstantRasterImage(cam->number_line(0), cam->number_sample(0), 10));
  ImageCoordinate ic(1.0, 1504 / 2);
  for(Time ti = orb.min_time(); ti < orb.max_time(); ti += 0.5) {
    BOOST_CHECK(GeoCal::distance(*orb.position_cf(ti), *korb.position_cf(ti)) <
                1e-2);
    OrbitDataImageGroundConnection igc(orb.orbit_data(ti), cam, dem, img);
    OrbitDataImageGroundConnection kigc(korb.orbit_data(ti), cam, dem, img);
    if(false)
      std::cerr << ti << ": "
                << GeoCal::distance(*igc.ground_coordinate(ic),
                                    *kigc.ground_coordinate(ic))
                << "\n";
    BOOST_CHECK(GeoCal::distance(*igc.ground_coordinate(ic),
                                 *kigc.ground_coordinate(ic)) < 1e-2);
  }
  // Check that initially CartesianInertial
  BOOST_CHECK(!orb.pos_csephb()->is_cf());
  BOOST_CHECK(!orb.att_csattb()->is_cf());
  // Should be a noop
  orb.convert_to_ci();
  BOOST_CHECK(!orb.pos_csephb()->is_cf());
  BOOST_CHECK(!orb.att_csattb()->is_cf());
  for(Time ti = orb.min_time(); ti < orb.max_time(); ti += 0.5) {
    BOOST_CHECK(GeoCal::distance(*orb.position_cf(ti), *korb.position_cf(ti)) <
                1e-2);
    OrbitDataImageGroundConnection igc(orb.orbit_data(ti), cam, dem, img);
    OrbitDataImageGroundConnection kigc(korb.orbit_data(ti), cam, dem, img);
    if(false)
      std::cerr << ti << ": "
                << GeoCal::distance(*igc.ground_coordinate(ic),
                                    *kigc.ground_coordinate(ic))
                << "\n";
    BOOST_CHECK(GeoCal::distance(*igc.ground_coordinate(ic),
                                 *kigc.ground_coordinate(ic)) < 1e-2);
  }

  // Convert to cf
  orb.convert_to_cf();
  BOOST_CHECK(orb.pos_csephb()->is_cf());
  BOOST_CHECK(orb.att_csattb()->is_cf());
  for(Time ti = orb.min_time(); ti < orb.max_time(); ti += 0.5) {
    BOOST_CHECK(GeoCal::distance(*orb.position_cf(ti), *korb.position_cf(ti)) <
                1e-2);
    OrbitDataImageGroundConnection igc(orb.orbit_data(ti), cam, dem, img);
    OrbitDataImageGroundConnection kigc(korb.orbit_data(ti), cam, dem, img);
    if(false)
      std::cerr << ti << ": "
                << GeoCal::distance(*igc.ground_coordinate(ic),
                                    *kigc.ground_coordinate(ic))
                << "\n";
    BOOST_CHECK(GeoCal::distance(*igc.ground_coordinate(ic),
                                 *kigc.ground_coordinate(ic)) < 1e-2);
  }

  // Convert back
  orb.convert_to_ci();
  BOOST_CHECK(!orb.pos_csephb()->is_cf());
  BOOST_CHECK(!orb.att_csattb()->is_cf());
  for(Time ti = orb.min_time(); ti < orb.max_time(); ti += 0.5) {
    BOOST_CHECK(GeoCal::distance(*orb.position_cf(ti), *korb.position_cf(ti)) <
                1e-2);
    OrbitDataImageGroundConnection igc(orb.orbit_data(ti), cam, dem, img);
    OrbitDataImageGroundConnection kigc(korb.orbit_data(ti), cam, dem, img);
    if(false)
      std::cerr << ti << ": "
                << GeoCal::distance(*igc.ground_coordinate(ic),
                                    *kigc.ground_coordinate(ic))
                << "\n";
    BOOST_CHECK(GeoCal::distance(*igc.ground_coordinate(ic),
                                 *kigc.ground_coordinate(ic)) < 1e-2);
  }
}

BOOST_AUTO_TEST_CASE(convert_samples_past_other_range)
{
  // Bug hunt finding 147: convert_to_cf raised when the attitude had
  // samples past the positions' range (or the other way around).
  Time t = Time::parse_time("2015-02-03T10:00:00Z");
  KeplerOrbit korb(t, t + 10.0);
  auto same = [](const boost::math::quaternion<double>& A,
                 const boost::math::quaternion<double>& B) {
    return std::min(abs(A - B), abs(A + B)) < 1e-8;
  };
  // Positions every 3 s (0 to 9), attitude every 1 s (0 to 10)
  OrbitDes od(std::make_shared<PosCsephb>(korb, 3.0),
              std::make_shared<AttCsattb>(korb, 1.0));
  od.convert_to_cf();
  BOOST_CHECK(od.pos_csephb()->is_cf());
  BOOST_CHECK(od.att_csattb()->is_cf());
  for(double dt : {0.0, 5.0, 9.0, 10.0})
    BOOST_CHECK(same(
        od.att_csattb()->att_q(t + dt),
        std::dynamic_pointer_cast<QuaternionOrbitData>(korb.orbit_data(t + dt))
            ->sc_to_cf()));
  od.convert_to_ci();
  BOOST_CHECK(!od.att_csattb()->is_cf());
  BOOST_CHECK(same(
      od.att_csattb()->att_q(t + 10.0),
      std::dynamic_pointer_cast<QuaternionOrbitData>(korb.orbit_data(t + 10.0))
          ->sc_to_ci()));
  // Positions every 1 s (0 to 10), attitude every 3 s (0 to 9)
  OrbitDes od2(std::make_shared<PosCsephb>(korb, 1.0),
               std::make_shared<AttCsattb>(korb, 3.0));
  od2.convert_to_cf();
  blitz::Array<double, 1> pv = od2.pos_csephb()->pos_vel(t + 10.0);
  std::array<double, 3> p = korb.position_cf(t + 10.0)->position;
  for(int i = 0; i < 3; ++i)
    BOOST_CHECK(std::abs(pv(i) - p[static_cast<std::size_t>(i)]) < 1e-3);
}

BOOST_AUTO_TEST_CASE(serialization_pos_csephb)
{
  if(!have_serialize_supported())
    return;
  Time t = Time::parse_time("1998-06-30T10:51:28.32Z");
  KeplerOrbit korb(t, t + 100.0);
  std::shared_ptr<PosCsephb> p = std::make_shared<PosCsephb>(korb, 1.0);
  std::string d = serialize_write_string(p);
  if(false)
    std::cerr << d;
  std::shared_ptr<PosCsephb> pr = serialize_read_string<PosCsephb>(d);
  BOOST_CHECK_CLOSE(pr->min_time() - t, 0.0, 1e-4);
  BOOST_CHECK_CLOSE(pr->max_time() - t, 100.0, 1e-4);
  BOOST_CHECK_CLOSE(pr->pos_vel(t)(0), -1788501.0, 1e-4);
  BOOST_CHECK_CLOSE(pr->pos_vel(t)(1), -6854177.0, 1e-4);
  BOOST_CHECK_CLOSE(pr->pos_vel(t)(2), -16811.0, 1e-3);
}

BOOST_AUTO_TEST_CASE(serialization_att_csattb)
{
  if(!have_serialize_supported())
    return;
  Time t = Time::parse_time("1998-06-30T10:51:28.32Z");
  KeplerOrbit korb(t, t + 100.0);
  std::shared_ptr<AttCsattb> att = std::make_shared<AttCsattb>(korb, 1.0);
  std::string d = serialize_write_string(att);
  if(false)
    std::cerr << d;
  std::shared_ptr<AttCsattb> attr = serialize_read_string<AttCsattb>(d);
  BOOST_CHECK_CLOSE(attr->min_time() - t, 0.0, 1e-4);
  BOOST_CHECK_CLOSE(attr->max_time() - t, 100.0, 1e-4);
}

BOOST_AUTO_TEST_CASE(serialization_orbit_des)
{
  if(!have_serialize_supported())
    return;
  Time t = Time::parse_time("1998-06-30T10:51:28.32Z");
  KeplerOrbit korb(t, t + 100.0);
  std::shared_ptr<Orbit> orb =
      std::make_shared<OrbitDes>(std::make_shared<PosCsephb>(korb, 1.0),
                                 std::make_shared<AttCsattb>(korb, 1.0));
  std::string d = serialize_write_string(orb);
  if(false)
    std::cerr << d;
  std::shared_ptr<Orbit> orbr = serialize_read_string<Orbit>(d);
  BOOST_CHECK_CLOSE(orbr->min_time() - t, 0.0, 1e-4);
  BOOST_CHECK_CLOSE(orbr->max_time() - t, 100.0, 1e-4);
  BOOST_CHECK_CLOSE(orbr->position_ci(t)->position[0], -1788501.0, 1e-4);
  BOOST_CHECK_CLOSE(orbr->position_ci(t)->position[1], -6854177.0, 1e-4);
  BOOST_CHECK_CLOSE(orbr->position_ci(t)->position[2], -16811.0, 1e-3);
}

BOOST_AUTO_TEST_CASE(snip_example)
{
  // Skip normally, depends on hardcoded path to data that isn't
  // generally available. This is really just to sort out NITF
  // conventions, we'll likely remove this test when we are done with it.
  return;
  // Test to sort out orientation etc.
  std::shared_ptr<OrbitDes> orb_des = serialize_read<OrbitDes>(
      "/home/smyth/Local/SNIP NITF Example/orb_des.xml");
  Time tm = Time::parse_time("2005-04-07T07:24:10Z");
  std::cerr << *orb_des->orbit_data(tm);
}

namespace {
// KeplerOrbit used as truth for all the tests below.
struct DesTruth {
  DesTruth()
    : t0(Time::parse_time("1998-06-30T10:51:28.32Z")), korb(t0, t0 + 100.0)
  {
  }
  Time t0;
  KeplerOrbit korb;
  double pos_err(const PosCsephb& p, const Time& t) const
  {
    blitz::Array<double, 1> pv = p.pos_vel(t);
    std::shared_ptr<OrbitData> od = korb.orbit_data(t);
    std::array<double, 3> e{};
    if(p.is_cf())
      e = od->position_cf()->position;
    else
      e = od->position_ci()->position;
    return sqrt((pv(0) - e[0]) * (pv(0) - e[0]) +
                (pv(1) - e[1]) * (pv(1) - e[1]) +
                (pv(2) - e[2]) * (pv(2) - e[2]));
  }
  double vel_err(const PosCsephb& p, const Time& t) const
  {
    blitz::Array<double, 1> pv = p.pos_vel(t);
    std::shared_ptr<OrbitData> od = korb.orbit_data(t);
    std::array<double, 3> e{};
    if(p.is_cf())
      e = od->velocity_cf();
    else
      e = od->velocity_ci();
    return sqrt((pv(3) - e[0]) * (pv(3) - e[0]) +
                (pv(4) - e[1]) * (pv(4) - e[1]) +
                (pv(5) - e[2]) * (pv(5) - e[2]));
  }
  double att_err(const AttCsattb& a, const Time& t) const
  {
    std::shared_ptr<QuaternionOrbitData> od =
        std::dynamic_pointer_cast<QuaternionOrbitData>(korb.orbit_data(t));
    return quaternion_delta_angle(a.att_q(t),
                                  a.is_cf() ? od->sc_to_cf() : od->sc_to_ci());
  }
};
}

BOOST_AUTO_TEST_CASE(pos_csephb_interpolation_types)
{
  DesTruth d;
  const double h = 2.0;
  PosCsephb pl(d.korb, h, PosCsephb::LINEAR);
  PosCsephb pn(d.korb, h, PosCsephb::NEAREST_NEIGHBOR);
  PosCsephb pl1(d.korb, h, PosCsephb::LAGRANGE, PosCsephb::LAGRANGE_1);
  PosCsephb pl3(d.korb, h, PosCsephb::LAGRANGE, PosCsephb::LAGRANGE_3);
  PosCsephb pl5(d.korb, h, PosCsephb::LAGRANGE, PosCsephb::LAGRANGE_5);
  PosCsephb pl7(d.korb, h, PosCsephb::LAGRANGE, PosCsephb::LAGRANGE_7);
  BOOST_CHECK_EQUAL(pl.position_data().rows(), 51);
  BOOST_CHECK_EQUAL(pl.position_data().cols(), 3);
  // Orbit acceleration is v^2 / r = 8 m/s^2. Linear interpolation over a step
  // h has error at most a h^2 / 8 in position (4 m here), and the finite
  // difference velocity has error up to a h / 2 (8 m/s).
  for(double dt : {0.3, 1.0, 11.3, 50.7, 97.4, 99.9, 100.0}) {
    Time t = d.t0 + dt;
    BOOST_CHECK(d.pos_err(pl, t) < 4.5);
    BOOST_CHECK(d.vel_err(pl, t) < 9.0);
    // The nearest neighbor uses the sample point at or before the time, so
    // is off by up to v h
    BOOST_CHECK(d.pos_err(pn, t) < 1.6e4);
    BOOST_CHECK(d.vel_err(pn, t) < 9.0);
    // Lagrange with 2 points is linear interpolation
    blitz::Array<double, 1> a = pl.pos_vel(t), b = pl1.pos_vel(t);
    BOOST_CHECK_MATRIX_CLOSE_TOL(a, b, 1e-6);
    // Higher order are much better. Fewer points are used near the edges of
    // the data, which limits the accuracy there.
    BOOST_CHECK(d.pos_err(pl3, t) < 1e-1);
    BOOST_CHECK(d.pos_err(pl5, t) < 1e-3);
    BOOST_CHECK(d.pos_err(pl7, t) < 1e-3);
    BOOST_CHECK(d.vel_err(pl3, t) < 1e-1);
    BOOST_CHECK(d.vel_err(pl5, t) < 1e-2);
    BOOST_CHECK(d.vel_err(pl7, t) < 1e-2);
  }
  // In the interior Lagrange is very accurate
  for(double dt : {20.3, 50.7, 77.7}) {
    BOOST_CHECK(d.pos_err(pl5, d.t0 + dt) < 1e-6);
    BOOST_CHECK(d.vel_err(pl5, d.t0 + dt) < 1e-6);
    BOOST_CHECK(d.pos_err(pl7, d.t0 + dt) < 1e-6);
  }
  // At a sample point all of them give the sample
  BOOST_CHECK_SMALL(d.pos_err(pn, d.t0 + 20.0), 1e-6);
  BOOST_CHECK_SMALL(d.pos_err(pl, d.t0 + 20.0), 1e-6);
  BOOST_CHECK_SMALL(d.pos_err(pl3, d.t0 + 20.0), 1e-6);
  // Out of range
  BOOST_CHECK_THROW(pl.pos_vel(d.t0 - 1.0), Exception);
  BOOST_CHECK_THROW(pl.pos_vel(d.t0 + 101.0), Exception);
  BOOST_CHECK_THROW(pl.pos_vel(TimeWithDerivative(d.t0 - 1.0)), Exception);
  BOOST_CHECK_THROW(pl.pos_vel(TimeWithDerivative(d.t0 + 101.0)), Exception);
}

BOOST_AUTO_TEST_CASE(pos_csephb_cf_and_constructors)
{
  DesTruth d;
  // Cartesian fixed positions, and explicit min and max time
  PosCsephb pf(d.korb, d.t0 + 10, d.t0 + 50, 2.0, PosCsephb::LAGRANGE,
               PosCsephb::LAGRANGE_5, PosCsephb::EPHEMERIS_QUALITY_SUSPECT,
               PosCsephb::PREDICTED, PosCsephb::CARTESIAN_FIXED);
  BOOST_CHECK(pf.is_cf());
  BOOST_CHECK_EQUAL(pf.position_data().rows(), 21);
  BOOST_CHECK_SMALL(pf.min_time() - (d.t0 + 10), 1e-6);
  BOOST_CHECK_SMALL(pf.max_time() - (d.t0 + 50), 1e-6);
  BOOST_CHECK_CLOSE(pf.time_step(), 2.0, 1e-8);
  BOOST_CHECK(pf.ephemeris_data_quality() ==
              PosCsephb::EPHEMERIS_QUALITY_SUSPECT);
  BOOST_CHECK(pf.ephemeris_source() == PosCsephb::PREDICTED);
  BOOST_CHECK(pf.interpolation_type() == PosCsephb::LAGRANGE);
  BOOST_CHECK(pf.lagrange_order() == PosCsephb::LAGRANGE_5);
  for(double dt : {10.0, 23.3, 35.5, 49.9}) {
    BOOST_CHECK(d.pos_err(pf, d.t0 + dt) < 1e-3);
    BOOST_CHECK(d.vel_err(pf, d.t0 + dt) < 1e-2);
  }
  BOOST_CHECK_THROW(pf.pos_vel(d.t0 + 5), Exception);
  BOOST_CHECK_THROW(pf.pos_vel(d.t0 + 55), Exception);
  // Whole orbit, cf
  PosCsephb pf2(d.korb, 2.0, PosCsephb::LINEAR, PosCsephb::NO_LAGRANGE,
                PosCsephb::EPHEMERIS_QUALITY_GOOD, PosCsephb::ACTUAL,
                PosCsephb::CARTESIAN_FIXED);
  BOOST_CHECK(pf2.is_cf());
  BOOST_CHECK(d.pos_err(pf2, d.t0 + 31.1) < 5.0);
  // Inertial, explicitly
  PosCsephb pi(d.korb, 2.0, PosCsephb::LINEAR, PosCsephb::NO_LAGRANGE,
               PosCsephb::EPHEMERIS_QUALITY_GOOD, PosCsephb::ACTUAL,
               PosCsephb::CARTESIAN_INERTIAL);
  BOOST_CHECK(!pi.is_cf());
  // The setters
  pi.interpolation_type(PosCsephb::NEAREST_NEIGHBOR);
  BOOST_CHECK(pi.interpolation_type() == PosCsephb::NEAREST_NEIGHBOR);
  pi.lagrange_order(PosCsephb::LAGRANGE_3);
  BOOST_CHECK(pi.lagrange_order() == PosCsephb::LAGRANGE_3);
  pi.ephemeris_data_quality(PosCsephb::EPHEMERIS_QUALITY_SUSPECT);
  BOOST_CHECK(pi.ephemeris_data_quality() ==
              PosCsephb::EPHEMERIS_QUALITY_SUSPECT);
  pi.ephemeris_source(PosCsephb::REFINED);
  BOOST_CHECK(pi.ephemeris_source() == PosCsephb::REFINED);
  pi.id("My id");
  BOOST_CHECK_EQUAL(pi.id(), "My id");
  // Print
  std::ostringstream os;
  os << pi << pf;
  BOOST_CHECK(os.str().contains("Nearest Neighbor"));
  BOOST_CHECK(os.str().contains("Refined"));
  BOOST_CHECK(os.str().contains("Suspect"));
  BOOST_CHECK(os.str().contains("Lagrange order:     5"));
  BOOST_CHECK(os.str().contains("Predicted"));
  // min_time_split
  std::string dm, tm;
  pi.min_time_split(dm, tm);
  BOOST_CHECK_EQUAL(dm, "19980630");
  BOOST_CHECK_EQUAL(static_cast<int>(tm.size()), 16);
  BOOST_CHECK_EQUAL(tm.substr(0, 9), "105128.32");
}

BOOST_AUTO_TEST_CASE(pos_csephb_derivative_version)
{
  DesTruth d;
  for(PosCsephb::InterpolationType it :
      {PosCsephb::LINEAR, PosCsephb::LAGRANGE}) {
    PosCsephb p(d.korb, 2.0, it,
                it == PosCsephb::LAGRANGE ? PosCsephb::LAGRANGE_5
                                          : PosCsephb::NO_LAGRANGE);
    for(double dt : {1.0, 11.3, 50.7, 97.4}) {
      Time t = d.t0 + dt;
      blitz::Array<double, 1> pv = p.pos_vel(t);
      blitz::Array<AutoDerivative<double>, 1> pvd =
          p.pos_vel(TimeWithDerivative(t));
      for(int i = 0; i < 6; ++i)
        BOOST_CHECK_SMALL(pvd(i).value() - pv(i), 1e-6);
      // Gradient of the position with respect to time is the velocity
      TimeWithDerivative td =
          TimeWithDerivative::time_pgs(AutoDerivative<double>(t.pgs(), 0, 1));
      blitz::Array<AutoDerivative<double>, 1> pvd2 = p.pos_vel(td);
      for(int i = 0; i < 3; ++i)
        BOOST_CHECK_SMALL(pvd2(i).gradient()(0) - pv(i + 3), 1e-4);
    }
  }
}

// At the last time point, the TimeWithDerivative version of pos_vel used to
// read one row past the end of the data (it checked i >= pos.rows() rather
// than pos.rows() - 1, as the Time version does).
BOOST_AUTO_TEST_CASE(pos_csephb_derivative_version_last_point)
{
  DesTruth d;
  PosCsephb p(d.korb, 2.0, PosCsephb::LINEAR);
  Time t = p.max_time();
  blitz::Array<double, 1> pv = p.pos_vel(t);
  blitz::Array<AutoDerivative<double>, 1> pvd =
      p.pos_vel(TimeWithDerivative(t));
  for(int i = 0; i < 6; ++i)
    BOOST_CHECK_SMALL(pvd(i).value() - pv(i), 1e-6);
}

BOOST_AUTO_TEST_CASE(att_csattb_interpolation_types)
{
  DesTruth d;
  const double h = 2.0;
  AttCsattb al(d.korb, h, AttCsattb::LINEAR);
  AttCsattb an(d.korb, h, AttCsattb::NEAREST_NEIGHBOR);
  AttCsattb al1(d.korb, h, AttCsattb::LAGRANGE, AttCsattb::LAGRANGE_1);
  AttCsattb al3(d.korb, h, AttCsattb::LAGRANGE, AttCsattb::LAGRANGE_3);
  AttCsattb al5(d.korb, h, AttCsattb::LAGRANGE, AttCsattb::LAGRANGE_5);
  BOOST_CHECK_EQUAL(al.attitude_data().rows(), 51);
  BOOST_CHECK_EQUAL(al.attitude_data().cols(), 4);
  // Spacecraft rotates at the orbital rate of 1.07e-3 rad/s
  for(double dt : {0.3, 11.3, 50.7, 97.4, 100.0}) {
    Time t = d.t0 + dt;
    BOOST_CHECK(d.att_err(al, t) < 1e-6);
    BOOST_CHECK(d.att_err(an, t) < 2.5e-3);
    BOOST_CHECK(d.att_err(al3, t) < 1e-6);
    BOOST_CHECK(d.att_err(al5, t) < 1e-6);
    BOOST_CHECK_SMALL(quaternion_delta_angle(al.att_q(t), al1.att_q(t)), 1e-6);
  }
  for(double dt : {20.3, 50.7, 77.7})
    BOOST_CHECK(d.att_err(al5, d.t0 + dt) < 1e-6);
  BOOST_CHECK_SMALL(d.att_err(an, d.t0 + 20.0), 1e-6);
  BOOST_CHECK_THROW(al.att_q(d.t0 - 1.0), Exception);
  BOOST_CHECK_THROW(al.att_q(d.t0 + 101.0), Exception);
  BOOST_CHECK_THROW(al.att_q(TimeWithDerivative(d.t0 - 1.0)), Exception);
  BOOST_CHECK_THROW(al.att_q(TimeWithDerivative(d.t0 + 101.0)), Exception);
  // The derivative version has the same value
  for(AttCsattb* a : {&al, &an, &al3, &al5})
    for(double dt : {11.3, 50.7, 97.4}) {
      Time t = d.t0 + dt;
      boost::math::quaternion<AutoDerivative<double>> qd =
          a->att_q(TimeWithDerivative(t));
      boost::math::quaternion<double> q = a->att_q(t);
      BOOST_CHECK_SMALL(boost::math::abs(value(qd) - q), 1e-8);
    }
}

BOOST_AUTO_TEST_CASE(att_csattb_cf_and_options)
{
  DesTruth d;
  AttCsattb ac(d.korb, d.t0 + 10, d.t0 + 50, 2.0, AttCsattb::LAGRANGE,
               AttCsattb::LAGRANGE_3, AttCsattb::ATTITUDE_QUALITY_SUSPECT,
               AttCsattb::PREDICTED, AttCsattb::CARTESIAN_FIXED);
  BOOST_CHECK(ac.is_cf());
  BOOST_CHECK_EQUAL(ac.attitude_data().rows(), 21);
  BOOST_CHECK_SMALL(ac.min_time() - (d.t0 + 10), 1e-6);
  BOOST_CHECK_SMALL(ac.max_time() - (d.t0 + 50), 1e-6);
  for(double dt : {10.0, 23.3, 49.9})
    BOOST_CHECK(d.att_err(ac, d.t0 + dt) < 1e-6);
  BOOST_CHECK(ac.attitude_data_quality() ==
              AttCsattb::ATTITUDE_QUALITY_SUSPECT);
  BOOST_CHECK(ac.attitude_source() == AttCsattb::PREDICTED);
  AttCsattb ai(d.korb, 2.0, AttCsattb::LINEAR, AttCsattb::NO_LAGRANGE,
               AttCsattb::ATTITUDE_QUALITY_GOOD, AttCsattb::ACTUAL,
               AttCsattb::CARTESIAN_INERTIAL);
  BOOST_CHECK(!ai.is_cf());
  AttCsattb af(d.korb, 2.0, AttCsattb::LINEAR, AttCsattb::NO_LAGRANGE,
               AttCsattb::ATTITUDE_QUALITY_GOOD, AttCsattb::ACTUAL,
               AttCsattb::CARTESIAN_FIXED);
  BOOST_CHECK(af.is_cf());
  // The cf and ci attitudes differ by the rotation from ci to cf
  std::shared_ptr<QuaternionOrbitData> od =
      std::dynamic_pointer_cast<QuaternionOrbitData>(
          d.korb.orbit_data(d.t0 + 20));
  BOOST_CHECK_SMALL(quaternion_delta_angle(af.att_q(d.t0 + 20), od->sc_to_cf()),
                    1e-6);
  BOOST_CHECK_SMALL(quaternion_delta_angle(ai.att_q(d.t0 + 20), od->sc_to_ci()),
                    1e-6);
  BOOST_CHECK(quaternion_delta_angle(ai.att_q(d.t0 + 20), af.att_q(d.t0 + 20)) >
              0.1);
  ai.interpolation_type(AttCsattb::NEAREST_NEIGHBOR);
  BOOST_CHECK(ai.interpolation_type() == AttCsattb::NEAREST_NEIGHBOR);
  ai.lagrange_order(AttCsattb::LAGRANGE_7);
  BOOST_CHECK(ai.lagrange_order() == AttCsattb::LAGRANGE_7);
  ai.attitude_data_quality(AttCsattb::ATTITUDE_QUALITY_SUSPECT);
  ai.attitude_source(AttCsattb::REFINED);
  ai.id("Att id");
  BOOST_CHECK_EQUAL(ai.id(), "Att id");
  std::ostringstream os;
  os << ai << ac;
  BOOST_CHECK(os.str().contains("Nearest Neighbor"));
  BOOST_CHECK(os.str().contains("Refined"));
  BOOST_CHECK(os.str().contains("Suspect"));
  BOOST_CHECK(os.str().contains("Lagrange order:     7"));
  std::string dm, tm;
  ai.min_time_split(dm, tm);
  BOOST_CHECK_EQUAL(dm, "19980630");
  BOOST_CHECK_EQUAL(tm.substr(0, 9), "105128.32");
}

// Derivative version of attitude should handle the sign change in the
// quaternion the way the value version does (q and -q are the same rotation).
// LINEAR interpolation used to compute the sign flipped quaternion and then
// interpolate with the unflipped one.
BOOST_AUTO_TEST_CASE(att_csattb_sign_change_derivative)
{
  blitz::Range ra = blitz::Range::all();
  boost::math::quaternion<double> q1(0.0007963267107332633, 0.0, 0.0,
                                     0.9999996829318346);
  boost::math::quaternion<double> q2(0.009203543268808336, 0.0, 0.0,
                                     -0.9999576464987401);
  blitz::Array<double, 2> att(10, 4);
  for(int i = 0; i < 10; ++i)
    att(i, ra) = quaternion_to_nitf(i < 5 ? q1 : q2);
  Time t = Time::parse_time("1998-06-30T10:51:28.32Z");
  AttCsattb a2(att, t, 1.0, true, AttCsattb::LINEAR);
  for(double dt : {4.25, 4.5, 4.75}) {
    boost::math::quaternion<double> q = a2.att_q(t + dt);
    boost::math::quaternion<AutoDerivative<double>> qd =
        a2.att_q(TimeWithDerivative(t + dt));
    BOOST_CHECK_SMALL(quaternion_delta_angle(value(qd), q), 1e-6);
  }
}

BOOST_AUTO_TEST_CASE(des_write_read_options)
{
  DesTruth d;
  PosCsephb p(d.korb, 4.0, PosCsephb::LAGRANGE, PosCsephb::LAGRANGE_7,
              PosCsephb::EPHEMERIS_QUALITY_SUSPECT, PosCsephb::REFINED,
              PosCsephb::CARTESIAN_FIXED);
  std::ostringstream os;
  p.des_write(os);
  std::istringstream is(os.str());
  std::shared_ptr<PosCsephb> pr = PosCsephb::des_read(is);
  BOOST_CHECK(pr->is_cf());
  BOOST_CHECK(pr->interpolation_type() == PosCsephb::LAGRANGE);
  BOOST_CHECK(pr->lagrange_order() == PosCsephb::LAGRANGE_7);
  BOOST_CHECK(pr->ephemeris_data_quality() ==
              PosCsephb::EPHEMERIS_QUALITY_SUSPECT);
  BOOST_CHECK(pr->ephemeris_source() == PosCsephb::REFINED);
  BOOST_CHECK_CLOSE(pr->time_step(), 4.0, 1e-8);
  BOOST_CHECK_EQUAL(pr->position_data().rows(), p.position_data().rows());
  // Positions are written with 2 digits after the decimal point
  BOOST_CHECK_MATRIX_CLOSE_TOL(pr->position_data(), p.position_data(), 0.006);
  // Truncated data is an error
  std::istringstream is2(os.str().substr(0, 60));
  BOOST_CHECK_THROW(PosCsephb::des_read(is2), Exception);

  AttCsattb a(d.korb, 4.0, AttCsattb::LAGRANGE, AttCsattb::LAGRANGE_5,
              AttCsattb::ATTITUDE_QUALITY_SUSPECT, AttCsattb::PREDICTED,
              AttCsattb::CARTESIAN_FIXED);
  std::ostringstream os2;
  a.des_write(os2);
  std::istringstream is3(os2.str());
  std::shared_ptr<AttCsattb> ar = AttCsattb::des_read(is3);
  BOOST_CHECK(ar->is_cf());
  BOOST_CHECK(ar->interpolation_type() == AttCsattb::LAGRANGE);
  BOOST_CHECK(ar->lagrange_order() == AttCsattb::LAGRANGE_5);
  BOOST_CHECK(ar->attitude_data_quality() ==
              AttCsattb::ATTITUDE_QUALITY_SUSPECT);
  BOOST_CHECK(ar->attitude_source() == AttCsattb::PREDICTED);
  BOOST_CHECK_EQUAL(ar->attitude_data().rows(), a.attitude_data().rows());
  BOOST_CHECK_MATRIX_CLOSE_TOL(ar->attitude_data(), a.attitude_data(), 1e-14);
  std::istringstream is4(os2.str().substr(0, 60));
  BOOST_CHECK_THROW(AttCsattb::des_read(is4), Exception);
}

BOOST_AUTO_TEST_CASE(orbit_des_options)
{
  DesTruth d;
  // Time range is the overlap of the position and attitude
  std::shared_ptr<PosCsephb> p =
      std::make_shared<PosCsephb>(d.korb, d.t0 + 5, d.t0 + 60, 1.0,
                                  PosCsephb::LAGRANGE, PosCsephb::LAGRANGE_5);
  std::shared_ptr<AttCsattb> a =
      std::make_shared<AttCsattb>(d.korb, d.t0 + 10, d.t0 + 80, 1.0,
                                  AttCsattb::LAGRANGE, AttCsattb::LAGRANGE_3);
  OrbitDes orb(p, a);
  BOOST_CHECK_SMALL(orb.min_time() - (d.t0 + 10), 1e-6);
  BOOST_CHECK_SMALL(orb.max_time() - (d.t0 + 60), 1e-6);
  BOOST_CHECK(orb.pos_csephb() == p);
  BOOST_CHECK(orb.att_csattb() == a);
  BOOST_CHECK_EQUAL(orb.naif_code(), Ecr::EARTH_NAIF_CODE);
  BOOST_CHECK_THROW(orb.orbit_data(d.t0 + 5), Exception);
  BOOST_CHECK_THROW(orb.orbit_data(d.t0 + 70), Exception);
  // Orbit data matches the Kepler orbit data, including velocity
  for(double dt : {10.0, 33.3, 59.9}) {
    Time t = d.t0 + dt;
    std::shared_ptr<OrbitData> od = orb.orbit_data(t);
    std::shared_ptr<OrbitData> ok = d.korb.orbit_data(t);
    BOOST_CHECK_SMALL(distance(*od->position_cf(), *ok->position_cf()), 1e-3);
    for(std::size_t i = 0; i < 3; ++i)
      BOOST_CHECK_SMALL(od->velocity_ci()[i] - ok->velocity_ci()[i], 1e-2);
    // With derivative, same values
    std::shared_ptr<OrbitData> odd = orb.orbit_data(TimeWithDerivative(t));
    BOOST_CHECK_SMALL(distance(*odd->position_cf(), *ok->position_cf()), 1e-3);
  }
  std::ostringstream os;
  os << orb;
  BOOST_CHECK(os.str().contains("OrbitDes"));
  BOOST_CHECK(os.str().contains("naif_code"));
  BOOST_CHECK(os.str().contains("PosCsephb"));
  BOOST_CHECK(os.str().contains("AttCsattb"));
  orb.naif_code(499);
  BOOST_CHECK_EQUAL(orb.naif_code(), 499);
}

BOOST_AUTO_TEST_CASE(orbit_des_frame_mismatch)
{
  DesTruth d;
  // Position in inertial and attitude in cartesian fixed doesn't work
  OrbitDes orb(std::make_shared<PosCsephb>(
                   d.korb, 1.0, PosCsephb::LINEAR, PosCsephb::NO_LAGRANGE,
                   PosCsephb::EPHEMERIS_QUALITY_GOOD, PosCsephb::ACTUAL,
                   PosCsephb::CARTESIAN_INERTIAL),
               std::make_shared<AttCsattb>(
                   d.korb, 1.0, AttCsattb::LINEAR, AttCsattb::NO_LAGRANGE,
                   AttCsattb::ATTITUDE_QUALITY_GOOD, AttCsattb::ACTUAL,
                   AttCsattb::CARTESIAN_FIXED));
  BOOST_CHECK_THROW(orb.orbit_data(d.t0 + 10), Exception);
  BOOST_CHECK_THROW(orb.orbit_data(TimeWithDerivative(d.t0 + 10)), Exception);
}

BOOST_AUTO_TEST_CASE(orbit_des_cartesian_fixed_planet)
{
  DesTruth d;
  // Data in cartesian fixed, for a planet other than the Earth. This doesn't
  // need any conversion, so we can check the numbers directly.
  std::shared_ptr<PosCsephb> p = std::make_shared<PosCsephb>(
      d.korb, 1.0, PosCsephb::LINEAR, PosCsephb::NO_LAGRANGE,
      PosCsephb::EPHEMERIS_QUALITY_GOOD, PosCsephb::ACTUAL,
      PosCsephb::CARTESIAN_FIXED);
  std::shared_ptr<AttCsattb> a = std::make_shared<AttCsattb>(
      d.korb, 1.0, AttCsattb::LINEAR, AttCsattb::NO_LAGRANGE,
      AttCsattb::ATTITUDE_QUALITY_GOOD, AttCsattb::ACTUAL,
      AttCsattb::CARTESIAN_FIXED);
  OrbitDes orb(p, a, 499);
  BOOST_CHECK_EQUAL(orb.naif_code(), 499);
  Time t = d.t0 + 20;
  std::shared_ptr<OrbitData> od = orb.orbit_data(t);
  BOOST_CHECK_EQUAL(od->position_cf()->naif_code(), 499);
  blitz::Array<double, 1> pv = p->pos_vel(t);
  for(int i = 0; i < 3; ++i)
    BOOST_CHECK_CLOSE(od->position_cf()->position[static_cast<std::size_t>(i)],
                      pv(i), 1e-10);
  std::shared_ptr<OrbitData> odd = orb.orbit_data(TimeWithDerivative(t));
  BOOST_CHECK_EQUAL(odd->position_cf()->naif_code(), 499);
  for(int i = 0; i < 3; ++i)
    BOOST_CHECK_CLOSE(odd->position_cf()->position[static_cast<std::size_t>(i)],
                      pv(i), 1e-10);
}

BOOST_AUTO_TEST_CASE(nearest_neighbor_and_lagrange_ends)
{
  // Phase 11 findings 63 and 171
  Time t = Time::parse_time("2015-02-03T10:00:00Z");
  blitz::Array<double, 2> pos(5, 3);
  for(int k = 0; k < 5; ++k) {
    pos(k, 0) = k * 1000.0;
    pos(k, 1) = 0;
    pos(k, 2) = 7e6;
  }
  PosCsephb p(pos, t, 1.0, true, PosCsephb::NEAREST_NEIGHBOR);
  BOOST_CHECK_CLOSE(p.pos_vel(t + 0.9)(0), 1000.0, 1e-8);
  BOOST_CHECK_SMALL(p.pos_vel(t + 0.1)(0), 1e-8);
  BOOST_CHECK_CLOSE(p.pos_vel(p.max_time())(0), 4000.0, 1e-8);
  auto orb = std::make_shared<KeplerOrbit>(t, t + 600);
  PosCsephb pl(*orb, 10.0, PosCsephb::LAGRANGE, PosCsephb::LAGRANGE_3);
  auto err = [&](double T0) {
    double e = 0;
    for(int k = 0; k < 10; ++k) {
      Time tm = t + T0 + (0.05 + 0.1 * k) * 10.0;
      blitz::Array<double, 1> pv = pl.pos_vel(tm);
      std::shared_ptr<CartesianInertial> pc = orb->position_ci(tm);
      for(int i = 0; i < 3; ++i)
        e = std::max(
            e, std::abs(pv(i) - pc->position[static_cast<std::size_t>(i)]));
    }
    return e;
  };
  BOOST_CHECK(err(300.0) < 0.01);
  BOOST_CHECK(err(0.0) < 0.02);
  BOOST_CHECK(err(590.0) < 0.02);
}

BOOST_AUTO_TEST_CASE(one_record)
{
  // Finding 170: a step longer than the orbit gives one record. The
  // attitude is that record for every interpolation; the position needs
  // two records for its velocity, so raises (both read row -1).
  Time t = Time::parse_time("2015-02-03T10:00:00Z");
  KeplerOrbit orb(t, t + 10);
  auto od = std::dynamic_pointer_cast<QuaternionOrbitData>(orb.orbit_data(t));
  BOOST_REQUIRE(od);
  boost::math::quaternion<double> qexpect = od->sc_to_ci();
  for(auto itype :
      {AttCsattb::NEAREST_NEIGHBOR, AttCsattb::LINEAR, AttCsattb::LAGRANGE}) {
    AttCsattb a(orb, 30.0, itype,
                (itype == AttCsattb::LAGRANGE ? AttCsattb::LAGRANGE_5
                                              : AttCsattb::NO_LAGRANGE));
    BOOST_CHECK_EQUAL(a.attitude_data().rows(), 1);
    boost::math::quaternion<double> q = a.att_q(t);
    if(q.R_component_1() * qexpect.R_component_1() < 0)
      q = -q;
    BOOST_CHECK_SMALL(abs(q - qexpect), 1e-8);
    boost::math::quaternion<AutoDerivative<double>> qd =
        a.att_q(TimeWithDerivative(t));
    BOOST_CHECK_SMALL(std::abs(std::abs(qd.R_component_1().value()) -
                               std::abs(qexpect.R_component_1())),
                      1e-8);
  }
  for(auto itype :
      {PosCsephb::NEAREST_NEIGHBOR, PosCsephb::LINEAR, PosCsephb::LAGRANGE}) {
    PosCsephb p(orb, 30.0, itype,
                (itype == PosCsephb::LAGRANGE ? PosCsephb::LAGRANGE_5
                                              : PosCsephb::NO_LAGRANGE));
    BOOST_CHECK_EQUAL(p.position_data().rows(), 1);
    BOOST_CHECK_THROW(p.pos_vel(t), Exception);
    BOOST_CHECK_THROW(p.pos_vel(TimeWithDerivative(t)), Exception);
  }
}

BOOST_AUTO_TEST_CASE(des_read_bad_codes)
{
  // Finding 91: a code outside its values (or a time step that isn't
  // positive) is refused, naming the field. Unchecked, an interpolation
  // type of 5 made an object whose pos_vel was memory never set.
  DesTruth d;
  auto check_refused = [](const std::string& Good, std::size_t I,
                          const std::string& V, const std::string& Field,
                          bool Is_pos) {
    std::string bad = Good;
    bad.replace(I, V.size(), V);
    std::istringstream is(bad);
    try {
      if(Is_pos)
        PosCsephb::des_read(is);
      else
        AttCsattb::des_read(is);
      BOOST_ERROR("Should have thrown for " + Field + " = " + V);
    } catch(const Exception& e) {
      std::string msg = e.what();
      BOOST_CHECK_MESSAGE(msg.find(Field) != std::string::npos, msg);
    }
  };
  PosCsephb p(d.korb, 4.0, PosCsephb::LAGRANGE, PosCsephb::LAGRANGE_7);
  std::ostringstream os;
  p.des_write(os);
  std::string s = os.str();
  // Quality, interpolation type, Lagrange order, source, frame, time step
  check_refused(s, 0, "2", "QUAL_FLAG_EPH", true);
  check_refused(s, 1, "5", "INTERP_TYPE_EPH", true);
  check_refused(s, 1, "9", "INTERP_TYPE_EPH", true);
  check_refused(s, 2, "4", "INTERP_ORDER_EPH", true);
  check_refused(s, 3, "3", "EPHEM_FLAG", true);
  check_refused(s, 4, "2", "ECI_ECF_EPHEM", true);
  check_refused(s, 5, "0000.00000000", "DT_EPHEM", true);
  check_refused(s, 5, "-001.00000000", "DT_EPHEM", true);
  AttCsattb a(d.korb, 4.0, AttCsattb::LAGRANGE, AttCsattb::LAGRANGE_5);
  std::ostringstream os2;
  a.des_write(os2);
  std::string s2 = os2.str();
  check_refused(s2, 0, "7", "QUAL_FLAG_ATT", false);
  check_refused(s2, 1, "5", "INTERP_TYPE_ATT", false);
  check_refused(s2, 2, "0", "INTERP_ORDER_ATT", false);
  check_refused(s2, 3, "9", "ATT_TYPE", false);
  check_refused(s2, 4, "2", "ECI_ECF_ATT", false);
  check_refused(s2, 5, "0000.00000000", "DT_ATT", false);
  // The values written are read back
  std::istringstream is(s2);
  BOOST_CHECK(AttCsattb::des_read(is)->lagrange_order() ==
              AttCsattb::LAGRANGE_5);
}

BOOST_AUTO_TEST_SUITE_END()
