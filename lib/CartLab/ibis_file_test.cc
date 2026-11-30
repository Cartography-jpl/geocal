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
  f.column<VicarHalf>(1).data[2] = static_cast<VicarHalf>(2);
  f.column<VicarFull>(2).data[4] = static_cast<VicarFull>(3);
  f.column<VicarFloat>(3).data[6] = static_cast<VicarFloat>(4.0);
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
  BOOST_CHECK_EQUAL(f2.column<VicarHalf>(1).data[2], static_cast<VicarHalf>(2));
  BOOST_CHECK_EQUAL(f2.column<VicarFull>(2).data[4], static_cast<VicarFull>(3));
  BOOST_CHECK_CLOSE(f.column<VicarFloat>(3).data[6],
                    static_cast<VicarFloat>(4.0), 1e-4);
  BOOST_CHECK_CLOSE(f.column<VicarDouble>(4).data[8], 5.0, 1e-4);
  BOOST_CHECK_EQUAL(f2.column<std::string>(5).data[0], "aaa");
  BOOST_CHECK_EQUAL(f2.column<std::string>(5).data[1], "abcdefghij");
}

BOOST_AUTO_TEST_CASE(data_get_range_check)
{
  // Finding 69: data_get and data_set (what python indexes through) check
  // the row, rather than reading past the column's buffer.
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

BOOST_AUTO_TEST_CASE(zero_rows)
{
  // A file with no rows has empty column buffers. Reading and writing
  // these used to index element 0 of an empty vector, which aborts in
  // builds with _GLIBCXX_ASSERTIONS (all geocal builds since Phase 7a.4).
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

BOOST_AUTO_TEST_CASE(update_mode)
{
  if(!VicarFile::vicar_available())
    return;
  std::vector<std::string> fmt(3);
  fmt[0] = "FULL";
  fmt[1] = "DOUB";
  fmt[2] = "A6";
  {
    IbisFile f("test_out/ibis_update.img", 4, fmt);
    for(int i = 0; i < 4; ++i) {
      f.column<VicarFull>(0).data[static_cast<std::size_t>(i)] = 10 + i;
      f.column<VicarDouble>(1).data[static_cast<std::size_t>(i)] = 0.5 * i;
      f.column<std::string>(2).data[static_cast<std::size_t>(i)] =
          "r" + std::to_string(i);
    }
  }
  {
    IbisFile f("test_out/ibis_update.img", IbisFile::UPDATE);
    BOOST_CHECK_EQUAL(f.data<VicarFull>(2, 0), 12);
    // Change column 0, and mark only that column as changed. Also change
    // column 1 but don't mark it, so that is not written.
    f.data<VicarFull>(2, 0) = 99;
    f.data<VicarDouble>(1, 1) = 123.0;
    f.data<std::string>(3, 2) = "new";
    f.mark_updated(0);
    f.mark_updated(2);
    f.flush();
  }
  IbisFile f2("test_out/ibis_update.img");
  BOOST_CHECK_EQUAL(f2.data<VicarFull>(0, 0), 10);
  BOOST_CHECK_EQUAL(f2.data<VicarFull>(2, 0), 99);
  BOOST_CHECK_CLOSE(f2.data<VicarDouble>(1, 1), 0.5, 1e-8);
  BOOST_CHECK_EQUAL(f2.data<std::string>(3, 2), "new");
  BOOST_CHECK_EQUAL(f2.data<std::string>(1, 2), "r1");
  const IbisFile& f2c = f2;
  BOOST_CHECK_EQUAL(f2c.data<VicarFull>(3, 0), 13);
  BOOST_CHECK(f2.access() == IbisFile::READ);
  // Now mark everything as updated
  {
    IbisFile f("test_out/ibis_update.img", IbisFile::UPDATE);
    f.data<VicarDouble>(1, 1) = 321.0;
    f.mark_updated();
    f.close();
  }
  IbisFile f3("test_out/ibis_update.img");
  BOOST_CHECK_CLOSE(f3.data<VicarDouble>(1, 1), 321.0, 1e-8);
  BOOST_CHECK_EQUAL(f3.data<VicarFull>(2, 0), 99);
  BOOST_CHECK_THROW(f3.mark_updated(3), Exception);
}

BOOST_AUTO_TEST_CASE(set_column_type)
{
  if(!VicarFile::vicar_available())
    return;
  std::vector<std::string> fmt(2);
  fmt[0] = "FULL";
  fmt[1] = "A4";
  {
    IbisFile f("test_out/ibis_settype.img", 3, fmt);
    for(int i = 0; i < 3; ++i) {
      f.data<VicarFull>(i, 0) = 5 * i + 1;
      f.data<std::string>(i, 1) = "s";
    }
  }
  IbisFile f("test_out/ibis_settype.img", IbisFile::UPDATE);
  BOOST_CHECK_EQUAL(f.column_data_type(0), IbisFile::VICAR_FULL);
  // Read the integer column as doubles
  f.set_column_type(0, IbisFile::VICAR_DOUBLE);
  BOOST_CHECK_CLOSE(f.data<VicarDouble>(2, 0), 11.0, 1e-8);
  BOOST_CHECK_CLOSE(f.data<VicarDouble>(1, 0), 6.0, 1e-8);
  BOOST_CHECK_THROW(f.data<VicarFull>(2, 0), Exception);
  f.set_column_type(0, IbisFile::VICAR_FLOAT);
  BOOST_CHECK_CLOSE(f.data<VicarFloat>(2, 0), 11.0, 1e-6);
  f.set_column_type(0, IbisFile::VICAR_HALF);
  BOOST_CHECK_EQUAL(f.data<VicarHalf>(2, 0), 11);
  f.set_column_type(0, IbisFile::VICAR_BYTE);
  BOOST_CHECK_EQUAL(f.data<VicarByte>(2, 0), 11);
  f.set_column_type(0, IbisFile::VICAR_FULL);
  BOOST_CHECK_EQUAL(f.data<VicarFull>(2, 0), 11);
  BOOST_CHECK_THROW(f.set_column_type(0, IbisFile::VICAR_ASCII), Exception);
}

// set_column_type updates column_data_type, and the type survives a
// flush (which closes the IBIS file) (finding 131)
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
      f.data<VicarHalf>(i, 0) = static_cast<VicarHalf>(100 + i);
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
  // In a new file, values written before set_column_type are kept (f197)
  {
    IbisFile f("test_out/ibis_settype_write.img", 3, fmt);
    for(int i = 0; i < 3; ++i)
      f.data<VicarHalf>(i, 0) = static_cast<VicarHalf>(10 + i);
    f.set_column_type(0, IbisFile::VICAR_DOUBLE);
    BOOST_CHECK_CLOSE(f.data<VicarDouble>(2, 0), 12.0, 1e-8);
    f.data<VicarDouble>(1, 0) = 5;
    f.data<VicarFull>(1, 1) = 6;
  }
  {
    IbisFile w("test_out/ibis_settype_write.img");
    BOOST_CHECK_EQUAL(w.data<VicarHalf>(1, 0), 5);
    BOOST_CHECK_EQUAL(w.data<VicarHalf>(2, 0), 12);
    BOOST_CHECK_EQUAL(w.data<VicarFull>(1, 1), 6);
  }
  IbisFile g("test_out/ibis_settype_flush.img");
  BOOST_CHECK_EQUAL(g.data<VicarHalf>(0, 0), 7);
  BOOST_CHECK_EQUAL(g.data<VicarHalf>(1, 0), 8);
  BOOST_CHECK_EQUAL(g.data<VicarHalf>(2, 0), 102);
  BOOST_CHECK_EQUAL(g.data<VicarFull>(2, 1), 202);
}

BOOST_AUTO_TEST_CASE(errors_and_print)
{
  if(!VicarFile::vicar_available())
    return;
  std::vector<std::string> fmt(2);
  fmt[0] = "REAL";
  fmt[1] = "A4";
  IbisFile f("test_out/ibis_errors.img", 3, fmt);
  // Wrong type for the column, and index out of range
  BOOST_CHECK_THROW(f.column<VicarDouble>(0), Exception);
  BOOST_CHECK_THROW(f.column<std::string>(0), Exception);
  BOOST_CHECK_THROW(f.column<VicarFloat>(1), Exception);
  BOOST_CHECK_THROW(f.column<VicarFloat>(2), Exception);
  BOOST_CHECK_THROW(f.column<VicarFloat>(-1), Exception);
  BOOST_CHECK_THROW(f.column_data_type(5), Exception);
  // Too long a format
  std::vector<std::string> badfmt(1);
  badfmt[0] = std::string(200, 'A');
  BOOST_CHECK_THROW(IbisFile("test_out/ibis_bad.img", 3, badfmt), Exception);
  // Missing file
  BOOST_CHECK_THROW(IbisFile("test_out/no_such_ibis_file.img"), Exception);
  // Printing
  std::string s = f.print_to_string();
  BOOST_CHECK(s.contains("IBIS File"));
  BOOST_CHECK(s.contains("Number row: 3"));
  BOOST_CHECK(s.contains("Number col: 2"));
  BOOST_CHECK(
      f.column<VicarFloat>(0).print_to_string().contains("IBIS Column"));
  std::string cs = f.column<std::string>(1).print_to_string();
  BOOST_CHECK(cs.contains("A5"));
  BOOST_CHECK_EQUAL(f.column<VicarFloat>(0).column_index(), 0);
  BOOST_CHECK_EQUAL(f.column<VicarFloat>(0).size_byte(), 4);
  BOOST_CHECK(&f.column<VicarFloat>(0).ibis_file() == &f);
  // Shrinking the data so it no longer matches the file is an error when
  // we write
  f.column<VicarFloat>(0).data.resize(2);
  BOOST_CHECK_THROW(f.flush(), Exception);
  f.column<VicarFloat>(0).data.resize(3);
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
  f.column<VicarHalf>(1).data[2] = static_cast<VicarHalf>(2);
  f.column<VicarFull>(2).data[4] = static_cast<VicarFull>(3);
  f.column<VicarFloat>(3).data[6] = static_cast<VicarFloat>(4.0);
  f.column<VicarDouble>(4).data[8] = 5.0;
  f.column<std::string>(5).data[0] = "aaa";
  f.column<std::string>(5).data[1] = "abcdefghijxxx"; // Test too long string.
  f.close();
  std::shared_ptr<IbisFile> f2(new IbisFile("test_out/ibis.img"));

  std::string d = serialize_write_string(f2);
  if(false)
    std::cerr << d;
  std::shared_ptr<IbisFile> f2r = serialize_read_string<IbisFile>(d);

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
  BOOST_CHECK_EQUAL(f2r->column<VicarHalf>(1).data[2],
                    static_cast<VicarHalf>(2));
  BOOST_CHECK_EQUAL(f2r->column<VicarFull>(2).data[4],
                    static_cast<VicarFull>(3));
  BOOST_CHECK_CLOSE(f.column<VicarFloat>(3).data[6],
                    static_cast<VicarFloat>(4.0), 1e-4);
  BOOST_CHECK_CLOSE(f.column<VicarDouble>(4).data[8], 5.0, 1e-4);
  BOOST_CHECK_EQUAL(f2r->column<std::string>(5).data[0], "aaa");
  BOOST_CHECK_EQUAL(f2r->column<std::string>(5).data[1], "abcdefghij");
}

BOOST_AUTO_TEST_SUITE_END()
