#include "geocal_temp_file.h"
#include "geocal_exception.h"
#include <cerrno>
#include <cstring>
#include <filesystem>
#include <unistd.h>
#include <vector>

using namespace GeoCal;

//-----------------------------------------------------------------------
/// Create a new, empty, file with a unique name in the temporary
/// directory. mkstemp creates the file, so another process can't take
/// the same name in between (std::filesystem has nothing like
/// boost::filesystem::unique_path, which this used before).
//-----------------------------------------------------------------------

GeoCalTempFile::GeoCalTempFile()
{
  std::string templ =
      (std::filesystem::temp_directory_path() / "geocal_XXXXXX").string();
  std::vector<char> buf(templ.begin(), templ.end());
  buf.push_back('\0');
  int fd = mkstemp(buf.data());
  if(fd < 0)
    throw Exception("Can't create a temporary file " + templ + ": " +
                    std::strerror(errno));
  close(fd);
  temp_f = buf.data();
}

GeoCalTempFile::~GeoCalTempFile()
{
  std::error_code ec;
  std::filesystem::remove(temp_f, ec);
}
