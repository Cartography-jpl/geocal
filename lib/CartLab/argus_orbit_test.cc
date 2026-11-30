#include <memory>
#include "unit_test_support.h"
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>
#include "argus_orbit.h"
#include "argus_camera.h"
#include "simple_dem.h"

using namespace GeoCal;

BOOST_FIXTURE_TEST_SUITE(argus_orbit, GlobalFixture)
BOOST_AUTO_TEST_CASE(argus_orbit)
{
  std::string fname = test_data_dir() + "argus.csv";
  ArgusOrbit f(fname);
  BOOST_CHECK_EQUAL(f.number_row(), 1138);
  BOOST_CHECK_EQUAL(f.nav(100, 1)->file_name(), "00010062.JPG");
  // A missing file is a GeoCal Exception (it was std::ios_failure)
  BOOST_CHECK_THROW(ArgusOrbit("nonexistent_file.csv"), Exception);
}

BOOST_AUTO_TEST_CASE(argus_orbit_focal_length)
{
  // This depends on real test data, so we don't normally run this.
  if(false) {
    ArgusOrbit orb("/raid1/smyth/mali/20090531_084101/20090531_084101.csv");
    for(int i = 1; i <= 13; ++i)
      std::cerr << i << ": " << orb.focal_length(i) << "\n";
  }
}

BOOST_AUTO_TEST_CASE(orbit_data_details)
{
  std::string fname = test_data_dir() + "argus.csv";
  ArgusOrbit orb(fname);
  BOOST_CHECK_EQUAL(orb.file_name(), fname);
  std::shared_ptr<ArgusOrbitData> od = orb.nav(100, 1);
  // Navigation by row and camera has the same position as the orbit at
  // that time.
  BOOST_CHECK(distance(*od->position_cf(), *orb.position_cf(od->time())) <
              1e-3);
  // First row of data in the file:
  // 00010001.JPG,CAM01,...,12.5330662117385,-7.95055884400073,9156.09...
  // Rows are numbered starting from the first one in the file
  std::shared_ptr<ArgusOrbitData> od0;
  for(int r = 0; r <= orb.number_row() && !od0; ++r)
    od0 = orb.nav(r, 1);
  BOOST_REQUIRE(od0);
  BOOST_CHECK_EQUAL(od0->file_name(), "00010001.JPG");
  BOOST_CHECK_EQUAL(od0->camera_number(), 1);
  BOOST_CHECK_CLOSE(od0->position_geodetic().latitude(), 12.5330662117385,
                    1e-8);
  BOOST_CHECK_CLOSE(od0->position_geodetic().longitude(), -7.95055884400073,
                    1e-8);
  BOOST_CHECK_CLOSE(od0->roll(), -3.74476289749146, 1e-8);
  BOOST_CHECK_CLOSE(od0->pitch(), 1.68333196640015, 1e-8);
  BOOST_CHECK_CLOSE(od0->heading(), 48.587890625, 1e-8);
  std::ostringstream os;
  os << *od0;
  BOOST_CHECK(os.str().contains("ArgusOrbitData:"));
  BOOST_CHECK(os.str().contains("File:     00010001.JPG"));
  std::ostringstream os2;
  os2 << orb;
  BOOST_CHECK(!os2.str().empty());
  // Rows or cameras that don't exist
  // (nav returns a null pointer rather than throwing)
  BOOST_CHECK(!orb.nav(-1, 1));
  BOOST_CHECK(!orb.nav(100, 100));
  BOOST_CHECK(!orb.nav(100000, 1));
  BOOST_CHECK_THROW(ArgusOrbit(test_data_dir() + "no_such_argus.csv"),
                    std::exception);
  // The ortho functions are disabled
  ArgusCamera cam(10);
  SimpleDem dem;
  MapInfo mi(std::shared_ptr<CoordinateConverter>(new GeodeticConverter), 0, 1,
             1, 0, 10, 10);
  BOOST_CHECK_THROW(
      od0->save_ortho(mi, cam, dem, "test_out/argus_ortho", "tif"), Exception);
  std::shared_ptr<RasterImage> img;
  BOOST_CHECK_THROW(od0->add_ortho_to_image(img, img, img, cam, dem),
                    Exception);
}

BOOST_AUTO_TEST_CASE(damaged_file_message)
{
  // Bug hunt finding 82: a damaged file gave only "basic_ios::clear:
  // iostream error". A last line with no line break is read; a cut one
  // gives an error naming the file and the line.
  std::vector<std::string> lines;
  {
    std::ifstream in(test_data_dir() + "argus.csv");
    std::string ln;
    while(std::getline(in, ln))
      lines.push_back(ln);
  }
  BOOST_REQUIRE(lines.size() > 5);
  std::filesystem::create_directories("test_out");
  {
    std::ofstream out("test_out/argus_no_newline.csv");
    for(std::size_t i = 0; i < 5; ++i)
      out << lines[i] << (i < 4 ? "\n" : "");
  }
  ArgusOrbit orb("test_out/argus_no_newline.csv");
  BOOST_CHECK(orb.min_time() < orb.max_time());
  {
    std::ofstream out("test_out/argus_cut.csv");
    for(std::size_t i = 0; i < 4; ++i)
      out << lines[i] << "\n";
    out << lines[4].substr(0, 30);
  }
  std::string m;
  try {
    ArgusOrbit orb2("test_out/argus_cut.csv");
  } catch(const Exception& E) {
    m = E.what();
  }
  BOOST_CHECK_MESSAGE(
      m.contains("argus_cut.csv") && m.contains("line number 5"), m);
}

BOOST_AUTO_TEST_CASE(orbit_data_image)
{
  // Image of the orbit data: there is a test JPEG in unit_test_data, use it
  // by making an ArgusOrbitData that refers to it.
  std::array<double, 3> vel = {{0, 0, 0}};
  ArgusOrbitData od(Time::parse_time("2009-05-31T00:00:00Z"),
                    test_data_dir() + "argus_camera6.jpg", 6,
                    Geodetic(12.5, -7.9, 9000), vel, 1.0, 2.0, 3.0);
  std::shared_ptr<GdalRasterImage> b1 = od.image(1);
  std::shared_ptr<GdalRasterImage> b3 = od.image(3);
  BOOST_CHECK(b1->number_line() > 0);
  BOOST_CHECK_EQUAL(b1->number_line(), b3->number_line());
  BOOST_CHECK_EQUAL(b1->number_sample(), b3->number_sample());
  BOOST_CHECK_THROW(od.image(4), Exception);
  BOOST_CHECK_EQUAL(od.camera_number(), 6);
  BOOST_CHECK_CLOSE(od.roll(), 1.0, 1e-8);
  BOOST_CHECK_CLOSE(od.pitch(), 2.0, 1e-8);
  BOOST_CHECK_CLOSE(od.heading(), 3.0, 1e-8);
  ArgusOrbitData missing(Time::parse_time("2009-05-31T00:00:00Z"),
                         test_data_dir() + "no_such_image.jpg", 6,
                         Geodetic(12.5, -7.9, 9000), vel, 1.0, 2.0, 3.0);
  BOOST_CHECK_THROW(missing.image(1), Exception);
}

BOOST_AUTO_TEST_CASE(serialization)
{
  if(!have_serialize_supported())
    return;
  std::string fname = test_data_dir() + "argus.csv";
  std::shared_ptr<ArgusOrbit> orb = std::make_shared<ArgusOrbit>(fname);
  std::string d = serialize_write_string(orb);
  if(false)
    std::cerr << d;
  std::shared_ptr<ArgusOrbit> orbr = serialize_read_string<ArgusOrbit>(d);
  BOOST_CHECK_EQUAL(orbr->number_row(), 1138);
  BOOST_CHECK_EQUAL(orbr->nav(100, 1)->file_name(), "00010062.JPG");
}

BOOST_AUTO_TEST_CASE(serialization_od)
{
  if(!have_serialize_supported())
    return;
  std::string fname = test_data_dir() + "argus.csv";
  ArgusOrbit orb(fname);
  std::shared_ptr<ArgusOrbitData> od = orb.nav(100, 1);
  std::string d = serialize_write_string(od);
  if(false)
    std::cerr << d;
  std::shared_ptr<ArgusOrbitData> odr =
      serialize_read_string<ArgusOrbitData>(d);
  // A copy through a string holds the absolute path.
  BOOST_CHECK_EQUAL(
      odr->file_name(),
      (std::filesystem::current_path() / "00010062.JPG").string());
}

BOOST_AUTO_TEST_CASE(duplicate_record)
{
  // Bug hunt finding 180: of two records of one camera in a row, nav
  // keeps the second (as the warning says), and agrees with the orbit.
  std::string fname = "test_out/argus_duplicate.csv";
  {
    std::ofstream f(fname);
    f << "File,Camera,Time,Lat,Lon,Alt,Roll,Pitch,Heading\n"
      << "2009-05-31 00:00:00\n"
      << "a.JPG,CAM01,100.0,12.5,-7.95,9156.0,0.0,0.0,10.0\n"
      << "b.JPG,CAM01,100.1,12.5,-7.95,9156.0,0.0,0.0,20.0\n"
      << "c.JPG,CAM02,100.05,12.5,-7.95,9156.0,0.0,0.0,30.0\n"
      << "d.JPG,CAM02,100.05,12.5,-7.95,9156.0,0.0,0.0,40.0\n"
      << "e.JPG,CAM01,110.0,12.6,-7.94,9156.0,0.0,0.0,50.0\n";
  }
  ArgusOrbit orb(fname);
  BOOST_CHECK_EQUAL(orb.number_row(), 2);
  BOOST_CHECK_EQUAL(orb.nav(0, 1)->file_name(), "b.JPG");
  std::shared_ptr<ArgusOrbitData> n2 = orb.nav(0, 2);
  BOOST_CHECK_EQUAL(n2->file_name(), "d.JPG");
  auto od = std::dynamic_pointer_cast<QuaternionOrbitData>(
      orb.orbit_data(n2->time()));
  BOOST_REQUIRE(od);
  boost::math::quaternion<double> d = od->sc_to_cf() - n2->sc_to_cf();
  BOOST_CHECK_SMALL(abs(d), 1e-9);
}

BOOST_AUTO_TEST_SUITE_END()
