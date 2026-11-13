#include <blitz/array.h>
#include "unit_test_support.h"
#include "geocal_serialize_support.h"
#ifdef GEOCAL_HAVE_BOOST_SERIALIZATION
#include <boost/archive/polymorphic_xml_iarchive.hpp>
#include <boost/archive/polymorphic_xml_oarchive.hpp>
#endif

using namespace GeoCal;
BOOST_FIXTURE_TEST_SUITE(blitz_array_serialize_support, GlobalFixture)

BOOST_AUTO_TEST_CASE(serialization)
{
  if(!have_serialize_supported())
    return;
  blitz::Array<double, 1> d(3);
  d = 1, 2, 3;
#ifdef GEOCAL_HAVE_BOOST_SERIALIZATION
  std::ostringstream os;
  {
    boost::archive::polymorphic_xml_oarchive oa(os);
    oa << GEOCAL_NVP(d);
  }
  if(false)
    std::cerr << os.str();

  std::istringstream is(os.str());
  boost::archive::polymorphic_xml_iarchive ia(is);
  blitz::Array<double, 1> dr;
  ia >> GEOCAL_NVP(dr);
  BOOST_CHECK_EQUAL(d.rows(), dr.rows());
  BOOST_CHECK_MATRIX_CLOSE(d, dr);
#endif
}

#ifdef GEOCAL_HAVE_BOOST_SERIALIZATION
namespace {
std::string write_arr(const blitz::Array<double, 2>& d)
{
  std::ostringstream os;
  {
    boost::archive::polymorphic_xml_oarchive oa(os);
    oa << GEOCAL_NVP(d);
  }
  return os.str();
}
void read_arr(const std::string& S, blitz::Array<double, 2>& d)
{
  std::istringstream is(S);
  boost::archive::polymorphic_xml_iarchive ia(is);
  ia >> GEOCAL_NVP(d);
}
}
#endif

// Arrays that aren't row-major contiguous are written in row-major order
// (column-major and reversed arrays used to be written in memory order,
// and strided ones refused), and a column-major target is loaded correctly
// (it used to be filled in memory order).
BOOST_AUTO_TEST_CASE(storage_order)
{
  if(!have_serialize_supported())
    return;
#ifdef GEOCAL_HAVE_BOOST_SERIALIZATION
  blitz::Array<double, 2> rm(3, 4);
  for(int i = 0; i < 3; ++i)
    for(int j = 0; j < 4; ++j)
      rm(i, j) = i * 10 + j;
  blitz::Array<double, 2> cm(3, 4, blitz::ColumnMajorArray<2>());
  cm = rm;
  // Same archive as the row-major array
  BOOST_CHECK_EQUAL(write_arr(cm), write_arr(rm));
  blitz::Array<double, 2> r1;
  read_arr(write_arr(cm), r1);
  BOOST_CHECK_MATRIX_CLOSE(r1, rm);
  // Column-major target
  blitz::Array<double, 2> r2(1, 1, blitz::ColumnMajorArray<2>());
  read_arr(write_arr(rm), r2);
  BOOST_CHECK_MATRIX_CLOSE(r2, rm);
  // Reversed and strided
  blitz::Array<double, 2> rev = rm.reverse(blitz::firstDim);
  blitz::Array<double, 2> r3;
  read_arr(write_arr(rev), r3);
  BOOST_CHECK_MATRIX_CLOSE(r3, rev);
  blitz::Array<double, 2> str = rm(blitz::Range::all(), blitz::Range(0, 3, 2));
  blitz::Array<double, 2> r4;
  read_arr(write_arr(str), r4);
  BOOST_CHECK_MATRIX_CLOSE(r4, str);
#endif
}

BOOST_AUTO_TEST_SUITE_END()
  
