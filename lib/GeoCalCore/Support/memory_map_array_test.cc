#include "unit_test_support.h"
#include "memory_map_array.h"
#include <boost/filesystem.hpp>

using namespace GeoCal;

BOOST_FIXTURE_TEST_SUITE(memory_map_array, GlobalFixture)

BOOST_AUTO_TEST_CASE(basic_test)
{
  std::string fname = "test_out/memory_map_array.bin";
  MemoryMapArray<int, 2> m(fname, boost::extents[5][4], 
			   MemoryMapArray<int, 2>::CREATE);
  BOOST_CHECK(m.data().shape()[0] ==5);
  BOOST_CHECK(m.data().shape()[1] ==4);
  int val = 0;
  for(boost::multi_array_types::index i = 0; i < 5; ++i)
    for(boost::multi_array_types::index j = 0; j < 4; 
	++j, ++val)
      m.data()[i][j] = val;
  m.flush();
  MemoryMapArray<int, 2> m2(fname, boost::extents[5][4]);
  val = 0;
  for(boost::multi_array_types::index i = 0; i < 5; ++i)
    for(boost::multi_array_types::index j = 0; j < 4; 
	++j, ++val)
      BOOST_CHECK(m2.data()[i][j] ==val);
}

BOOST_AUTO_TEST_CASE(closes_file_on_throw)
{
  // Bug hunt finding 99: a constructor that throws must not leave its
  // file open.
  std::string fname = "test_out/memory_map_array_small.bin";
  typedef MemoryMapArray<int, 1> mm;
  {
    mm m(fname, boost::extents[2], mm::CREATE);
  }
  int n0 = (int) std::distance(boost::filesystem::directory_iterator("/proc/self/fd"),
			       boost::filesystem::directory_iterator());
  for(int i = 0; i < 20; ++i)
    BOOST_CHECK_THROW(mm m2(fname, boost::extents[10], mm::READ), Exception);
  int n1 = (int) std::distance(boost::filesystem::directory_iterator("/proc/self/fd"),
			       boost::filesystem::directory_iterator());
  BOOST_CHECK_EQUAL(n1, n0);
}

BOOST_AUTO_TEST_SUITE_END()
