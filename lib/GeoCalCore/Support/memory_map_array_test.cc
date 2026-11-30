#include "unit_test_support.h"
#include <filesystem>
#include "memory_map_array.h"
#include <fstream>

using namespace GeoCal;

BOOST_FIXTURE_TEST_SUITE(memory_map_array, GlobalFixture)

BOOST_AUTO_TEST_CASE(basic_test)
{
  std::string fname = "test_out/memory_map_array.bin";
  MemoryMapArray<int, 2> m(fname, blitz::shape(5, 4),
                           MemoryMapArray<int, 2>::CREATE);
  BOOST_CHECK(m.data().shape()[0] == 5);
  BOOST_CHECK(m.data().shape()[1] == 4);
  int val = 0;
  for(int i = 0; i < 5; ++i)
    for(int j = 0; j < 4; ++j, ++val)
      m.data()(i, j) = val;
  m.flush();
  MemoryMapArray<int, 2> m2(fname, blitz::shape(5, 4));
  val = 0;
  for(int i = 0; i < 5; ++i)
    for(int j = 0; j < 4; ++j, ++val)
      BOOST_CHECK(m2.data()(i, j) == val);
}

BOOST_AUTO_TEST_CASE(update_and_errors)
{
  std::string fname = "test_out/memory_map_array2.bin";
  using mm = MemoryMapArray<double, 2>;
  {
    mm m(fname, blitz::shape(3, 2), mm::CREATE);
    BOOST_CHECK_EQUAL(m.file_name(), fname);
    m.data()(2, 1) = 5.5;
    m.data()(0, 0) = -1.5;
  }
  // Update changes the file, read only doesn't allow that (not tested, it
  // would be a segfault)
  {
    mm m(fname, blitz::shape(3, 2), mm::UPDATE);
    BOOST_CHECK_EQUAL(m.data()(2, 1), 5.5);
    m.data()(1, 1) = 7.25;
    m.flush();
  }
  {
    mm m(fname, blitz::shape(3, 2));
    const mm& mc = m;
    BOOST_CHECK_EQUAL(mc.data()(0, 0), -1.5);
    BOOST_CHECK_EQUAL(mc.data()(1, 1), 7.25);
    BOOST_CHECK_EQUAL(mc.data()(2, 1), 5.5);
    BOOST_CHECK_EQUAL(mc.data()(0, 1), 0.0);
  }
  // File too small for the requested size
  BOOST_CHECK_THROW(mm(fname, blitz::shape(30, 20)), Exception);
  BOOST_CHECK_THROW(mm(fname, blitz::shape(30, 20), mm::UPDATE), Exception);
  // Missing file
  BOOST_CHECK_THROW(mm("test_out/not_a_file_xyz.bin", blitz::shape(3, 2)),
                    Exception);
  BOOST_CHECK_THROW(
      mm("test_out/not_a_dir/f.bin", blitz::shape(3, 2), mm::CREATE),
      Exception);
}

BOOST_AUTO_TEST_CASE(offset)
{
  // Data starting part way into a file
  std::string fname = "test_out/memory_map_array3.bin";
  using mm = MemoryMapArray<int, 1>;
  {
    mm m(fname, blitz::shape(10), mm::CREATE, 16);
    for(int i = 0; i < 10; ++i)
      m.data()(i) = i * i;
  }
  mm m2(fname, blitz::shape(10), mm::READ, 16);
  for(int i = 0; i < 10; ++i)
    BOOST_CHECK_EQUAL(m2.data()(i), i * i);
  // Offset takes the file size to 16 + 40 bytes, so the larger one is too
  // big
  BOOST_CHECK_THROW(mm(fname, blitz::shape(10), mm::READ, 32), Exception);
  // Reading the same data directly from the file
  std::ifstream in(fname.c_str(), std::ios::binary);
  in.seekg(16 + 3 * 4);
  int v;
  in.read(reinterpret_cast<char*>(&v), 4);
  BOOST_CHECK_EQUAL(v, 9);
}

BOOST_AUTO_TEST_CASE(closes_file_on_throw)
{
  // Bug hunt finding 99: a constructor that throws must not leave its
  // file open.
  std::string fname = "test_out/memory_map_array_small.bin";
  using mm = MemoryMapArray<int, 1>;
  {
    mm m(fname, blitz::shape(2), mm::CREATE);
  }
  auto nfd = []() {
    return std::distance(std::filesystem::directory_iterator("/proc/self/fd"),
                         std::filesystem::directory_iterator());
  };
  auto n0 = nfd();
  for(int i = 0; i < 20; ++i)
    BOOST_CHECK_THROW(mm(fname, blitz::shape(10), mm::READ), Exception);
  BOOST_CHECK_EQUAL(nfd(), n0);
}

BOOST_AUTO_TEST_SUITE_END()
