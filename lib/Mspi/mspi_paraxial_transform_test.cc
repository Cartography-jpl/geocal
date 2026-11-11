#include "unit_test_support.h"
#include "mspi_paraxial_transform.h"
#include <iostream>
#include <fstream>
#include <boost/filesystem.hpp>
using namespace GeoCal;

BOOST_FIXTURE_TEST_SUITE(mspi_paraxial_transform, GlobalFixture)
BOOST_AUTO_TEST_CASE(basic_test)
{
  MspiParaxialTransform p(test_data_dir() + "mspi_camera_test.config");
  double real_x, real_y;
  p.paraxial_to_real(32, 0.1, -0.2, real_x, real_y);
  BOOST_CHECK_CLOSE(real_x, 1.05852897147680050094e-01, 1e-8);
  BOOST_CHECK_CLOSE(real_y, -1.98878552619107251687e-01, 1e-8);
  double paraxial_x, paraxial_y;
  p.real_to_paraxial(32, real_x, real_y, paraxial_x, paraxial_y);
  BOOST_CHECK(fabs(paraxial_x - 0.1) < 0.01);
  BOOST_CHECK(fabs(paraxial_y - -0.2) < 0.01);
}

namespace {
// Write a config file with 2 rows with simple coefficients we can use for
// hand calculations
void write_paraxial_config(const std::string& fname, int mode = -1,
                           int number_band = 2)
{
  boost::filesystem::create_directories("test_out");
  std::ofstream out(fname);
  out << number_band << " : number_band\n";
  out << "5 7 : row_numbers\n";
  out << "0.25 -0.5 : Y0\n";
  out << "1.0 0.1 0.01 0.001 : a5\n";
  out << "0.5 0.2 0.02 0.002 : a7\n";
  out << "0.3 0.03 0.003 0.0003 : b5\n";
  out << "0.4 0.04 0.004 0.0004 : b7\n";
  out << "1.1 0.11 0.011 0.0011 0.00011 0.000011 0.1 0.01 0.001 0.2 0.02 0.002"
         " : c5\n";
  out << "1.2 0.12 0.012 0.0012 0.00012 0.000012 0.3 0.03 0.003 0.4 0.04 0.004"
         " : c7\n";
  out << "0.7 0.07 0.007 0.0007 0.00007 0.000007 0.6 0.06 0.006 0.5 0.05 0.005"
         " : d5\n";
  out << "0.8 0.08 0.008 0.0008 0.00008 0.000008 0.9 0.09 0.009 0.1 0.01 0.001"
         " : d7\n";
  if(mode >= 0)
    out << mode << " : paraxial_y_mode\n";
}
}

BOOST_AUTO_TEST_CASE(hand_calculation)
{
  write_paraxial_config("test_out/paraxial1.config");
  MspiParaxialTransform p("test_out/paraxial1.config");
  BOOST_CHECK_EQUAL(p.file_name(), "test_out/paraxial1.config");
  BOOST_CHECK(p.has_row(5));
  BOOST_CHECK(p.has_row(7));
  BOOST_CHECK(!p.has_row(6));
  BOOST_CHECK_EQUAL(p.a().rows(), 2);
  BOOST_CHECK_EQUAL(p.a().cols(), 4);
  BOOST_CHECK_EQUAL(p.c().cols(), 12);
  BOOST_CHECK_CLOSE(p.y0()[1], -0.5, 1e-10);
  BOOST_CHECK_CLOSE(p.b()(1, 2), 0.004, 1e-10);
  BOOST_CHECK_CLOSE(p.d()(0, 11), 0.005, 1e-10);
  double x = 0.3, y = -0.2;
  // real -> paraxial for row 5 (index 0)
  double px, py;
  p.real_to_paraxial(5, x, y, px, py);
  BOOST_CHECK_CLOSE(
      px, 1.0 * x + 0.1 * pow(x, 3) + 0.01 * pow(x, 5) + 0.001 * pow(x, 7),
      1e-10);
  BOOST_CHECK_CLOSE(py,
                    0.3 + (y - 0.25) + 0.03 * pow(x, 2) + 0.003 * pow(x, 4) +
                        0.0003 * pow(x, 6),
                    1e-10);
  // And row 7 (index 1), which has different coefficients and Y0
  p.real_to_paraxial(7, x, y, px, py);
  BOOST_CHECK_CLOSE(
      px, 0.5 * x + 0.2 * pow(x, 3) + 0.02 * pow(x, 5) + 0.002 * pow(x, 7),
      1e-10);
  BOOST_CHECK_CLOSE(py,
                    0.4 + (y + 0.5) + 0.04 * pow(x, 2) + 0.004 * pow(x, 4) +
                        0.0004 * pow(x, 6),
                    1e-10);
  // paraxial -> real for row 5
  double rx, ry;
  double xf = 0.3, yf = -0.2;
  p.paraxial_to_real(5, xf, yf, rx, ry);
  double ex =
      1.1 * xf + 0.11 * xf * yf + 0.011 * xf * yf * yf + 0.0011 * pow(xf, 3) +
      0.00011 * pow(xf, 3) * yf + 0.000011 * pow(xf, 3) * yf * yf +
      0.1 * pow(xf, 5) + 0.01 * pow(xf, 5) * yf + 0.001 * pow(xf, 5) * yf * yf +
      0.2 * pow(xf, 7) + 0.02 * pow(xf, 7) * yf + 0.002 * pow(xf, 7) * yf * yf;
  double ey = 0.7 + 0.07 * yf + 0.007 * yf * yf + 0.0007 * pow(xf, 2) +
              0.00007 * pow(xf, 2) * yf + 0.000007 * pow(xf, 2) * yf * yf +
              0.6 * pow(xf, 4) + 0.06 * pow(xf, 4) * yf +
              0.006 * pow(xf, 4) * yf * yf + 0.5 * pow(xf, 6) +
              0.05 * pow(xf, 6) * yf + 0.005 * pow(xf, 6) * yf * yf;
  BOOST_CHECK_CLOSE(rx, ex, 1e-10);
  BOOST_CHECK_CLOSE(ry, ey, 1e-10);
  // Missing row
  BOOST_CHECK_THROW(p.real_to_paraxial(6, x, y, px, py), Exception);
  BOOST_CHECK_THROW(p.paraxial_to_real(6, x, y, rx, ry), Exception);
  AutoDerivative<double> ax(x, 0, 2), ay(y, 1, 2), a1, a2;
  BOOST_CHECK_THROW(p.real_to_paraxial(6, ax, ay, a1, a2), Exception);
  BOOST_CHECK_THROW(p.paraxial_to_real(6, ax, ay, a1, a2), Exception);
  std::ostringstream os;
  os << p;
  BOOST_CHECK(os.str().find("MspiParaxialTransform") != std::string::npos);
  BOOST_CHECK(os.str().find("paraxial1.config") != std::string::npos);
  p.file_name("other");
  BOOST_CHECK_EQUAL(p.file_name(), "other");
}

BOOST_AUTO_TEST_CASE(y_mode)
{
  // paraxial_y_mode of 1 ignores the real Y when going to paraxial
  write_paraxial_config("test_out/paraxial_mode1.config", 1);
  MspiParaxialTransform p("test_out/paraxial_mode1.config");
  double px, py, px2, py2;
  p.real_to_paraxial(5, 0.3, -0.2, px, py);
  p.real_to_paraxial(5, 0.3, 17.0, px2, py2);
  BOOST_CHECK_CLOSE(py, py2, 1e-10);
  BOOST_CHECK_CLOSE(
      py, 0.3 + 0.03 * pow(0.3, 2) + 0.003 * pow(0.3, 4) + 0.0003 * pow(0.3, 6),
      1e-10);
  AutoDerivative<double> a1, a2;
  p.real_to_paraxial(5, AutoDerivative<double>(0.3),
                     AutoDerivative<double>(5.0), a1, a2);
  BOOST_CHECK_CLOSE(a2.value(), py, 1e-10);
  // Mode 0 explicitly is the default
  write_paraxial_config("test_out/paraxial_mode0.config", 0);
  MspiParaxialTransform p0("test_out/paraxial_mode0.config");
  p0.real_to_paraxial(5, 0.3, 17.0, px2, py2);
  BOOST_CHECK(fabs(py2 - py) > 1.0);
}

BOOST_AUTO_TEST_CASE(derivatives)
{
  // The AutoDerivative versions agree in value with the double versions
  // and have derivatives matching finite differences.
  MspiParaxialTransform p(test_data_dir() + "mspi_camera_test.config");
  double x = 0.12, y = -0.05, d = 1e-6;
  AutoDerivative<double> ax(x, 0, 2), ay(y, 1, 2), r1, r2;
  double v1, v2;
  p.paraxial_to_real(32, ax, ay, r1, r2);
  p.paraxial_to_real(32, x, y, v1, v2);
  BOOST_CHECK_CLOSE(r1.value(), v1, 1e-10);
  BOOST_CHECK_CLOSE(r2.value(), v2, 1e-10);
  double vx1, vx2, vy1, vy2, w1, w2;
  p.paraxial_to_real(32, x + d, y, vx1, vx2);
  p.paraxial_to_real(32, x - d, y, w1, w2);
  BOOST_CHECK_CLOSE(r1.gradient()(0), (vx1 - w1) / (2 * d), 1e-4);
  BOOST_CHECK_CLOSE(r2.gradient()(0), (vx2 - w2) / (2 * d), 1e-4);
  p.paraxial_to_real(32, x, y + d, vy1, vy2);
  p.paraxial_to_real(32, x, y - d, w1, w2);
  BOOST_CHECK_CLOSE(r1.gradient()(1), (vy1 - w1) / (2 * d), 1e-4);
  BOOST_CHECK_CLOSE(r2.gradient()(1), (vy2 - w2) / (2 * d), 1e-4);
  // And real to paraxial
  p.real_to_paraxial(32, ax, ay, r1, r2);
  p.real_to_paraxial(32, x, y, v1, v2);
  BOOST_CHECK_CLOSE(r1.value(), v1, 1e-10);
  BOOST_CHECK_CLOSE(r2.value(), v2, 1e-10);
  p.real_to_paraxial(32, x + d, y, vx1, vx2);
  p.real_to_paraxial(32, x - d, y, w1, w2);
  BOOST_CHECK_CLOSE(r1.gradient()(0), (vx1 - w1) / (2 * d), 1e-4);
  BOOST_CHECK_CLOSE(r2.gradient()(0), (vx2 - w2) / (2 * d), 1e-4);
  p.real_to_paraxial(32, x, y + d, vy1, vy2);
  p.real_to_paraxial(32, x, y - d, w1, w2);
  BOOST_CHECK_CLOSE(r1.gradient()(1), (vy1 - w1) / (2 * d), 1e-4);
  BOOST_CHECK_CLOSE(r2.gradient()(1), (vy2 - w2) / (2 * d), 1e-4);
}

BOOST_AUTO_TEST_CASE(bad_config)
{
  // number_band doesn't match the number of rows
  write_paraxial_config("test_out/paraxial_bad1.config", -1, 3);
  BOOST_CHECK_THROW(MspiParaxialTransform("test_out/paraxial_bad1.config"),
                    Exception);
  // Y0 has the wrong number of values
  {
    write_paraxial_config("test_out/paraxial_bad2.config");
    std::ifstream in("test_out/paraxial_bad2.config");
    std::stringstream ss;
    ss << in.rdbuf();
    std::string t = ss.str();
    t.replace(t.find("0.25 -0.5 : Y0"), 14, "0.25 : Y0");
    std::ofstream out("test_out/paraxial_bad2.config");
    out << t;
  }
  BOOST_CHECK_THROW(MspiParaxialTransform("test_out/paraxial_bad2.config"),
                    Exception);
  // Coefficient with the wrong length
  write_paraxial_config("test_out/paraxial1.config");
  {
    std::ifstream in("test_out/paraxial1.config");
    std::stringstream ss;
    ss << in.rdbuf();
    std::string t = ss.str();
    t.replace(t.find("1.0 0.1 0.01 0.001 : a5"), 23, "1.0 0.1 0.01 : a5");
    std::ofstream out("test_out/paraxial_bad3.config");
    out << t;
  }
  BOOST_CHECK_THROW(MspiParaxialTransform("test_out/paraxial_bad3.config"),
                    Exception);
  BOOST_CHECK_THROW(MspiParaxialTransform("test_out/no_such_paraxial.config"),
                    Exception);
}

BOOST_AUTO_TEST_CASE(serialization)
{
  if(!have_serialize_supported())
    return;
  boost::shared_ptr<MspiParaxialTransform> p(
      new MspiParaxialTransform(test_data_dir() + "mspi_camera_test.config"));
  std::string d = serialize_write_string(p);
  if(false)
    std::cerr << d;
  boost::shared_ptr<MspiParaxialTransform> pr =
      serialize_read_string<MspiParaxialTransform>(d);
  double real_x, real_y;
  pr->paraxial_to_real(32, 0.1, -0.2, real_x, real_y);
  BOOST_CHECK_CLOSE(real_x, 1.05852897147680050094e-01, 1e-8);
  BOOST_CHECK_CLOSE(real_y, -1.98878552619107251687e-01, 1e-8);
  double paraxial_x, paraxial_y;
  pr->real_to_paraxial(32, real_x, real_y, paraxial_x, paraxial_y);
  BOOST_CHECK(fabs(paraxial_x - 0.1) < 0.01);
  BOOST_CHECK(fabs(paraxial_y - -0.2) < 0.01);
}

BOOST_AUTO_TEST_SUITE_END()
