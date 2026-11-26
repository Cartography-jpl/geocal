#pragma once
#include <array>
#include "printable.h"
#include "geocal_exception.h"
#include <memory>
#include <string>
#include <vector>

namespace GeoCal {
/****************************************************************/ /**
  A common implementation of MapProjectedMultifile is to have some
  sort of a look up table that gives the file name for a particular
  location. This class is a thin wrapper around an R-tree (the
  Boost.Geometry one, kept in location_to_file.cc) to give a mapping
  between location and file name.

  Each file covers the half open range x1 <= x < x2, y1 <= y < y2, so
  files that share an edge don't overlap. When several files cover a
  point, find returns the one added first, and find_region returns
  the files in the order they were added.

  Thread safety: the const functions can be called from several
  threads at once; add can't be called at the same time as anything
  else.
*******************************************************************/

class LocationToFile : public Printable<LocationToFile> {
public:
  // The const functions are queries of a boost R-tree, which allows
  // concurrent const queries. add() needs exclusive use.
  GEOCAL_THREAD_SAFE(LocationToFile)
  LocationToFile();
  LocationToFile(const LocationToFile& V);
  LocationToFile(LocationToFile&& V) noexcept;
  LocationToFile& operator=(const LocationToFile& V);
  LocationToFile& operator=(LocationToFile&& V) noexcept;
  ~LocationToFile() override;

  void add(int x1, int y1, int x2, int y2, const std::string& fname);
  std::string find(int x, int y) const;
  std::vector<std::string> find_region(int x, int y, int num_x_pixel,
                                       int num_y_pixel) const;
  bool find_index(int x, int y, std::size_t& Index, int& X1, int& Y1, int& X2,
                  int& Y2, std::size_t Min_index = 0) const;
  bool any_in_region(int x, int y, int num_x_pixel, int num_y_pixel) const;

  //-----------------------------------------------------------------------
  /// The name of file I (the I-th added, as find_index gives it).
  //-----------------------------------------------------------------------

  const std::string& file_name(std::size_t I) const { return filename.at(I); }
  std::vector<std::array<int, 4>>
  ranges_in_region(int x, int y, int num_x_pixel, int num_y_pixel) const;
  void print(std::ostream& Os) const;
private:
  struct Impl;
  std::unique_ptr<Impl> impl;
  std::vector<std::string> filename;
  std::vector<std::array<int, 4>> bound; ///< x1, y1, x2, y2 of each file
  std::vector<std::size_t> query(int x, int y, int num_x_pixel,
                                 int num_y_pixel) const;
};

}
