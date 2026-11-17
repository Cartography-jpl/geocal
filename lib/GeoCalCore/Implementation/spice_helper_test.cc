#include "unit_test_support.h"
#include <cstdlib>
#include "spice_helper.h"
#include "geocal_matrix.h"
#include "geocal_time.h"    
#include "eci.h"
#include "ecr.h"
#include "geodetic.h"
#include <iostream>
#include <fstream>
#include <boost/filesystem.hpp>

using namespace GeoCal;

BOOST_FIXTURE_TEST_SUITE(spice_helper, GlobalFixture)

BOOST_AUTO_TEST_CASE(basic_test)
{
  if(!SpiceHelper::spice_available()) {
    BOOST_WARN_MESSAGE(false, "Not configured to use SPICE library, so skipping Spice tests.");
    return;
  }
  ToolkitCoordinateInterface* keep = 
    CartesianFixed::toolkit_coordinate_interface;
  SpiceToolkitCoordinateInterface tk;
  CartesianFixed::toolkit_coordinate_interface = &tk;
  ToolkitTimeInterface* keep2 = 
    Time::toolkit_time_interface;
  SpiceToolkitTimeInterface tk2;
  Time::toolkit_time_interface = &tk2;
  Time r = SpiceHelper::parse_time("1996-07-03T04:13:57.987654Z");
  BOOST_CHECK_CLOSE(r.pgs(), 110520840.987654, 1e-6);
  r += 2.0 * 365 * 24 * 60 * 60; // This goes through a leapsecond
  BOOST_CHECK_EQUAL(SpiceHelper::to_string(r), 
		    std::string("1998-07-03T04:13:56.987654Z"));

  Time t = Time::parse_time("2003-01-01T10:30:00Z");
  boost::shared_ptr<CartesianFixed> e_ecr_start = 
    Geodetic(10, 20, 30).convert_to_cf();
  boost::shared_ptr<CartesianInertial> e_eci = e_ecr_start->convert_to_ci(t);
  BOOST_CHECK_CLOSE(e_eci->position[0], 888551.27707691176, 1e-4);
  BOOST_CHECK_CLOSE(e_eci->position[1], -6218769.7591331499, 1e-4);
  BOOST_CHECK_CLOSE(e_eci->position[2], 1100106.8473076127, 1e-4);
  boost::shared_ptr<CartesianFixed> e_ecr = e_eci->convert_to_cf(t);
  BOOST_CHECK_CLOSE(e_ecr->position[0], e_ecr_start->position[0], 1e-4);
  BOOST_CHECK_CLOSE(e_ecr->position[1], e_ecr_start->position[1], 1e-4);
  BOOST_CHECK_CLOSE(e_ecr->position[2], e_ecr_start->position[2], 1e-4);
  double ci_to_cf[3][3];
  e_eci->ci_to_cf(t, ci_to_cf);
  boost::array<double, 3> eci_arr;
  mul_t(ci_to_cf, e_ecr->position, eci_arr);
  BOOST_CHECK_CLOSE(eci_arr[0], e_eci->position[0], 1e-4);
  BOOST_CHECK_CLOSE(eci_arr[1], e_eci->position[1], 1e-4);
  BOOST_CHECK_CLOSE(eci_arr[2], e_eci->position[2], 1e-4);
  boost::array<double, 3> ecr_arr;
  mul(ci_to_cf, e_eci->position, ecr_arr);
  BOOST_CHECK_CLOSE(ecr_arr[0], e_ecr->position[0], 1e-4);
  BOOST_CHECK_CLOSE(ecr_arr[1], e_ecr->position[1], 1e-4);
  BOOST_CHECK_CLOSE(ecr_arr[2], e_ecr->position[2], 1e-4);

  // Trigger an error on purpose, to testing handling.
  try {
    Time r2 = SpiceHelper::parse_time("2396-07-03T04:13:57.987654Z");
    boost::shared_ptr<CartesianFixed> e_ecr2 = e_eci->convert_to_cf(r2);
    BOOST_FAIL("Should have thrown an error");
  } catch(const SpiceException& E) {
    BOOST_CHECK_EQUAL(E.short_message, std::string("SPICE(FRAMEDATANOTFOUND)"));
  }
  CartesianFixed::toolkit_coordinate_interface = keep;
  Time::toolkit_time_interface = keep2;
  std::string bname = boost::filesystem::absolute(std::string(getenv("SPICEDATA"))).string() + "/";
  BOOST_CHECK(SpiceHelper::kernel_loaded(bname + "geocal.ker"));
  BOOST_CHECK(!SpiceHelper::kernel_loaded(bname + "geocal_fake.ker"));
  BOOST_CHECK(SpiceHelper::kernel_loaded("fk/planets/eci_tod.tf"));
}

BOOST_AUTO_TEST_CASE(toolkit_coordinate_interface_velocity)
{
  // to_inertial/to_fixed with velocity used a stale (or zero) 6x6 state
  // matrix (backport of the develop_2_0 fix).
  if(!SpiceHelper::spice_available()) {
    BOOST_WARN_MESSAGE(false, "Not configured to use SPICE library, so skipping Spice tests.");
    return;
  }
  const double earth_rotation_rate = 7.292115e-5; // rad/s
  SpiceToolkitCoordinateInterface tk;
  Time t = SpiceHelper::parse_time("2003-01-01T10:30:00Z");
  Ecr pos(6378137.0 + 700000, 0, 0);
  // Point at rest in the Earth fixed frame moves at omega * r_xy in inertial
  boost::array<double, 3> vcf = {{0, 0, 0}}, vci, vcf2;
  Eci ci;
  tk.to_inertial(399, t, pos, vcf, ci, vci);
  BOOST_CHECK_CLOSE(norm(vci), earth_rotation_rate * (6378137.0 + 700000),
                    0.1);
  BOOST_CHECK_CLOSE(norm(ci.position), 6378137.0 + 700000, 1e-8);
  // Same position as without velocity version
  Eci ci2;
  tk.to_inertial(399, t, pos, ci2);
  for(int i = 0; i < 3; ++i)
    BOOST_CHECK_SMALL(ci.position[i] - ci2.position[i], 1e-6);
  // And back again
  Ecr pos2;
  tk.to_fixed(399, t, ci, vci, pos2, vcf2);
  for(int i = 0; i < 3; ++i) {
    BOOST_CHECK_SMALL(pos2.position[i] - pos.position[i], 1e-5);
    BOOST_CHECK_SMALL(vcf2[i], 1e-8);
  }
}

BOOST_AUTO_TEST_CASE(long_path_test)
{
  // SPICE can't handle file names or meta-kernel PATH_VALUES longer
  // than 255 characters (SPICE(FILENAMETOOLONG) and
  // SPICE(PATHTOOLONG)). add_kernel works around this with links in
  // a temporary directory.
  if(!SpiceHelper::spice_available()) {
    BOOST_WARN_MESSAGE(false, "Not configured to use SPICE library, so skipping Spice tests.");
    return;
  }
  boost::filesystem::path base =
    boost::filesystem::absolute("test_out/spice_long_path");
  boost::filesystem::remove_all(base);
  boost::filesystem::path d = base / std::string(50, 'x');
  while(d.string().size() < 300)
    d /= std::string(50, 'y');
  boost::filesystem::create_directories(d);
  auto write_kernel = [](const std::string& Fname, int Value) {
    std::ofstream out(Fname.c_str());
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
  write_kernel((d / "test2.tk").string(), 43);
  std::string meta = (base / "test.ker").string();
  {
    std::ofstream out(meta.c_str());
    out << "\\begindata\nPATH_VALUES = (\n";
    std::string ds = d.string();
    for(size_t i = 0; i < ds.size(); i += 60)
      out << "  '" << ds.substr(i, 60) << (i + 60 < ds.size() ? "+'\n" : "'\n");
    out << ")\nPATH_SYMBOLS = ( 'A' )\n"
	<< "KERNELS_TO_LOAD = ( '$A/test2.tk' )\n\\begintext\n";
  }
  SpiceHelper::add_kernel(meta);
  BOOST_CHECK(SpiceHelper::kernel_loaded(meta));
  BOOST_CHECK_EQUAL(SpiceHelper::kernel_data_double("GEOCAL_LONG_PATH_TEST"),
		    43);

  // Reset, so other tests don't see these kernels
  SpiceHelper::spice_setup("geocal.ker", true);
}

BOOST_AUTO_TEST_SUITE_END()
