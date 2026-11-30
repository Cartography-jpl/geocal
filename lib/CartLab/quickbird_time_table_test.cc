#include "unit_test_support.h"
#include "quickbird_time_table.h"
#include <cmath>
#include <iostream>
#include <fstream>
#include <filesystem>
#include <iterator>
#include <string>
using namespace GeoCal;

BOOST_FIXTURE_TEST_SUITE(quickbird_time_table, GlobalFixture)

BOOST_AUTO_TEST_CASE(basic_test)
{
  std::string fname =
      test_data_dir() + "06JAN06033849-P1BS-005545519120_01_P001.IMD";
  QuickBirdTimeTable tt(fname);
  BOOST_CHECK_EQUAL(tt.file_name(), fname);

  // All these expected results come from directly looking at the
  // input file. This is in plain text, so it is easy to read by eye.

  BOOST_CHECK_EQUAL(tt.min_line(), 0);
  BOOST_CHECK_EQUAL(tt.max_line(), 29224);
  BOOST_CHECK(fabs(tt.min_time() -
                   Time::parse_time("2006-01-06T03:38:49.805725Z")) < 1e-3);
  BOOST_CHECK_CLOSE(tt.max_time() - tt.min_time(), 4.235362, 1e-4);
  ImageCoordinate ic =
      tt.image_coordinate(tt.min_time() + (tt.max_time() - tt.min_time()) / 2,
                          FrameCoordinate(0, 100));
  BOOST_CHECK_CLOSE(ic.line, 29224 / 2.0, 1e-4);
  BOOST_CHECK_CLOSE(ic.sample, 100.0, 1e-4);
}

BOOST_AUTO_TEST_CASE(round_trip_and_errors)
{
  std::string fname =
      test_data_dir() + "06JAN06033849-P1BS-005545519120_01_P001.IMD";
  QuickBirdTimeTable tt(fname);
  // A missing file is a GeoCal Exception (it was std::ios_failure)
  BOOST_CHECK_THROW(QuickBirdTimeTable("nonexistent_file.IMD"), Exception);
  // image coordinate -> time -> image coordinate
  for(double line : {0.0, 1.5, 1000.25, 14612.0, 29223.5}) {
    ImageCoordinate ic(line, 250.5);
    Time t;
    FrameCoordinate fc;
    tt.time(ic, t, fc);
    BOOST_CHECK_SMALL(fc.line, 1e-12);
    BOOST_CHECK_CLOSE(fc.sample, 250.5, 1e-10);
    ImageCoordinate ic2 = tt.image_coordinate(t, fc);
    BOOST_CHECK_SMALL(ic2.line - line, 1e-3);
    BOOST_CHECK_CLOSE(ic2.sample, 250.5, 1e-10);
    // Version with derivative gives the same
    TimeWithDerivative td;
    FrameCoordinateWithDerivative fcd;
    tt.time_with_derivative(
        ImageCoordinateWithDerivative(AutoDerivative<double>(ic.line),
                                      AutoDerivative<double>(ic.sample)),
        td, fcd);
    BOOST_CHECK_SMALL(td.value() - t, 1e-9);
    ImageCoordinateWithDerivative icd =
        tt.image_coordinate_with_derivative(td, fcd);
    BOOST_CHECK_SMALL(icd.line.value() - line, 1e-3);
    BOOST_CHECK_CLOSE(icd.sample.value(), 250.5, 1e-10);
  }
  // Line spacing is constant, so time is linear in line to the extent of
  // the file (compare to the overall duration of 4.235362 s over 29224
  // lines; the spacing is the same on each of the intervals within 1%).
  Time t0, t1;
  FrameCoordinate fc;
  tt.time(ImageCoordinate(1000, 0), t0, fc);
  tt.time(ImageCoordinate(2000, 0), t1, fc);
  BOOST_CHECK_CLOSE((t1 - t0) / 1000.0, 4.235362 / 29224, 1.0);
  // Outside the range
  Time t;
  BOOST_CHECK_THROW(tt.time(ImageCoordinate(-10, 0), t, fc), Exception);
  BOOST_CHECK_THROW(tt.time(ImageCoordinate(30000, 0), t, fc), Exception);
  BOOST_CHECK_THROW(
      tt.image_coordinate(tt.min_time() - 1, FrameCoordinate(0, 0)), Exception);
  BOOST_CHECK_THROW(
      tt.image_coordinate(tt.max_time() + 1, FrameCoordinate(0, 0)), Exception);
  std::ostringstream os;
  os << tt;
  BOOST_CHECK(os.str().contains("QuickBirdTimeTable:"));
  BOOST_CHECK(os.str().contains("Maximum line: 29224"));
  // File problems
  BOOST_CHECK_THROW(QuickBirdTimeTable(test_data_dir() + "no_such.IMD"),
                    std::exception);
  std::filesystem::create_directories("test_out");
  {
    std::ofstream out("test_out/bad_tt.IMD");
    out << "BEGIN_GROUP = IMAGE_1\n  TLCTime = ;\nEND_GROUP\n";
  }
  BOOST_CHECK_THROW(QuickBirdTimeTable("test_out/bad_tt.IMD"), std::exception);
}

BOOST_AUTO_TEST_CASE(first_and_last_half_pixel)
{
  // Phase 11 finding 102 (K4): pixel 0 covers lines -0.5 to 0.5
  QuickBirdTimeTable tt(test_data_dir() +
                        "06JAN06033849-P1BS-005545519120_01_P001.IMD");
  Time t, t0;
  FrameCoordinate f;
  tt.time(ImageCoordinate(-0.3, 10), t, f);
  tt.time(ImageCoordinate(0.0, 10), t0, f);
  double dt = (tt.max_time() - tt.min_time()) / (tt.max_line() - tt.min_line());
  // dt is the average spacing, and Time has about 1e-7 s precision
  BOOST_CHECK_CLOSE(t - t0, -0.3 * dt, 0.5);
  BOOST_CHECK_SMALL(tt.image_coordinate(t, f).line + 0.3, 1e-3);
  tt.time(ImageCoordinate(tt.max_line() + 0.3, 10), t, f);
  BOOST_CHECK_SMALL(tt.image_coordinate(t, f).line - (tt.max_line() + 0.3),
                    1e-3);
  BOOST_CHECK_THROW(tt.time(ImageCoordinate(-0.6, 10), t, f), Exception);
}

BOOST_AUTO_TEST_CASE(damaged_file_message)
{
  // Bug hunt finding 82: a file that ends early gave only
  // "basic_ios::clear: iostream error"; the message names the file and
  // what was looked for.
  std::string fname =
      test_data_dir() + "06JAN06033849-P1BS-005545519120_01_P001.IMD";
  std::string txt;
  {
    std::ifstream in(fname);
    txt.assign(std::istreambuf_iterator<char>(in),
               std::istreambuf_iterator<char>());
  }
  std::filesystem::create_directories("test_out");
  auto message = [](const std::string& F) -> std::string {
    try {
      QuickBirdTimeTable tt(F);
    } catch(const Exception& E) {
      return E.what();
    }
    return "";
  };
  {
    std::ofstream out("test_out/cut_tt.IMD");
    out << txt.substr(0, 200);
  }
  std::string m = message("test_out/cut_tt.IMD");
  BOOST_CHECK_MESSAGE(m.contains("cut_tt.IMD") && m.contains("BEGIN_GROUP"), m);
  // Cut inside the TLC list
  {
    std::ofstream out("test_out/cut_tlc.IMD");
    out << txt.substr(0, txt.find("TLCList") + 20);
  }
  m = message("test_out/cut_tlc.IMD");
  BOOST_CHECK_MESSAGE(m.contains("cut_tlc.IMD"), m);
}

BOOST_AUTO_TEST_SUITE_END()
