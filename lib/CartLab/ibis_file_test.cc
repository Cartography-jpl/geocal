#include "unit_test_support.h"
#include "ibis_file.h"

using namespace GeoCal;

BOOST_FIXTURE_TEST_SUITE(ibis, GlobalFixture)

BOOST_AUTO_TEST_CASE(ibis_file_create)
{
  if(!VicarFile::vicar_available())
    return;
  std::vector<std::string> fmt(6);
  fmt[0] = "BYTE";
  fmt[1] = "HALF";
  fmt[2] = "FULL";
  fmt[3] = "REAL";
  fmt[4] = "DOUB";
  fmt[5] = "A10";
  IbisFile f("test_out/ibis.img", 10, fmt);
  BOOST_CHECK_EQUAL(f.column_data_type(0), IbisFile::VICAR_BYTE);
  BOOST_CHECK_EQUAL(f.column_data_type(1), IbisFile::VICAR_HALF);
  BOOST_CHECK_EQUAL(f.column_data_type(2), IbisFile::VICAR_FULL);
  BOOST_CHECK_EQUAL(f.column_data_type(3), IbisFile::VICAR_FLOAT);
  BOOST_CHECK_EQUAL(f.column_data_type(4), IbisFile::VICAR_DOUBLE);
  BOOST_CHECK_EQUAL(f.column_data_type(5), IbisFile::VICAR_ASCII);
  f.column<VicarByte>(0).data[0] = '\1';
  f.column<VicarHalf>(1).data[2] = (VicarHalf) 2;
  f.column<VicarFull>(2).data[4] = (VicarFull) 3;
  f.column<VicarFloat>(3).data[6] = (VicarFloat) 4.0;
  f.column<VicarDouble>(4).data[8] = 5.0;
  f.column<std::string>(5).data[0] = "aaa";
  f.column<std::string>(5).data[1] = "abcdefghijxxx"; // Test too long string.
  f.close();
  IbisFile f2("test_out/ibis.img");
  BOOST_CHECK_EQUAL(f2.number_row(), 10);
  BOOST_CHECK_EQUAL(f2.number_col(), 6);
  BOOST_CHECK_EQUAL(f2.column<std::string>(5).size_byte(), 11);
  BOOST_CHECK_EQUAL(f2.column_data_type(0), IbisFile::VICAR_BYTE);
  BOOST_CHECK_EQUAL(f2.column_data_type(1), IbisFile::VICAR_HALF);
  BOOST_CHECK_EQUAL(f2.column_data_type(2), IbisFile::VICAR_FULL);
  BOOST_CHECK_EQUAL(f2.column_data_type(3), IbisFile::VICAR_FLOAT);
  BOOST_CHECK_EQUAL(f2.column_data_type(4), IbisFile::VICAR_DOUBLE);
  BOOST_CHECK_EQUAL(f2.column_data_type(5), IbisFile::VICAR_ASCII);
  BOOST_CHECK_EQUAL(f2.column<VicarByte>(0).data[0], '\1');
  BOOST_CHECK_EQUAL(f2.column<VicarHalf>(1).data[2], (VicarHalf) 2);
  BOOST_CHECK_EQUAL(f2.column<VicarFull>(2).data[4], (VicarFull) 3);
  BOOST_CHECK_CLOSE(f.column<VicarFloat>(3).data[6], (VicarFloat) 4.0,
		    1e-4);
  BOOST_CHECK_CLOSE(f.column<VicarDouble>(4).data[8], 5.0, 1e-4);
  BOOST_CHECK_EQUAL(f2.column<std::string>(5).data[0], "aaa");
  BOOST_CHECK_EQUAL(f2.column<std::string>(5).data[1], "abcdefghij");
}

// set_column_type updates column_data_type, and the type survives a
// flush (which closes the IBIS file) (bug hunt finding 131)
BOOST_AUTO_TEST_CASE(set_column_type_and_flush)
{
  if(!VicarFile::vicar_available())
    return;
  std::vector<std::string> fmt(2);
  fmt[0] = "HALF";
  fmt[1] = "FULL";
  {
    IbisFile f("test_out/ibis_settype_flush.img", 3, fmt);
    for(int i = 0; i < 3; ++i) {
      f.data<VicarHalf>(i, 0) = (VicarHalf) (100 + i);
      f.data<VicarFull>(i, 1) = 200 + i;
    }
  }
  {
    IbisFile f("test_out/ibis_settype_flush.img", IbisFile::UPDATE);
    f.set_column_type(0, IbisFile::VICAR_DOUBLE);
    BOOST_CHECK_EQUAL(f.column_data_type(0), IbisFile::VICAR_DOUBLE);
    BOOST_CHECK_CLOSE(f.data<VicarDouble>(1, 0), 101.0, 1e-8);
    f.data<VicarDouble>(0, 0) = 7;
    f.mark_updated(0);
    f.flush();
    f.data<VicarDouble>(1, 0) = 8;
    f.mark_updated(0);
  }
  IbisFile g("test_out/ibis_settype_flush.img");
  BOOST_CHECK_EQUAL(g.data<VicarHalf>(0, 0), 7);
  BOOST_CHECK_EQUAL(g.data<VicarHalf>(1, 0), 8);
  BOOST_CHECK_EQUAL(g.data<VicarHalf>(2, 0), 102);
  BOOST_CHECK_EQUAL(g.data<VicarFull>(2, 1), 202);
}

// data_get and data_set (what python indexes through) check the row,
// rather than reading past the column's buffer (bug hunt finding 69)
BOOST_AUTO_TEST_CASE(data_get_range_check)
{
  if(!VicarFile::vicar_available())
    return;
  std::vector<std::string> fmt(1, "FULL");
  IbisFile f("test_out/ibis_range.img", 3, fmt);
  IbisColumn<VicarFull>& c = f.column<VicarFull>(0);
  c.data_set(2, 12);
  BOOST_CHECK_EQUAL(c.data_get(2), 12);
  BOOST_CHECK_THROW(c.data_get(3), Exception);
  BOOST_CHECK_THROW(c.data_get(-1), Exception);
  BOOST_CHECK_THROW(c.data_set(3, 1), Exception);
  BOOST_CHECK_THROW(c.data_set(-1, 1), Exception);
}

BOOST_AUTO_TEST_CASE(serialization)
{
  if(!VicarFile::vicar_available())
    return;
  if(!have_serialize_supported())
    return;

  std::vector<std::string> fmt(6);
  fmt[0] = "BYTE";
  fmt[1] = "HALF";
  fmt[2] = "FULL";
  fmt[3] = "REAL";
  fmt[4] = "DOUB";
  fmt[5] = "A10";
  IbisFile f("test_out/ibis.img", 10, fmt);
  f.column<VicarByte>(0).data[0] = '\1';
  f.column<VicarHalf>(1).data[2] = (VicarHalf) 2;
  f.column<VicarFull>(2).data[4] = (VicarFull) 3;
  f.column<VicarFloat>(3).data[6] = (VicarFloat) 4.0;
  f.column<VicarDouble>(4).data[8] = 5.0;
  f.column<std::string>(5).data[0] = "aaa";
  f.column<std::string>(5).data[1] = "abcdefghijxxx"; // Test too long string.
  f.close();
  boost::shared_ptr<IbisFile> f2(new IbisFile("test_out/ibis.img"));

  std::string d = serialize_write_string(f2);
  if(false)
    std::cerr << d;
  boost::shared_ptr<IbisFile> f2r =
    serialize_read_string<IbisFile>(d);

  BOOST_CHECK_EQUAL(f2r->number_row(), 10);
  BOOST_CHECK_EQUAL(f2r->number_col(), 6);
  BOOST_CHECK_EQUAL(f2r->column<std::string>(5).size_byte(), 11);
  BOOST_CHECK_EQUAL(f2r->column_data_type(0), IbisFile::VICAR_BYTE);
  BOOST_CHECK_EQUAL(f2r->column_data_type(1), IbisFile::VICAR_HALF);
  BOOST_CHECK_EQUAL(f2r->column_data_type(2), IbisFile::VICAR_FULL);
  BOOST_CHECK_EQUAL(f2r->column_data_type(3), IbisFile::VICAR_FLOAT);
  BOOST_CHECK_EQUAL(f2r->column_data_type(4), IbisFile::VICAR_DOUBLE);
  BOOST_CHECK_EQUAL(f2r->column_data_type(5), IbisFile::VICAR_ASCII);
  BOOST_CHECK_EQUAL(f2r->column<VicarByte>(0).data[0], '\1');
  BOOST_CHECK_EQUAL(f2r->column<VicarHalf>(1).data[2], (VicarHalf) 2);
  BOOST_CHECK_EQUAL(f2r->column<VicarFull>(2).data[4], (VicarFull) 3);
  BOOST_CHECK_CLOSE(f.column<VicarFloat>(3).data[6], (VicarFloat) 4.0,
		    1e-4);
  BOOST_CHECK_CLOSE(f.column<VicarDouble>(4).data[8], 5.0, 1e-4);
  BOOST_CHECK_EQUAL(f2r->column<std::string>(5).data[0], "aaa");
  BOOST_CHECK_EQUAL(f2r->column<std::string>(5).data[1], "abcdefghij");
}


BOOST_AUTO_TEST_CASE(zero_rows)
{
  // A file with no rows has empty column buffers. Reading and writing
  // these used to index element 0 of an empty vector, which aborts in
  // builds with _GLIBCXX_ASSERTIONS (the default for gcc 15 at -O0).
  if(!VicarFile::vicar_available())
    return;
  std::vector<std::string> fmt(2);
  fmt[0] = "DOUB";
  fmt[1] = "FULL";
  {
    IbisFile f("test_out/ibis_zero.img", 0, fmt);
    BOOST_CHECK_EQUAL(f.column<VicarDouble>(0).data.size(), 0u);
  }
  IbisFile f2("test_out/ibis_zero.img");
  BOOST_CHECK_EQUAL(f2.number_row(), 0);
  BOOST_CHECK_EQUAL(f2.number_col(), 2);
  BOOST_CHECK_EQUAL(f2.column<VicarDouble>(0).data.size(), 0u);
  BOOST_CHECK_EQUAL(f2.column<VicarFull>(1).data.size(), 0u);
}

BOOST_AUTO_TEST_SUITE_END()
