#include "unit_test_support.h"
#include "gdal_raster_image.h"
#include "rpc_fixture.h"
#include "locale_number.h"
#include "vicar_lite_file.h"
#include "vicar_raster_image.h"
#include <clocale>
#include <cstdio>
#include <cstdlib>
#include <filesystem>

using namespace GeoCal;

namespace {
//-----------------------------------------------------------------------
/// Switch the process to a locale with a decimal comma (de_DE) while
/// this object exists. A python script that calls locale.setlocale, or
/// a GUI toolkit, does the same to a program using GeoCal.
///
/// Most build machines don't have such a locale installed, so we build
/// one in the test's directory with localedef and point LOCPATH at it.
/// If that doesn't work (no localedef, or no de_DE source) ok() is
/// false and the test is skipped.
//-----------------------------------------------------------------------

class CommaLocale {
public:
  CommaLocale()
  {
    std::filesystem::create_directories("test_out/locale");
    std::string dir =
        std::filesystem::absolute("test_out/locale").lexically_normal();
    std::string cmd =
        "localedef -i de_DE -f UTF-8 " + dir + "/de_DE.UTF-8 > /dev/null 2>&1";
    // localedef returns 1 for warnings, with the locale written.
    // NOLINTNEXTLINE(bugprone-command-processor)
    [[maybe_unused]] int status = std::system(cmd.c_str());
    setenv("LOCPATH", dir.c_str(), 1);
    if(!std::setlocale(LC_ALL, "de_DE.UTF-8"))
      return;
    char buf[20];
    std::snprintf(buf, sizeof(buf), "%.1f", 1.5);
    ok_ = (std::string(buf) == "1,5");
  }
  CommaLocale(const CommaLocale&) = delete;
  CommaLocale& operator=(const CommaLocale&) = delete;
  ~CommaLocale()
  {
    std::setlocale(LC_ALL, "C");
    unsetenv("LOCPATH");
  }
  bool ok() const { return ok_; }
private:
  bool ok_ = false;
};
} // namespace

BOOST_FIXTURE_TEST_SUITE(locale_number, RpcFixture)

BOOST_AUTO_TEST_CASE(parse)
{
  CommaLocale loc;
  if(!loc.ok()) {
    BOOST_TEST_MESSAGE("Skipping: couldn't set up a decimal comma locale");
    return;
  }
  BOOST_CHECK_EQUAL(c_strtod("1.5"), 1.5);
  BOOST_CHECK_EQUAL(c_strtod("  -2.5E+01 "), -25.0);
  BOOST_CHECK_EQUAL(c_strtod("+3.25,4"), 3.25);
  BOOST_CHECK_EQUAL(c_strtod("abc"), 0.0);
  BOOST_CHECK_EQUAL(c_format(1.5, 'g', 12), "1.5");
  BOOST_CHECK_EQUAL(c_format(-25.0, 'e', 16), "-2.5000000000000000e+01");
}

BOOST_AUTO_TEST_CASE(gdal_rpc)
{
  CommaLocale loc;
  if(!loc.ok()) {
    BOOST_TEST_MESSAGE("Skipping: couldn't set up a decimal comma locale");
    return;
  }
  std::string fname = "test_out/locale_rpc.tif";
  {
    GdalRasterImage f(fname, "gtiff", 10, 10, 1, GdalRasterImage::Byte);
    f.set_rpc(rpc);
  }
  Rpc r = GdalRasterImage(fname).rpc();
  BOOST_CHECK_CLOSE(r.latitude_offset, rpc.latitude_offset, 1e-10);
  BOOST_CHECK_CLOSE(r.latitude_scale, rpc.latitude_scale, 1e-10);
  for(std::size_t i = 0; i < 20; ++i) {
    BOOST_CHECK_CLOSE(r.line_numerator[i], rpc.line_numerator[i], 1e-10);
    BOOST_CHECK_CLOSE(r.sample_denominator[i], rpc.sample_denominator[i],
                      1e-10);
  }
}

BOOST_AUTO_TEST_CASE(vicar_rpc_and_map_info)
{
  if(!VicarFile::vicar_available())
    return;
  CommaLocale loc;
  if(!loc.ok()) {
    BOOST_TEST_MESSAGE("Skipping: couldn't set up a decimal comma locale");
    return;
  }
  std::string fname = "test_out/locale_vicar.img";
  MapInfo mi(boost::make_shared<GeodeticConverter>(), 50.5, 60.25, 53.0, 55.25,
             10, 10);
  {
    VicarRasterImage f(fname, mi, "BYTE");
    f.set_rpc(rpc);
  }
  VicarRasterImage f2(fname);
  BOOST_REQUIRE(f2.has_map_info());
  BOOST_CHECK_CLOSE(f2.map_info().ulc_x(), 50.5, 1e-10);
  BOOST_CHECK_CLOSE(f2.map_info().ulc_y(), 60.25, 1e-10);
  BOOST_CHECK_CLOSE(f2.map_info().lrc_x(), 53.0, 1e-10);
  Rpc r = f2.rpc();
  BOOST_CHECK_CLOSE(r.latitude_offset, rpc.latitude_offset, 1e-10);
  BOOST_CHECK_CLOSE(r.latitude_scale, rpc.latitude_scale, 1e-10);
  BOOST_CHECK_CLOSE(r.line_numerator[1], rpc.line_numerator[1], 1e-10);
  Rpc r2 = VicarLiteRasterImage(fname).rpc();
  BOOST_CHECK_CLOSE(r2.latitude_offset, rpc.latitude_offset, 1e-10);
  BOOST_CHECK_CLOSE(r2.latitude_scale, rpc.latitude_scale, 1e-10);
  BOOST_CHECK_CLOSE(r2.line_numerator[1], rpc.line_numerator[1], 1e-10);
}

BOOST_AUTO_TEST_SUITE_END()
