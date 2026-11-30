#include "unit_test_support.h"
#include "tiled_file.h"
#include "coordinate_converter.h"
#include "unit_test_support.h"
#include <array>

using namespace GeoCal;

BOOST_FIXTURE_TEST_SUITE(tiled_file, GlobalFixture)

class TestClass : public TiledFile<int, 3> {
public:
  using index = TiledFile<int, 3>::index;
  using atype = blitz::Array<int, 3>;

  TestClass(const std::array<index, 3>& File_size,
            const std::array<index, 3>& Tile_size, unsigned int Number_tile = 4)
    : TiledFile<int, 3>(File_size, Tile_size, Number_tile),
      data(blitz::shape(static_cast<int>(File_size[0]),
                        static_cast<int>(File_size[1]),
                        static_cast<int>(File_size[2])))
  {
    data = 0;
  }
  void read_tile(const std::array<index, 3>& Min_index,
                 const std::array<index, 3>& Max_index, int* Res) const override
  {
    for(int i1 = static_cast<int>(Min_index[0]); i1 < Max_index[0]; ++i1)
      for(int i2 = static_cast<int>(Min_index[1]); i2 < Max_index[1]; ++i2)
        for(int i3 = static_cast<int>(Min_index[2]); i3 < Max_index[2];
            ++i3, ++Res)
          *Res = data(i1, i2, i3);
  }
  void write_tile(const std::array<index, 3>& Min_index,
                  const std::array<index, 3>& Max_index,
                  const int* V) const override
  {
    if(fail_write)
      throw Exception("write_tile failed");
    for(int i1 = static_cast<int>(Min_index[0]); i1 < Max_index[0]; ++i1)
      for(int i2 = static_cast<int>(Min_index[1]); i2 < Max_index[1]; ++i2)
        for(int i3 = static_cast<int>(Min_index[2]); i3 < Max_index[2];
            ++i3, ++V)
          data(i1, i2, i3) = *V;
  }
  mutable atype data;
  bool fail_write = false;
};

using atype = std::array<std::ptrdiff_t, 3>;
BOOST_AUTO_TEST_CASE(basic_test)
{
  atype fsize = {{10, 20, 30}};
  atype tsize = {{5, 6, 7}};
  TestClass tc(fsize, tsize);
  BOOST_CHECK(tc.number_swap() == 0);
  BOOST_CHECK(tc.size() == fsize);
  BOOST_CHECK(tc.tile_size() == tsize);
  tc.data(1, 2, 3) = 0;
  tc(1, 2, 3) = 1;
  BOOST_CHECK(tc.number_swap() == 1);
  BOOST_CHECK(tc(1, 2, 3) == 1);
  BOOST_CHECK(tc.data(1, 2, 3) == 0);
  tc.flush();
  BOOST_CHECK(tc.number_swap() == 1);
  BOOST_CHECK(tc(1, 2, 3) == 1);
  BOOST_CHECK(tc.data(1, 2, 3) == 1);
  int val = 0;
  for(int i1 = 0; i1 < tc.size()[0]; ++i1)
    for(int i2 = 0; i2 < tc.size()[1]; ++i2)
      for(int i3 = 0; i3 < tc.size()[2]; ++i3, ++val)
        tc(i1, i2, i3) = val;
  val = 0;
  tc.flush();
  for(int i1 = 0; i1 < tc.size()[0]; ++i1)
    for(int i2 = 0; i2 < tc.size()[1]; ++i2)
      for(int i3 = 0; i3 < tc.size()[2]; ++i3, ++val) {
        BOOST_CHECK(tc.data(i1, i2, i3) == val);
        BOOST_CHECK(tc(i1, i2, i3) == val);
      }
  tc(1, 2, 3) = 1;
  ++tc(1, 2, 3);
  BOOST_CHECK(tc(1, 2, 3) == 2);
  --tc(1, 2, 3);
  BOOST_CHECK(tc(1, 2, 3) == 1);
  tc(1, 2, 3) += 10;
  BOOST_CHECK(tc(1, 2, 3) == 11);
  tc(1, 2, 3) -= 10;
  BOOST_CHECK(tc(1, 2, 3) == 1);
  tc(1, 2, 3) *= 10;
  BOOST_CHECK(tc(1, 2, 3) == 10);
  tc(1, 2, 3) /= 10;
  BOOST_CHECK(tc(1, 2, 3) == 1);

  atype mini = {{2, 3, 4}};
  atype maxi = {{5, 10, 23}};
  blitz::Array<int, 3> r = tc.read(mini, maxi);
  BOOST_CHECK(r.shape()[0] == 3);
  BOOST_CHECK(r.shape()[1] == 7);
  BOOST_CHECK(r.shape()[2] == 19);
  for(int i1 = 2; i1 < 5; ++i1)
    for(int i2 = 3; i2 < 10; ++i2)
      for(int i3 = 4; i3 < 23; ++i3)
        BOOST_CHECK_EQUAL(r(i1 - 2, i2 - 3, i3 - 4), tc(i1, i2, i3));
}

// 2D version, with access to the protected clear_tile and counters on
// the number of reads and writes of tiles.
class TestClass2 : public TiledFile<int, 2> {
public:
  using index = TiledFile<int, 2>::index;
  using arr2 = std::array<index, 2>;
  TestClass2(const arr2& File_size, const arr2& Tile_size,
             unsigned int Number_tile = 2)
    : TiledFile<int, 2>(File_size, Tile_size, Number_tile),
      data(blitz::shape(static_cast<int>(File_size[0]),
                        static_cast<int>(File_size[1])))
  {
    for(int i = 0; i < File_size[0]; ++i)
      for(int j = 0; j < File_size[1]; ++j)
        data(i, j) = 100 * i + j;
  }
  void clear() const { clear_tile(); }
  void read_tile(const arr2& Min_index, const arr2& Max_index,
                 int* Res) const override
  {
    ++nread;
    for(int i = static_cast<int>(Min_index[0]); i < Max_index[0]; ++i)
      for(int j = static_cast<int>(Min_index[1]); j < Max_index[1]; ++j, ++Res)
        *Res = data(i, j);
  }
  void write_tile(const arr2& Min_index, const arr2& Max_index,
                  const int* V) const override
  {
    ++nwrite;
    for(int i = static_cast<int>(Min_index[0]); i < Max_index[0]; ++i)
      for(int j = static_cast<int>(Min_index[1]); j < Max_index[1]; ++j, ++V)
        data(i, j) = *V;
  }
  mutable blitz::Array<int, 2> data;
  mutable int nread{0};
  mutable int nwrite{0};
};

using atype2 = std::array<std::ptrdiff_t, 2>;

BOOST_AUTO_TEST_CASE(failed_write_drops_tile)
{
  // A tile that can't be written is dropped, so a later flush (a
  // destructor's) doesn't write it again and the cache matches the
  // file (finding 74)
  atype fsize = {{10, 20, 30}};
  atype tsize = {{5, 6, 7}};
  TestClass tc(fsize, tsize, 1);
  const TestClass& ctc = tc;
  tc(1, 2, 3) = 5;
  tc.fail_write = true;
  BOOST_CHECK_THROW(tc.flush(), Exception);
  BOOST_CHECK_NO_THROW(tc.flush());
  BOOST_CHECK_EQUAL(ctc(1, 2, 3), 0);
  // The same when the tile is swapped out
  tc(1, 2, 3) = 7;
  BOOST_CHECK_THROW((void)ctc(9, 19, 29), Exception);
  BOOST_CHECK_NO_THROW(tc.flush());
  BOOST_CHECK_EQUAL(ctc(9, 19, 29), 0);
  BOOST_CHECK_EQUAL(ctc(1, 2, 3), 0);
  tc.fail_write = false;
  tc(1, 2, 3) = 8;
  tc.flush();
  BOOST_CHECK_EQUAL(tc.data(1, 2, 3), 8);
}

BOOST_AUTO_TEST_CASE(reference_operators)
{
  // Each compound operator on the proxy returned by operator() should
  // act as it does on a plain int, and mark the tile as changed so it
  // gets written back by flush.
  atype2 fsize = {{6, 8}};
  atype2 tsize = {{3, 4}};
  TestClass2 tc(fsize, tsize);
  atype2 pt = {{4, 5}};
  tc(pt) = 17;
  tc(pt) %= 5;
  BOOST_CHECK_EQUAL(static_cast<int>(tc(pt)), 2);
  tc(pt) = 12;
  tc(pt) &= 6;
  BOOST_CHECK_EQUAL(static_cast<int>(tc(pt)), 4);
  tc(pt) |= 3;
  BOOST_CHECK_EQUAL(static_cast<int>(tc(pt)), 7);
  tc(pt) ^= 5;
  BOOST_CHECK_EQUAL(static_cast<int>(tc(pt)), 2);
  tc(pt) *= 7;
  BOOST_CHECK_EQUAL(static_cast<int>(tc(pt)), 14);
  int old = tc(pt)++;
  BOOST_CHECK_EQUAL(old, 14);
  BOOST_CHECK_EQUAL(static_cast<int>(tc(pt)), 15);
  old = tc(pt)--;
  BOOST_CHECK_EQUAL(old, 15);
  BOOST_CHECK_EQUAL(static_cast<int>(tc(pt)), 14);
  // Not yet written to the underlying data
  BOOST_CHECK_EQUAL(tc.data(4, 5), 405);
  tc.flush();
  BOOST_CHECK_EQUAL(tc.data(4, 5), 14);
  BOOST_CHECK_EQUAL(tc.nwrite, 1);
  // Flushing again does nothing, since nothing is changed.
  tc.flush();
  BOOST_CHECK_EQUAL(tc.nwrite, 1);
}

BOOST_AUTO_TEST_CASE(tile_swap)
{
  // 2 tiles of size 3x4 in a 6x8 file: 4 tile locations. Walk around
  // them to force eviction, and check that changes aren't lost.
  atype2 fsize = {{6, 8}};
  atype2 tsize = {{3, 4}};
  TestClass2 tc(fsize, tsize, 2);
  BOOST_CHECK_EQUAL(tc.number_tile(), 2);
  BOOST_CHECK_EQUAL((static_cast<const TiledFile<int, 2>&>(tc).number_tile()),
                    2);
  atype2 p00 = {{0, 0}}, p01 = {{0, 5}}, p10 = {{4, 1}}, p11 = {{5, 7}};
  BOOST_CHECK_EQUAL(static_cast<int>(tc(p00)), 0);
  BOOST_CHECK_EQUAL(static_cast<int>(tc(p01)), 5);
  BOOST_CHECK_EQUAL(tc.number_swap(), 2u);
  // In cache, no new swap
  BOOST_CHECK_EQUAL(static_cast<int>(tc(p00)), 0);
  BOOST_CHECK_EQUAL(tc.number_swap(), 2u);
  tc(p00) = -1;
  // Evicts the first tile (which is changed), so it gets written
  BOOST_CHECK_EQUAL(static_cast<int>(tc(p10)), 401);
  BOOST_CHECK_EQUAL(tc.nwrite, 1);
  BOOST_CHECK_EQUAL(tc.data(0, 0), -1);
  BOOST_CHECK_EQUAL(static_cast<int>(tc(p11)), 507);
  // Read it back from the file
  BOOST_CHECK_EQUAL(static_cast<int>(tc(p00)), -1);
  // Out of range index
  atype2 bad = {{6, 0}};
  BOOST_CHECK_THROW(tc(bad), Exception);
  // clear_tile forgets the cache, so the next access rereads
  int nr = tc.nread;
  BOOST_CHECK_EQUAL(static_cast<int>(tc(p00)), -1);
  BOOST_CHECK_EQUAL(tc.nread, nr);
  tc.clear();
  BOOST_CHECK_EQUAL(static_cast<int>(tc(p00)), -1);
  BOOST_CHECK_EQUAL(tc.nread, nr + 1);
}

BOOST_AUTO_TEST_CASE(bad_construction)
{
  atype2 fsize = {{6, 8}};
  atype2 tsize = {{3, 4}};
  atype2 zero = {{0, 4}};
  BOOST_CHECK_THROW(TestClass2(zero, tsize), Exception);
  BOOST_CHECK_THROW(TestClass2(fsize, zero), Exception);
}

BOOST_AUTO_TEST_CASE(read_write_arrays)
{
  atype2 fsize = {{6, 8}};
  atype2 tsize = {{3, 4}};
  TestClass2 tc(fsize, tsize);
  atype2 mn = {{1, 2}}, mx = {{5, 7}};
  // read goes straight to the file, ignoring the cache.
  blitz::Array<int, 2> r = tc.read(mn, mx);
  BOOST_CHECK_EQUAL(r.rows(), 4);
  BOOST_CHECK_EQUAL(r.cols(), 5);
  for(int i = 0; i < 4; ++i)
    for(int j = 0; j < 5; ++j)
      BOOST_CHECK_EQUAL(r(i, j), 100 * (i + 1) + j + 2);
  // write a subset, and read it back
  blitz::Array<int, 2> w(blitz::shape(2, 3));
  for(int i = 0; i < 2; ++i)
    for(int j = 0; j < 3; ++j)
      w(i, j) = -10 * i - j;
  atype2 wmn = {{2, 4}};
  tc.write(wmn, w);
  for(int i = 0; i < 2; ++i)
    for(int j = 0; j < 3; ++j)
      BOOST_CHECK_EQUAL(tc.data(2 + i, 4 + j), -10 * i - j);
  BOOST_CHECK_EQUAL(tc.data(1, 4), 104);
  BOOST_CHECK_EQUAL(tc.data(4, 4), 404);
  // Raw pointer versions
  std::array<int, 6> buf{};
  atype2 wmx = {{4, 7}};
  tc.read_ptr(wmn, wmx, buf.data());
  BOOST_CHECK_EQUAL(buf[0], 0);
  BOOST_CHECK_EQUAL(buf[5], -12);
  for(int i = 0; i < 6; ++i)
    buf[static_cast<std::size_t>(i)] = 1000 + i;
  tc.write_ptr(wmn, wmx, buf.data());
  BOOST_CHECK_EQUAL(tc.data(3, 6), 1005);
  // write takes any blitz::Array, including one that isn't contiguous
  // in C order (here a transpose, and a strided slice).
  blitz::Array<int, 2> wt(3, 2);
  for(int i = 0; i < 3; ++i)
    for(int j = 0; j < 2; ++j)
      wt(i, j) = 50 + 10 * j + i;
  tc.write(wmn, wt.transpose(blitz::secondDim, blitz::firstDim));
  for(int i = 0; i < 2; ++i)
    for(int j = 0; j < 3; ++j)
      BOOST_CHECK_EQUAL(tc.data(2 + i, 4 + j), 50 + 10 * i + j);
  blitz::Array<int, 2> big(4, 6);
  for(int i = 0; i < 4; ++i)
    for(int j = 0; j < 6; ++j)
      big(i, j) = 70 + 10 * i + j;
  tc.write(wmn, big(blitz::Range(0, 2, 2), blitz::Range(0, 4, 2)));
  for(int i = 0; i < 2; ++i)
    for(int j = 0; j < 3; ++j)
      BOOST_CHECK_EQUAL(tc.data(2 + i, 4 + j), 70 + 20 * i + 2 * j);
}

BOOST_AUTO_TEST_CASE(range_errors)
{
  atype2 fsize = {{6, 8}};
  atype2 tsize = {{3, 4}};
  TestClass2 tc(fsize, tsize);
  atype2 ok_mn = {{1, 1}}, ok_mx = {{3, 3}};
  atype2 neg = {{-1, 0}};
  atype2 empty_mx = {{1, 3}}; // Max_index == Min_index in first dimension
  atype2 too_big = {{7, 3}};
  blitz::Array<int, 2> w(blitz::shape(2, 2));
  std::array<int, 4> buf = {0, 0, 0, 0};
  BOOST_CHECK_NO_THROW(tc.read(ok_mn, ok_mx));
  BOOST_CHECK_THROW(tc.read(neg, ok_mx), Exception);
  BOOST_CHECK_THROW(tc.read(ok_mn, empty_mx), Exception);
  BOOST_CHECK_THROW(tc.read(ok_mn, too_big), Exception);
  BOOST_CHECK_THROW(tc.read_ptr(neg, ok_mx, buf.data()), Exception);
  BOOST_CHECK_THROW(tc.write_ptr(ok_mn, too_big, buf.data()), Exception);
  BOOST_CHECK_THROW(tc.write(neg, w), Exception);
  atype2 last = {{5, 7}};
  BOOST_CHECK_THROW(tc.write(last, w), Exception);
}

BOOST_AUTO_TEST_CASE(base_class_interface)
{
  // Use the type independent interface through TiledFileBase.
  atype2 fsize = {{6, 8}};
  atype2 tsize = {{3, 4}};
  TestClass2 tc(fsize, tsize);
  TiledFileBase<2>& b = tc;
  BOOST_CHECK(b.size() == fsize);
  BOOST_CHECK(b.tile_size() == tsize);
  BOOST_CHECK_EQUAL(b.number_tile(), 2u);
  atype2 pt = {{3, 6}};
  BOOST_CHECK_EQUAL(b.get_int(pt), 306);
  BOOST_CHECK_CLOSE(b.get_double(pt), 306.0, 1e-8);
  b.write_int(pt, 77);
  BOOST_CHECK_EQUAL(b.get_int(pt), 77);
  b.write_double(pt, 12.6); // Converted to int type, truncating
  BOOST_CHECK_EQUAL(b.get_int(pt), 12);
  BOOST_CHECK_CLOSE(b.get_double(pt), 12.0, 1e-8);
  b.flush();
  atype2 mn = {{2, 1}}, mx = {{4, 4}};
  std::array<int, 6> ri{};
  std::array<double, 6> rd{};
  b.read_int(mn, mx, ri.data());
  b.read_double(mn, mx, rd.data());
  for(int i = 0; i < 2; ++i)
    for(int j = 0; j < 3; ++j) {
      BOOST_CHECK_EQUAL(ri[static_cast<std::size_t>(3 * i + j)],
                        100 * (i + 2) + j + 1);
      BOOST_CHECK_CLOSE(rd[static_cast<std::size_t>(3 * i + j)],
                        100.0 * (i + 2) + j + 1, 1e-8);
    }
  std::array<int, 6> wi = {1, 2, 3, 4, 5, 6};
  b.write_int_arr(mn, mx, wi.data());
  BOOST_CHECK_EQUAL(tc.data(2, 1), 1);
  BOOST_CHECK_EQUAL(tc.data(3, 3), 6);
  std::array<double, 6> wd = {-1.9, 2.2, 3.5, 4.9, 5.0, 6.1};
  b.write_double_arr(mn, mx, wd.data());
  BOOST_CHECK_EQUAL(tc.data(2, 1), -1); // truncation toward zero
  BOOST_CHECK_EQUAL(tc.data(2, 2), 2);
  BOOST_CHECK_EQUAL(tc.data(3, 2), 5);
  BOOST_CHECK_EQUAL(tc.data(3, 3), 6);
  // Bad ranges
  atype2 neg = {{-1, 0}};
  BOOST_CHECK_THROW(b.read_int(neg, mx, ri.data()), Exception);
  BOOST_CHECK_THROW(b.read_double(neg, mx, rd.data()), Exception);
}

BOOST_AUTO_TEST_CASE(map_info_default)
{
  // The default is no map information, and it can't be set.
  atype2 fsize = {{6, 8}};
  atype2 tsize = {{3, 4}};
  TestClass2 tc(fsize, tsize);
  TiledFileBase<2>& b = tc;
  BOOST_CHECK(!b.has_map_info());
  BOOST_CHECK(!b.can_set_map_info());
  BOOST_CHECK_THROW(b.map_info(), Exception);
  BOOST_CHECK_THROW(b.map_info(MapInfo(std::make_shared<GeodeticConverter>(), 0,
                                       0, 1, 1, 10, 10)),
                    Exception);
}

BOOST_AUTO_TEST_SUITE_END()
