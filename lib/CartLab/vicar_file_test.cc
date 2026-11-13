#include "unit_test_support.h"
#include "vicar_file.h"
#include "rpc_fixture.h"
#include "image_ground_connection.h"
#include "vicar_tiled_file.h"
#include "vicar_raster_image.h"
#include "vicar_argument.h"
#include "ibis_file.h"
#include <boost/foreach.hpp>
#include <iostream>

using namespace GeoCal;

// All the VICAR tests that use the PDF file parsing need to be done
// here, because we can only initialize the VICAR interface once.

// Structure to initialize everything before each test. Ensures
// zvzinit which initializes the PDF parsing only gets called once.

struct VicarFixture : public GlobalFixture {
  std::string fname, fname2, fname3, fname4, fname5, fname6, fname7, fname8;
  static boost::shared_ptr<VicarArgument> va;
  VicarFixture()
  {
    if(!VicarFile::vicar_available())
      return;
    fname = test_data_dir() + "vicar.img";
    fname2 = test_data_dir() + "rpc.ntf";
    fname3 = "test_out/vicar_write.img";
    fname4 = "test_out/vicar_write2.img";
    fname5 = "test_data/vicar_copy.img";
    fname6 = "test_out/vicar_write3.img";
    fname7 = "test_out/vicar_write4.img";
    fname8 = "test_out/vicar_write5.img";
    
    if(va)
      return;
    std::string t = "INP=" + fname + "," + fname;
    std::string t2 = "OUT=" + fname3;
    std::string str = "STR=test1";
    char* argv[9];
    argv[0] = const_cast<char*>("dummy");
    argv[1] = const_cast<char*>(t.c_str());
    argv[2] = const_cast<char*>(t2.c_str());
    argv[3] = const_cast<char*>("STR=test1");
    argv[4] = const_cast<char*>("STRV=test2,test3,test4");
    argv[5] = const_cast<char*>("RL=1.23456789011");
    argv[6] = const_cast<char*>("RLV=1.1,2.2,3.3");
    argv[7] = const_cast<char*>("IN=10");
    argv[8] = const_cast<char*>("INV=11,12,13");
    va.reset(new VicarArgument(9, argv));
  }
};

boost::shared_ptr<VicarArgument> VicarFixture::va;

BOOST_FIXTURE_TEST_SUITE(vicar, VicarFixture)


BOOST_AUTO_TEST_CASE(vicar_argument)
{
  if(!VicarFile::vicar_available()) {
    BOOST_WARN_MESSAGE(false, "Not configured to use VICAR library, so skipping Vicar tests.");
    return;
  }
  std::string tp;
  int count;
  va->type("STR", tp, count);
  BOOST_CHECK_EQUAL(tp, std::string("STRING"));
  BOOST_CHECK_EQUAL(count,1);
  va->type("STRV", tp, count);
  BOOST_CHECK_EQUAL(tp, std::string("STRING"));
  BOOST_CHECK_EQUAL(count,3);
  va->type("RL", tp, count);
  BOOST_CHECK_EQUAL(tp, std::string("REAL"));
  BOOST_CHECK_EQUAL(count,1);
  va->type("RLV", tp, count);
  BOOST_CHECK_EQUAL(tp, std::string("REAL"));
  BOOST_CHECK_EQUAL(count,3);
  va->type("IN", tp, count);
  BOOST_CHECK_EQUAL(tp, std::string("INT"));
  BOOST_CHECK_EQUAL(count,1);
  va->type("INV", tp, count);
  BOOST_CHECK_EQUAL(tp, std::string("INT"));
  BOOST_CHECK_EQUAL(count,3);
  BOOST_CHECK_EQUAL(va->arg<std::string>("STR"), 
		    std::string("test1"));
  BOOST_CHECK_EQUAL(va->arg<std::vector<std::string> >("STRV")[0], 
		    std::string("test2"));
  BOOST_CHECK_EQUAL(va->arg<std::vector<std::string> >("STRV")[1], 
		    std::string("test3"));
  BOOST_CHECK_EQUAL(va->arg<std::vector<std::string> >("STRV")[2], 
		    std::string("test4"));
  BOOST_CHECK_CLOSE(va->arg<double>("RL"), 1.23456789011, 1e-12);
  BOOST_CHECK_CLOSE(va->arg<std::vector<double> >("RLV")[0], 
		    1.1, 1e-4);
  BOOST_CHECK_CLOSE(va->arg<std::vector<double> >("RLV")[1], 
		    2.2, 1e-4);
  BOOST_CHECK_CLOSE(va->arg<std::vector<double> >("RLV")[2], 
		    3.3, 1e-4);
  BOOST_CHECK_EQUAL(va->arg<int>("IN"), 10);
  BOOST_CHECK_EQUAL(va->arg<std::vector<int> >("INV")[0], 11);
  BOOST_CHECK_EQUAL(va->arg<std::vector<int> >("INV")[1], 12);
  BOOST_CHECK_EQUAL(va->arg<std::vector<int> >("INV")[2], 13);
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
  BOOST_CHECK(f.label<std::vector<int> >("NL") == nl_expect);
  BOOST_CHECK_CLOSE((double) f.label<float>("BINC"), 1.0, 1e-4);
  BOOST_CHECK_CLOSE((double) f.label<std::vector<float> >("BINC").front(), 
		    1.0, 1e-4);
  BOOST_CHECK_EQUAL(f.label<std::string>("USER"), "pkim");
  BOOST_CHECK_EQUAL(f.label<std::vector<std::string> >("USER").front(), 
		    "pkim");
  BOOST_CHECK(f2.label<std::vector<int> >("NL") == nl_expect);
  BOOST_CHECK_CLOSE((double) f2.label<float>("BINC"), 1.0, 1e-4);
  BOOST_CHECK_CLOSE((double) f2.label<std::vector<float> >("BINC").front(), 
		    1.0, 1e-4);
  BOOST_CHECK_EQUAL(f2.label<std::string>("USER"), "pkim");
  BOOST_CHECK_EQUAL(f2.label<std::vector<std::string> >("USER").front(), 
		    "pkim");
  BOOST_CHECK(VicarFile::is_vicar_file(fname));
  BOOST_CHECK(!VicarFile::is_vicar_file(fname2));

  {				// This will close the file by calling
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
  f.column<VicarHalf>(1).data[2] = (VicarHalf) 2;
  f.column<VicarFull>(2).data[4] = (VicarFull) 3;
  f.column<VicarFloat>(3).data[6] = (VicarFloat) 4.0;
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
  BOOST_CHECK_EQUAL(f2.column<VicarHalf>(1).data[2], (VicarHalf) 2);
  BOOST_CHECK_EQUAL(f2.column<VicarFull>(2).data[4], (VicarFull) 3);
  BOOST_CHECK_CLOSE(f.column<VicarFloat>(3).data[6], (VicarFloat) 4.0,
		    1e-4);
  BOOST_CHECK_CLOSE(f.column<VicarDouble>(4).data[8], 5.0, 1e-4);
}

BOOST_AUTO_TEST_CASE(serialization_vicar_file)
{
  if(!have_serialize_supported())
    return;
  if(!VicarFile::vicar_available())
    return;
  boost::shared_ptr<VicarFile> f(new VicarFile(fname));
  std::string d = serialize_write_string(f);
  if(false)
    // Can dump to screen, if we want to see the text
    std::cerr << d;
  boost::shared_ptr<VicarFile> fr = 
    serialize_read_string<VicarFile>(d);
  BOOST_CHECK_EQUAL(fr->file_name(), fname);
}

BOOST_AUTO_TEST_CASE(label_set_double_property)
{
  // A double label stored in a property used to be stored with the format
  // "REAL", giving a garbage value (backport of the develop_2_0 fix).
  if(!VicarFile::vicar_available())
    return;
  std::string f = "test_out/vicar_labels_pdoub.img";
  {
    VicarFile out(f, 4, 5, "HALF");
    out.label_set("PDOUB", 3.125, "MYPROP");
  }
  VicarFile in(f);
  BOOST_CHECK_CLOSE(in.label<float>("PDOUB", "MYPROP"), 3.125f, 1e-6);
}

// The RPC offsets and scales are written at full precision (they used to be
// written with 4 digits after the decimal point).
BOOST_FIXTURE_TEST_CASE(rpc_full_precision, RpcFixture)
{
  if(!VicarFile::vicar_available())
    return;
  std::string f = "test_out/vicar_rpc_prec.img";
  Rpc rs = rpc;
  rs.latitude_scale = 0.0123456;
  {
    VicarFile out(f, 20, 10, "BYTE");
    out.rpc(rs);
  }
  Rpc r = VicarFile(f).rpc();
  BOOST_CHECK_EQUAL(r.latitude_scale, 0.0123456);
  BOOST_CHECK_EQUAL(r.longitude_offset, rpc.longitude_offset);
  BOOST_CHECK_EQUAL(r.line_offset, rpc.line_offset);
}

// The RTL crashes writing compressed REAL or DOUB, so we refuse them (a
// segmentation fault in compress_writ_rec before).
BOOST_AUTO_TEST_CASE(compressed_real_refused)
{
  if(!VicarFile::vicar_available())
    return;
  const char* types[] = {"REAL", "DOUB"};
  for(const char* type : types) {
    BOOST_CHECK_THROW(VicarFile("test_out/vicar_comp_real.img", 6, 7, type,
				VicarFile::BASIC), Exception);
    BOOST_CHECK_THROW(VicarFile("test_out/vicar_comp_real.img", 6, 7, 1, type,
				"BSQ", VicarFile::BASIC2), Exception);
  }
}

// The label list of a file open for write is kept up to date (it used to
// only be updated when the file was reopened), and a double label keeps its
// precision (label<double> used to always throw, since VICAR reports
// double labels as REAL).
BOOST_AUTO_TEST_CASE(label_list_and_double_label)
{
  if(!VicarFile::vicar_available())
    return;
  std::string f = "test_out/vicar_label_list.img";
  {
    VicarFile out(f, 3, 4, "BYTE");
    out.label_set("MYINT", 44);
    out.label_set("DLAB", 1.234567890123);
    out.label_set("DLAB", 1.234567890123, "GEOTIFF");
    out.label_set("MYSTR", std::string("hello world"));
    out.label_set("TOBEDELETED", 1);
    out.label_delete("TOBEDELETED");
    BOOST_CHECK(out.has_label("MYINT"));
    BOOST_CHECK(out.has_label("DLAB", "GEOTIFF"));
    BOOST_CHECK(!out.has_label("TOBEDELETED"));
    BOOST_CHECK_EQUAL(out.property().count("GEOTIFF"), 1u);
    BOOST_CHECK(out.label_type().find("DLAB")->second == VicarFile::VICAR_REAL);
    BOOST_CHECK(out.label_type().find("MYSTR")->second ==
		VicarFile::VICAR_STRING);
  }
  VicarFile in(f);
  BOOST_CHECK_CLOSE(in.label<double>("DLAB"), 1.234567890123, 1e-12);
  BOOST_CHECK_CLOSE(in.label<double>("DLAB", "GEOTIFF"), 1.234567890123,
		    1e-12);
  BOOST_CHECK_EQUAL(in.label<std::vector<double> >("DLAB").size(), 1u);
  BOOST_CHECK_THROW(in.label<double>("NOT_THERE"), Exception);
}

// The GLAS/GFM file has a different name than the RSM file, so a file can
// have both (they used to be the same name, so the second replaced the
// first).
BOOST_AUTO_TEST_CASE(glas_gfm_file_name)
{
  if(!VicarFile::vicar_available() || !have_serialize_supported())
    return;
  boost::shared_ptr<ImageGroundConnection> igc =
    serialize_read<ImageGroundConnection>(test_data_dir() +
					  "steep_igc_gfm.xml");
  std::string f = "test_out/vicar_glas_name.img";
  {
    VicarFile out(f, 3, 4, "BYTE");
    out.igc_glas_gfm(igc, VicarFile::GLAS_GFM_XML_FILE);
  }
  VicarFile in(f);
  BOOST_CHECK_EQUAL(in.label<std::string>("GLAS_GFM_XML_FILE", "GEOTIFF"),
		    "vicar_glas_name_glas_gfm.xml");
  BOOST_CHECK(in.has_igc_glas_gfm());
}

BOOST_AUTO_TEST_SUITE_END()


