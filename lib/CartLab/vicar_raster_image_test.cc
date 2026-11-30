#include "unit_test_support.h"
#include "vicar_raster_image.h"
#include "vicar_lite_file.h"
#include "rpc_fixture.h"
#include "rsm_fixture.h"
#include <filesystem>
#include <memory>
#include <array>
using namespace GeoCal;

BOOST_FIXTURE_TEST_SUITE(vicar_raster_image, GlobalFixture)

BOOST_AUTO_TEST_CASE(basic_test)
{
  if(!VicarFile::vicar_available())
    return;
  std::string fname = test_data_dir() + "vicar.img";
  VicarRasterImage f(fname);
  BOOST_CHECK_EQUAL(f.number_line(), 10);
  BOOST_CHECK_EQUAL(f.number_sample(), 10);
  BOOST_CHECK_EQUAL(f.number_tile_line(), 10);
  BOOST_CHECK_EQUAL(f.number_tile_sample(), 10);

  for(int i = 0; i < 10; ++i)
    for(int j = 0; j < 10; ++j)
      BOOST_CHECK_EQUAL(f(i, j), (i + j));
  BOOST_CHECK(f.has_rpc());
  Rpc rpc = f.rpc();
  ImageCoordinate ic_expect(5729.22, 27561.36);
  Geodetic g(35.8399968, 45.0770183, 1017);
  BOOST_CHECK_EQUAL(rpc.image_coordinate(g), ic_expect);

  BOOST_CHECK(f.has_map_info());
  BOOST_CHECK_EQUAL(f.map_info().number_x_pixel(), 10);
  BOOST_CHECK_EQUAL(f.map_info().number_y_pixel(), 10);
  BOOST_CHECK_CLOSE(f.map_info().ulc_x(), 44.799913294865902, 1e-4);
  BOOST_CHECK_CLOSE(f.map_info().ulc_y(), 35.900027777778142, 1e-4);
}

BOOST_AUTO_TEST_CASE(create)
{
  if(!VicarFile::vicar_available())
    return;
  VicarRasterImage out("test_out/vicar_out.img", "BYTE", 10, 11, 1);
  int val = 0;
  for(int i = 9; i >= 0; --i)
    for(int j = 0; j < 11; ++j, ++val)
      out.write(i, j, val);
  val = 0;
  for(int i = 9; i >= 0; --i)
    for(int j = 0; j < 11; ++j, ++val)
      BOOST_CHECK_EQUAL(out(i, j), val);
  val = 0;
  for(int i = 0; i <= 9; ++i)
    for(int j = 10; j >= 0; --j, ++val)
      out.write(i, j, val);
  val = 0;
  for(int i = 0; i <= 9; ++i)
    for(int j = 10; j >= 0; --j, ++val)
      BOOST_CHECK_EQUAL(out(i, j), val);
}

BOOST_FIXTURE_TEST_CASE(vicar_label, RpcFixture)
{
  if(!VicarFile::vicar_available())
    return;
  // Make our own copy to update, so this test doesn't depend on any other
  // test having created a file.
  std::filesystem::create_directories("test_out");
  std::string fname = "test_out/vicar_copy.img";
  std::filesystem::copy_file(test_data_dir() + "vicar.img", fname,
                             std::filesystem::copy_options::overwrite_existing);
  double ulc_x = 50;
  double ulc_y = 60;
  double x_pixel_res = 0.25;
  double y_pixel_res = -0.50;
  int number_x_pixel = 10;
  int number_y_pixel = 10;
  MapInfo mi(std::shared_ptr<CoordinateConverter>(new GeodeticConverter), ulc_x,
             ulc_y, ulc_x + x_pixel_res * number_x_pixel,
             ulc_y + y_pixel_res * number_y_pixel, number_x_pixel,
             number_y_pixel);
  {
    VicarRasterImage r(fname, 1, VicarFile::UPDATE);
    r.set_rpc(rpc);
    r.set_map_info(mi);
    BOOST_CHECK(r.has_rpc());
    BOOST_CHECK_CLOSE(r.map_info().ulc_x(), ulc_x, 1e-8);
  }
  // Read back from the file, the new rpc and map info should be there
  VicarRasterImage r2(fname);
  BOOST_CHECK(r2.has_rpc());
  BOOST_CHECK(r2.has_map_info());
  Geodetic g(35.8399968, 45.0770183, 1017);
  ImageCoordinate ic1 = rpc.image_coordinate(g);
  ImageCoordinate ic2 = r2.rpc().image_coordinate(g);
  BOOST_CHECK_SMALL(ic1.line - ic2.line, 1e-3);
  BOOST_CHECK_SMALL(ic1.sample - ic2.sample, 1e-3);
  BOOST_CHECK_EQUAL(r2.map_info().number_x_pixel(), number_x_pixel);
  BOOST_CHECK_EQUAL(r2.map_info().number_y_pixel(), number_y_pixel);
  BOOST_CHECK_CLOSE(r2.map_info().ulc_x(), ulc_x, 1e-8);
  BOOST_CHECK_CLOSE(r2.map_info().ulc_y(), ulc_y, 1e-8);
  BOOST_CHECK_CLOSE(r2.map_info().lrc_x(), ulc_x + x_pixel_res * number_x_pixel,
                    1e-8);
  BOOST_CHECK_CLOSE(r2.map_info().lrc_y(), ulc_y + y_pixel_res * number_y_pixel,
                    1e-8);
  // Pixel data is not touched by writing labels
  for(int i = 0; i < 10; ++i)
    for(int j = 0; j < 10; ++j)
      BOOST_CHECK_EQUAL(r2(i, j), i + j);
}

BOOST_FIXTURE_TEST_CASE(vicar_rsm, RsmFixture)
{
  if(!VicarFile::vicar_available())
    return;
  if(!have_serialize_supported())
    return;
  {
    VicarRasterImage out("test_out/vicar_rsm_out.img", "BYTE", 10, 11, 1);
    int val = 0;
    for(int i = 9; i >= 0; --i)
      for(int j = 0; j < 11; ++j, ++val)
        out.write(i, j, val);
    out.set_rsm(rsm, VicarFile::RSM_XML_FILE);
  }
  VicarRasterImage in("test_out/vicar_rsm_out.img");
}

BOOST_FIXTURE_TEST_CASE(vicar_rsm_nitf, RsmFixtureRadian)
{
  // This test depends on having geocal and python scripts installed,
  // it is really a installcheck test rather than a check test. Don't
  // normally run this, but leave in place so we can test this out if
  // desired.
  return;
  if(!VicarFile::vicar_available())
    return;
  if(!have_serialize_supported())
    return;
  {
    VicarRasterImage out("test_out/vicar_rsm_nitf_out.img", "BYTE", 10, 11, 1);
    int val = 0;
    for(int i = 9; i >= 0; --i)
      for(int j = 0; j < 11; ++j, ++val)
        out.write(i, j, val);
    out.set_rsm(rsm, VicarFile::RSM_NITF_FILE);
  }
  VicarRasterImage in("test_out/vicar_rsm_nitf_out.img");
}

BOOST_AUTO_TEST_CASE(vicar_raster_image_point_vs_area)
{
  if(!VicarFile::vicar_available())
    return;
  // Check correct handling of pixel area vs point.

  // These 2 files have the same tiepoint, but in one case this is
  // for area and in the other point. For area, the geotiff (0,0)
  // corresponds to GeoCal (-0.5,-0.5) (since they use a different
  // convention of (0,0) - for geotiff this is the ulc of the first pixel,
  // for geocal this is the cneter of the first pixel). For pixel is
  // point, geotiff and Geocal both have (0,0) as the pixel.
  std::string pixel_is_area = test_data_dir() + "test_pixel_is_area.img";
  std::string pixel_is_point = test_data_dir() + "test_pixel_is_point.img";
  VicarRasterImage fpixel_is_area(pixel_is_area);
  VicarRasterImage fpixel_is_point(pixel_is_point);
  Geodetic ulc(20, 10);
  BOOST_CHECK_CLOSE(
      distance(*fpixel_is_area.ground_coordinate(-0.5, -0.5), ulc), 0, 1e-4);
  BOOST_CHECK_CLOSE(distance(*fpixel_is_point.ground_coordinate(0, 0), ulc), 0,
                    1e-4);
  BOOST_CHECK(fpixel_is_point.map_info().is_point());
  BOOST_CHECK(!fpixel_is_area.map_info().is_point());

  // Check that we can force pixel as point to pixel as area. This is
  // really meant just as a workaround for the SRTM erroneously
  // marking the files as pixel is point when really it is pixel as
  // area, see Srtm class for details.
  VicarRasterImage fpixel_is_point_make_area(pixel_is_point, 1, VicarFile::READ,
                                             100, 4, true);
  BOOST_CHECK_CLOSE(
      distance(*fpixel_is_point_make_area.ground_coordinate(-0.5, -0.5), ulc),
      0, 1e-4);
}

BOOST_AUTO_TEST_CASE(write_pixel_is_point)
{
  // Test data where we have data as point instead of image. Already
  // have test above for reading, this checks that we can write this
  // correctly.
  if(!VicarFile::vicar_available())
    return;
  double ulc_x = 50;
  double ulc_y = 60;
  double x_pixel_res = 0.25;
  double y_pixel_res = -0.50;
  int number_x_pixel = 100;
  int number_y_pixel = 200;
  MapInfo mi(std::shared_ptr<CoordinateConverter>(new GeodeticConverter), ulc_x,
             ulc_y, ulc_x + x_pixel_res * number_x_pixel,
             ulc_y + y_pixel_res * number_y_pixel, number_x_pixel,
             number_y_pixel, true);
  VicarRasterImage d("test_out/vicar_point.img", mi, "HALF");
  int val = 0;
  for(int i = 0; i < d.number_line(); ++i)
    for(int j = 0; j < d.number_sample(); ++j)
      d.write(i, j, ++val);
  d.close();
  VicarFile f2("test_out/vicar_point.img");
  VicarRasterImage d2("test_out/vicar_point.img");
  BOOST_CHECK(d.map_info().is_point());
  BOOST_CHECK(d2.map_info().is_point());
  BOOST_CHECK(
      distance(*d.ground_coordinate(0, 0), *d2.ground_coordinate(0, 0)) < 0.1);
  BOOST_CHECK(distance(*d.ground_coordinate(50, 70),
                       *d2.ground_coordinate(50, 70)) < 0.1);
}

BOOST_AUTO_TEST_CASE(all_types_round_trip)
{
  // Write a file of each type with VicarRasterImage, then read it back
  // through VicarRasterImage and through vicar_open (which uses the
  // memory mapped VicarLiteRasterImage when it can).
  if(!VicarFile::vicar_available())
    return;
  std::filesystem::create_directories("test_out");
  const auto types =
      std::to_array<const char*>({"BYTE", "HALF", "FULL", "REAL", "DOUB"});
  for(std::size_t it = 0; it < 5; ++it)
    for(const char* org : {"BSQ", "BIL"}) {
      std::string t = types[it];
      bool is_float = (it >= 3);
      std::string fname = "test_out/vicar_type_" + t + ".img";
      BOOST_TEST_CONTEXT(t + " " + org)
      {
        {
          VicarRasterImage out(fname, t, 7, 9, 1, org, 3);
          BOOST_CHECK_EQUAL(out.number_line(), 7);
          BOOST_CHECK_EQUAL(out.number_sample(), 9);
          BOOST_CHECK_EQUAL(out.number_band(), 1);
          BOOST_CHECK_EQUAL(out.copy_needs_double(), is_float);
          for(int i = 0; i < 7; ++i)
            for(int j = 0; j < 9; ++j) {
              if(is_float)
                out.write(i, j, i * 10 + j + 0.5);
              else
                out.write(i, j, i * 10 + j);
            }
          out.close();
        }
        VicarRasterImage in(fname, 1, VicarFile::READ, 3, 2);
        BOOST_CHECK_EQUAL(in.number_tile_line(), 3);
        BOOST_CHECK_EQUAL(in.band_id(), 1);
        for(int favor = 0; favor < 2; ++favor) {
          std::shared_ptr<RasterImage> in2 =
              vicar_open(fname, 1, VicarFile::READ, favor, 3, 2);
          // Memory mapped version is the lite class
          BOOST_CHECK_EQUAL(
              std::dynamic_pointer_cast<VicarLiteRasterImage>(in2) != nullptr,
              favor == 1);
          BOOST_CHECK_EQUAL(in2->number_line(), 7);
          for(int i = 0; i < 7; ++i)
            for(int j = 0; j < 9; ++j) {
              if(is_float) {
                BOOST_CHECK_CLOSE(in2->read_double(i, j, 1, 1)(0, 0),
                                  i * 10 + j + 0.5, 1e-8);
                BOOST_CHECK_CLOSE(in.read_double(i, j, 1, 1)(0, 0),
                                  i * 10 + j + 0.5, 1e-8);
              } else {
                BOOST_CHECK_EQUAL((*in2)(i, j), i * 10 + j);
                BOOST_CHECK_EQUAL(in(i, j), i * 10 + j);
              }
            }
        }
      }
    }
  BOOST_CHECK_THROW(vicar_open("test_out/no_such_file.img"), std::exception);
}

BOOST_AUTO_TEST_CASE(multi_band)
{
  // Multiple bands, read through the band_id of VicarRasterImage and
  // through the lite class.
  if(!VicarFile::vicar_available())
    return;
  std::filesystem::create_directories("test_out");
  std::string fname = "test_out/vicar_3band.img";
  std::shared_ptr<VicarFile> f(new VicarFile(fname, 5, 6, 3, "HALF", "BSQ"));
  for(int b = 1; b <= 3; ++b) {
    VicarRasterImage out(f, b, 100, 1);
    for(int i = 0; i < 5; ++i)
      for(int j = 0; j < 6; ++j)
        out.write(i, j, b * 100 + i * 10 + j);
    out.flush();
  }
  f.reset();
  for(int b = 1; b <= 3; ++b) {
    VicarRasterImage in(fname, b);
    VicarLiteRasterImage lite(fname, b);
    BOOST_CHECK_EQUAL(in.band_id(), b);
    BOOST_CHECK_EQUAL(in.number_band(), 3);
    for(int i = 0; i < 5; ++i)
      for(int j = 0; j < 6; ++j) {
        BOOST_CHECK_EQUAL(in(i, j), b * 100 + i * 10 + j);
        BOOST_CHECK_EQUAL(lite(i, j), b * 100 + i * 10 + j);
      }
  }
  BOOST_CHECK_THROW(VicarRasterImage(fname, 4), Exception);
  BOOST_CHECK_THROW(VicarRasterImage(fname, 0), Exception);
}

// Compressed VICAR files can only be written in order (triage #47: the RTL
// gives status -82 otherwise, it isn't a problem with a particular build).
BOOST_AUTO_TEST_CASE(compressed_write)
{
  if(!VicarFile::vicar_available())
    return;
  std::filesystem::create_directories("test_out");
  const int nl = 250, ns = 100;
  blitz::Array<int, 2> d(nl, ns);
  for(int i = 0; i < nl; ++i)
    for(int j = 0; j < ns; ++j)
      d(i, j) = (i * ns + j) % 100;
  for(auto c : {VicarFile::BASIC, VicarFile::BASIC2}) {
    std::string fname = "test_out/vicar_compressed_" +
                        std::to_string(static_cast<int>(c)) + ".img";
    {
      VicarRasterImage f(fname, "HALF", nl, ns, 1, "BSQ", 100, c);
      f.write(0, 0, d(blitz::Range(0, 99), blitz::Range::all()));
      f.write(100, 0, d(blitz::Range(100, 199), blitz::Range::all()));
      f.write(200, 0, d(blitz::Range(200, 249), blitz::Range::all()));
    }
    VicarRasterImage r(fname);
    BOOST_CHECK_EQUAL(r.vicar_file().label<std::string>("COMPRESS"),
                      c == VicarFile::BASIC ? "BASIC" : "BASIC2");
    for(int i = 0; i < nl; i += 17)
      for(int j = 0; j < ns; j += 13)
        BOOST_CHECK_EQUAL(r(i, j), d(i, j));
  }
  // Out of order fails with RTL status -82
  VicarRasterImage f("test_out/vicar_compressed_bad.img", "HALF", nl, ns, 1,
                     "BSQ", 100, VicarFile::BASIC);
  BOOST_CHECK_THROW(
      f.write(200, 0, d(blitz::Range(200, 249), blitz::Range::all())),
      Exception);
}

BOOST_AUTO_TEST_CASE(failures)
{
  if(!VicarFile::vicar_available())
    return;
  BOOST_CHECK_THROW(VicarRasterImage("test_out/does_not_exist.img"),
                    VicarException);
  BOOST_CHECK_THROW(VicarFile("test_out/does_not_exist.img"), VicarException);
  BOOST_CHECK_THROW(
      VicarRasterImage("test_out/vicar_bad.img", "NOTATYPE", 4, 4),
      std::exception);
  BOOST_CHECK_THROW(
      VicarRasterImage("test_out/vicar_bip.img", "BYTE", 4, 4, 2, "BIP"),
      Exception);
}

BOOST_AUTO_TEST_CASE(refused_write)
{
  // Finding 74: a write refused for the access is refused before the
  // tile is changed, so the destructor has nothing to write (it used to
  // write it again, and the exception leaving the destructor aborted).
  if(!VicarFile::vicar_available())
    return;
  {
    VicarRasterImage f("test_out/vicar_refused.img", "BYTE", 10, 10);
    f.write(0, 0, 1);
    f.close();
  }
  for(auto acc : {VicarFile::UPDATE, VicarFile::READ}) {
    {
      VicarRasterImage f("test_out/vicar_refused.img", 1, acc);
      BOOST_CHECK_THROW(f.write(0, 0, 5), Exception);
      BOOST_CHECK_THROW(f.write(0, 0, 5.0), Exception);
      BOOST_CHECK_EQUAL(f(0, 0), 1);
    }
    VicarRasterImage f("test_out/vicar_refused.img");
    BOOST_CHECK_EQUAL(f(0, 0), 1);
  }
}

BOOST_AUTO_TEST_CASE(close_fails)
{
  // Finding 83: when closing the file fails (here every write fails, as
  // with a full disk: the file is /dev/full), the error is raised and the
  // file counts as closed, so the destructor doesn't close it again (that
  // crashed the VICAR library).
  if(!VicarFile::vicar_available() || !std::filesystem::exists("/dev/full"))
    return;
  std::filesystem::remove("test_out/vicar_full.img");
  std::filesystem::create_symlink("/dev/full", "test_out/vicar_full.img");
  {
    VicarRasterImage f("test_out/vicar_full.img", "BYTE", 10, 10);
    BOOST_CHECK_THROW(
        {
          f.write(0, 0, 5);
          f.close();
        },
        Exception);
    // Closed, so these raise rather than call the VICAR library
    BOOST_CHECK_NO_THROW(f.close());
    BOOST_CHECK_THROW(f.vicar_file().reopen_file(), Exception);
  }
}

BOOST_AUTO_TEST_CASE(glas_gfm_xml)
{
  // GLAS/GFM is stored in a detached file. We use the xml form because
  // the NITF version needs the python scripts installed.
  if(!VicarFile::vicar_available() || !have_serialize_supported())
    return;
  std::filesystem::create_directories("test_out");
  RsmFixture fix;
  // The fixture's igc has an image the size of the whole scene, too big to
  // write out. Use one with a small image.
  std::shared_ptr<ImageGroundConnection> small_igc =
      std::make_shared<RpcImageGroundConnection>(
          fix.rpc, std::make_shared<SimpleDem>(),
          std::make_shared<MemoryRasterImage>(10, 10, 0));
  {
    VicarRasterImage out("test_out/vicar_glas.img", "BYTE", 4, 4);
    BOOST_CHECK(!out.has_igc_glas_gfm());
    out.set_igc_glas_gfm(small_igc, VicarFile::GLAS_GFM_XML_FILE);
    out.close();
  }
  VicarRasterImage in("test_out/vicar_glas.img");
  BOOST_CHECK(in.has_igc_glas_gfm());
  BOOST_CHECK(!in.has_rsm());
  Geodetic g(35.8399968, 45.0770183, 1017);
  ImageCoordinate ic1 = small_igc->image_coordinate(g);
  ImageCoordinate ic2 = in.igc_glas_gfm()->image_coordinate(g);
  BOOST_CHECK_SMALL(ic1.line - ic2.line, 1e-6);
  BOOST_CHECK_SMALL(ic1.sample - ic2.sample, 1e-6);
  // A separate file for the RSM
  {
    VicarRasterImage out("test_out/vicar_rsm2.img", "BYTE", 4, 4);
    out.set_rsm(fix.rsm, VicarFile::RSM_XML_FILE);
    out.close();
  }
  VicarRasterImage in2("test_out/vicar_rsm2.img");
  BOOST_CHECK(in2.has_rsm());
  BOOST_CHECK(!in2.has_igc_glas_gfm());
  BOOST_CHECK_THROW(in2.igc_glas_gfm(), Exception);
  ImageCoordinate ic3, ic4;
  bool s1, s2;
  fix.rsm->image_coordinate(g, ic3, s1);
  in2.rsm()->image_coordinate(g, ic4, s2);
  BOOST_CHECK(s1 && s2);
  BOOST_CHECK_SMALL(ic3.line - ic4.line, 1e-6);
  BOOST_CHECK_SMALL(ic3.sample - ic4.sample, 1e-6);
  // Both RSM and GLAS/GFM on the same file (GLAS/GFM used to write the same
  // file name as the RSM, so the second replaced the first)
  // (XML only, NITF needs the installed boost_nitf_rsm; the file names
  // are chosen the same way.)
  {
    {
      VicarRasterImage out("test_out/vicar_both.img", "BYTE", 4, 4);
      out.set_rsm(fix.rsm, VicarFile::RSM_XML_FILE);
      out.set_igc_glas_gfm(small_igc, VicarFile::GLAS_GFM_XML_FILE);
      out.close();
    }
    VicarRasterImage in3("test_out/vicar_both.img");
    BOOST_CHECK(in3.has_rsm());
    BOOST_CHECK(in3.has_igc_glas_gfm());
    ImageCoordinate ic5, ic6;
    bool s3;
    in3.rsm()->image_coordinate(g, ic5, s3);
    BOOST_CHECK(s3);
    BOOST_CHECK_SMALL(ic3.line - ic5.line, 1e-6);
    ic6 = in3.igc_glas_gfm()->image_coordinate(g);
    BOOST_CHECK_SMALL(ic1.line - ic6.line, 1e-3);
    BOOST_CHECK_SMALL(ic1.sample - ic6.sample, 1e-3);
  }
}

BOOST_AUTO_TEST_CASE(serialization)
{
  if(!have_serialize_supported())
    return;
  if(!VicarFile::vicar_available())
    return;
  std::string fname = test_data_dir() + "vicar.img";
  std::shared_ptr<VicarRasterImage> f =
      std::make_shared<VicarRasterImage>(fname);
  std::string d = serialize_write_string(f);
  if(false)
    // Can dump to screen, if we want to see the text
    std::cerr << d;
  std::shared_ptr<VicarRasterImage> fr =
      serialize_read_string<VicarRasterImage>(d);
  BOOST_CHECK_EQUAL(fr->number_line(), 10);
  BOOST_CHECK_EQUAL(fr->number_sample(), 10);
  BOOST_CHECK_EQUAL(fr->number_tile_line(), 10);
  BOOST_CHECK_EQUAL(fr->number_tile_sample(), 10);
}

BOOST_AUTO_TEST_SUITE_END()
