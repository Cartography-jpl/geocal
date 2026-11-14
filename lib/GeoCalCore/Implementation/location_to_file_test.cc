#include "unit_test_support.h"
#include "location_to_file.h"
#include <algorithm>

using namespace GeoCal;

BOOST_FIXTURE_TEST_SUITE(location_to_file, GlobalFixture)

BOOST_AUTO_TEST_CASE(basic_test)
{
  LocationToFile lf;
  lf.add(1, 1, 3, 4, "file1");
  lf.add(3, 4, 5, 6, "file2");
  lf.add(7, 7, 8, 9, "file3");
  BOOST_CHECK_EQUAL(lf.find(1, 1), "file1");
  BOOST_CHECK_EQUAL(lf.find(3, 4), "file2");
  BOOST_CHECK_EQUAL(lf.find(5, 4), "");
  BOOST_CHECK_EQUAL(lf.find(6, 7), "");
  BOOST_CHECK_EQUAL(lf.find(7, 7), "file3");
  std::vector<std::string> flist = lf.find_region(2, 2, 2, 3);
  // Sort so we can test files w/o worrying about order they are returned.
  std::ranges::sort(flist);
  BOOST_CHECK_EQUAL(static_cast<int>(flist.size()), 2);
  BOOST_CHECK_EQUAL(flist[0], "file1");
  BOOST_CHECK_EQUAL(flist[1], "file2");
  flist = lf.find_region(7, 4, 1, 1);
  BOOST_CHECK_EQUAL(static_cast<int>(flist.size()), 0);
  flist = lf.find_region(2, 3, 10, 10);
  std::ranges::sort(flist);
  BOOST_CHECK_EQUAL(static_cast<int>(flist.size()), 3);
  BOOST_CHECK_EQUAL(flist[0], "file1");
  BOOST_CHECK_EQUAL(flist[1], "file2");
  BOOST_CHECK_EQUAL(flist[2], "file3");
}

BOOST_AUTO_TEST_CASE(empty_and_edges)
{
  LocationToFile lf;
  BOOST_CHECK_EQUAL(lf.find(0, 0), "");
  BOOST_CHECK_EQUAL(static_cast<int>(lf.find_region(0, 0, 10, 10).size()), 0);
  // Range is x1 <= x < x2, y1 <= y < y2, including negative coordinates.
  lf.add(-10, -20, 0, -5, "neg");
  BOOST_CHECK_EQUAL(lf.find(-10, -20), "neg");
  BOOST_CHECK_EQUAL(lf.find(-1, -6), "neg");
  BOOST_CHECK_EQUAL(lf.find(0, -6), "");
  BOOST_CHECK_EQUAL(lf.find(-1, -5), "");
  BOOST_CHECK_EQUAL(lf.find(-11, -20), "");
  BOOST_CHECK_EQUAL(lf.find(-10, -21), "");
  // A region just touching the edge doesn't overlap, one pixel in does.
  BOOST_CHECK_EQUAL(static_cast<int>(lf.find_region(0, -20, 5, 5).size()), 0);
  BOOST_CHECK_EQUAL(static_cast<int>(lf.find_region(-1, -20, 5, 5).size()), 1);
  BOOST_CHECK_EQUAL(static_cast<int>(lf.find_region(-20, -5, 30, 30).size()),
                    0);
  // Single pixel region
  lf.add(5, 5, 6, 6, "one");
  BOOST_CHECK_EQUAL(lf.find(5, 5), "one");
  BOOST_CHECK_EQUAL(lf.find(6, 5), "");
  BOOST_CHECK_EQUAL(lf.find(5, 6), "");
  std::ostringstream os;
  os << lf;
  BOOST_CHECK_EQUAL(os.str(), "Location to file with 2 entries\n");
}

BOOST_AUTO_TEST_CASE(overlapping_regions)
{
  LocationToFile lf;
  lf.add(0, 0, 10, 10, "a");
  lf.add(5, 5, 15, 15, "b");
  lf.add(5, 5, 8, 8, "c");
  BOOST_CHECK_EQUAL(lf.find(2, 2), "a");
  BOOST_CHECK_EQUAL(lf.find(12, 12), "b");
  // Overlap: find gives the file added first, find_region all of them in
  // the order they were added (GdalMultiFile and the CartLab multifiles
  // use the first one that has the point).
  BOOST_CHECK_EQUAL(lf.find(6, 6), "a");
  BOOST_CHECK_EQUAL(lf.find(9, 9), "a");
  BOOST_CHECK_EQUAL(lf.find(10, 10), "b");
  std::vector<std::string> flist = lf.find_region(6, 6, 1, 1);
  BOOST_CHECK_EQUAL(static_cast<int>(flist.size()), 3);
  BOOST_CHECK_EQUAL(flist[0], "a");
  BOOST_CHECK_EQUAL(flist[1], "b");
  BOOST_CHECK_EQUAL(flist[2], "c");
  flist = lf.find_region(9, 9, 1, 1);
  BOOST_CHECK_EQUAL(static_cast<int>(flist.size()), 2);
  BOOST_CHECK_EQUAL(flist[0], "a");
  BOOST_CHECK_EQUAL(flist[1], "b");
  // Same range added twice gives both names back
  lf.add(100, 100, 110, 110, "dup1");
  lf.add(100, 100, 110, 110, "dup2");
  BOOST_CHECK_EQUAL(static_cast<int>(lf.find_region(105, 105, 1, 1).size()), 2);
  BOOST_CHECK_EQUAL(lf.find(105, 105), "dup1");
  // Added later but lower in the tree: order is still the order added.
  for(int i = 0; i < 100; ++i)
    lf.add(200 + i, 200, 201 + i, 201, "x" + std::to_string(i));
  lf.add(150, 150, 400, 400, "big");
  flist = lf.find_region(250, 200, 1, 1);
  BOOST_CHECK_EQUAL(static_cast<int>(flist.size()), 2);
  BOOST_CHECK_EQUAL(flist[0], "x50");
  BOOST_CHECK_EQUAL(flist[1], "big");
}

BOOST_AUTO_TEST_CASE(many_regions)
{
  // A grid of tiles, compared to the obvious calculation of the answer.
  // Tiles are 7 wide by 5 high, with a gap column every 4th tile.
  LocationToFile lf;
  const int ntx = 30, nty = 30, tw = 7, th = 5;
  for(int i = 0; i < ntx; i++)
    for(int j = 0; j < nty; j++)
      if(i % 4 != 3)
        lf.add(i * tw, j * th, (i + 1) * tw, (j + 1) * th,
               "t" + std::to_string(i) + "_" + std::to_string(j));
  for(int x = -3; x < ntx * tw + 3; x += 3)
    for(int y = -2; y < nty * th + 2; y += 4) {
      std::string expect;
      if(x >= 0 && y >= 0 && x < ntx * tw && y < nty * th) {
        int i = x / tw, j = y / th;
        if(i % 4 != 3)
          expect = "t" + std::to_string(i) + "_" + std::to_string(j);
      }
      BOOST_CHECK_EQUAL(lf.find(x, y), expect);
    }
  // A region spanning 3x2 tiles, with the middle column being a gap column
  std::vector<std::string> flist =
      lf.find_region(2 * tw + 1, 4 * th + 1, 2 * tw, th + 1);
  BOOST_CHECK_EQUAL(static_cast<int>(flist.size()), 2 * 2);
  // A region that covers everything
  BOOST_CHECK_EQUAL(
      static_cast<int>(lf.find_region(-5, -5, 10000, 10000).size()),
      (ntx - ntx / 4) * nty);
}

BOOST_AUTO_TEST_CASE(shared_edges)
{
  // Tiles that share an edge or a corner don't overlap: each pixel is in
  // exactly one tile.
  LocationToFile lf;
  lf.add(0, 0, 10, 10, "a");
  lf.add(10, 0, 20, 10, "b");
  lf.add(0, 10, 10, 20, "c");
  lf.add(10, 10, 20, 20, "d");
  BOOST_CHECK_EQUAL(lf.find(9, 9), "a");
  BOOST_CHECK_EQUAL(lf.find(10, 9), "b");
  BOOST_CHECK_EQUAL(lf.find(9, 10), "c");
  BOOST_CHECK_EQUAL(lf.find(10, 10), "d");
  BOOST_CHECK_EQUAL(lf.find(20, 10), "");
  BOOST_CHECK_EQUAL(lf.find(10, 20), "");
  std::vector<std::string> flist = lf.find_region(9, 9, 1, 1);
  BOOST_CHECK_EQUAL(static_cast<int>(flist.size()), 1);
  BOOST_CHECK_EQUAL(flist[0], "a");
  flist = lf.find_region(9, 0, 2, 1);
  std::ranges::sort(flist);
  BOOST_CHECK_EQUAL(static_cast<int>(flist.size()), 2);
  BOOST_CHECK_EQUAL(flist[0], "a");
  BOOST_CHECK_EQUAL(flist[1], "b");
  flist = lf.find_region(9, 9, 2, 2);
  BOOST_CHECK_EQUAL(static_cast<int>(flist.size()), 4);
  // Region ending exactly at a tile's start doesn't include it.
  BOOST_CHECK_EQUAL(static_cast<int>(lf.find_region(0, 0, 10, 10).size()), 1);
  BOOST_CHECK_EQUAL(static_cast<int>(lf.find_region(-5, -5, 5, 30).size()), 0);
}

BOOST_AUTO_TEST_CASE(empty_region)
{
  // A region of size 0 (or negative) finds the tiles with x1 < x + n and
  // x < x2 (and the same in y), the libsdbx behavior. So a zero size region
  // inside a tile finds it, and one on its first row or column doesn't.
  LocationToFile lf;
  lf.add(0, 0, 10, 10, "a");
  BOOST_CHECK_EQUAL(static_cast<int>(lf.find_region(5, 5, 0, 1).size()), 1);
  BOOST_CHECK_EQUAL(static_cast<int>(lf.find_region(5, 5, 1, 0).size()), 1);
  BOOST_CHECK_EQUAL(static_cast<int>(lf.find_region(0, 5, 0, 1).size()), 0);
  BOOST_CHECK_EQUAL(static_cast<int>(lf.find_region(5, 0, 1, 0).size()), 0);
  BOOST_CHECK_EQUAL(static_cast<int>(lf.find_region(5, 5, -4, 1).size()), 1);
  BOOST_CHECK_EQUAL(static_cast<int>(lf.find_region(5, 5, -5, 1).size()), 0);
}

BOOST_AUTO_TEST_CASE(copy_and_move)
{
  LocationToFile lf;
  lf.add(0, 0, 10, 10, "a");
  LocationToFile lf2(lf);
  lf2.add(10, 0, 20, 10, "b");
  // The copy is independent of the original.
  BOOST_CHECK_EQUAL(lf.find(15, 5), "");
  BOOST_CHECK_EQUAL(lf2.find(15, 5), "b");
  BOOST_CHECK_EQUAL(lf2.find(5, 5), "a");
  lf2 = lf;
  BOOST_CHECK_EQUAL(lf2.find(15, 5), "");
  LocationToFile lf3(std::move(lf2));
  BOOST_CHECK_EQUAL(lf3.find(5, 5), "a");
  // A moved from object is empty, and can be used again.
  // NOLINTNEXTLINE(bugprone-use-after-move,clang-analyzer-cplusplus.Move)
  BOOST_CHECK_EQUAL(lf2.find(5, 5), "");
  lf2.add(0, 0, 1, 1, "c");
  BOOST_CHECK_EQUAL(lf2.find(0, 0), "c");
  lf = std::move(lf3);
  BOOST_CHECK_EQUAL(lf.find(5, 5), "a");
  // A moved from object can also be copied and assigned from (this was
  // a null pointer dereference).
  // NOLINTNEXTLINE(bugprone-use-after-move,clang-analyzer-cplusplus.Move)
  LocationToFile lf4(lf3);
  BOOST_CHECK_EQUAL(lf4.find(5, 5), "");
  lf4.add(0, 0, 1, 1, "d");
  BOOST_CHECK_EQUAL(lf4.find(0, 0), "d");
  lf4 = lf3;
  BOOST_CHECK_EQUAL(lf4.find(0, 0), "");
}

BOOST_AUTO_TEST_CASE(bad_range)
{
  LocationToFile lf;
  BOOST_CHECK_THROW(lf.add(1, 1, 1, 5, "empty_x"), Exception);
  BOOST_CHECK_THROW(lf.add(1, 1, 5, 1, "empty_y"), Exception);
  BOOST_CHECK_THROW(lf.add(5, 1, 1, 5, "reversed"), Exception);
}

BOOST_AUTO_TEST_SUITE_END()
