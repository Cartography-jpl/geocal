#include "unit_test_support.h"
#include "tile.h"

using namespace GeoCal;

BOOST_FIXTURE_TEST_SUITE(tile, GlobalFixture)

using atype = boost::array<std::ptrdiff_t, 3>;
BOOST_AUTO_TEST_CASE(tile_constructor)
{
  Tile<int, 3> t;
  atype i = {{0, 0, 0}};
  BOOST_CHECK(!t.changed);
  BOOST_CHECK(!t.in_tile(i));
}

BOOST_AUTO_TEST_CASE(tile_use)
{
  Tile<int, 3> t;
  atype mini = {{10, 20, 30}};
  atype maxi = {{30, 40, 80}};
  t.swap(mini, maxi);
  atype i = {{15, 25, 35}};
  BOOST_CHECK(!t.changed);
  BOOST_CHECK(t.in_tile(i));
  t(i) = 5;
  BOOST_CHECK(t(i) == 5);
  t.changed = true;
  t.swap(mini, maxi);
  BOOST_CHECK(!t.changed);
  BOOST_CHECK(t.min_index() == mini);
  BOOST_CHECK(t.max_index() == maxi);
}

BOOST_AUTO_TEST_CASE(tile_layout)
{
  // data_ptr() is the element at min_index(), and the data is contiguous
  // in C order (what TiledFile's read_tile and write_tile expect).
  Tile<int, 3> t;
  atype mini = {{10, 20, 30}};
  atype maxi = {{12, 23, 34}};
  t.swap(mini, maxi);
  int* p = t.data_ptr();
  for(int k = 0; k < 2 * 3 * 4; ++k)
    p[k] = k;
  BOOST_CHECK_EQUAL(t(mini), 0);
  BOOST_CHECK_EQUAL(t(atype{{10, 20, 31}}), 1);
  BOOST_CHECK_EQUAL(t(atype{{10, 21, 30}}), 4);
  BOOST_CHECK_EQUAL(t(atype{{11, 20, 30}}), 12);
  BOOST_CHECK_EQUAL(t(atype{{11, 22, 33}}), 23);
  BOOST_CHECK(!t.in_tile(maxi));
  BOOST_CHECK(!t.in_tile(atype{{9, 20, 30}}));
  // Swapping to an empty range empties the tile.
  t.swap(atype{}, atype{});
  BOOST_CHECK(!t.in_tile(atype{}));
  BOOST_CHECK(!t.in_tile(mini));
  // An empty range away from 0 (blitz would add an offset to its null
  // data pointer), and then a real tile again.
  t.swap(mini, mini);
  BOOST_CHECK(!t.in_tile(mini));
  t.swap(mini, maxi);
  BOOST_CHECK(t.in_tile(mini));
  t(mini) = 5;
  BOOST_CHECK_EQUAL(t.data_ptr()[0], 5);
  BOOST_CHECK(t.max_index() == maxi);
}

BOOST_AUTO_TEST_CASE(tile_copy)
{
  // Copies don't share data (copying a blitz::Array would).
  Tile<int, 2> t;
  boost::array<std::ptrdiff_t, 2> mini = {{5, 6}};
  boost::array<std::ptrdiff_t, 2> maxi = {{7, 9}};
  t.swap(mini, maxi);
  t(mini) = 1;
  t.changed = true;
  Tile<int, 2> t2(t);
  BOOST_CHECK(t2.changed);
  BOOST_CHECK(t2.min_index() == mini);
  BOOST_CHECK(t2.max_index() == maxi);
  BOOST_CHECK_EQUAL(t2(mini), 1);
  t2(mini) = 2;
  BOOST_CHECK_EQUAL(t(mini), 1);
  Tile<int, 2> t3;
  t3 = t;
  t3(mini) = 3;
  BOOST_CHECK_EQUAL(t(mini), 1);
  BOOST_CHECK(t3.min_index() == mini);
  // A copy of an empty tile is empty.
  Tile<int, 2> te;
  Tile<int, 2> te2(te);
  BOOST_CHECK(!te2.in_tile(mini));
  te2.swap(mini, maxi);
  BOOST_CHECK(te2.in_tile(mini));
  BOOST_CHECK(!te.in_tile(mini));
}

BOOST_AUTO_TEST_SUITE_END()
