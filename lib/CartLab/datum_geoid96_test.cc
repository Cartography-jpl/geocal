#include "unit_test_support.h"
#include "geodetic.h"
#include "datum_geoid96.h"
#include "ecr.h"
#include <filesystem>
#include <atomic>
#include <thread>
#include <vector>
#include <memory>
using namespace GeoCal;

BOOST_FIXTURE_TEST_SUITE(datum_geoid96, GlobalFixture)

BOOST_AUTO_TEST_CASE(basic_test)
{
  if(!VicarFile::vicar_available())
    return;
  try {
    DatumGeoid96 d;
    // We compare this the geoid calculation found at
    // http://earth-info.nga.mil/nga-bin/gandg-bin/intpt.cgi
    BOOST_CHECK_CLOSE(d.undulation(Geodetic(34.2, -118.03)), -33.3435, 1e-4);
  } catch(const Exception&) {
    BOOST_WARN_MESSAGE(false, "Skipping DatumGeoid96 test, data wasn't found");
    // Don't worry if we can't find the data.
  }
}

namespace {
// Make a small synthetic version of the EGM96 file: whole globe,
// 1 degree pixels, values are 100 * undulation so heights are bilinear.
// undulation(lat, lon) = 0.01 * (2 * lat + 4 * lon), which is an integer
// at the pixel centers. Longitude in the file runs from 0 to 360.
std::string make_geoid_file(bool Compress = false)
{
  std::filesystem::create_directories("test_out");
  std::string fname = Compress ? "test_out/synthetic_geoid_compressed.hlf"
                               : "test_out/synthetic_geoid.hlf";
  MapInfo mi(std::make_shared<GeodeticConverter>(), 0, 90, 360, -90, 360, 180);
  VicarRasterImage out(fname, mi, "HALF", 1, "BSQ", 100,
                       Compress ? VicarFile::BASIC : VicarFile::NONE);
  // Whole lines in order (a compressed file must be written that way).
  blitz::Array<int, 2> line(1, 360);
  for(int i = 0; i < 180; ++i) {
    for(int j = 0; j < 360; ++j) {
      double lat = 90 - (i + 0.5);
      double lon = j + 0.5;
      line(0, j) = static_cast<int>(round(2 * lat + 4 * lon));
    }
    out.write(i, 0, line);
  }
  out.close();
  return fname;
}
}

BOOST_AUTO_TEST_CASE(synthetic_file)
{
  if(!VicarFile::vicar_available())
    return;
  std::string fname = make_geoid_file();
  DatumGeoid96 d(fname);
  BOOST_CHECK_EQUAL(d.file_name(), fname);
  // Pixel values are integers (the real file has units of cm, so scaled
  // by 0.01), so bilinear interpolation is exact between pixel centers.
  // Point lat=30.25, lon=100.75: value = 60.5 + 403 = 463.5 -> 4.635
  BOOST_CHECK_CLOSE(d.undulation(Geodetic(30.25, 100.75)), 0.01 * 463.5, 1e-6);
  // The GroundCoordinate version agrees
  Ecr e(Geodetic(30.25, 100.75, 0));
  BOOST_CHECK_CLOSE(d.undulation(e), d.undulation(Geodetic(30.25, 100.75)),
                    1e-8);
  // Before the first sample (just past the dateline) the samples wrap:
  // lon 0.2 is 0.3 of the way from the last sample (lon 359.5) to the
  // first (lon 0.5) (Phase 11 finding 48). The synthetic values jump
  // there; the real geoid doesn't.
  BOOST_CHECK_CLOSE(
      d.undulation(Geodetic(30.5, 0.2)),
      0.01 * (0.3 * (2 * 30.5 + 4 * 359.5) + 0.7 * (2 * 30.5 + 4 * 0.5)), 1e-4);
  std::ostringstream os;
  os << d;
  BOOST_CHECK(os.str().contains("Geoid 96 Datum"));
  BOOST_CHECK(os.str().contains(fname));
  BOOST_CHECK_THROW(DatumGeoid96("test_out/no_such_geoid.hlf"), VicarException);
  // No file name and no environment variable
  char* old = getenv("AFIDS_VDEV_DATA");
  std::string saved = old ? old : "";
  unsetenv("AFIDS_VDEV_DATA");
  BOOST_CHECK_THROW(DatumGeoid96(), Exception);
  if(old)
    setenv("AFIDS_VDEV_DATA", saved.c_str(), 1);
  if(have_serialize_supported()) {
    std::shared_ptr<Datum> dp(new DatumGeoid96(fname));
    std::shared_ptr<Datum> dr =
        serialize_read_string<Datum>(serialize_write_string(dp));
    BOOST_CHECK_CLOSE(dr->undulation(Geodetic(30.25, 100.75)), 0.01 * 463.5,
                      1e-6);
  }
}

BOOST_AUTO_TEST_CASE(datum_dateline)
{
  // Don't normally run, since we might not have the data available
  return;
  if(!VicarFile::vicar_available())
    return;
  DatumGeoid96 d;
  // Point we found that triggered an error in earlier version of
  // DatumGeoid96.
  Ecr pt(-5221153.4541370645, -2243.3630535693374, -3651177.4652836625);
  std::cerr << d.undulation(pt);
}

BOOST_AUTO_TEST_CASE(serialization)
{
  if(!VicarFile::vicar_available())
    return;
  if(!have_serialize_supported())
    return;

  std::shared_ptr<Datum> datum;
  try {
    datum = std::make_shared<DatumGeoid96>();
  } catch(const Exception&) {
    // Don't worry if we can't find the data.
  }
  if(!datum)
    return;
  std::string d = serialize_write_string(datum);
  if(false)
    std::cerr << d;
  std::shared_ptr<Datum> datumr = serialize_read_string<Datum>(d);

  BOOST_CHECK_CLOSE(datumr->undulation(Geodetic(34.2, -118.03)), -33.3435,
                    1e-4);
}

// Undulation read straight from the file with the VICAR RTL, as
// DatumGeoid96 did before it read through VicarLiteRasterImage.
double rtl_undulation(const VicarRasterImage& Img, const Geodetic& Gc)
{
  ImageCoordinate ic = Img.coordinate(Gc);
  if(ic.sample < 0)
    ic.sample = 0;
  if(ic.sample >= Img.number_sample() - 1)
    ic.sample = Img.number_sample() - 1 - 0.01;
  return Img.interpolate(ic) * 0.01;
}

BOOST_AUTO_TEST_CASE(thread_safety)
{
  if(!VicarFile::vicar_available())
    return;
  // The uncompressed file is read with VicarLiteRasterImage: thread safe.
  auto d = std::make_shared<DatumGeoid96>(make_geoid_file());
  BOOST_CHECK(d->thread_safety() == ThreadSafety::THREAD_SAFE);
  check_thread_safety_members(d);
  // A compressed one falls back to VicarRasterImage, with the same values,
  // and isn't thread safe.
  std::string cname = make_geoid_file(true);
  auto dc = std::make_shared<DatumGeoid96>(cname);
  BOOST_CHECK(dc->thread_safety() == ThreadSafety::NOT_THREAD_SAFE);
  BOOST_CHECK(dc->thread_unsafe_reason().contains("VicarRasterImage"));
  BOOST_CHECK_EQUAL(dc->file_name(), cname);
  // (Positive longitudes only: for a negative longitude the
  // two map infos differ, see below.)
  for(int ilat = 0; -89 + 7.3 * ilat < 90; ++ilat)
    for(int ilon = 0; 0.7 + 5.3 * ilon < 179.5; ++ilon)
      BOOST_CHECK_EQUAL(
          dc->undulation(Geodetic(-89 + 7.3 * ilat, 0.7 + 5.3 * ilon)),
          d->undulation(Geodetic(-89 + 7.3 * ilat, 0.7 + 5.3 * ilon)));
  // VicarLiteRasterImage reads a file whose longitudes run 0 to 360 with a
  // Geodetic360Converter, so a negative longitude wraps around (the
  // VicarRasterImage map info clamps it to the first sample). The real
  // EGM96 file runs -180 to 180, where they agree (real_file_same_as_rtl).
  // lon -100.75 is 259.25: value 2 * 30.25 + 4 * 259.25 = 1097.5.
  BOOST_CHECK_CLOSE(d->undulation(Geodetic(30.25, -100.75)), 0.01 * 1097.5,
                    1e-6);
  // Undulation from several threads at once gives the serial answer.
  std::vector<Geodetic> pts;
  std::vector<double> expect;
  for(int ilat = 0; -89 + 3.1 * ilat < 90; ++ilat)
    for(int ilon = 0; -179.9 + 4.7 * ilon < 180; ++ilon) {
      pts.emplace_back(-89 + 3.1 * ilat, -179.9 + 4.7 * ilon);
      expect.push_back(d->undulation(pts.back()));
    }
  std::atomic<int> bad{0};
  ThreadErrors errs;
  std::vector<std::thread> threads;
  threads.reserve(4);
  for(int t = 0; t < 4; ++t)
    threads.emplace_back(errs.wrap([&, t] {
      for(int rep = 0; rep < 3; ++rep)
        for(std::size_t k = 0; k < pts.size(); ++k) {
          std::size_t i = (k + 17 * static_cast<std::size_t>(t)) % pts.size();
          if(d->undulation(pts[i]) != expect[i])
            ++bad;
        }
    }));
  for(auto& th : threads)
    th.join();
  errs.rethrow();
  BOOST_CHECK_EQUAL(bad.load(), 0);
}

BOOST_AUTO_TEST_CASE(real_file_same_as_rtl)
{
  // With the real EGM96 file (if we have it): the values through
  // VicarLiteRasterImage are those VicarRasterImage gives.
  if(!VicarFile::vicar_available())
    return;
  std::shared_ptr<DatumGeoid96> d;
  try {
    d = std::make_shared<DatumGeoid96>();
  } catch(const Exception&) {
    return;
  }
  BOOST_CHECK(d->thread_safety() == ThreadSafety::THREAD_SAFE);
  VicarRasterImage img(d->file_name());
  for(int ilat = 0; -89.9 + 1.37 * ilat < 90; ++ilat)
    for(int ilon = 0; -179.97 + 2.11 * ilon < 180; ++ilon)
      BOOST_CHECK_EQUAL(
          d->undulation(Geodetic(-89.9 + 1.37 * ilat, -179.97 + 2.11 * ilon)),
          rtl_undulation(img,
                         Geodetic(-89.9 + 1.37 * ilat, -179.97 + 2.11 * ilon)));
}

BOOST_AUTO_TEST_CASE(date_line_and_poles)
{
  // Phase 11 findings 48 and 133
  if(!VicarFile::vicar_available())
    return;
  try {
    DatumGeoid96 d;
    for(double lat : {34.2, 0.0}) {
      double u = d.undulation(Geodetic(lat, 180.0));
      BOOST_CHECK_CLOSE(d.undulation(Geodetic(lat, -180.0)), u, 1e-8);
      BOOST_CHECK(std::abs(d.undulation(Geodetic(lat, 179.99)) - u) < 0.03);
      BOOST_CHECK(std::abs(d.undulation(Geodetic(lat, -179.99)) - u) < 0.03);
    }
    BOOST_CHECK(std::abs(d.undulation(Geodetic(90, 10)) - 13.61) < 0.3);
    BOOST_CHECK(std::abs(d.undulation(Geodetic(-90, 10)) + 29.53) < 0.3);
    // P16 E4: each pole is one value, whatever the longitude (the south
    // pole varied by 0.11 m), and the value near the pole goes to it
    for(double lat : {90.0, -90.0}) {
      double u = d.undulation(Geodetic(lat, 0));
      for(int i = 0; i <= 48; ++i)
        BOOST_CHECK_CLOSE(d.undulation(Geodetic(lat, -180 + 7.5 * i)), u,
                          1e-10);
    }
    BOOST_CHECK(std::abs(d.undulation(Geodetic(-89.999, 100)) -
                         d.undulation(Geodetic(-90, 0))) < 0.01);
  } catch(const Exception&) {
    BOOST_WARN_MESSAGE(false, "Skipping DatumGeoid96 test, data wasn't found");
  }
}

BOOST_AUTO_TEST_SUITE_END()
