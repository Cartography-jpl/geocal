#include "unit_test_support.h"
#include <cstdlib>
#include <exception>
#include "spice_helper.h"
#include "geocal_matrix.h"
#include "geocal_time.h"
#include "eci.h"
#include "ecr.h"
#include "geodetic.h"
#include <iostream>
#include <fstream>
#include <filesystem>
#include <thread>
#include <atomic>
#include <csignal>
#include <chrono>
#include <sys/wait.h>
#include <unistd.h>
#include <vector>
#include "planet_coordinate.h"

using namespace GeoCal;

BOOST_FIXTURE_TEST_SUITE(spice_helper, GlobalFixture)

BOOST_AUTO_TEST_CASE(basic_test)
{
  if(!SpiceHelper::spice_available()) {
    BOOST_WARN_MESSAGE(
        false, "Not configured to use SPICE library, so skipping Spice tests.");
    return;
  }
  ToolkitCoordinateInterface* keep =
      CartesianFixed::toolkit_coordinate_interface;
  SpiceToolkitCoordinateInterface tk;
  CartesianFixed::toolkit_coordinate_interface = &tk;
  ToolkitTimeInterface* keep2 = Time::toolkit_time_interface;
  SpiceToolkitTimeInterface tk2;
  Time::toolkit_time_interface = &tk2;
  Time r = SpiceHelper::parse_time("1996-07-03T04:13:57.987654Z");
  BOOST_CHECK_CLOSE(r.pgs(), 110520840.987654, 1e-6);
  r += 2.0 * 365 * 24 * 60 * 60; // This goes through a leapsecond
  BOOST_CHECK_EQUAL(SpiceHelper::to_string(r),
                    std::string("1998-07-03T04:13:56.987654Z"));

  Time t = Time::parse_time("2003-01-01T10:30:00Z");
  std::shared_ptr<CartesianFixed> e_ecr_start =
      Geodetic(10, 20, 30).convert_to_cf();
  std::shared_ptr<CartesianInertial> e_eci = e_ecr_start->convert_to_ci(t);
  BOOST_CHECK_CLOSE(e_eci->position[0], 888551.27707691176, 1e-4);
  BOOST_CHECK_CLOSE(e_eci->position[1], -6218769.7591331499, 1e-4);
  BOOST_CHECK_CLOSE(e_eci->position[2], 1100106.8473076127, 1e-4);
  std::shared_ptr<CartesianFixed> e_ecr = e_eci->convert_to_cf(t);
  BOOST_CHECK_CLOSE(e_ecr->position[0], e_ecr_start->position[0], 1e-4);
  BOOST_CHECK_CLOSE(e_ecr->position[1], e_ecr_start->position[1], 1e-4);
  BOOST_CHECK_CLOSE(e_ecr->position[2], e_ecr_start->position[2], 1e-4);
  Matrix<double, 3> ci_to_cf = e_eci->ci_to_cf(t);
  std::array<double, 3> eci_arr{};
  mul_t(ci_to_cf, e_ecr->position, eci_arr);
  BOOST_CHECK_CLOSE(eci_arr[0], e_eci->position[0], 1e-4);
  BOOST_CHECK_CLOSE(eci_arr[1], e_eci->position[1], 1e-4);
  BOOST_CHECK_CLOSE(eci_arr[2], e_eci->position[2], 1e-4);
  std::array<double, 3> ecr_arr{};
  mul(ci_to_cf, e_eci->position, ecr_arr);
  BOOST_CHECK_CLOSE(ecr_arr[0], e_ecr->position[0], 1e-4);
  BOOST_CHECK_CLOSE(ecr_arr[1], e_ecr->position[1], 1e-4);
  BOOST_CHECK_CLOSE(ecr_arr[2], e_ecr->position[2], 1e-4);

  // Trigger an error on purpose, to testing handling.
  try {
    Time r2 = SpiceHelper::parse_time("2396-07-03T04:13:57.987654Z");
    std::shared_ptr<CartesianFixed> e_ecr2 = e_eci->convert_to_cf(r2);
    BOOST_FAIL("Should have thrown an error");
  } catch(const SpiceException& E) {
    BOOST_CHECK_EQUAL(E.short_message, std::string("SPICE(FRAMEDATANOTFOUND)"));
  }
  CartesianFixed::toolkit_coordinate_interface = keep;
  Time::toolkit_time_interface = keep2;
  std::string bname =
      std::filesystem::absolute(std::string(getenv("SPICEDATA"))).string() +
      "/";
  BOOST_CHECK(SpiceHelper::kernel_loaded(bname + "geocal.ker"));
  BOOST_CHECK(!SpiceHelper::kernel_loaded(bname + "geocal_fake.ker"));
  // A kernel loaded by a meta-kernel is known by its absolute name
  BOOST_CHECK(SpiceHelper::kernel_loaded(bname + "fk/planets/eci_tod.tf"));
}

namespace {
//-----------------------------------------------------------------------
/// Run Body, then reload geocal.ker whether or not Body threw, so other
/// tests don't see the kernels Body loaded. The reload isn't in a
/// destructor: a failed kernel read there would leave a destructor and
/// call std::terminate (finding 161). If both fail, Body's error is the
/// one thrown and the reload's is reported.
//-----------------------------------------------------------------------

template<class F> void with_kernel_reset(F Body)
{
  std::exception_ptr err;
  try {
    Body();
  } catch(...) {
    err = std::current_exception();
  }
  try {
    SpiceHelper::spice_setup("geocal.ker", true);
  } catch(const std::exception& E) {
    if(!err)
      throw;
    BOOST_ERROR("Reloading geocal.ker failed too: " << E.what());
  }
  if(err)
    std::rethrow_exception(err);
}

// Skip tests if we don't have spice
bool have_spice_or_warn()
{
  if(!SpiceHelper::spice_available()) {
    BOOST_WARN_MESSAGE(
        false, "Not configured to use SPICE library, so skipping Spice tests.");
    return false;
  }
  return true;
}
double vnorm(const std::array<double, 3>& v)
{
  return sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
}
const double earth_rotation_rate = 7.292115e-5; // rad/s
}

BOOST_AUTO_TEST_CASE(body_names)
{
  if(!have_spice_or_warn())
    return;
  BOOST_CHECK_EQUAL(SpiceHelper::name_to_body("EARTH"), 399);
  BOOST_CHECK_EQUAL(SpiceHelper::name_to_body("MOON"), 301);
  BOOST_CHECK_EQUAL(SpiceHelper::name_to_body("SUN"), 10);
  BOOST_CHECK_EQUAL(SpiceHelper::name_to_body("JUPITER"), 599);
  // A number given as a string is passed through
  BOOST_CHECK_EQUAL(SpiceHelper::name_to_body("2000001"), 2000001);
  BOOST_CHECK_THROW(SpiceHelper::name_to_body("NO_SUCH_BODY_XYZ"), Exception);
  BOOST_CHECK_EQUAL(SpiceHelper::body_name(399), "EARTH");
  BOOST_CHECK_EQUAL(SpiceHelper::body_name(499), "MARS");
  BOOST_CHECK_EQUAL(SpiceHelper::body_name(301), "MOON");
  BOOST_CHECK_EQUAL(SpiceHelper::body_name(10), "SUN");
  BOOST_CHECK_EQUAL(SpiceHelper::body_name(599), "JUPITER");
  BOOST_CHECK_THROW(SpiceHelper::body_name(-99999999), Exception);
  // name <-> id round trip
  for(int id : {10, 199, 301, 399, 499, 502, 599})
    BOOST_CHECK_EQUAL(SpiceHelper::name_to_body(SpiceHelper::body_name(id)),
                      id);
  BOOST_CHECK_EQUAL(SpiceHelper::fixed_frame_name(399), "ITRF93");
  BOOST_CHECK_EQUAL(SpiceHelper::fixed_frame_name(499), "IAU_MARS");
  BOOST_CHECK_EQUAL(SpiceHelper::fixed_frame_name(502), "IAU_EUROPA");
  BOOST_CHECK_EQUAL(SpiceHelper::fixed_frame_name(301), "IAU_MOON");
  BOOST_CHECK_EQUAL(SpiceHelper::fixed_frame_name(2000001), "CERES_FIXED");
  BOOST_CHECK_EQUAL(SpiceHelper::fixed_frame_name(599), "IAU_JUPITER");
}

BOOST_AUTO_TEST_CASE(kernel_data)
{
  if(!have_spice_or_warn())
    return;
  // Earth radii from pck00010.tpc (km): 6378.1366 6378.1366 6356.7519
  blitz::Array<double, 1> r =
      SpiceHelper::kernel_data_array_double("BODY399_RADII");
  BOOST_REQUIRE_EQUAL(r.rows(), 3);
  BOOST_CHECK_CLOSE(r(0), 6378.1366, 1e-5);
  BOOST_CHECK_CLOSE(r(1), 6378.1366, 1e-5);
  BOOST_CHECK_CLOSE(r(2), 6356.7519, 1e-5);
  BOOST_CHECK_CLOSE(SpiceHelper::kernel_data_double("BODY399_RADII"), 6378.1366,
                    1e-5);
  BOOST_CHECK_EQUAL(SpiceHelper::kernel_data_int("BODY399_RADII"), 6378);
  BOOST_CHECK_THROW(SpiceHelper::kernel_data_double("NO_SUCH_KERNEL_VARIABLE"),
                    Exception);
  BOOST_CHECK_THROW(SpiceHelper::kernel_data_int("NO_SUCH_KERNEL_VARIABLE"),
                    Exception);
  BOOST_CHECK_THROW(
      SpiceHelper::kernel_data_array_double("NO_SUCH_KERNEL_VARIABLE"),
      Exception);
}

BOOST_AUTO_TEST_CASE(planet_constant)
{
  if(!have_spice_or_warn())
    return;
  SpicePlanetConstant earth(399);
  BOOST_CHECK_EQUAL(earth.planet_name(), "EARTH");
  BOOST_CHECK_CLOSE(earth.planet_a(), 6378136.6, 1e-6);
  BOOST_CHECK_CLOSE(earth.planet_b(), 6356751.9, 1e-6);
  // esq = 1 - b^2 / a^2
  BOOST_CHECK_CLOSE(earth.planet_esq(),
                    1 - earth.planet_b() * earth.planet_b() /
                            (earth.planet_a() * earth.planet_a()),
                    1e-8);
  // Eccentricity squared of the Earth, from reference (wgs84 0.00669437999)
  BOOST_CHECK_CLOSE(earth.planet_esq(), 0.0066943800, 0.01);
  // Mars: a = 3396.19 km, b = 3376.20 km in pck00010
  SpicePlanetConstant mars(499);
  BOOST_CHECK_EQUAL(mars.planet_name(), "MARS");
  BOOST_CHECK_CLOSE(mars.planet_a(), 3396190.0, 1e-5);
  BOOST_CHECK_CLOSE(mars.planet_b(), 3376200.0, 1e-5);
  SpicePlanetConstant moon(301);
  BOOST_CHECK_CLOSE(moon.planet_a(), 1737400.0, 1e-5);
}

BOOST_AUTO_TEST_CASE(time_conversion)
{
  if(!have_spice_or_warn())
    return;
  // ET 0 is J2000 TDB, which is 2000-01-01T11:58:55.816 UTC (ET - UTC = 64.184
  // seconds at that time).
  Time tj = SpiceHelper::parse_time("2000-01-01T11:58:55.816Z");
  BOOST_CHECK_SMALL(SpiceHelper::geocal_to_et(tj), 1e-3);
  Time tj2 = SpiceHelper::et_to_geocal(0.0);
  BOOST_CHECK_SMALL(tj2 - tj, 1e-3);
  // Round trip
  for(double et : {-1e8, 0.0, 1.234567e8, 4.5e8}) {
    BOOST_CHECK_SMALL(
        SpiceHelper::geocal_to_et(SpiceHelper::et_to_geocal(et)) - et, 1e-5);
  }
  // 1 second of UTC is 1 second of ET away from leap seconds
  // (Not exact, TDB - TT has a small periodic term, microseconds here)
  BOOST_CHECK_SMALL(SpiceHelper::geocal_to_et(tj + 1000.0) -
                        SpiceHelper::geocal_to_et(tj) - 1000.0,
                    1e-3);
  // Leap second at the end of 2016: 2 UTC days apart straddling
  // 2016-12-31T23:59:60 has 86400 + 1 seconds.
  Time a = SpiceHelper::parse_time("2016-12-31T00:00:00Z");
  Time b = SpiceHelper::parse_time("2017-01-01T00:00:00Z");
  BOOST_CHECK_SMALL(SpiceHelper::geocal_to_et(b) -
                        SpiceHelper::geocal_to_et(a) - 86401.0,
                    1e-3);
  // String round trip
  BOOST_CHECK_EQUAL(SpiceHelper::to_string(
                        SpiceHelper::parse_time("2010-03-04T05:06:07.250000Z")),
                    "2010-03-04T05:06:07.250000Z");
  // Time interface is used by the time interface class.
  SpiceToolkitTimeInterface tk;
  BOOST_CHECK_EQUAL(tk.to_string(tk.parse_time("2010-03-04T05:06:07.250000Z")),
                    "2010-03-04T05:06:07.250000Z");
  // A fraction is only taken apart after a seconds field; a Julian date
  // or fractional minutes go to str2et_c whole (finding 149: the first
  // ".ddd" anywhere was taken as seconds)
  Time ref = SpiceHelper::parse_time("2015-02-03T00:00:00Z");
  BOOST_CHECK_SMALL(SpiceHelper::parse_time("JD 2457056.5") - ref, 1e-3);
  BOOST_CHECK_SMALL(SpiceHelper::parse_time("JD 2457056.75") - ref - 6 * 3600.0,
                    1e-3);
  BOOST_CHECK_SMALL(SpiceHelper::parse_time("2015-02-03 10:30.5 UTC") - ref -
                        (10 * 3600.0 + 30 * 60 + 30),
                    1e-3);
  BOOST_CHECK_SMALL(SpiceHelper::parse_time("2015-02-03 10:30:20.25 UTC") -
                        ref - (10 * 3600.0 + 30 * 60 + 20.25),
                    1e-6);
}

BOOST_AUTO_TEST_CASE(conversion_between_frames)
{
  if(!have_spice_or_warn())
    return;
  Time t = SpiceHelper::parse_time("2003-01-01T10:30:00Z");
  std::array<double, 3> pin = {{1000000.0, 2000000.0, 6000000.0}}, pout{},
                        pback{};
  SpiceHelper::conversion("J2000", "ITRF93", t, pin, pout);
  // Rotation, so length preserved
  BOOST_CHECK_CLOSE(vnorm(pout), vnorm(pin), 1e-9);
  // Frames are close to each other, Earth rotates about z by the Greenwich
  // sidereal angle so z is nearly unchanged (precession and nutation make
  // up the difference, less than 0.01 degree)
  BOOST_CHECK_SMALL(pout[2] - pin[2], vnorm(pin) * 3e-4);
  // Reverse conversion undoes this
  SpiceHelper::conversion("ITRF93", "J2000", t, pout, pback);
  for(std::size_t i = 0; i < 3; ++i)
    BOOST_CHECK_SMALL(pback[i] - pin[i], 1e-6);
  // The quaternion version gives the same rotation
  boost::math::quaternion<double> q =
      SpiceHelper::conversion_quaternion("J2000", "ITRF93", t);
  boost::math::quaternion<double> v(0, pin[0], pin[1], pin[2]);
  boost::math::quaternion<double> vr = conj(q) * v * q;
  boost::math::quaternion<double> vr2 = q * v * conj(q);
  // Whichever convention is used, one of them should match the matrix
  double d1 = fabs(vr.R_component_2() - pout[0]) +
              fabs(vr.R_component_3() - pout[1]) +
              fabs(vr.R_component_4() - pout[2]);
  double d2 = fabs(vr2.R_component_2() - pout[0]) +
              fabs(vr2.R_component_3() - pout[1]) +
              fabs(vr2.R_component_4() - pout[2]);
  BOOST_CHECK_SMALL(std::min(d1, d2), 1e-5);
  BOOST_CHECK_CLOSE(boost::math::abs(q), 1.0, 1e-9);
  // State version. A point at rest in J2000 moves in the rotating
  // ITRF93 frame at omega * r_xy
  std::array<double, 6> sin_{}, sout{};
  sin_[0] = pin[0];
  sin_[1] = pin[1];
  sin_[2] = pin[2];
  sin_[3] = sin_[4] = sin_[5] = 0;
  SpiceHelper::conversion("J2000", "ITRF93", t, sin_, sout);
  for(std::size_t i = 0; i < 3; ++i)
    BOOST_CHECK_SMALL(sout[i] - pout[i], 1e-6);
  double vxy = sqrt(sout[3] * sout[3] + sout[4] * sout[4]);
  double rxy = sqrt(pout[0] * pout[0] + pout[1] * pout[1]);
  BOOST_CHECK_CLOSE(vxy, earth_rotation_rate * rxy, 0.1);
  BOOST_CHECK_SMALL(sout[5], 1e-2);
}

BOOST_AUTO_TEST_CASE(toolkit_coordinate_interface_velocity)
{
  if(!have_spice_or_warn())
    return;
  SpiceToolkitCoordinateInterface tk;
  Time t = SpiceHelper::parse_time("2003-01-01T10:30:00Z");
  Ecr pos(6378137.0 + 700000, 0, 0);
  // Point at rest in the Earth fixed frame moves at omega * r_xy in inertial
  std::array<double, 3> vcf = {{0, 0, 0}}, vci{}, vcf2{};
  Eci ci;
  tk.to_inertial(399, t, pos, vcf, ci, vci);
  BOOST_CHECK_CLOSE(vnorm(vci), earth_rotation_rate * (6378137.0 + 700000),
                    0.1);
  BOOST_CHECK_CLOSE(sqrt(ci.position[0] * ci.position[0] +
                         ci.position[1] * ci.position[1] +
                         ci.position[2] * ci.position[2]),
                    6378137.0 + 700000, 1e-8);
  // Same position as without velocity version
  Eci ci2;
  tk.to_inertial(399, t, pos, ci2);
  for(std::size_t i = 0; i < 3; ++i)
    BOOST_CHECK_SMALL(ci.position[i] - ci2.position[i], 1e-6);
  // And back again
  Ecr pos2;
  tk.to_fixed(399, t, ci, vci, pos2, vcf2);
  for(std::size_t i = 0; i < 3; ++i) {
    BOOST_CHECK_SMALL(pos2.position[i] - pos.position[i], 1e-5);
    BOOST_CHECK_SMALL(vcf2[i], 1e-8);
  }
  // 6x6 matrices are inverses of each other
  Matrix<double, 6> ci_to_cf = tk.to_fixed_with_vel(399, t);
  Matrix<double, 6> cf_to_ci = tk.to_inertial_with_vel(399, t);
  for(std::size_t i = 0; i < 6; ++i)
    for(std::size_t j = 0; j < 6; ++j) {
      double sum = 0;
      for(std::size_t k = 0; k < 6; ++k)
        sum += ci_to_cf[i][k] * cf_to_ci[k][j];
      BOOST_CHECK_SMALL(sum - (i == j ? 1.0 : 0.0), 1e-9);
    }
  // 3x3 matrix agrees with the upper left block
  Matrix<double, 3> m3 = tk.to_fixed(399, t);
  for(std::size_t i = 0; i < 3; ++i)
    for(std::size_t j = 0; j < 3; ++j)
      BOOST_CHECK_SMALL(m3[i][j] - ci_to_cf[i][j], 1e-12);
}

BOOST_AUTO_TEST_CASE(ephemeris)
{
  if(!have_spice_or_warn())
    return;
  // Sun distance. Earth is at perihelion (0.9833 AU) in early January and at
  // aphelion (1.0167 AU) in early July.
  const double au = 1.495978707e11;
  SpiceToolkitCoordinateInterface tk;
  BOOST_CHECK_CLOSE(
      tk.solar_distance(399, SpiceHelper::parse_time("2003-01-04T05:00:00Z")),
      0.98330 * au, 0.1);
  BOOST_CHECK_CLOSE(
      tk.solar_distance(399, SpiceHelper::parse_time("2003-07-04T05:00:00Z")),
      1.01672 * au, 0.1);
  Time t = SpiceHelper::parse_time("2003-03-21T12:00:00Z");
  // Sub solar point is on the surface of the Earth, at latitude close to 0 near
  // equinox
  Ecr sp;
  tk.sub_solar_point(399, t, sp);
  Geodetic g(sp);
  BOOST_CHECK_SMALL(g.latitude(), 1.0);
  // The SPICE ellipsoid (pck00010) differs from WGS84 by less than a meter
  BOOST_CHECK_SMALL(g.height_reference_surface(), 1.0);
  // Sun is overhead at noon UTC near longitude 0 (with equation of time of
  // about 7 minutes = 1.7 degree)
  BOOST_CHECK_SMALL(g.longitude(), 3.0);
  // Moon: distance between perigee and apogee
  double d = tk.body_distance(399, 301, t);
  BOOST_CHECK(d > 3.56e8 && d < 4.07e8);
  Ecr sb;
  tk.sub_body_point(399, 301, t, sb);
  Geodetic gm(sb);
  // Moon is always within about 28.6 degrees latitude of the equator
  BOOST_CHECK(fabs(gm.latitude()) < 29.0);
  // state_vector of the Moon relative to Earth
  std::array<double, 3> pos{}, vel{};
  SpiceHelper::state_vector(399, "MOON", t, pos, vel);
  BOOST_CHECK(vnorm(pos) > 3.56e8 && vnorm(pos) < 4.07e8);
  // body_distance is the distance from center of Earth to moon, to within
  // the light time correction (about 1.3 s * 1 km/s, so 1.3 km or so, but the
  // state vector call here has no aberration correction either).
  BOOST_CHECK_CLOSE(vnorm(pos), d, 1e-3);
  // Velocity in the Earth fixed frame is dominated by the frame rotation,
  // omega * r_xy ~ 7.29e-5 * 3.8e8 ~ 28 km/s (the Moon orbital speed is 1
  // km/s)
  double rxy = sqrt(pos[0] * pos[0] + pos[1] * pos[1]);
  BOOST_CHECK(vnorm(vel) > 0.9 * earth_rotation_rate * rxy);
  BOOST_CHECK(vnorm(vel) < 1.1 * earth_rotation_rate * rxy + 1500.0);
  // Unknown target
  BOOST_CHECK_THROW(
      SpiceHelper::state_vector(399, "NO_SUCH_TARGET", t, pos, vel), Exception);
}

BOOST_AUTO_TEST_CASE(kernel_pool_reset)
{
  if(!have_spice_or_warn())
    return;
  // Forcing a reset reloads the default kernel
  SpiceHelper::spice_setup("geocal.ker", true);
  std::string bname =
      std::filesystem::absolute(std::string(getenv("SPICEDATA"))).string() +
      "/";
  BOOST_CHECK(SpiceHelper::kernel_loaded(bname + "geocal.ker"));
  BOOST_CHECK_EQUAL(SpiceHelper::name_to_body("SUN"), 10);
  // Adding a kernel that doesn't exist is an error
  BOOST_CHECK_THROW(SpiceHelper::add_kernel("/no/such/spice_kernel.ker"),
                    Exception);
}

BOOST_AUTO_TEST_CASE(long_path_test)
{
  // SPICE can't handle file names or meta-kernel PATH_VALUES longer
  // than 255 characters (SPICE(FILENAMETOOLONG) and
  // SPICE(PATHTOOLONG)). add_kernel works around this with links in
  // a temporary directory.
  if(!have_spice_or_warn())
    return;
  // Reset when done (even if a check throws), so other tests don't see
  // these kernels
  with_kernel_reset([&] {
    std::filesystem::path base =
        std::filesystem::absolute("test_out/spice_long_path");
    std::filesystem::path d = base / std::string(50, 'x');
    while(d.string().size() < 300)
      d /= std::string(50, 'y');
    std::filesystem::create_directories(d);
    auto write_kernel = [](const std::filesystem::path& Fname, int Value) {
      std::ofstream out(Fname);
      out << "KPL/PCK\n\\begindata\nGEOCAL_LONG_PATH_TEST = " << Value
          << "\n\\begintext\n";
    };

    // Kernel with a long path
    std::string f = (d / "test.tk").string();
    BOOST_CHECK(f.size() > 255);
    write_kernel(f, 42);
    SpiceHelper::add_kernel(f);
    BOOST_CHECK(SpiceHelper::kernel_loaded(f));
    BOOST_CHECK_EQUAL(SpiceHelper::kernel_data_double("GEOCAL_LONG_PATH_TEST"),
                      42);

    // Meta-kernel with a short path, but long PATH_VALUES. Strings in a
    // text kernel are limited to 80 characters, so use the "+" continuation.
    write_kernel(d / "test2.tk", 43);
    std::string meta = (base / "test.ker").string();
    {
      std::ofstream out(meta);
      out << "\\begindata\nPATH_VALUES = (\n";
      std::string ds = d.string();
      for(size_t i = 0; i < ds.size(); i += 60)
        out << "  '" << ds.substr(i, 60)
            << (i + 60 < ds.size() ? "+'\n" : "'\n");
      out << ")\nPATH_SYMBOLS = ( 'A' )\n"
          << "KERNELS_TO_LOAD = ( '$A/test2.tk' )\n\\begintext\n";
    }
    SpiceHelper::add_kernel(meta);
    BOOST_CHECK(SpiceHelper::kernel_loaded(meta));
    BOOST_CHECK_EQUAL(SpiceHelper::kernel_data_double("GEOCAL_LONG_PATH_TEST"),
                      43);
  });
}

BOOST_AUTO_TEST_CASE(relative_meta_kernel)
{
  // Relative file names in a meta-kernel are relative to its own
  // directory, not the current one, and add_kernel doesn't change the
  // current directory (it gives SPICE a copy with absolute names).
  if(!have_spice_or_warn())
    return;
  with_kernel_reset([&] {
    std::filesystem::path base =
        std::filesystem::absolute("test_out/spice_relative");
    std::filesystem::create_directories(base / "sub" / "deeper");
    auto write_kernel = [](const std::filesystem::path& Fname,
                           const std::string& Name, int Value) {
      std::ofstream out(Fname);
      out << "KPL/PCK\n\\begindata\n"
          << Name << " = " << Value << "\n\\begintext\n";
    };
    write_kernel(base / "sub" / "a.tk", "GEOCAL_RELATIVE_A", 1);
    write_kernel(base / "b.tk", "GEOCAL_RELATIVE_B", 2);
    write_kernel(base / "sub" / "deeper" / "c.tk", "GEOCAL_RELATIVE_C", 3);
    {
      std::ofstream out(base / "test.ker");
      out << "KPL/MK\n\\begindata\n"
          << "PATH_VALUES = ( 'sub' )\n"
          << "PATH_SYMBOLS = ( 'S' )\n"
          << "KERNELS_TO_LOAD = ( 'sub/a.tk' )\n"
          << "KERNELS_TO_LOAD += ( 'b.tk',\n"
          << "                     '$S/deeper/c.tk' )\n"
          << "\\begintext\n";
    }
    std::filesystem::path cwd = std::filesystem::current_path();
    SpiceHelper::add_kernel("test_out/spice_relative/test.ker");
    BOOST_CHECK(std::filesystem::current_path() == cwd);
    BOOST_CHECK(SpiceHelper::kernel_loaded("test_out/spice_relative/test.ker"));
    BOOST_CHECK_EQUAL(SpiceHelper::kernel_data_int("GEOCAL_RELATIVE_A"), 1);
    BOOST_CHECK_EQUAL(SpiceHelper::kernel_data_int("GEOCAL_RELATIVE_B"), 2);
    BOOST_CHECK_EQUAL(SpiceHelper::kernel_data_int("GEOCAL_RELATIVE_C"), 3);
  });
}

BOOST_AUTO_TEST_CASE(fork_child_uses_spice)
{
  // A forked child can use SPICE: the fork handler gives it an unlocked
  // SPICE lock, and spice_setup reloads the kernels. Fork while another
  // thread is busy calling SPICE, so the lock is in use around the fork.
  if(!have_spice_or_warn())
    return;
  Time t = Time::parse_time("2003-01-01T10:30:00Z");
  double et_expect = t.et();
  std::atomic<bool> done{false};
  ThreadErrors errs;
  std::thread busy(errs.wrap([&] {
    while(!done)
      (void)t.et();
  }));
  pid_t pid = fork();
  if(pid == 0) {
    // Child: only async signal safe calls are strictly allowed after a
    // fork in a threaded program, but that is what we are checking.
    bool ok = false;
    try {
      ok = (std::abs(t.et() - et_expect) < 1e-6 &&
            SpiceHelper::body_name(599) == "JUPITER");
    } catch(...) {
      ok = false;
    }
    _exit(ok ? 0 : 1);
  }
  done = true;
  busy.join();
  errs.rethrow();
  BOOST_REQUIRE(pid > 0);
  // Wait at most 60 seconds, so a hang fails rather than blocking.
  int status = 0;
  pid_t r = 0;
  for(int i = 0; i < 600 && r == 0; ++i) {
    r = waitpid(pid, &status, WNOHANG);
    if(r == 0)
      std::this_thread::sleep_for(std::chrono::milliseconds(100));
  }
  if(r == 0) {
    kill(pid, SIGKILL);
    waitpid(pid, &status, 0);
    BOOST_FAIL("Forked child hung using SPICE");
  }
  BOOST_CHECK(WIFEXITED(status) && WEXITSTATUS(status) == 0);
}

BOOST_AUTO_TEST_CASE(nested_relative_meta_kernel)
{
  // A meta-kernel loaded by another one needs absolute names; we detect
  // it rather than leave SPICE to fail on the inner name. A meta-kernel
  // we can't parse is an error too.
  if(!have_spice_or_warn())
    return;
  with_kernel_reset([&] {
    std::filesystem::path base =
        std::filesystem::absolute("test_out/spice_nested");
    std::filesystem::create_directories(base);
    {
      std::ofstream out(base / "inner.ker");
      out << "KPL/MK\n\\begindata\nKERNELS_TO_LOAD = ( 'a.tk' )\n\\begintext\n";
    }
    {
      std::ofstream out(base / "outer.ker");
      out << "KPL/MK\n\\begindata\nKERNELS_TO_LOAD = ( 'inner.ker' )\n"
          << "\\begintext\n";
    }
    BOOST_CHECK_THROW(SpiceHelper::add_kernel((base / "outer.ker").string()),
                      Exception);
    {
      std::ofstream out(base / "bad.ker");
      out << "KPL/MK\n\\begindata\nKERNELS_TO_LOAD = 'a.tk\n\\begintext\n";
    }
    BOOST_CHECK_THROW(SpiceHelper::add_kernel((base / "bad.ker").string()),
                      Exception);
  });
}

BOOST_AUTO_TEST_CASE(threads)
{
  // Several threads using SPICE at once, through SpiceHelper::spice_lock:
  // planet constants read the first time while the threads race (bodies
  // no other test uses), time and frame conversions, and SPICE errors
  // (whose error state is global). Boost.Test isn't thread safe, so the
  // threads count what is wrong and we check here.
  if(!have_spice_or_warn())
    return;
  const std::vector<int> codes = {199, 299, 401, 402, 501, 503, 504, 599, 601,
                                  602, 603, 604, 605, 606, 699, 799, 899};
  std::vector<double> a_expect;
  a_expect.reserve(codes.size());
  for(int c : codes)
    a_expect.push_back(SpicePlanetConstant(c).planet_a());
  Time t = Time::parse_time("2003-01-01T10:30:00Z");
  const int nrep = 20;
  std::vector<double> et_expect;
  et_expect.reserve(nrep);
  for(int i = 0; i < nrep; ++i)
    et_expect.push_back((t + i).et());
  Matrix<double, 3> m_expect =
      SpiceHelper::conversion_matrix("J2000", "ITRF93", t);
  const std::size_t nthread = 8;
  std::vector<int> nbad(nthread, 0);
  std::vector<std::thread> workers;
  workers.reserve(nthread);
  for(std::size_t i = 0; i < nthread; ++i)
    workers.emplace_back([&, i] {
      try {
        for(int rep = 0; rep < nrep; ++rep) {
          for(std::size_t j = 0; j < codes.size(); ++j) {
            std::size_t k = (j + i) % codes.size();
            if(PlanetConstant::a(codes[k]) != a_expect[k])
              ++nbad[i];
          }
          if(std::abs((t + rep).et() -
                      et_expect[static_cast<std::size_t>(rep)]) > 1e-6)
            ++nbad[i];
          if(SpiceHelper::conversion_matrix("J2000", "ITRF93", t) != m_expect)
            ++nbad[i];
          if(SpiceHelper::body_name(599) != "JUPITER")
            ++nbad[i];
          try {
            SpiceHelper::conversion_matrix("NO_SUCH_FRAME", "J2000", t);
            ++nbad[i];
          } catch(const SpiceException&) {
            // Expected
          }
        }
      } catch(...) {
        nbad[i] += 1000;
      }
    });
  for(auto& th : workers)
    th.join();
  for(std::size_t i = 0; i < nthread; ++i)
    BOOST_CHECK_EQUAL(nbad[i], 0);
}

BOOST_AUTO_TEST_CASE(kernel_data_array_long)
{
  // Bug hunt finding 185: kernel_data_array_double stopped at 1000
  // values with no error.
  if(!have_spice_or_warn())
    return;
  std::filesystem::create_directories("test_out");
  const int n = 1500;
  {
    std::ofstream out("test_out/spice_long_array.tk");
    out << "\\begindata\nGEOCAL_LONG_ARRAY = (\n";
    for(int i = 0; i < n; ++i)
      out << (i + 0.5) << (i + 1 < n ? ",\n" : "\n");
    out << ")\nGEOCAL_STRING_VALUE = 'text'\n\\begintext\n";
  }
  // The kernel is unloaded afterwards (P16 S59: it stayed loaded for the
  // tests after this one)
  with_kernel_reset([&] {
    SpiceHelper::add_kernel("test_out/spice_long_array.tk");
    blitz::Array<double, 1> v =
        SpiceHelper::kernel_data_array_double("GEOCAL_LONG_ARRAY");
    BOOST_REQUIRE_EQUAL(v.rows(), n);
    BOOST_CHECK_CLOSE(v(0), 0.5, 1e-12);
    BOOST_CHECK_CLOSE(v(n - 1), n - 0.5, 1e-12);
    BOOST_CHECK_THROW(
        SpiceHelper::kernel_data_array_double("GEOCAL_STRING_VALUE"),
        Exception);
  });
  BOOST_CHECK_THROW(SpiceHelper::kernel_data_array_double("GEOCAL_LONG_ARRAY"),
                    Exception);
}

BOOST_AUTO_TEST_CASE(failed_kernel_not_reloaded_in_fork)
{
  // Bug hunt finding 150: a kernel that failed to load stayed in the list
  // a forked child reloads, so the child failed on it and never loaded
  // the kernels after it.
  if(!have_spice_or_warn())
    return;
  std::filesystem::create_directories("test_out");
  {
    std::ofstream out("test_out/spice_after_failed.tk");
    out << "\\begindata\nGEOCAL_AFTER_FAILED = 42.5\n\\begintext\n";
  }
  // Unloaded afterwards, as kernel_data_array_long (P16 S59)
  with_kernel_reset([&] {
    BOOST_CHECK_THROW(SpiceHelper::add_kernel("test_out/no_such_kernel.bsp"),
                      Exception);
    SpiceHelper::add_kernel("test_out/spice_after_failed.tk");
    BOOST_CHECK_CLOSE(SpiceHelper::kernel_data_double("GEOCAL_AFTER_FAILED"),
                      42.5, 1e-12);
    pid_t pid = fork();
    if(pid == 0) {
      bool ok = false;
      try {
        ok = (SpiceHelper::kernel_data_double("GEOCAL_AFTER_FAILED") == 42.5 &&
              SpiceHelper::kernel_data_double("GEOCAL_AFTER_FAILED") == 42.5);
      } catch(...) {
        ok = false;
      }
      _exit(ok ? 0 : 1);
    }
    BOOST_REQUIRE(pid > 0);
    int status = 0;
    pid_t r = 0;
    for(int i = 0; i < 600 && r == 0; ++i) {
      r = waitpid(pid, &status, WNOHANG);
      if(r == 0)
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
    if(r == 0) {
      kill(pid, SIGKILL);
      waitpid(pid, &status, 0);
      BOOST_FAIL("Forked child hung using SPICE");
    }
    BOOST_CHECK(WIFEXITED(status) && WEXITSTATUS(status) == 0);
  });
  BOOST_CHECK_THROW(SpiceHelper::kernel_data_double("GEOCAL_AFTER_FAILED"),
                    Exception);
}

BOOST_AUTO_TEST_SUITE_END()
