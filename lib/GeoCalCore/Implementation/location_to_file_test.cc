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
  // Overlap: we get one of the files covering the point.
  std::string f = lf.find(6, 6);
  BOOST_CHECK(f == "a" || f == "b" || f == "c");
  f = lf.find(9, 9);
  BOOST_CHECK(f == "a" || f == "b");
  std::vector<std::string> flist = lf.find_region(6, 6, 1, 1);
  std::ranges::sort(flist);
  BOOST_CHECK_EQUAL(static_cast<int>(flist.size()), 3);
  flist = lf.find_region(9, 9, 1, 1);
  std::ranges::sort(flist);
  BOOST_CHECK_EQUAL(static_cast<int>(flist.size()), 2);
  BOOST_CHECK_EQUAL(flist[0], "a");
  BOOST_CHECK_EQUAL(flist[1], "b");
  // Same range added twice gives both names back
  lf.add(100, 100, 110, 110, "dup1");
  lf.add(100, 100, 110, 110, "dup2");
  BOOST_CHECK_EQUAL(static_cast<int>(lf.find_region(105, 105, 1, 1).size()), 2);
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

BOOST_AUTO_TEST_CASE(bad_range)
{
  LocationToFile lf;
  BOOST_CHECK_THROW(lf.add(1, 1, 1, 5, "empty_x"), Exception);
  BOOST_CHECK_THROW(lf.add(1, 1, 5, 1, "empty_y"), Exception);
  BOOST_CHECK_THROW(lf.add(5, 1, 1, 5, "reversed"), Exception);
}

BOOST_AUTO_TEST_SUITE_END()
