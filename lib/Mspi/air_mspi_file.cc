#include "air_mspi_file.h"
#include <filesystem>
#include <boost/algorithm/string.hpp>
#include <boost/foreach.hpp>
#include <cstdlib>
#include <iostream>
using namespace GeoCal;
using std::filesystem::absolute;
using std::filesystem::path;

//-----------------------------------------------------------------------
/// Normalize a path without looking at the file system. See the
/// header.
//-----------------------------------------------------------------------

std::filesystem::path GeoCal::lexically_normal(const std::filesystem::path& p)
{
  path res = p.lexically_normal();
  if(!res.has_filename() && res.has_relative_path())
    res = res.parent_path();
  return res;
}

//-----------------------------------------------------------------------
/// Returns true if second path contains the first
//-----------------------------------------------------------------------

inline bool has_path(const path& p1, const path& p2)
{
  path::iterator i2(p2.begin());
  for(path::iterator i1(p1.begin()); i1 != p1.end(); ++i1, ++i2) {
    if(i2 == p2.end())
      return false;
    if(i1->compare(*i2) != 0)
      return false;
  }
  return true;
}

//-----------------------------------------------------------------------
/// Removes second path from the first if it is present.
//-----------------------------------------------------------------------

inline path remove_path(const path& p1, const path& p2)
{
  if(!has_path(p1, p2))
    return p2;
  path::iterator i2(p2.begin());
  for(path::iterator i1(p1.begin()); i1 != p1.end(); ++i1, ++i2)
    ;
  path res("/");
  for(; i2 != p2.end(); ++i2)
    res /= *i2;
  return res;
}

//-----------------------------------------------------------------------
/// AirMSPI uses a file caching mechanism to speed up the processing
/// by copying files to a local disk before running executables. What
/// this means in practice is that a file can either be found in its
/// original location, or possibly in the directory pointed to by
/// MSPI_TEMP_DIR environment variable.
///
/// This routine handles the logic of determining the permanent file
/// name if given either a permanent file name or a local file name
/// (e.g., it strips off the MSPI_TEMP_DIR part).
//-----------------------------------------------------------------------

std::string GeoCal::air_mspi_permanent_file_name(const std::string& Fname)
{
  path res = lexically_normal(absolute(Fname));
  if(getenv("MSPI_TEMP_DIR")) {
    path t = lexically_normal(absolute(getenv("MSPI_TEMP_DIR")));
    res = remove_path(t, res);
  }
  return res.string();
}

//-----------------------------------------------------------------------
/// AirMSPI uses a file caching mechanism to speed up the processing
/// by copying files to a local disk before running executables. What
/// this means in practice is that a file can either be found in its
/// original location, or possibly in the directory pointed to by
/// MSPI_TEMP_DIR environment variable.
///
/// This routine handles the logic of determining the local file
/// name if given either a permanent file name or a local file name
/// (e.g., it adds the MSPI_TEMP_DIR part).
///
/// Since the file might not have been copied to the MSPI_TEMP_DIR, we
/// check if the file exists. If it doesn't we return the permanent
/// name instead.
//-----------------------------------------------------------------------

std::string GeoCal::air_mspi_local_file_name(const std::string& Fname)
{
  path res(air_mspi_permanent_file_name(Fname));
  if(getenv("MSPI_TEMP_DIR")) {
    path t = lexically_normal(absolute(getenv("MSPI_TEMP_DIR")));
    t /= res;
    if(exists(t))
      res = t;
  }
  return res.string();
}
