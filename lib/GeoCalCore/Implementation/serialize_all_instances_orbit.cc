// Table entries for orbits, orbit data, time tables and cameras
#include "serialize_all_instances.h"
#include "geocal_build_config.h"
#include "camera_radial_distortion_and_transform.h"
#include "eci_tod.h"
#include "eci_tod_burl.h"
#include "hdf_orbit.h"
#include "orbit.h"
#include "orbit_array.h"
#include "orbit_offset_correction.h"
#include "orbit_piecewise_correction.h"
#include "orbit_time_shift.h"
#include "piecewise_linear.h"
#include "spice_kepler_orbit.h"
#include "time_table.h"
#include <filesystem>

using namespace GeoCal;
using namespace blitz;

namespace {
Time t0()
{
  return Time::time_pgs(215077459.472);
}

std::shared_ptr<Orbit> kepler()
{
  return std::make_shared<KeplerOrbit>(t0(), t0() + 1000);
}

// Compare position and velocity of two orbits at a time
void check_orbit(const Orbit& a, const Orbit& b)
{
  Time t = t0() + 100;
  BOOST_CHECK_CLOSE(a.min_time() - t0(), b.min_time() - t0(), 1e-8);
  BOOST_CHECK_CLOSE(a.max_time() - t0(), b.max_time() - t0(), 1e-8);
  auto oa = a.orbit_data(t);
  auto ob = b.orbit_data(t);
  for(std::size_t i = 0; i < 3; ++i) {
    BOOST_CHECK_CLOSE(oa->position_ci()->position[i],
                      ob->position_ci()->position[i], 1e-6);
    BOOST_CHECK_CLOSE(oa->velocity_ci()[i], ob->velocity_ci()[i], 1e-6);
  }
}

template<class PosType, class TimeCreator>
std::shared_ptr<OrbitArray<PosType, TimeCreator>> orbit_array()
{
  Array<double, 1> eph_time(3), att_time(3);
  Array<double, 2> pos(3, 3), vel(3, 3), quat(3, 4);
  eph_time = 1.0e8, 1.0e8 + 10, 1.0e8 + 20;
  att_time = 1.0e8, 1.0e8 + 10, 1.0e8 + 20;
  pos = 7.0e6, 0, 0, 7.0e6, 7.0e4, 0, 7.0e6, 1.4e5, 0;
  vel = 0, 7000, 0, 0, 7000, 0, 0, 7000, 0;
  quat = 1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0;
  return std::make_shared<OrbitArray<PosType, TimeCreator>>(eph_time, pos, vel,
                                                            att_time, quat);
}

template<class PosType, class TimeCreator>
void check_orbit_array(const OrbitArray<PosType, TimeCreator>& a,
                       const OrbitArray<PosType, TimeCreator>& b)
{
  BOOST_CHECK_CLOSE(a.min_time() - b.min_time() + 1, 1.0, 1e-8);
  BOOST_CHECK_CLOSE(a.max_time() - b.max_time() + 1, 1.0, 1e-8);
  Time t = a.min_time() + 5;
  auto oa = a.orbit_data(t);
  auto ob = b.orbit_data(t);
  for(std::size_t i = 0; i < 3; ++i)
    BOOST_CHECK_CLOSE(oa->position_ci()->position[i],
                      ob->position_ci()->position[i], 1e-6);
}

bool have_hdf_file()
{
#ifdef HAVE_HDF5
  return std::filesystem::exists(serialize_test_data_dir() + "sample_orbit.h5");
#else
  return false;
#endif
}

#ifdef HAVE_HDF5
template<class PosType, class TimeCreator>
std::shared_ptr<HdfOrbit<PosType, TimeCreator>> hdf_orbit()
{
  return std::make_shared<HdfOrbit<PosType, TimeCreator>>(
      serialize_test_data_dir() + "sample_orbit.h5");
}
#endif

std::shared_ptr<PiecewiseLinear> piecewise(double v)
{
  Array<Time, 1> x(3);
  Array<int, 1> tp(2);
  x = t0(), t0() + 10, t0() + 20;
  tp = PiecewiseLinear::LINEAR, PiecewiseLinear::LINEAR_TO_ZERO;
  Array<double, 1> y(2);
  y = v, 2 * v;
  return std::make_shared<PiecewiseLinear>(x, y, tp);
}
}

void GeoCal::add_serialize_instances_orbit(SerializeInstanceTable& t)
{
  add_object<KeplerOrbit>(
      t, "KeplerOrbit",
      []() { return std::make_shared<KeplerOrbit>(t0(), t0() + 1000); },
      [](const KeplerOrbit& a, const KeplerOrbit& b) { check_orbit(a, b); });
  add_object<EciTod>(
      t, "EciTod",
      []() { return std::make_shared<EciTod>(7.0e6, 1.0e5, -2.0e5); },
      [](const EciTod& a, const EciTod& b) {
        for(std::size_t i = 0; i < 3; ++i)
          BOOST_CHECK_CLOSE(a.position[i], b.position[i], 1e-8);
      });
  add_object<EciTodBurl>(
      t, "EciTodBurl",
      []() { return std::make_shared<EciTodBurl>(7.0e6, 1.0e5, -2.0e5); },
      [](const EciTodBurl& a, const EciTodBurl& b) {
        for(std::size_t i = 0; i < 3; ++i)
          BOOST_CHECK_CLOSE(a.position[i], b.position[i], 1e-8);
      });
  add_object<QuaternionOrbitData>(
      t, "QuaternionOrbitData",
      []() {
        std::array<double, 3> vel = {{0, 7000, 0}};
        std::shared_ptr<CartesianFixed> pos(new Ecr(7.0e6, 0, 0));
        return std::make_shared<QuaternionOrbitData>(
            t0(), pos, vel, boost::math::quaternion<double>(1, 0, 0, 0));
      },
      [](const QuaternionOrbitData& a, const QuaternionOrbitData& b) {
        for(std::size_t i = 0; i < 3; ++i) {
          BOOST_CHECK_CLOSE(a.position_cf()->position[i],
                            b.position_cf()->position[i], 1e-8);
          BOOST_CHECK_CLOSE(a.velocity_cf()[i] + 1, b.velocity_cf()[i] + 1,
                            1e-8);
        }
      });
  add_object<OrbitOffsetCorrection>(
      t, "OrbitOffsetCorrection",
      []() {
        auto o = std::make_shared<OrbitOffsetCorrection>(kepler());
        o->insert_position_time_point(t0() + 10);
        o->insert_attitude_time_point(t0() + 10);
        o->insert_attitude_time_point(t0() + 20);
        Array<double, 1> parm(9);
        parm = 1, 2, 3, 4, 5, 6, 7, 8, 9;
        o->parameter(parm);
        return o;
      },
      [](const OrbitOffsetCorrection& a, const OrbitOffsetCorrection& b) {
        BOOST_CHECK_MATRIX_CLOSE(a.parameter(), b.parameter());
        check_orbit(a, b);
      });
  add_object<OrbitPiecewiseCorrection>(
      t, "OrbitPiecewiseCorrection",
      []() {
        return std::make_shared<OrbitPiecewiseCorrection>(
            kepler(), piecewise(1), piecewise(2), piecewise(3));
      },
      [](const OrbitPiecewiseCorrection& a, const OrbitPiecewiseCorrection& b) {
        BOOST_CHECK_MATRIX_CLOSE(a.parameter(), b.parameter());
        BOOST_CHECK_CLOSE(a.u_corr()->value(t0() + 5),
                          b.u_corr()->value(t0() + 5), 1e-8);
      });
  add_object<OrbitTimeShift>(
      t, "OrbitTimeShift",
      []() { return std::make_shared<OrbitTimeShift>(kepler(), 0.5); },
      [](const OrbitTimeShift& a, const OrbitTimeShift& b) {
        BOOST_CHECK_CLOSE(a.time_shift(), b.time_shift(), 1e-8);
        check_orbit(a, b);
      });
  add_object<SpiceKeplerOrbit>(
      t, "SpiceKeplerOrbit",
      []() {
        // Conic elements: perifocal distance (km), eccentricity,
        // inclination, ascending node, argument of periapsis, mean anomaly
        // at epoch, epoch (et), mu (km^3/s^2)
        Array<double, 1> e(8);
        e = 6778.0, 0.001, 1.7, 0.5, 0.3, 0.2, 0.0, 398600.4355;
        return std::make_shared<SpiceKeplerOrbit>(e, t0(), t0() + 1000);
      },
      [](const SpiceKeplerOrbit& a, const SpiceKeplerOrbit& b) {
        BOOST_CHECK_MATRIX_CLOSE(a.elements(), b.elements());
      });
  add_object<ConstantSpacingFrameletTimeTable>(
      t, "ConstantSpacingFrameletTimeTable",
      []() {
        return std::make_shared<ConstantSpacingFrameletTimeTable>(
            t0(), t0() + 10, 10, 0.1);
      },
      [](const ConstantSpacingFrameletTimeTable& a,
         const ConstantSpacingFrameletTimeTable& b) {
        BOOST_CHECK_EQUAL(a.min_line(), b.min_line());
        BOOST_CHECK_EQUAL(a.max_line(), b.max_line());
        BOOST_CHECK_EQUAL(a.framelet_size(), b.framelet_size());
        BOOST_CHECK_CLOSE(a.time_space(), b.time_space(), 1e-8);
      });
  add_object<OrbitArray<Eci, TimeJ2000Creator>>(
      t, "OrbitArray<Eci,TimeJ2000Creator>",
      []() { return orbit_array<Eci, TimeJ2000Creator>(); },
      check_orbit_array<Eci, TimeJ2000Creator>);
  add_object<OrbitArray<Eci, TimePgsCreator>>(
      t, "OrbitArray<Eci,TimePgsCreator>",
      []() { return orbit_array<Eci, TimePgsCreator>(); },
      check_orbit_array<Eci, TimePgsCreator>);
  add_object<OrbitArray<EciTod, TimeJ2000Creator>>(
      t, "OrbitArray<EciTod,TimeJ2000Creator>",
      []() { return orbit_array<EciTod, TimeJ2000Creator>(); },
      check_orbit_array<EciTod, TimeJ2000Creator>);
#ifdef HAVE_HDF5
  add_object<HdfOrbit<Eci, TimeJ2000Creator>>(
      t, "HdfOrbit<Eci,TimeJ2000Creator>",
      []() { return hdf_orbit<Eci, TimeJ2000Creator>(); },
      check_orbit_array<Eci, TimeJ2000Creator>, have_hdf_file);
  add_object<HdfOrbit<Eci, TimePgsCreator>>(
      t, "HdfOrbit<Eci,TimePgsCreator>",
      []() { return hdf_orbit<Eci, TimePgsCreator>(); },
      check_orbit_array<Eci, TimePgsCreator>, have_hdf_file);
  add_object<HdfOrbit<EciTod, TimeJ2000Creator>>(
      t, "HdfOrbit<EciTod,TimeJ2000Creator>",
      []() { return hdf_orbit<EciTod, TimeJ2000Creator>(); },
      check_orbit_array<EciTod, TimeJ2000Creator>, have_hdf_file);
  add_object<HdfOrbit<EciTodBurl, TimeAcsCreator>>(
      t, "HdfOrbit<EciTodBurl,TimeAcsCreator>",
      []() { return hdf_orbit<EciTodBurl, TimeAcsCreator>(); },
      check_orbit_array<EciTodBurl, TimeAcsCreator>,
      // Converting EciTodBurl to Ecr needs carto (a --without-carto build,
      // as for the wheel, throws).
      [] {
#ifdef HAVE_CARTO
        return have_hdf_file();
#else
        return false;
#endif
      });
#endif
}
