#include "unit_test_support.h"
#include "orbit_des.h"
#include "orbit_data_image_ground_connection.h"
#include "simple_dem.h"
#include "memory_raster_image.h"
#include "constant_raster_image.h"
#include "nitf_support.h"
#include "geocal_autoderivative_quaternion.h"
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
  boost::shared_ptr<PosCsephb> p2 = PosCsephb::des_read(is);
  BOOST_CHECK(fabs(p2->min_time() - t) < 1e-6);
  BOOST_CHECK_CLOSE(p2->max_time() - t, 100.0, 1e-4);
  BOOST_CHECK_CLOSE(p2->pos_vel(t)(0), -1788501.0, 1e-4);
  BOOST_CHECK_CLOSE(p2->pos_vel(t)(1), -6854177.0, 1e-4);
  BOOST_CHECK_CLOSE(p2->pos_vel(t)(2), -16811.0, 1e-3);
  BOOST_CHECK_EQUAL(p2->is_cf(), p.is_cf());
  BOOST_CHECK_CLOSE(p2->time_step(), p.time_step(), 1e-4);
  if(false)
    std::cerr << p << "\n"
	      << *p2 << "\n";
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
  boost::shared_ptr<AttCsattb> att2 = AttCsattb::des_read(is);
  BOOST_CHECK(fabs(att2->min_time() - t) < 1e-6);
  BOOST_CHECK_CLOSE(att2->max_time() - t, 100.0, 1e-4);
  BOOST_CHECK_EQUAL(att2->is_cf(), att.is_cf());
  BOOST_CHECK_CLOSE(att2->time_step(), att.time_step(), 1e-4);
  if(false)
    std::cerr << att << "\n"
	      << *att2 << "\n";
}

BOOST_AUTO_TEST_CASE(att_csattb_sign_change)
{
  blitz::Range ra = blitz::Range::all();
  boost::math::quaternion<double> q1(0.0007963267107332633, 0.0, 0.0,
			       0.9999996829318346);
  boost::math::quaternion<double> q2(0.009203543268808336, 0.0, 0.0,
			       -0.9999576464987401);
  blitz::Array<double, 2> att(10,4);
  att(0,ra) = quaternion_to_nitf(q1);
  att(1,ra) = quaternion_to_nitf(q1);
  att(2,ra) = quaternion_to_nitf(q1);
  att(3,ra) = quaternion_to_nitf(q1);
  att(4,ra) = quaternion_to_nitf(q1);
  att(5,ra) = quaternion_to_nitf(q2);
  att(6,ra) = quaternion_to_nitf(q2);
  att(7,ra) = quaternion_to_nitf(q2);
  att(8,ra) = quaternion_to_nitf(q2);
  att(9,ra) = quaternion_to_nitf(q2);
  Time t = Time::parse_time("1998-06-30T10:51:28.32Z");
  AttCsattb a2(att, t, 1.0, true, AttCsattb::LINEAR);
  AttCsattb a3(att, t, 1.0, true, AttCsattb::LAGRANGE,
	       AttCsattb::LAGRANGE_3);
  AttCsattb a5(att, t, 1.0, true, AttCsattb::LAGRANGE,
	       AttCsattb::LAGRANGE_5);
  for(Time it = t + 3.0; it < t + 7.0; it += 0.25) {
    BOOST_CHECK(quaternion_delta_angle(a2.att_q(it-0.25), a2.att_q(it)) < 0.02);
    BOOST_CHECK(quaternion_delta_angle(a3.att_q(it-0.25), a3.att_q(it)) < 0.02);
    BOOST_CHECK(quaternion_delta_angle(a5.att_q(it-0.25), a5.att_q(it)) < 0.02);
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
  OrbitDes orb(boost::make_shared<PosCsephb>(korb, 1.0, PosCsephb::LAGRANGE,
					     PosCsephb::LAGRANGE_5),
	       boost::make_shared<AttCsattb>(korb, 1.0, AttCsattb::LAGRANGE,
					     AttCsattb::LAGRANGE_3));
  boost::shared_ptr<Camera> cam(new SimpleCamera);
  boost::shared_ptr<Dem> dem(new SimpleDem(100));
  boost::shared_ptr<RasterImage> img(new ConstantRasterImage(cam->number_line(0),
				     cam->number_sample(0), 10));
  ImageCoordinate ic(1.0, 1504 / 2);
  for(Time ti = orb.min_time(); ti < orb.max_time(); ti += 0.5) {
    BOOST_CHECK(GeoCal::distance(*orb.position_cf(ti), *korb.position_cf(ti)) < 1e-2);
    OrbitDataImageGroundConnection igc(orb.orbit_data(ti), cam, dem, img);
    OrbitDataImageGroundConnection kigc(korb.orbit_data(ti), cam, dem, img);
    if(false)
      std::cerr << ti << ": "
		<< GeoCal::distance(*igc.ground_coordinate(ic),
				    *kigc.ground_coordinate(ic)) << "\n";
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
    BOOST_CHECK(GeoCal::distance(*orb.position_cf(ti), *korb.position_cf(ti)) < 1e-2);
    OrbitDataImageGroundConnection igc(orb.orbit_data(ti), cam, dem, img);
    OrbitDataImageGroundConnection kigc(korb.orbit_data(ti), cam, dem, img);
    if(false)
      std::cerr << ti << ": "
		<< GeoCal::distance(*igc.ground_coordinate(ic),
				    *kigc.ground_coordinate(ic)) << "\n";
    BOOST_CHECK(GeoCal::distance(*igc.ground_coordinate(ic),
     				 *kigc.ground_coordinate(ic)) < 1e-2);
  }

  // Convert to cf
  orb.convert_to_cf();
  BOOST_CHECK(orb.pos_csephb()->is_cf());
  BOOST_CHECK(orb.att_csattb()->is_cf());
  for(Time ti = orb.min_time(); ti < orb.max_time(); ti += 0.5) {
    BOOST_CHECK(GeoCal::distance(*orb.position_cf(ti), *korb.position_cf(ti)) < 1e-2);
    OrbitDataImageGroundConnection igc(orb.orbit_data(ti), cam, dem, img);
    OrbitDataImageGroundConnection kigc(korb.orbit_data(ti), cam, dem, img);
    if(false)
      std::cerr << ti << ": "
		<< GeoCal::distance(*igc.ground_coordinate(ic),
				    *kigc.ground_coordinate(ic)) << "\n";
    BOOST_CHECK(GeoCal::distance(*igc.ground_coordinate(ic),
     				 *kigc.ground_coordinate(ic)) < 1e-2);
  }

  // Convert back
  orb.convert_to_ci();
  BOOST_CHECK(!orb.pos_csephb()->is_cf());
  BOOST_CHECK(!orb.att_csattb()->is_cf());
  for(Time ti = orb.min_time(); ti < orb.max_time(); ti += 0.5) {
    BOOST_CHECK(GeoCal::distance(*orb.position_cf(ti), *korb.position_cf(ti)) < 1e-2);
    OrbitDataImageGroundConnection igc(orb.orbit_data(ti), cam, dem, img);
    OrbitDataImageGroundConnection kigc(korb.orbit_data(ti), cam, dem, img);
    if(false)
      std::cerr << ti << ": "
		<< GeoCal::distance(*igc.ground_coordinate(ic),
				    *kigc.ground_coordinate(ic)) << "\n";
    BOOST_CHECK(GeoCal::distance(*igc.ground_coordinate(ic),
     				 *kigc.ground_coordinate(ic)) < 1e-2);
  }
}

BOOST_AUTO_TEST_CASE(serialization_pos_csephb)
{
  if(!have_serialize_supported())
    return;
  Time t = Time::parse_time("1998-06-30T10:51:28.32Z");
  KeplerOrbit korb(t, t + 100.0);
  boost::shared_ptr<PosCsephb> p = boost::make_shared<PosCsephb>(korb, 1.0);
  std::string d = serialize_write_string(p);
  if(false)
    std::cerr << d;
  boost::shared_ptr<PosCsephb> pr = 
    serialize_read_string<PosCsephb>(d);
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
  boost::shared_ptr<AttCsattb> att = boost::make_shared<AttCsattb>(korb, 1.0);
  std::string d = serialize_write_string(att);
  if(false)
    std::cerr << d;
  boost::shared_ptr<AttCsattb> attr = 
    serialize_read_string<AttCsattb>(d);
  BOOST_CHECK_CLOSE(attr->min_time() - t, 0.0, 1e-4);
  BOOST_CHECK_CLOSE(attr->max_time() - t, 100.0, 1e-4);
}

BOOST_AUTO_TEST_CASE(serialization_orbit_des)
{
  if(!have_serialize_supported())
    return;
  Time t = Time::parse_time("1998-06-30T10:51:28.32Z");
  KeplerOrbit korb(t, t + 100.0);
  boost::shared_ptr<Orbit> orb =
    boost::make_shared<OrbitDes>(boost::make_shared<PosCsephb>(korb, 1.0),
				 boost::make_shared<AttCsattb>(korb, 1.0));
  std::string d = serialize_write_string(orb);
  if(false)
    std::cerr << d;
  boost::shared_ptr<Orbit> orbr = 
    serialize_read_string<Orbit>(d);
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
  boost::shared_ptr<OrbitDes> orb_des = 
    serialize_read<OrbitDes>("/home/smyth/Local/SNIP NITF Example/orb_des.xml");
  Time tm = Time::parse_time("2005-04-07T07:24:10Z");
  std::cerr << *orb_des->orbit_data(tm);
}

// At the last time point, the TimeWithDerivative version of pos_vel used to
// read one row past the end of the data.
BOOST_AUTO_TEST_CASE(pos_csephb_derivative_version_last_point)
{
  Time t0 = Time::parse_time("1998-06-30T10:51:28.32Z");
  KeplerOrbit korb(t0, t0 + 100.0);
  PosCsephb p(korb, 2.0, PosCsephb::LINEAR);
  Time t = p.max_time();
  blitz::Array<double, 1> pv = p.pos_vel(t);
  blitz::Array<AutoDerivative<double>, 1> pvd =
    p.pos_vel(TimeWithDerivative(t));
  for(int i = 0; i < 6; ++i)
    BOOST_CHECK_SMALL(pvd(i).value() - pv(i), 1e-6);
}

// LINEAR interpolation with a TimeWithDerivative used to compute the sign
// flipped quaternion and then interpolate with the unflipped one.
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
  double dts[] = {4.25, 4.5, 4.75};
  for(double dt : dts) {
    boost::math::quaternion<double> q = a2.att_q(t + dt);
    boost::math::quaternion<AutoDerivative<double> > qd =
      a2.att_q(TimeWithDerivative(t + dt));
    BOOST_CHECK_SMALL(quaternion_delta_angle(value(qd), q), 1e-6);
  }
}

BOOST_AUTO_TEST_SUITE_END()

