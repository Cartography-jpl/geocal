#include "unit_test_support.h"
#include "vicar_dem.h"
#include "vicar_raster_image.h"
#include <boost/filesystem.hpp>
#include <boost/make_shared.hpp>

using namespace GeoCal;

BOOST_FIXTURE_TEST_SUITE(vicar_dem, GlobalFixture)

BOOST_AUTO_TEST_CASE(basic_test)
{
  if(!VicarFile::vicar_available())
    return;
  std::string fname = test_data_dir() + "vicar.img";
  VicarDem d(fname);
  Geodetic g1(35.9, 44.800, 100);
  BOOST_CHECK_CLOSE(d.height_reference_surface(g1), 1.0, 1e-4);
}

BOOST_AUTO_TEST_CASE(all_types)
{
  // Dem from a synthetic file of each data type. The height is a
  // bilinear function of line and sample, so interpolation is exact.
  if(!VicarFile::vicar_available())
    return;
  boost::filesystem::create_directories("test_out");
  // Pixel (line, sample) has center at lon = 10 + 0.5 * (s + 0.5),
  // lat = 20 - 0.5 * (l + 0.5). Height = 3 * l + 2 * s + 10
  MapInfo mi(boost::make_shared<GeodeticConverter>(), 10, 20, 15, 15, 10, 10);
  for(const char* t : {"BYTE", "HALF", "FULL", "REAL", "DOUB"}) {
    std::string fname = std::string("test_out/vicar_dem_") + t + ".img";
    {
      VicarRasterImage out(fname, mi, t);
      for(int i = 0; i < 10; ++i)
        for(int j = 0; j < 10; ++j)
          out.write(i, j, 3 * i + 2 * j + 10);
      out.close();
    }
    BOOST_TEST_CONTEXT(t)
    {
      VicarDem d(fname, true, 4, 2);
      BOOST_CHECK_EQUAL(d.vicar_file().number_line(), 10);
      BOOST_CHECK(d.vicar_file_ptr());
      // At a pixel center, we get the pixel value
      Geodetic g1(20 - 0.5 * 3.5, 10 + 0.5 * 2.5, 0);
      BOOST_CHECK_CLOSE(d.height_reference_surface(g1), 3 * 3 + 2 * 2 + 10,
                        1e-6);
      // Midway between four pixels is the bilinear value: the average
      // of a linear function is the function at the center
      Geodetic g2(20 - 0.5 * 5.0, 10 + 0.5 * 4.0, 0);
      BOOST_CHECK_CLOSE(d.height_reference_surface(g2), 3 * 4.5 + 2 * 3.5 + 10,
                        1e-6);
      // Outside the Dem is an error when asked for
      BOOST_CHECK_THROW(d.height_reference_surface(Geodetic(30, 10)),
                        Exception);
      std::ostringstream os;
      os << d;
      BOOST_CHECK(os.str().find("Vicar Dem") != std::string::npos);
      BOOST_CHECK(os.str().find("Outside Dem is error: 1") !=
                  std::string::npos);
    }
    // And returns 0 if not
    VicarDem d2(fname);
    BOOST_CHECK_SMALL(d2.height_reference_surface(Geodetic(30, 10)), 1e-8);
  }
  BOOST_CHECK_THROW(VicarDem("test_out/does_not_exist.img"), VicarException);
}

BOOST_AUTO_TEST_CASE(serialization)
{
  if(!have_serialize_supported())
    return;
  if(!VicarFile::vicar_available())
    return;
  std::string fname = test_data_dir() + "vicar.img";
  boost::shared_ptr<VicarDem> f(new VicarDem(fname));
  std::string d = serialize_write_string(f);
  if(false)
    // Can dump to screen, if we want to see the text
    std::cerr << d;
  boost::shared_ptr<VicarDem> fr = serialize_read_string<VicarDem>(d);
  Geodetic g1(35.9, 44.800, 100);
  BOOST_CHECK_CLOSE(fr->height_reference_surface(g1), 1.0, 1e-4);
}

BOOST_AUTO_TEST_SUITE_END()
