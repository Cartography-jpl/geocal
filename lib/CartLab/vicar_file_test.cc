#include "unit_test_support.h"
#include "vicar_file.h"
#include "vicar_tiled_file.h"
#include "vicar_raster_image.h"
#include "vicar_argument.h"
#include "ibis_file.h"
#include "vicar_lite_file.h"
#include "rpc_fixture.h"
#include "geocal_gdal.h"
#include "simple_dem.h"
#include <filesystem>
#include <fstream>
#include <iterator>
#include <iostream>
#include <memory>
#include <array>
using namespace GeoCal;

// All the VICAR tests that use the PDF file parsing need to be done
// here, because we can only initialize the VICAR interface once.

// Structure to initialize everything before each test. Ensures
// zvzinit which initializes the PDF parsing only gets called once.

struct VicarFixture : public GlobalFixture {
  std::string fname, fname2, fname3, fname4, fname6, fname7, fname8;
  static std::shared_ptr<VicarArgument> va;
  VicarFixture()
  {
    if(!VicarFile::vicar_available())
      return;
    fname = test_data_dir() + "vicar.img";
    fname2 = test_data_dir() + "rpc.ntf";
    fname3 = "test_out/vicar_write.img";
    fname4 = "test_out/vicar_write2.img";
    fname6 = "test_out/vicar_write3.img";
    fname7 = "test_out/vicar_write4.img";
    fname8 = "test_out/vicar_write5.img";

    if(va)
      return;
    std::string t = "INP=" + fname + "," + fname;
    std::string t2 = "OUT=" + fname3;
    // VICAR reads the program's PDF file, <argv[0]>.pdf. Use the one in
    // the source tree, since each test case runs in its own directory.
    std::string prog = test_data_dir() + "../lib/dummy";
    std::array<char*, 9> argv{};
    argv[0] = const_cast<char*>(prog.c_str());
    argv[1] = const_cast<char*>(t.c_str());
    argv[2] = const_cast<char*>(t2.c_str());
    argv[3] = const_cast<char*>("STR=test1");
    argv[4] = const_cast<char*>("STRV=test2,test3,test4");
    argv[5] = const_cast<char*>("RL=1.23456789011");
    argv[6] = const_cast<char*>("RLV=1.1,2.2,3.3");
    argv[7] = const_cast<char*>("IN=10");
    argv[8] = const_cast<char*>("INV=11,12,13");
    va = std::make_shared<VicarArgument>(9, argv.data());
  }
};

std::shared_ptr<VicarArgument> VicarFixture::va;

BOOST_FIXTURE_TEST_SUITE(vicar, VicarFixture)

BOOST_AUTO_TEST_CASE(vicar_argument)
{
  if(!VicarFile::vicar_available()) {
    BOOST_WARN_MESSAGE(
        false, "Not configured to use VICAR library, so skipping Vicar tests.");
    return;
  }
  std::string tp;
  int count;
  va->type("STR", tp, count);
  BOOST_CHECK_EQUAL(tp, std::string("STRING"));
  BOOST_CHECK_EQUAL(count, 1);
  va->type("STRV", tp, count);
  BOOST_CHECK_EQUAL(tp, std::string("STRING"));
  BOOST_CHECK_EQUAL(count, 3);
  va->type("RL", tp, count);
  BOOST_CHECK_EQUAL(tp, std::string("REAL"));
  BOOST_CHECK_EQUAL(count, 1);
  va->type("RLV", tp, count);
  BOOST_CHECK_EQUAL(tp, std::string("REAL"));
  BOOST_CHECK_EQUAL(count, 3);
  va->type("IN", tp, count);
  BOOST_CHECK_EQUAL(tp, std::string("INT"));
  BOOST_CHECK_EQUAL(count, 1);
  va->type("INV", tp, count);
  BOOST_CHECK_EQUAL(tp, std::string("INT"));
  BOOST_CHECK_EQUAL(count, 3);
  BOOST_CHECK_EQUAL(va->arg<std::string>("STR"), std::string("test1"));
  BOOST_CHECK_EQUAL(va->arg<std::vector<std::string>>("STRV")[0],
                    std::string("test2"));
  BOOST_CHECK_EQUAL(va->arg<std::vector<std::string>>("STRV")[1],
                    std::string("test3"));
  BOOST_CHECK_EQUAL(va->arg<std::vector<std::string>>("STRV")[2],
                    std::string("test4"));
  BOOST_CHECK_CLOSE(va->arg<double>("RL"), 1.23456789011, 1e-12);
  BOOST_CHECK_CLOSE(va->arg<std::vector<double>>("RLV")[0], 1.1, 1e-4);
  BOOST_CHECK_CLOSE(va->arg<std::vector<double>>("RLV")[1], 2.2, 1e-4);
  BOOST_CHECK_CLOSE(va->arg<std::vector<double>>("RLV")[2], 3.3, 1e-4);
  BOOST_CHECK_EQUAL(va->arg<int>("IN"), 10);
  BOOST_CHECK_EQUAL(va->arg<std::vector<int>>("INV")[0], 11);
  BOOST_CHECK_EQUAL(va->arg<std::vector<int>>("INV")[1], 12);
  BOOST_CHECK_EQUAL(va->arg<std::vector<int>>("INV")[2], 13);
}

BOOST_AUTO_TEST_CASE(vicar_file)
{
  if(!VicarFile::vicar_available())
    return;
  VicarFile f(fname);
  VicarFile f2(2);
  BOOST_CHECK_EQUAL(f.file_name(), fname);
  BOOST_CHECK_EQUAL(f2.file_name(), "INP Instance: 2");
  BOOST_CHECK(f.unit() != -1);
  BOOST_CHECK(f2.unit() != -1);
  BOOST_CHECK_EQUAL(f.label<int>("NL"), 10);
  BOOST_CHECK_EQUAL(f2.label<int>("NL"), 10);
  std::vector<int> nl_expect;
  nl_expect.push_back(10);
  BOOST_CHECK(f.label<std::vector<int>>("NL") == nl_expect);
  BOOST_CHECK_CLOSE(static_cast<double>(f.label<float>("BINC")), 1.0, 1e-4);
  BOOST_CHECK_CLOSE(
      static_cast<double>(f.label<std::vector<float>>("BINC").front()), 1.0,
      1e-4);
  BOOST_CHECK_EQUAL(f.label<std::string>("USER"), "pkim");
  BOOST_CHECK_EQUAL(f.label<std::vector<std::string>>("USER").front(), "pkim");
  BOOST_CHECK(f2.label<std::vector<int>>("NL") == nl_expect);
  BOOST_CHECK_CLOSE(static_cast<double>(f2.label<float>("BINC")), 1.0, 1e-4);
  BOOST_CHECK_CLOSE(
      static_cast<double>(f2.label<std::vector<float>>("BINC").front()), 1.0,
      1e-4);
  BOOST_CHECK_EQUAL(f2.label<std::string>("USER"), "pkim");
  BOOST_CHECK_EQUAL(f2.label<std::vector<std::string>>("USER").front(), "pkim");
  BOOST_CHECK(VicarFile::is_vicar_file(fname));
  BOOST_CHECK(!VicarFile::is_vicar_file(fname2));

  { // This will close the file by calling
    // the destructor
    VicarFile f3(1, 10, 20);
    VicarFile f4(fname4, 4, 5, "HALF");
    VicarFile f6(fname6, 4, 5, 3, "HALF");
    VicarFile f7(fname7, 4, 5, 3, "HALF", "BIL");
    // BIP doesn't currently work. We'll fix this is we ever need it
    //    VicarFile f8(fname8, 4, 5, 3, "HALF", "BIP");
  }
  VicarFile f3(fname3);
  VicarFile f4(fname4);
  VicarFile f6(fname6);
  VicarFile f7(fname7);
  //  VicarFile f8(fname8);
  BOOST_CHECK_EQUAL(f3.label<int>("NL"), 10);
  BOOST_CHECK_EQUAL(f3.label<int>("NS"), 20);
  BOOST_CHECK_EQUAL(f3.label<std::string>("FORMAT"), "BYTE");
  BOOST_CHECK_EQUAL(f4.label<int>("NL"), 4);
  BOOST_CHECK_EQUAL(f4.label<int>("NS"), 5);
  BOOST_CHECK_EQUAL(f4.label<int>("NB"), 1);
  BOOST_CHECK_EQUAL(f4.number_line(), 4);
  BOOST_CHECK_EQUAL(f4.number_sample(), 5);
  BOOST_CHECK_EQUAL(f4.number_band(), 1);
  BOOST_CHECK_EQUAL(f4.label<std::string>("FORMAT"), "HALF");
  BOOST_CHECK_EQUAL(f6.label<int>("NL"), 4);
  BOOST_CHECK_EQUAL(f6.label<int>("NS"), 5);
  BOOST_CHECK_EQUAL(f6.label<int>("NB"), 3);
  BOOST_CHECK_EQUAL(f6.label<std::string>("ORG"), "BSQ");
  BOOST_CHECK_EQUAL(f6.number_line(), 4);
  BOOST_CHECK_EQUAL(f6.number_sample(), 5);
  BOOST_CHECK_EQUAL(f6.number_band(), 3);
  BOOST_CHECK_EQUAL(f6.label<std::string>("FORMAT"), "HALF");
  BOOST_CHECK_EQUAL(f7.label<int>("NL"), 4);
  BOOST_CHECK_EQUAL(f7.label<int>("NS"), 5);
  BOOST_CHECK_EQUAL(f7.label<int>("NB"), 3);
  BOOST_CHECK_EQUAL(f7.label<std::string>("ORG"), "BIL");
  BOOST_CHECK_EQUAL(f7.number_line(), 4);
  BOOST_CHECK_EQUAL(f7.number_sample(), 5);
  BOOST_CHECK_EQUAL(f7.number_band(), 3);
  BOOST_CHECK_EQUAL(f7.label<std::string>("FORMAT"), "HALF");
  // BOOST_CHECK_EQUAL(f8.label<int>("NL"), 4);
  // BOOST_CHECK_EQUAL(f8.label<int>("NS"), 5);
  // BOOST_CHECK_EQUAL(f8.label<int>("NB"), 3);
  // BOOST_CHECK_EQUAL(f8.label<std::string>("ORG"), "BIP");
  // BOOST_CHECK_EQUAL(f8.number_line(), 4);
  // BOOST_CHECK_EQUAL(f8.number_sample(), 5);
  // BOOST_CHECK_EQUAL(f8.number_band(), 3);
  // BOOST_CHECK_EQUAL(f8.label<std::string>("FORMAT"), "HALF");
}

BOOST_AUTO_TEST_CASE(label_set_get)
{
  // Write every kind of label, with and without a property, and read back
  // after closing and reopening the file.
  if(!VicarFile::vicar_available())
    return;
  std::filesystem::create_directories("test_out");
  std::string f = "test_out/vicar_labels.img";
  {
    VicarFile out(f, 4, 5, "HALF");
    out.label_set("MYINT", 42);
    out.label_set("MYREAL", 1.5f);
    out.label_set("MYDOUB", 2.25);
    out.label_set("MYSTR", "hello world");
    out.label_set("PINT", 43, "MYPROP");
    out.label_set("PREAL", 2.5f, "MYPROP");
    out.label_set("PSTR", "prop string", "MYPROP");
    out.label_set("PDOUB", 3.125, "MYPROP");
    // Setting again replaces the value
    out.label_set("MYINT", 44);
    out.label_set("PINT", 45, "MYPROP");
    out.label_set("TOBEDELETED", 1);
    out.label_set("PTOBEDELETED", 1, "MYPROP");
    out.label_delete("TOBEDELETED");
    out.label_delete("PTOBEDELETED", "MYPROP");
    // Deleting something that isn't there is not an error
    out.label_delete("NOT_THERE");
    out.label_delete("NOT_THERE", "MYPROP");
    out.label_delete("NOT_THERE", "NOT_A_PROPERTY");
    // The label list of a file open for write is kept up to date (it used
    // to only be updated when the file was reopened)
    BOOST_CHECK(out.has_label("MYINT"));
    BOOST_CHECK(out.has_label("PDOUB", "MYPROP"));
    BOOST_CHECK(!out.has_label("TOBEDELETED"));
    BOOST_CHECK(!out.has_label("PTOBEDELETED", "MYPROP"));
    BOOST_CHECK_EQUAL(out.property().count("MYPROP"), 1u);
    BOOST_CHECK(out.label_type().at("MYDOUB") == VicarFile::VICAR_REAL);
    BOOST_CHECK(out.label_type().at("MYSTR") == VicarFile::VICAR_STRING);
  }
  VicarFile in(f);
  BOOST_CHECK_EQUAL(in.label<int>("MYINT"), 44);
  BOOST_CHECK_CLOSE(in.label<float>("MYREAL"), 1.5f, 1e-6);
  // VICAR reports labels written as double as REAL. They can be read as
  // float or (at full precision) as double.
  BOOST_CHECK_CLOSE(in.label<float>("MYDOUB"), 2.25f, 1e-6);
  BOOST_CHECK_EQUAL(in.label<double>("MYDOUB"), 2.25);
  BOOST_CHECK_EQUAL(in.label<double>("PDOUB", "MYPROP"), 3.125);
  BOOST_CHECK_EQUAL(in.label<std::vector<double>>("MYDOUB").size(), 1u);
  BOOST_CHECK_EQUAL(in.label<double>("MYREAL"), 1.5);
  BOOST_CHECK_EQUAL(in.label<std::string>("MYSTR"), "hello world");
  BOOST_CHECK_EQUAL(in.label_string("MYSTR"), "hello world");
  BOOST_CHECK_EQUAL(in.label<int>("PINT", "MYPROP"), 45);
  BOOST_CHECK_CLOSE(in.label<float>("PREAL", "MYPROP"), 2.5f, 1e-6);
  BOOST_CHECK_EQUAL(in.label<std::string>("PSTR", "MYPROP"), "prop string");
  BOOST_CHECK(in.has_label("MYINT"));
  BOOST_CHECK(in.has_label("PINT", "MYPROP"));
  BOOST_CHECK(in.has_label("MYPROP PINT"));
  BOOST_CHECK(!in.has_label("PINT"));
  BOOST_CHECK(!in.has_label("TOBEDELETED"));
  BOOST_CHECK(!in.has_label("PTOBEDELETED", "MYPROP"));
  BOOST_CHECK_EQUAL(in.property().count("MYPROP"), 1u);
  BOOST_CHECK(in.label_type().at("MYINT") == VicarFile::VICAR_INT);
  BOOST_CHECK(in.label_type().at("MYREAL") == VicarFile::VICAR_REAL);
  BOOST_CHECK(in.label_type().at("MYSTR") == VicarFile::VICAR_STRING);
  BOOST_CHECK_EQUAL(in.label_nelement().at("MYINT"), 1);
  BOOST_CHECK_EQUAL(in.label<std::vector<int>>("MYINT").size(), 1u);
  BOOST_CHECK_EQUAL(in.label<std::vector<std::string>>("MYSTR").size(), 1u);
  // Wrong type or missing label
  BOOST_CHECK_THROW(in.label<int>("MYSTR"), Exception);
  BOOST_CHECK_THROW(in.label<std::string>("MYINT"), Exception);
  BOOST_CHECK_THROW(in.label<float>("MYINT"), Exception);
  BOOST_CHECK_THROW(in.label<int>("NOT_THERE"), Exception);
  BOOST_CHECK_THROW(in.label<std::string>("NOT_THERE"), Exception);
  BOOST_CHECK_THROW(in.label<std::vector<int>>("NOT_THERE"), Exception);
  BOOST_CHECK_THROW(in.label<int>("PINT"), Exception);
  // No map or rpc information
  BOOST_CHECK(!in.has_map_info());
  BOOST_CHECK(!in.has_rpc());
  BOOST_CHECK(!in.has_rsm());
  BOOST_CHECK(!in.has_igc_glas_gfm());
  BOOST_CHECK_THROW(in.map_info(), Exception);
}

// A double label keeps its precision (label<double> used to always throw,
// since VICAR reports double labels as REAL)
BOOST_AUTO_TEST_CASE(double_label_precision)
{
  if(!VicarFile::vicar_available())
    return;
  std::filesystem::create_directories("test_out");
  std::string f = "test_out/vicar_double_label.img";
  {
    VicarFile out(f, 3, 4, "BYTE");
    out.label_set("DLAB", 1.234567890123);
    out.label_set("DLAB", 1.234567890123, "GEOTIFF");
  }
  VicarFile in(f);
  BOOST_CHECK_CLOSE(in.label<double>("DLAB"), 1.234567890123, 1e-12);
  BOOST_CHECK_CLOSE(in.label<double>("DLAB", "GEOTIFF"), 1.234567890123, 1e-12);
  BOOST_CHECK_THROW(in.label<double>("NOT_THERE"), Exception);
}

BOOST_AUTO_TEST_CASE(label_set_double_property)
{
  // A double label stored in a property (compare MYDOUB in label_set_get).
  // This used to store the double with the format "REAL", giving a garbage
  // value.
  if(!VicarFile::vicar_available())
    return;
  std::filesystem::create_directories("test_out");
  std::string f = "test_out/vicar_labels_pdoub.img";
  {
    VicarFile out(f, 4, 5, "HALF");
    out.label_set("PDOUB", 3.125, "MYPROP");
  }
  VicarFile in(f);
  BOOST_CHECK_CLOSE(in.label<float>("PDOUB", "MYPROP"), 3.125f, 1e-6);
}

BOOST_AUTO_TEST_CASE(update_labels)
{
  // Open an existing file for update, change a label and reopen
  if(!VicarFile::vicar_available())
    return;
  std::filesystem::create_directories("test_out");
  std::string f = "test_out/vicar_update_labels.img";
  {
    VicarFile out(f, 4, 5, "BYTE");
  }
  {
    VicarFile u(f, VicarFile::UPDATE);
    BOOST_CHECK(u.access() == VicarFile::UPDATE);
    u.label_set("NEWLABEL", 7);
    u.close();
    // Closing twice is fine
    u.close();
  }
  VicarFile in(f);
  BOOST_CHECK(in.access() == VicarFile::READ);
  BOOST_CHECK_EQUAL(in.label<int>("NEWLABEL"), 7);
  BOOST_CHECK_EQUAL(in.number_line(), 4);
  BOOST_CHECK(in.type() == VicarFile::VICAR_BYTE);
  std::ostringstream os;
  os << in;
  BOOST_CHECK(os.str().contains("Number sample: 5"));
}

BOOST_AUTO_TEST_CASE(types)
{
  if(!VicarFile::vicar_available())
    return;
  std::filesystem::create_directories("test_out");
  const auto t =
      std::to_array<const char*>({"BYTE", "HALF", "FULL", "REAL", "DOUB"});
  auto e = std::to_array<VicarFile::data_type>(
      {VicarFile::VICAR_BYTE, VicarFile::VICAR_HALF, VicarFile::VICAR_FULL,
       VicarFile::VICAR_FLOAT, VicarFile::VICAR_DOUBLE});
  for(std::size_t i = 0; i < 5; ++i) {
    std::string fn = std::string("test_out/vicar_type_") + t[i] + "_f.img";
    {
      VicarFile out(fn, 3, 4, t[i]);
    }
    VicarFile in(fn);
    BOOST_CHECK(in.type() == e[i]);
    BOOST_CHECK_EQUAL(in.label<std::string>("FORMAT"), t[i]);
  }
  BOOST_CHECK_THROW(VicarFile("test_out/vicar_badtype.img", 3, 4, "NOTATYPE"),
                    std::exception);
  BOOST_CHECK_THROW(VicarFile("test_out/vicar_nofile_xx.img"), VicarException);
  BOOST_CHECK_THROW(VicarFile("test_out/vicar_bip.img", 3, 4, 2, "BYTE", "BIP"),
                    Exception);
}

BOOST_AUTO_TEST_CASE(map_info_round_trip)
{
  if(!VicarFile::vicar_available())
    return;
  std::filesystem::create_directories("test_out");
  MapInfo mi(std::shared_ptr<CoordinateConverter>(new GeodeticConverter), 50,
             60, 52.5, 55, 10, 20);
  std::string f = "test_out/vicar_mi_rt.img";
  {
    VicarFile out(f, 20, 10, "BYTE");
    BOOST_CHECK(!out.has_map_info());
    out.map_info(mi);
    BOOST_CHECK(out.has_map_info());
  }
  VicarFile in(f);
  BOOST_CHECK(in.has_map_info());
  MapInfo mi2 = in.map_info();
  BOOST_CHECK_EQUAL(mi2.number_x_pixel(), 10);
  BOOST_CHECK_EQUAL(mi2.number_y_pixel(), 20);
  BOOST_CHECK_CLOSE(mi2.ulc_x(), 50, 1e-8);
  BOOST_CHECK_CLOSE(mi2.ulc_y(), 60, 1e-8);
  BOOST_CHECK_CLOSE(mi2.lrc_x(), 52.5, 1e-8);
  BOOST_CHECK_CLOSE(mi2.lrc_y(), 55, 1e-8);
  // The lite reader sees the same thing
  VicarLiteFile lite(f);
  MapInfo mi3 = lite.map_info();
  BOOST_CHECK_CLOSE(mi3.ulc_x(), 50, 1e-8);
  BOOST_CHECK_CLOSE(mi3.lrc_y(), 55, 1e-8);
}

// The map is read again after a GEOTIFF label is set or deleted
// (finding 181: the cached map was kept)
BOOST_AUTO_TEST_CASE(map_info_after_label_change)
{
  if(!VicarFile::vicar_available())
    return;
  std::filesystem::create_directories("test_out");
  MapInfo mi(std::shared_ptr<CoordinateConverter>(new GeodeticConverter), 10,
             11, 10.1, 10.9, 10, 10);
  std::string f = "test_out/vicar_mi_label.img";
  {
    VicarFile out(f, 10, 10, "BYTE");
    out.map_info(mi);
  }
  VicarFile vf(f, VicarFile::UPDATE);
  BOOST_CHECK_CLOSE(vf.map_info().resolution_x(), mi.resolution_x(), 1e-8);
  vf.label_set("MODELPIXELSCALETAG", "(0.02,0.02,0.0)", "GEOTIFF");
  // The same tie point, pixels of 0.02 degree
  MapInfo mi2(std::shared_ptr<CoordinateConverter>(new GeodeticConverter), 10,
              11, 10.2, 10.8, 10, 10);
  BOOST_CHECK_CLOSE(vf.map_info().resolution_x(), mi2.resolution_x(), 1e-6);
  for(const char* k : {"MODELPIXELSCALETAG", "MODELTIEPOINTTAG"})
    vf.label_delete(k, "GEOTIFF");
  BOOST_CHECK(!vf.has_map_info());
  BOOST_CHECK_THROW(vf.map_info(), Exception);
}

BOOST_AUTO_TEST_CASE(rpc_round_trip)
{
  if(!VicarFile::vicar_available())
    return;
  std::filesystem::create_directories("test_out");
  RpcFixture fix;
  std::string f = "test_out/vicar_rpc_rt.img";
  {
    VicarFile out(f, 20, 10, "BYTE");
    BOOST_CHECK(!out.has_rpc());
    out.rpc(fix.rpc);
  }
  VicarFile in(f);
  BOOST_CHECK(in.has_rpc());
  Rpc r = in.rpc();
  BOOST_CHECK(r.rpc_type == Rpc::RPC_B);
  Geodetic g(35.8399968, 45.0770183, 1017);
  ImageCoordinate ic1 = fix.rpc.image_coordinate(g);
  ImageCoordinate ic2 = r.image_coordinate(g);
  BOOST_CHECK_SMALL(ic1.line - ic2.line, 1e-3);
  BOOST_CHECK_SMALL(ic1.sample - ic2.sample, 1e-3);
  // The lite reader reads the same labels
  VicarLiteFile lite(f);
  Rpc r2 = lite.rpc();
  ImageCoordinate ic3 = r2.image_coordinate(g);
  BOOST_CHECK_SMALL(ic3.line - ic2.line, 1e-6);
  BOOST_CHECK_SMALL(ic3.sample - ic2.sample, 1e-6);
  // Offsets and scales are written at full precision (they used to be
  // written with 4 digits after the decimal point)
  BOOST_CHECK_EQUAL(r.latitude_scale, fix.rpc.latitude_scale);
  BOOST_CHECK_EQUAL(r.longitude_offset, fix.rpc.longitude_offset);
  BOOST_CHECK_EQUAL(r.line_offset, fix.rpc.line_offset);
  Rpc rs = fix.rpc;
  rs.latitude_scale = 0.0123456;
  {
    VicarFile out(f, 20, 10, "BYTE");
    out.rpc(rs);
  }
  BOOST_CHECK_EQUAL(VicarFile(f).rpc().latitude_scale, 0.0123456);
  // RPC_A and Mars naif code
  Rpc ra = fix.rpc;
  ra.rpc_type = Rpc::RPC_A;
  ra.naif_code(499);
  {
    VicarFile out(f, 20, 10, "BYTE");
    out.rpc(ra);
  }
  VicarFile in2(f);
  BOOST_CHECK(in2.rpc().rpc_type == Rpc::RPC_A);
  BOOST_CHECK_EQUAL(in2.rpc().naif_code(), 499);
  // Reading the rpc of a file that doesn't have one
  {
    VicarFile out(f, 20, 10, "BYTE");
  }
  VicarFile in3(f);
  BOOST_CHECK_THROW(in3.rpc(), Exception);
}

BOOST_AUTO_TEST_CASE(rpc_nitf_corners)
{
  // Bug hunt finding 122: VicarFile writes the NITF corners at the outer
  // corners of the image, as gdal_rpc does and as afids has them.
  if(!VicarFile::vicar_available())
    return;
  std::filesystem::create_directories("test_out");
  RpcFixture fix;
  const int nl = 20, ns = 10;
  std::string f = "test_out/vicar_rpc_corner.img";
  {
    VicarFile out(f, nl, ns, "BYTE");
    out.rpc(fix.rpc);
  }
  VicarFile in(f);
  BOOST_REQUIRE_EQUAL(in.number_line(), nl);
  BOOST_REQUIRE_EQUAL(in.number_sample(), ns);
  GDALDriver* mem = GetGDALDriverManager()->GetDriverByName("MEM");
  auto ds = gdal_dataset_ptr(mem->Create("", ns, nl, 1, GDT_Byte, nullptr));
  gdal_rpc(*ds, fix.rpc);
  SimpleDem d(fix.rpc.height_offset);
  auto corners = std::to_array<ImageCoordinate>(
      {ImageCoordinate(-0.5, -0.5), ImageCoordinate(-0.5, ns - 0.5),
       ImageCoordinate(nl - 0.5, ns - 0.5), ImageCoordinate(nl - 0.5, -0.5)});
  for(int i = 0; i < 4; ++i) {
    std::shared_ptr<GroundCoordinate> g =
        fix.rpc.ground_coordinate(corners[static_cast<std::size_t>(i)], d);
    std::string n = std::to_string(i + 1);
    double lat =
        std::stod(in.label<std::string>("NITF_CORNERLAT" + n, "GEOTIFF"));
    double lon =
        std::stod(in.label<std::string>("NITF_CORNERLON" + n, "GEOTIFF"));
    BOOST_CHECK_SMALL(lat - g->latitude(), 1e-12);
    BOOST_CHECK_SMALL(lon - g->longitude(), 1e-12);
    BOOST_CHECK_SMALL(
        lat - gdal_metadata<double>(*ds, "NITF_CORNERLAT" + n, ""), 1e-12);
    BOOST_CHECK_SMALL(
        lon - gdal_metadata<double>(*ds, "NITF_CORNERLON" + n, ""), 1e-12);
  }
}

BOOST_AUTO_TEST_CASE(compression_and_errors)
{
  if(!VicarFile::vicar_available())
    return;
  std::filesystem::create_directories("test_out");
  // Each of the creation constructors with each compression type. The
  // file doesn't have to be filled in to be reopened.
  const auto ctypes =
      std::to_array<std::pair<VicarFile::compression, std::string>>(
          {{VicarFile::NONE, "NONE"},
           {VicarFile::BASIC, "BASIC"},
           {VicarFile::BASIC2, "BASIC2"}});
  for(const auto& c : ctypes) {
    std::string fa = "test_out/vicar_comp_a_" + c.second + ".img";
    std::string fb = "test_out/vicar_comp_b_" + c.second + ".img";
    {
      VicarFile a(fa, 6, 7, "HALF", c.first);
      VicarFile b(fb, 6, 7, 2, "HALF", "BSQ", c.first);
    }
    VicarFile ra(fa);
    BOOST_CHECK_EQUAL(ra.number_line(), 6);
    BOOST_CHECK_EQUAL(ra.number_sample(), 7);
    BOOST_CHECK_EQUAL(ra.label<std::string>("FORMAT"), "HALF");
    VicarFile rb(fb);
    BOOST_CHECK_EQUAL(rb.number_band(), 2);
    if(c.first == VicarFile::NONE) {
      BOOST_CHECK(!ra.has_label("COMPRESS") ||
                  ra.label<std::string>("COMPRESS") == "NONE");
    } else {
      BOOST_CHECK_EQUAL(ra.label<std::string>("COMPRESS"), c.second);
      BOOST_CHECK_EQUAL(rb.label<std::string>("COMPRESS"), c.second);
    }
  }
  // The RTL crashes writing compressed REAL or DOUB, so we refuse them
  for(std::string type : {"REAL", "DOUB"}) {
    BOOST_CHECK_THROW(
        VicarFile("test_out/vicar_comp_real.img", 6, 7, type, VicarFile::BASIC),
        Exception);
    BOOST_CHECK_THROW(VicarFile("test_out/vicar_comp_real.img", 6, 7, 1, type,
                                "BSQ", VicarFile::BASIC2),
                      Exception);
  }
  // Bad compression type
  BOOST_CHECK_THROW(VicarFile("test_out/vicar_comp_bad.img", 6, 7, "HALF",
                              static_cast<VicarFile::compression>(7)),
                    Exception);
  BOOST_CHECK_THROW(VicarFile("test_out/vicar_comp_bad.img", 6, 7, 2, "HALF",
                              "BSQ", static_cast<VicarFile::compression>(7)),
                    Exception);
  // BIP is not supported
  BOOST_CHECK_THROW(VicarFile("test_out/vicar_bip.img", 4, 5, 3, "HALF", "BIP"),
                    Exception);
  // Missing file
  BOOST_CHECK_THROW(VicarFile("test_out/no_such_vicar_file.img"), Exception);
  // Not a VICAR file
  BOOST_CHECK(!VicarFile::is_vicar_file("test_out/no_such_vicar_file.img"));
}

// Finding 79: a label whose RECSIZE isn't NBB plus NS pixels made zvread
// write past geocal's line buffer. It is refused on open, naming the file
// and RECSIZE.
BOOST_AUTO_TEST_CASE(recsize_against_ns)
{
  if(!VicarFile::vicar_available())
    return;
  {
    VicarFile f("test_out/recsize.img", 10, 10, "HALF");
  }
  std::string raw;
  {
    std::ifstream in("test_out/recsize.img", std::ios::binary);
    raw.assign(std::istreambuf_iterator<char>(in),
               std::istreambuf_iterator<char>());
  }
  BOOST_REQUIRE(raw.contains("RECSIZE=20 "));
  // The file as written opens
  BOOST_CHECK_EQUAL(VicarFile("test_out/recsize.img").number_sample(), 10);
  for(const std::string v : {"RECSIZE=50 ", "RECSIZE=22 ", "RECSIZE=10 "}) {
    std::string bad = raw;
    bad.replace(bad.find("RECSIZE=20 "), 11, v);
    {
      std::ofstream out("test_out/recsize_bad.img", std::ios::binary);
      out << bad;
    }
    try {
      VicarFile f("test_out/recsize_bad.img");
      BOOST_ERROR("Should have thrown for " + v);
    } catch(const Exception& e) {
      std::string msg = e.what();
      BOOST_CHECK_MESSAGE(
          msg.contains("RECSIZE") && msg.contains("recsize_bad.img"), msg);
    }
  }
}

// P16 S30, S31: a failed open leaked the VICAR unit (and IBIS's
// handle), so after a few thousand failures zvunit refused every file
BOOST_AUTO_TEST_CASE(failed_open_frees_unit)
{
  if(!VicarFile::vicar_available())
    return;
  {
    std::ofstream out("test_out/not_vicar.img");
    for(int i = 0; i < 5; ++i)
      out << "LBLSIZE=100 not really a vicar label\n";
  }
  {
    VicarFile f("test_out/not_ibis.img", 3, 4, "BYTE");
  }
  // The RTL allows 1000 active units and 1000 IBIS handles. (An IBIS open
  // of a file that isn't VICAR at all leaks an IBIS handle inside the RTL,
  // which geocal can't free, so the IBIS loop uses a VICAR image that
  // isn't IBIS.)
  int nfail = 0;
  for(int i = 0; i < 1500; ++i) {
    try {
      VicarFile f("test_out/not_vicar.img");
    } catch(const Exception&) {
      ++nfail;
    }
    try {
      IbisFile f("test_out/not_ibis.img");
    } catch(const Exception&) {
      ++nfail;
    }
  }
  BOOST_CHECK_EQUAL(nfail, 3000);
  // A new file can still be made and opened
  {
    VicarFile f("test_out/after_failures.img", 3, 4, "BYTE");
  }
  BOOST_CHECK_EQUAL(VicarFile("test_out/after_failures.img").number_line(), 3);
  std::vector<std::string> fmt = {"FULL"};
  IbisFile fi("test_out/after_failures_ibis.img", 2, fmt);
  BOOST_CHECK_EQUAL(fi.number_row(), 2);
}

BOOST_AUTO_TEST_CASE(ibis_file_create)
{
  if(!VicarFile::vicar_available())
    return;
  std::vector<std::string> fmt(5);
  fmt[0] = "BYTE";
  fmt[1] = "HALF";
  fmt[2] = "FULL";
  fmt[3] = "REAL";
  fmt[4] = "DOUB";
  IbisFile f("test_out/ibis.img", 10, fmt);
  BOOST_CHECK_EQUAL(f.column_data_type(0), IbisFile::VICAR_BYTE);
  BOOST_CHECK_EQUAL(f.column_data_type(1), IbisFile::VICAR_HALF);
  BOOST_CHECK_EQUAL(f.column_data_type(2), IbisFile::VICAR_FULL);
  BOOST_CHECK_EQUAL(f.column_data_type(3), IbisFile::VICAR_FLOAT);
  BOOST_CHECK_EQUAL(f.column_data_type(4), IbisFile::VICAR_DOUBLE);
  f.column<VicarByte>(0).data[0] = '\1';
  f.column<VicarHalf>(1).data[2] = static_cast<VicarHalf>(2);
  f.column<VicarFull>(2).data[4] = static_cast<VicarFull>(3);
  f.column<VicarFloat>(3).data[6] = static_cast<VicarFloat>(4.0);
  f.column<VicarDouble>(4).data[8] = 5.0;
  f.flush();
  IbisFile f2("test_out/ibis.img");
  BOOST_CHECK_EQUAL(f2.number_row(), 10);
  BOOST_CHECK_EQUAL(f2.number_col(), 5);
  BOOST_CHECK_EQUAL(f2.column_data_type(0), IbisFile::VICAR_BYTE);
  BOOST_CHECK_EQUAL(f2.column_data_type(1), IbisFile::VICAR_HALF);
  BOOST_CHECK_EQUAL(f2.column_data_type(2), IbisFile::VICAR_FULL);
  BOOST_CHECK_EQUAL(f2.column_data_type(3), IbisFile::VICAR_FLOAT);
  BOOST_CHECK_EQUAL(f2.column_data_type(4), IbisFile::VICAR_DOUBLE);
  BOOST_CHECK_EQUAL(f2.column<VicarByte>(0).data[0], '\1');
  BOOST_CHECK_EQUAL(f2.column<VicarHalf>(1).data[2], static_cast<VicarHalf>(2));
  BOOST_CHECK_EQUAL(f2.column<VicarFull>(2).data[4], static_cast<VicarFull>(3));
  BOOST_CHECK_CLOSE(f.column<VicarFloat>(3).data[6],
                    static_cast<VicarFloat>(4.0), 1e-4);
  BOOST_CHECK_CLOSE(f.column<VicarDouble>(4).data[8], 5.0, 1e-4);
}

BOOST_AUTO_TEST_CASE(serialization_vicar_file)
{
  if(!have_serialize_supported())
    return;
  if(!VicarFile::vicar_available())
    return;
  std::shared_ptr<VicarFile> f = std::make_shared<VicarFile>(fname);
  std::string d = serialize_write_string(f);
  if(false)
    // Can dump to screen, if we want to see the text
    std::cerr << d;
  std::shared_ptr<VicarFile> fr = serialize_read_string<VicarFile>(d);
  BOOST_CHECK_EQUAL(fr->file_name(), fname);
}

BOOST_AUTO_TEST_SUITE_END()
