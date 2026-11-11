#include "unit_test_support.h"
#include "geocal_build_config.h"
#ifdef HAVE_HDF5
#include "hdf_orbit.h"
#endif
#include "eci_tod.h"
#include "orbit_piecewise_correction.h"
#include "geocal_quaternion.h"
#include "aircraft_orbit_data.h"
#include "orbit_quaternion_list.h"
#include "orbit_offset_correction.h"
#include "geodetic.h"
using namespace GeoCal;
using namespace blitz;

class OrbitPiecewiseCorrectionFixture : public GlobalFixture {
public:
  OrbitPiecewiseCorrectionFixture()
  {
    std::string fname = test_data_dir() + "sample_orbit.h5";
#ifdef HAVE_HDF5
    orb_uncorr.reset(new HdfOrbit<EciTod, TimeAcsCreator>(fname));
#endif
    t = Time::time_acs(215077459.472);
    Array<Time, 1> x(3);
    Array<int, 1> tp(2);
    x = t, t + 10, t + 20;
    tp = PiecewiseLinear::LINEAR, PiecewiseLinear::LINEAR_TO_ZERO;
    Array<double, 1> y(2);
    y = 0, 0;
    boost::shared_ptr<PiecewiseLinear> corr1(new PiecewiseLinear(x, y, tp));
    boost::shared_ptr<PiecewiseLinear> corr2(new PiecewiseLinear(x, y, tp));
    boost::shared_ptr<PiecewiseLinear> corr3(new PiecewiseLinear(x, y, tp));
    if(orb_uncorr) {
      orb.reset(new OrbitPiecewiseCorrection(orb_uncorr, corr1, corr2, corr3));
    }
  }
  boost::shared_ptr<Orbit> orb_uncorr;
  boost::shared_ptr<OrbitPiecewiseCorrection> orb;
  Time t;
};

BOOST_FIXTURE_TEST_SUITE(orbit_piecewise_correction,
                         OrbitPiecewiseCorrectionFixture)

BOOST_AUTO_TEST_CASE(basic)
{
  // Skip test if we don't have HDF5 support
  if(!orb_uncorr)
    return;
  Array<double, 1> parm(6);
  parm = 10, 20, 10, 20, 10, 20;
  orb->parameter(parm);
}

BOOST_AUTO_TEST_CASE(serialization)
{
  // Skip test if we don't have HDF5 or serialization support
  if(!orb_uncorr || !have_serialize_supported())
    return;
  blitz::Array<double, 1> parm(6);
  parm = 10, 20, 10, 20, 10, 20;
  orb->parameter(parm);
  std::string d = serialize_write_string(orb);
  if(false)
    std::cerr << d;
  boost::shared_ptr<Orbit> orbr =
      serialize_read_string<OrbitPiecewiseCorrection>(d);
  BOOST_CHECK(fabs(orb->min_time() - orbr->min_time()) < 1e-3);
  BOOST_CHECK(fabs(orb->max_time() - orbr->max_time()) < 1e-3);
  BOOST_CHECK_MATRIX_CLOSE_TOL(orb->parameter(), orbr->parameter(), 1e-4);
}

namespace {
// Short orbit with the position in CartesianFixed, so we can apply the ENU
// correction.
boost::shared_ptr<OrbitQuaternionList> aircraft_orbit()
{
  Time t1 = Time::time_pgs(100.0);
  Time t2 = Time::time_pgs(102.0);
  Geodetic p1(10, 20, 200);
  Geodetic p2(12, 22, 400);
  std::vector<boost::shared_ptr<QuaternionOrbitData>> v;
  v.push_back(
      boost::make_shared<AircraftOrbitData>(t1, p1, t2, p2, 10, 20, 30));
  v.push_back(
      boost::make_shared<AircraftOrbitData>(t2, p2, t1, p1, 20, 30, 20));
  return boost::make_shared<OrbitQuaternionList>(v);
}

// Piecewise linear function with 3 time points; the first two are LINEAR
// so there are 2 parameters.
boost::shared_ptr<PiecewiseLinear> pw(double v0, double v1)
{
  Array<Time, 1> x(3);
  x = Time::time_pgs(100.2), Time::time_pgs(100.8), Time::time_pgs(101.4);
  Array<int, 1> tp(2);
  tp = PiecewiseLinear::LINEAR, PiecewiseLinear::CONSTANT;
  Array<double, 1> y(2);
  y = v0, v1;
  return boost::make_shared<PiecewiseLinear>(x, y, tp);
}
}

BOOST_AUTO_TEST_CASE(agrees_with_offset_correction)
{
  // The piecewise correction in ENU should give the same orbit as an
  // OrbitOffsetCorrection with local north coordinates, with the same offsets
  // at the same time points.
  boost::shared_ptr<OrbitQuaternionList> oa = aircraft_orbit();
  OrbitPiecewiseCorrection opw(oa, pw(10, 30), pw(-5, 15), pw(2, 4));
  OrbitOffsetCorrection oc(oa, false, true);
  oc.insert_position_time_point(Time::time_pgs(100.2));
  oc.insert_position_time_point(Time::time_pgs(100.8));
  oc.insert_position_time_point(Time::time_pgs(101.4));
  blitz::Array<double, 1> parm(9);
  parm = 10, -5, 2, 30, 15, 4, 30, 15, 4;
  oc.parameter(parm);
  for(double local_t : {100.0, 100.2, 100.5, 100.8, 101.1, 101.4, 101.9}) {
    Time tm = Time::time_pgs(local_t);
    boost::shared_ptr<CartesianFixed> p1 = opw.position_cf(tm);
    boost::shared_ptr<CartesianFixed> p2 = oc.position_cf(tm);
    for(int i = 0; i < 3; ++i)
      BOOST_CHECK_SMALL(p1->position[i] - p2->position[i], 1e-6);
    // With derivative agrees with the value
    boost::array<AutoDerivative<double>, 3> pd =
        opw.position_cf_with_derivative(TimeWithDerivative(tm));
    for(int i = 0; i < 3; ++i)
      BOOST_CHECK_SMALL(pd[i].value() - p1->position[i], 1e-6);
    // Attitude is not changed
    boost::shared_ptr<QuaternionOrbitData> o1 =
        boost::dynamic_pointer_cast<QuaternionOrbitData>(opw.orbit_data(tm));
    boost::shared_ptr<QuaternionOrbitData> o2 =
        boost::dynamic_pointer_cast<QuaternionOrbitData>(oa->orbit_data(tm));
    BOOST_CHECK_SMALL(boost::math::abs(o1->sc_to_cf() - o2->sc_to_cf()), 1e-12);
  }
  // Displacement is 20 east, 5 north, 3 up at 100.5 (halfway through first
  // segment): size sqrt(400 + 25 + 9) for 3 m up, 10 east, -5 north, ... check
  // size at the first time point exactly.
  boost::shared_ptr<CartesianFixed> d0 = oa->position_cf(Time::time_pgs(100.2));
  boost::shared_ptr<CartesianFixed> d1 = opw.position_cf(Time::time_pgs(100.2));
  double d2 = 0;
  for(int i = 0; i < 3; ++i)
    d2 += (d1->position[i] - d0->position[i]) *
          (d1->position[i] - d0->position[i]);
  BOOST_CHECK_CLOSE(sqrt(d2), sqrt(10.0 * 10 + 5 * 5 + 2 * 2), 1e-4);
}

BOOST_AUTO_TEST_CASE(parameters)
{
  boost::shared_ptr<OrbitQuaternionList> oa = aircraft_orbit();
  boost::shared_ptr<PiecewiseLinear> e = pw(10, 30), n = pw(-5, 15),
                                     u = pw(2, 4);
  OrbitPiecewiseCorrection opw(oa, e, n, u);
  BOOST_CHECK(opw.e_corr() == e);
  BOOST_CHECK(opw.n_corr() == n);
  BOOST_CHECK(opw.u_corr() == u);
  BOOST_CHECK(opw.orbit_uncorrected() == oa);
  blitz::Array<double, 1> pexp(6);
  pexp = 10, 30, -5, 15, 2, 4;
  BOOST_CHECK_MATRIX_CLOSE_TOL(opw.parameter(), pexp, 1e-10);
  std::vector<std::string> nm = opw.parameter_name();
  BOOST_REQUIRE_EQUAL((int)nm.size(), 6);
  BOOST_CHECK_EQUAL(nm[0], "E correction");
  BOOST_CHECK_EQUAL(nm[1], "E correction");
  BOOST_CHECK_EQUAL(nm[2], "N correction");
  BOOST_CHECK_EQUAL(nm[4], "U correction");
  BOOST_CHECK(blitz::all(opw.parameter_mask()));
  // Mask on one of the underlying functions shows up in parameter mask
  blitz::Array<bool, 1> pm(2);
  pm = true, false;
  n->parameter_mask(pm);
  blitz::Array<bool, 1> pmexp(6);
  pmexp = true, true, true, false, true, true;
  BOOST_CHECK(blitz::all(opw.parameter_mask() == pmexp));
  // Setting the parameters sets the underlying functions
  pexp = 1, 2, 3, 4, 5, 6;
  opw.parameter(pexp);
  BOOST_CHECK_CLOSE(e->value(Time::time_pgs(100.2)), 1.0, 1e-8);
  BOOST_CHECK_CLOSE(e->value(Time::time_pgs(100.8)), 2.0, 1e-8);
  BOOST_CHECK_CLOSE(n->value(Time::time_pgs(100.8)), 4.0, 1e-8);
  BOOST_CHECK_CLOSE(u->value(Time::time_pgs(100.2)), 5.0, 1e-8);
  BOOST_CHECK_MATRIX_CLOSE_TOL(opw.parameter(), pexp, 1e-10);
  // Wrong size
  blitz::Array<double, 1> bad(5);
  bad = 1, 2, 3, 4, 5;
  BOOST_CHECK_THROW(opw.parameter(bad), Exception);
  blitz::Array<double, 1> bad2(7);
  bad2 = 1, 2, 3, 4, 5, 6, 7;
  BOOST_CHECK_THROW(opw.parameter(bad2), Exception);
}

BOOST_AUTO_TEST_CASE(position_derivative_finite_difference)
{
  boost::shared_ptr<OrbitQuaternionList> oa = aircraft_orbit();
  OrbitPiecewiseCorrection opw(oa, pw(10, 30), pw(-5, 15), pw(2, 4));
  opw.add_identity_gradient();
  Time tm = Time::time_pgs(100.5);
  boost::array<AutoDerivative<double>, 3> pd =
      opw.position_cf_with_derivative(TimeWithDerivative(tm));
  blitz::Array<double, 1> parm(opw.parameter().copy());
  double h = 1.0;
  for(int j = 0; j < 6; ++j) {
    blitz::Array<double, 1> pp(parm.copy()), pm(parm.copy());
    pp(j) += h;
    pm(j) -= h;
    opw.parameter(pp);
    boost::shared_ptr<CartesianFixed> cp = opw.position_cf(tm);
    opw.parameter(pm);
    boost::shared_ptr<CartesianFixed> cm = opw.position_cf(tm);
    for(int i = 0; i < 3; ++i)
      BOOST_CHECK_SMALL(pd[i].gradient()(j) -
                            (cp->position[i] - cm->position[i]) / (2 * h),
                        1e-6);
  }
}

BOOST_AUTO_TEST_CASE(inertial_underlying_orbit_is_error)
{
  // The correction is in a local ENU system, which only makes sense if the
  // underlying orbit has fixed (CartesianFixed) positions.
  boost::shared_ptr<Orbit> ok(
      new KeplerOrbit(Time::time_pgs(173357492.32 - 1000),
                      Time::time_pgs(173357492.32 + 1000)));
  Time tk = Time::time_pgs(173357492.32);
  OrbitPiecewiseCorrection opw(ok, pw(1, 2), pw(1, 2), pw(1, 2));
  BOOST_CHECK_THROW(opw.orbit_data(tk), Exception);
  BOOST_CHECK_THROW(opw.orbit_data(TimeWithDerivative(tk)), Exception);
}

BOOST_AUTO_TEST_CASE(print_and_serialization_cf)
{
  boost::shared_ptr<OrbitQuaternionList> oa = aircraft_orbit();
  boost::shared_ptr<OrbitPiecewiseCorrection> opw(
      new OrbitPiecewiseCorrection(oa, pw(10, 30), pw(-5, 15), pw(2, 4)));
  std::ostringstream os;
  os << *opw;
  BOOST_CHECK(os.str().find("OrbitPiecewiseCorrection") != std::string::npos);
  BOOST_CHECK(os.str().find("E correction") != std::string::npos);
  BOOST_CHECK(os.str().find("U correction") != std::string::npos);
  if(!have_serialize_supported())
    return;
  std::string d = serialize_write_string(opw);
  boost::shared_ptr<OrbitPiecewiseCorrection> opwr =
      serialize_read_string<OrbitPiecewiseCorrection>(d);
  BOOST_CHECK_MATRIX_CLOSE_TOL(opwr->parameter(), opw->parameter(), 1e-10);
  Time tm = Time::time_pgs(100.5);
  BOOST_CHECK_SMALL(distance(*opwr->position_cf(tm), *opw->position_cf(tm)),
                    1e-6);
}

BOOST_AUTO_TEST_SUITE_END()
