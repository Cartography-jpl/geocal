#include "location_to_file.h"
#include <array>
#include "geocal_exception.h"
#include <boost/geometry.hpp>
#include <boost/geometry/index/rtree.hpp>
#include <algorithm>
#include <iterator>
#include <utility>

using namespace GeoCal;
namespace bg = boost::geometry;
namespace bgi = boost::geometry::index;

namespace {
// The coordinates are integers, so the half open range [x1, x2) is
// stored as the closed box [x1, x2 - 1]. Boost.Geometry's boxes are
// closed (boxes that touch intersect), so this gives the same overlap
// test as the half open ranges.
using point = bg::model::point<int, 2, bg::cs::cartesian>;
using box = bg::model::box<point>;
using value = std::pair<box, std::size_t>;

box bounds(int x1, int y1, int x2, int y2)
{
  return box(point(x1, y1), point(x2 - 1, y2 - 1));
}
} // namespace

struct LocationToFile::Impl {
  bgi::rtree<value, bgi::rstar<16>> rtree;
};

//-----------------------------------------------------------------------
/// Constructor.
//-----------------------------------------------------------------------

LocationToFile::LocationToFile() : impl(std::make_unique<Impl>())
{
}

LocationToFile::LocationToFile(const LocationToFile& V)
  : GenericObject(V), Printable<LocationToFile>(V),
    impl(V.impl ? std::make_unique<Impl>(*V.impl) : nullptr),
    filename(V.filename), bound(V.bound)
{
}

// A moved from object is left empty, but usable.
LocationToFile::LocationToFile(LocationToFile&& V) noexcept
  : impl(std::exchange(V.impl, nullptr)), filename(std::move(V.filename)),
    bound(std::move(V.bound))
{
}

LocationToFile& LocationToFile::operator=(const LocationToFile& V)
{
  if(this != &V) {
    impl = (V.impl ? std::make_unique<Impl>(*V.impl) : nullptr);
    filename = V.filename;
    bound = V.bound;
  }
  return *this;
}

LocationToFile& LocationToFile::operator=(LocationToFile&& V) noexcept
{
  if(this != &V) {
    impl = std::exchange(V.impl, nullptr);
    filename = std::move(V.filename);
    bound = std::move(V.bound);
  }
  return *this;
}

LocationToFile::~LocationToFile() = default;

//-----------------------------------------------------------------------
/// Add a file with the given range. The range is in x1 <= x < x2, y1
/// <= y < y2.
//-----------------------------------------------------------------------

void LocationToFile::add(int x1, int y1, int x2, int y2,
                         const std::string& fname)
{
  range_min_check(x2, x1 + 1);
  range_min_check(y2, y1 + 1);
  if(!impl)
    impl = std::make_unique<Impl>();
  filename.push_back(fname);
  bound.push_back({x1, y1, x2, y2});
  impl->rtree.insert(value(bounds(x1, y1, x2, y2), filename.size() - 1));
}

//-----------------------------------------------------------------------
/// The first file (in the order added) whose range covers (x, y), of
/// those with index Min_index or more: its index and range x1 <= x <
/// x2, y1 <= y < y2. False if none does.
//-----------------------------------------------------------------------

bool LocationToFile::find_index(int x, int y, std::size_t& Index, int& X1,
                                int& Y1, int& X2, int& Y2,
                                std::size_t Min_index) const
{
  std::vector<std::size_t> ind = query(x, y, 1, 1);
  auto it = std::ranges::lower_bound(ind, Min_index);
  if(it == ind.end())
    return false;
  Index = *it;
  const std::array<int, 4>& b = bound[Index];
  X1 = b[0];
  Y1 = b[1];
  X2 = b[2];
  Y2 = b[3];
  return true;
}

//-----------------------------------------------------------------------
/// True if any file's range overlaps the region x <= x' < x +
/// num_x_pixel, y <= y' < y + num_y_pixel.
//-----------------------------------------------------------------------

bool LocationToFile::any_in_region(int x, int y, int num_x_pixel,
                                   int num_y_pixel) const
{
  return !query(x, y, num_x_pixel, num_y_pixel).empty();
}

//-----------------------------------------------------------------------
/// The ranges (x1, y1, x2, y2) of the files that overlap the region x
/// <= x' < x + num_x_pixel, y <= y' < y + num_y_pixel.
//-----------------------------------------------------------------------

std::vector<std::array<int, 4>>
LocationToFile::ranges_in_region(int x, int y, int num_x_pixel,
                                 int num_y_pixel) const
{
  std::vector<std::array<int, 4>> res;
  for(std::size_t i : query(x, y, num_x_pixel, num_y_pixel))
    res.push_back(bound[i]);
  return res;
}

//-----------------------------------------------------------------------
/// Find the filename that covers a given point. If multiple files
/// cover a point, this returns the one added first. If no filenames
/// cover the point, then we return the empty string "".
//-----------------------------------------------------------------------

std::string LocationToFile::find(int x, int y) const
{
  std::vector<std::size_t> ind = query(x, y, 1, 1);
  return ind.empty() ? "" : filename[ind.front()];
}

//-----------------------------------------------------------------------
/// Find the filenames that covers a given region, x <= x' < x +
/// num_x_pixel, y <= y' < y + num_y_pixel, in the order they were
/// added. If no filenames cover the region, then we return a empty
/// vector.
//-----------------------------------------------------------------------

std::vector<std::string> LocationToFile::find_region(int x, int y,
                                                     int num_x_pixel,
                                                     int num_y_pixel) const
{
  std::vector<std::string> res;
  for(std::size_t i : query(x, y, num_x_pixel, num_y_pixel))
    res.push_back(filename[i]);
  return res;
}

//-----------------------------------------------------------------------
/// Indexes of the files that overlap the region, sorted.
///
/// A region of size 0 or less gives a box with min > max. The R-tree's
/// intersects is a per axis comparison (min1 <= max2 and min2 <=
/// max1), so this still finds the files with x1 < x + n and x < x2, as
/// libsdbx (which geocal used before) did.
//-----------------------------------------------------------------------

std::vector<std::size_t> LocationToFile::query(int x, int y, int num_x_pixel,
                                               int num_y_pixel) const
{
  std::vector<std::size_t> res;
  if(!impl)
    return res;
  std::vector<value> hit;
  impl->rtree.query(
      bgi::intersects(bounds(x, y, x + num_x_pixel, y + num_y_pixel)),
      std::back_inserter(hit));
  res.reserve(hit.size());
  for(const auto& h : hit)
    res.push_back(h.second);
  std::ranges::sort(res);
  return res;
}

//-----------------------------------------------------------------------
/// Print to stream.
//-----------------------------------------------------------------------

void LocationToFile::print(std::ostream& Os) const
{
  Os << "Location to file with " << filename.size() << " entries\n";
}
