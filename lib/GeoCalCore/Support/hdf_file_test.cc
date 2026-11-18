#include <memory>
#include "unit_test_support.h"
#include "hdf_file.h"
#include <array>

using namespace GeoCal;
using namespace blitz;
BOOST_FIXTURE_TEST_SUITE(hdf_file, GlobalFixture)

BOOST_AUTO_TEST_CASE(basic)
{
  std::string fname = test_data_dir() + "sample_orbit.h5";
  HdfFile f(fname);
  std::string desc =
      f.read_attribute<std::string>("/Orbit/Ephemeris/Position/Description");
  BOOST_CHECK_EQUAL(desc, "This is ECI True of Date Position, in meters");
  Array<double, 2> pos = f.read_field<double, 2>("/Orbit/Ephemeris/Position");
  BOOST_CHECK_EQUAL(pos.shape()[0], 100);
  BOOST_CHECK_EQUAL(pos.shape()[1], 3);
  BOOST_CHECK_CLOSE(pos(0, 0), 3435100.496, 1e-6);
  BOOST_CHECK_CLOSE(pos(0, 1), 945571.538, 1e-6);
  BOOST_CHECK_CLOSE(pos(0, 2), -6053387.573, 1e-6);
}

BOOST_AUTO_TEST_CASE(serialization)
{
  if(!have_serialize_supported())
    return;
  std::string fname = test_data_dir() + "sample_orbit.h5";
  std::shared_ptr<HdfFile> f = std::make_shared<HdfFile>(fname);
  std::string d = serialize_write_string(f);
  if(false)
    std::cerr << d;
  std::shared_ptr<HdfFile> fr = serialize_read_string<HdfFile>(d);
  std::string desc =
      fr->read_attribute<std::string>("/Orbit/Ephemeris/Position/Description");
  BOOST_CHECK_EQUAL(desc, "This is ECI True of Date Position, in meters");
  Array<double, 2> pos = fr->read_field<double, 2>("/Orbit/Ephemeris/Position");
  BOOST_CHECK_EQUAL(pos.shape()[0], 100);
  BOOST_CHECK_EQUAL(pos.shape()[1], 3);
  BOOST_CHECK_CLOSE(pos(0, 0), 3435100.496, 1e-6);
  BOOST_CHECK_CLOSE(pos(0, 1), 945571.538, 1e-6);
  BOOST_CHECK_CLOSE(pos(0, 2), -6053387.573, 1e-6);
}

namespace {
// Write a small HDF 5 file using the HDF 5 C++ API directly, so the
// reading code is tested against something independent of HdfFile.
void write_small_file(const std::string& fname)
{
  using namespace H5;
  H5File f(fname, H5F_ACC_TRUNC);
  // 2d double array 3 x 4, value 10 * i + j
  {
    std::array<hsize_t, 2> dims = {3, 4};
    DataSpace ds(2, dims.data());
    DataSet d = f.createDataSet("/dbl2", PredType::NATIVE_DOUBLE, ds);
    std::array<double, 12> v{};
    for(std::size_t i = 0; i < 3; ++i)
      for(std::size_t j = 0; j < 4; ++j)
        v[i * 4 + j] =
            10.0 * static_cast<double>(i) + static_cast<double>(j) + 0.5;
    d.write(v.data(), PredType::NATIVE_DOUBLE);
  }
  // 1d int array
  {
    std::array<hsize_t, 1> dims = {5};
    DataSpace ds(1, dims.data());
    DataSet d = f.createDataSet("/int1", PredType::NATIVE_INT32, ds);
    std::array<int, 5> v = {2, 3, 5, 7, 11};
    d.write(v.data(), PredType::NATIVE_INT);
    // Attributes on a dataset
    std::array<hsize_t, 1> one = {1};
    DataSpace as(1, one.data());
    Attribute a = d.createAttribute("scale", PredType::NATIVE_DOUBLE, as);
    double sc = 2.5;
    a.write(PredType::NATIVE_DOUBLE, &sc);
    std::array<hsize_t, 1> adims = {3};
    DataSpace as2(1, adims.data());
    Attribute a2 = d.createAttribute("vals", PredType::NATIVE_INT32, as2);
    std::array<int, 3> av = {4, 5, 6};
    a2.write(PredType::NATIVE_INT, av.data());
  }
  // Scalar double and scalar variable length string
  {
    DataSpace ds(H5S_SCALAR);
    DataSet d = f.createDataSet("/scalar_dbl", PredType::NATIVE_DOUBLE, ds);
    double v = 3.25;
    d.write(&v, PredType::NATIVE_DOUBLE);
    StrType st(PredType::C_S1, H5T_VARIABLE);
    DataSet d2 = f.createDataSet("/scalar_str", st, ds);
    const char* sv = "hello world";
    d2.write(static_cast<const void*>(&sv), st);
  }
  // Fixed length 1d string dataset, 2 elements of 4 characters
  {
    std::array<hsize_t, 1> dims = {2};
    DataSpace ds(1, dims.data());
    StrType st(PredType::C_S1, 4);
    DataSet d = f.createDataSet("/fixstr", st, ds);
    std::array<char, 8> v = {'a', 'b', 'c', 'd', 'e', 'f', '\0', '\0'};
    d.write(v.data(), st);
  }
  // Variable length 1d string dataset
  {
    std::array<hsize_t, 1> dims = {3};
    DataSpace ds(1, dims.data());
    StrType st(PredType::C_S1, H5T_VARIABLE);
    DataSet d = f.createDataSet("/varstr", st, ds);
    std::array<const char*, 3> v = {"one", "three", "fourteen"};
    d.write(static_cast<const void*>(v.data()), st);
  }
  // Group with attributes
  {
    Group g = f.createGroup("/Grp");
    DataSpace ds(H5S_SCALAR);
    StrType st(PredType::C_S1, 8);
    Attribute a = g.createAttribute("desc", st, ds);
    // Fixed length string with trailing spaces
    std::array<char, 8> v = {'a', 'b', 'c', ' ', ' ', ' ', ' ', ' '};
    a.write(st, v.data());
    std::array<hsize_t, 1> dims = {2};
    DataSpace ds2(1, dims.data());
    StrType vst(PredType::C_S1, H5T_VARIABLE);
    Attribute a2 = g.createAttribute("names", vst, ds2);
    std::array<const char*, 2> nv = {"alpha", "beta  "};
    a2.write(vst, static_cast<const void*>(nv.data()));
    std::array<hsize_t, 1> one = {1};
    DataSpace ds3(1, one.data());
    Attribute a3 = g.createAttribute("n", PredType::NATIVE_INT32, ds3);
    int n = 42;
    a3.write(PredType::NATIVE_INT, &n);
    // Scalar (rank 0) attribute
    Attribute a4 = g.createAttribute("sc", PredType::NATIVE_DOUBLE, ds);
    double sc = 1.75;
    a4.write(PredType::NATIVE_DOUBLE, &sc);
    // Fixed length string array attribute, 2 elements of 4 characters
    StrType fst(PredType::C_S1, 4);
    Attribute a5 = g.createAttribute("fixnames", fst, ds2);
    std::array<char, 8> fv = {'a', 'b', 'c', 'd', 'e', 'f', ' ', '\0'};
    a5.write(fst, fv.data());
  }
  // Attribute on the root group
  {
    DataSpace ds(H5S_SCALAR);
    Attribute a = f.openGroup("/").createAttribute("rootattr",
                                                   PredType::NATIVE_DOUBLE, ds);
    double v = 7.5;
    a.write(PredType::NATIVE_DOUBLE, &v);
  }
}
}

BOOST_AUTO_TEST_CASE(read_written_file)
{
  std::string fname = "test_out/hdf_file_small.h5";
  write_small_file(fname);
  BOOST_CHECK(HdfFile::is_hdf(fname));
  HdfFile f(fname);
  BOOST_CHECK_EQUAL(f.file_name(), fname);
  BOOST_CHECK(f.has_object("/dbl2"));
  BOOST_CHECK(f.has_object("/Grp"));
  BOOST_CHECK(!f.has_object("/not_there"));
  BOOST_CHECK(f.has_attribute("/int1/scale"));
  BOOST_CHECK(f.has_attribute("/Grp/desc"));
  BOOST_CHECK(!f.has_attribute("/Grp/nothing"));
  // A name without a group is an attribute of the root group (this used to
  // throw)
  BOOST_CHECK(!f.has_attribute("noslash"));
  BOOST_CHECK(f.has_attribute("rootattr"));
  BOOST_CHECK(f.has_attribute("/rootattr"));
  std::ostringstream os;
  os << f;
  BOOST_CHECK(os.str().contains(fname));

  // Double 2d, whole and subset
  Array<double, 2> d = f.read_field<double, 2>("/dbl2");
  BOOST_CHECK_EQUAL(d.rows(), 3);
  BOOST_CHECK_EQUAL(d.cols(), 4);
  for(int i = 0; i < 3; ++i)
    for(int j = 0; j < 4; ++j)
      BOOST_CHECK_CLOSE(d(i, j), 10.0 * i + j + 0.5, 1e-8);
  TinyVector<int, 2> start(1, 2), size(2, 2);
  Array<double, 2> dsub = f.read_field<double, 2>("/dbl2", start, size);
  BOOST_CHECK_EQUAL(dsub.rows(), 2);
  BOOST_CHECK_EQUAL(dsub.cols(), 2);
  BOOST_CHECK_CLOSE(dsub(0, 0), 12.5, 1e-8);
  BOOST_CHECK_CLOSE(dsub(1, 1), 23.5, 1e-8);
  // Integer 1d
  Array<int, 1> iv = f.read_field<int, 1>("/int1");
  BOOST_CHECK_EQUAL(iv.rows(), 5);
  BOOST_CHECK_EQUAL(iv(3), 7);
  Array<int, 1> ivsub = f.read_field<int, 1>("/int1", TinyVector<int, 1>(1),
                                             TinyVector<int, 1>(3));
  BOOST_CHECK_EQUAL(ivsub.rows(), 3);
  BOOST_CHECK_EQUAL(ivsub(0), 3);
  BOOST_CHECK_EQUAL(ivsub(2), 7);
  // Scalars
  BOOST_CHECK_CLOSE(f.read_field<double>("/scalar_dbl"), 3.25, 1e-8);
  BOOST_CHECK_EQUAL(f.read_field<std::string>("/scalar_str"), "hello world");
  // Strings
  Array<std::string, 1> fs = f.read_field<std::string, 1>("/fixstr");
  BOOST_CHECK_EQUAL(fs.rows(), 2);
  BOOST_CHECK_EQUAL(fs(0), "abcd");
  BOOST_CHECK_EQUAL(fs(1), "ef");
  Array<std::string, 1> fs2 = f.read_field<std::string, 1>(
      "/fixstr", TinyVector<int, 1>(1), TinyVector<int, 1>(1));
  BOOST_CHECK_EQUAL(fs2.rows(), 1);
  BOOST_CHECK_EQUAL(fs2(0), "ef");
  Array<std::string, 1> vs = f.read_field<std::string, 1>("/varstr");
  BOOST_CHECK_EQUAL(vs.rows(), 3);
  BOOST_CHECK_EQUAL(vs(0), "one");
  BOOST_CHECK_EQUAL(vs(2), "fourteen");
  Array<std::string, 1> vs2 = f.read_field<std::string, 1>(
      "/varstr", TinyVector<int, 1>(1), TinyVector<int, 1>(2));
  BOOST_CHECK_EQUAL(vs2.rows(), 2);
  BOOST_CHECK_EQUAL(vs2(0), "three");
  BOOST_CHECK_EQUAL(vs2(1), "fourteen");
  // Attributes
  BOOST_CHECK_CLOSE(f.read_attribute<double>("/int1/scale"), 2.5, 1e-8);
  Array<int, 1> av = f.read_attribute<int, 1>("/int1/vals");
  BOOST_CHECK_EQUAL(av.rows(), 3);
  BOOST_CHECK_EQUAL(av(2), 6);
  BOOST_CHECK_EQUAL(f.read_attribute<int>("/Grp/n"), 42);
  BOOST_CHECK_EQUAL(f.read_attribute<std::string>("/Grp/desc"), "abc");
  std::vector<std::string> names =
      f.read_attribute<std::vector<std::string>>("/Grp/names");
  BOOST_CHECK_EQUAL(names.size(), 2u);
  BOOST_CHECK_EQUAL(names[0], "alpha");
  BOOST_CHECK_EQUAL(names[1], "beta");
  // Scalar attributes (these used to need rank 1)
  BOOST_CHECK_CLOSE(f.read_attribute<double>("/Grp/sc"), 1.75, 1e-12);
  BOOST_CHECK_CLOSE(f.read_attribute<double>("rootattr"), 7.5, 1e-12);
  // Fixed length string array attribute (this used to read garbage)
  std::vector<std::string> fnames =
      f.read_attribute<std::vector<std::string>>("/Grp/fixnames");
  BOOST_CHECK_EQUAL(fnames.size(), 2u);
  BOOST_CHECK_EQUAL(fnames[0], "abcd");
  BOOST_CHECK_EQUAL(fnames[1], "ef");
  f.close();
}

BOOST_AUTO_TEST_CASE(failure_paths)
{
  std::string fname = "test_out/hdf_file_small.h5";
  write_small_file(fname);
  HdfFile f(fname);
  // Wrong rank
  BOOST_CHECK_THROW((f.read_field<double, 1>("/dbl2")), Exception);
  BOOST_CHECK_THROW((f.read_field<std::string, 2>("/varstr")), Exception);
  BOOST_CHECK_THROW((f.read_field<double, 1>("/dbl2", TinyVector<int, 1>(0),
                                             TinyVector<int, 1>(1))),
                    Exception);
  BOOST_CHECK_THROW(
      (f.read_field<std::string, 2>("/varstr", TinyVector<int, 2>(0, 0),
                                    TinyVector<int, 2>(1, 1))),
      Exception);
  BOOST_CHECK_THROW((f.read_attribute<int, 2>("/int1/vals")), Exception);
  // Rank check for string vector attribute (this is scalar)
  BOOST_CHECK_THROW(f.read_attribute<std::vector<std::string>>("/Grp/desc"),
                    Exception);
  // Missing data
  BOOST_CHECK_THROW((f.read_field<double, 2>("/missing")), Exception);
  BOOST_CHECK_THROW((f.read_field<std::string, 1>("/missing")), Exception);
  BOOST_CHECK_THROW(f.read_field<double>("/missing"), Exception);
  BOOST_CHECK_THROW(f.read_field<std::string>("/missing"), Exception);
  // Subset outside of data
  BOOST_CHECK_THROW((f.read_field<double, 2>("/dbl2", TinyVector<int, 2>(2, 2),
                                             TinyVector<int, 2>(5, 5))),
                    Exception);
  // A non string attribute read as strings (this used to segfault)
  BOOST_CHECK_THROW(f.read_attribute<std::vector<std::string>>("/int1/vals"),
                    Exception);
  // Missing attributes
  BOOST_CHECK_THROW(f.read_attribute<double>("noslash"), Exception);
  BOOST_CHECK_THROW(f.read_attribute<double>("/int1/missing"), Exception);
  BOOST_CHECK_THROW(f.read_attribute<std::string>("/Grp/missing"), Exception);
  // Missing file
  BOOST_CHECK_THROW(HdfFile("test_out/does_not_exist.h5"), Exception);
  BOOST_CHECK_THROW(HdfFile::is_hdf("test_out/does_not_exist.h5"), Exception);
  BOOST_CHECK(HdfFile::is_hdf(test_data_dir() + "sample_orbit.h5"));
}

BOOST_AUTO_TEST_CASE(create_and_read_write)
{
  std::string fname = "test_out/hdf_file_create.h5";
  {
    HdfFile f(fname, HdfFile::CREATE);
    BOOST_CHECK(!f.has_object("/x"));
    f.close();
  }
  BOOST_CHECK(HdfFile::is_hdf(fname));
  HdfFile f2(fname, HdfFile::READ_WRITE);
  BOOST_CHECK(!f2.has_object("/x"));
  f2.close();
  // Can't open for read write a file that doesn't exist
  BOOST_CHECK_THROW(HdfFile("test_out/hdf_file_nope.h5", HdfFile::READ_WRITE),
                    Exception);
}

BOOST_AUTO_TEST_CASE(serialization_missing_file)
{
  if(!have_serialize_supported())
    return;
  std::string fname = "test_out/hdf_file_ser.h5";
  write_small_file(fname);
  std::shared_ptr<HdfFile> f = std::make_shared<HdfFile>(fname);
  std::string d = serialize_write_string(f);
  f.reset();
  BOOST_CHECK_EQUAL(HdfFile::is_hdf(fname), true);
  std::shared_ptr<HdfFile> fr = serialize_read_string<HdfFile>(d);
  BOOST_CHECK_CLOSE(fr->read_field<double>("/scalar_dbl"), 3.25, 1e-8);
  fr.reset();
  // If the file disappears, reading the serialized object fails
  std::remove(fname.c_str());
  BOOST_CHECK_THROW(static_cast<void>(serialize_read_string<HdfFile>(d)),
                    Exception);
}

BOOST_AUTO_TEST_SUITE_END()
