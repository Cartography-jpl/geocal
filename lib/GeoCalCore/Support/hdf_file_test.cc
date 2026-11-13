#include "unit_test_support.h"
#include "hdf_file.h"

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
  BOOST_CHECK_CLOSE(pos(0,0), 3435100.496, 1e-6);
  BOOST_CHECK_CLOSE(pos(0,1), 945571.538, 1e-6);
  BOOST_CHECK_CLOSE(pos(0,2), -6053387.573, 1e-6);
}

BOOST_AUTO_TEST_CASE(serialization)
{
  if(!have_serialize_supported())
    return;
  std::string fname = test_data_dir() + "sample_orbit.h5";
  boost::shared_ptr<HdfFile> f(new HdfFile(fname));
  std::string d = serialize_write_string(f);
  if(false)
    std::cerr << d;
  boost::shared_ptr<HdfFile> fr = 
    serialize_read_string<HdfFile>(d);
  std::string desc = 
    fr->read_attribute<std::string>("/Orbit/Ephemeris/Position/Description");
  BOOST_CHECK_EQUAL(desc, "This is ECI True of Date Position, in meters");
  Array<double, 2> pos = fr->read_field<double, 2>("/Orbit/Ephemeris/Position");
  BOOST_CHECK_EQUAL(pos.shape()[0], 100);
  BOOST_CHECK_EQUAL(pos.shape()[1], 3);
  BOOST_CHECK_CLOSE(pos(0,0), 3435100.496, 1e-6);
  BOOST_CHECK_CLOSE(pos(0,1), 945571.538, 1e-6);
  BOOST_CHECK_CLOSE(pos(0,2), -6053387.573, 1e-6);
}  

// Scalar and root group attributes, fixed length string arrays, and a non
// string attribute read as strings.
BOOST_AUTO_TEST_CASE(attribute_kinds)
{
  using namespace H5;
  std::string fname = "test_out/hdf_attr.h5";
  {
    H5File h(fname, H5F_ACC_TRUNC);
    Group g = h.createGroup("/Grp");
    DataSpace ds(H5S_SCALAR);
    Attribute a1 = g.createAttribute("sc", PredType::NATIVE_DOUBLE, ds);
    double sc = 1.75;
    a1.write(PredType::NATIVE_DOUBLE, &sc);
    hsize_t dim[1] = {2};
    DataSpace ds2(1, dim);
    StrType fst(PredType::C_S1, 4);
    Attribute a2 = g.createAttribute("fixnames", fst, ds2);
    char fv[8] = {'a', 'b', 'c', 'd', 'e', 'f', ' ', '\0'};
    a2.write(fst, fv);
    Attribute a3 = g.createAttribute("vals", PredType::NATIVE_INT, ds2);
    int iv[2] = {1, 2};
    a3.write(PredType::NATIVE_INT, iv);
    Attribute a4 = h.openGroup("/").createAttribute("rootattr",
                                                    PredType::NATIVE_DOUBLE,
                                                    ds);
    double v = 7.5;
    a4.write(PredType::NATIVE_DOUBLE, &v);
  }
  HdfFile f(fname);
  // A name without a group is an attribute of the root group (this used to
  // throw)
  BOOST_CHECK(!f.has_attribute("noslash"));
  BOOST_CHECK(f.has_attribute("rootattr"));
  BOOST_CHECK(f.has_attribute("/rootattr"));
  // Scalar attributes (these used to need rank 1)
  BOOST_CHECK_CLOSE(f.read_attribute<double>("/Grp/sc"), 1.75, 1e-12);
  BOOST_CHECK_CLOSE(f.read_attribute<double>("rootattr"), 7.5, 1e-12);
  // Fixed length string array attribute (this used to read garbage)
  std::vector<std::string> fnames =
    f.read_attribute<std::vector<std::string> >("/Grp/fixnames");
  BOOST_CHECK_EQUAL(fnames.size(), 2u);
  BOOST_CHECK_EQUAL(fnames[0], "abcd");
  BOOST_CHECK_EQUAL(fnames[1], "ef");
  // A non string attribute read as strings (this used to segfault)
  BOOST_CHECK_THROW(f.read_attribute<std::vector<std::string> >("/Grp/vals"),
                    GeoCal::Exception);
}

BOOST_AUTO_TEST_SUITE_END()
