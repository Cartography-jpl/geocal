#include "archive_path.h"
#include "serialize_function.h"
#include <filesystem>
#include <regex>
#include <system_error>

using namespace GeoCal;

namespace {
// The base directory a relative name is joined to.
std::filesystem::path base_directory()
{
  const std::filesystem::path& b = archive_base_directory();
  return b.empty() ? std::filesystem::current_path()
                   : std::filesystem::absolute(b);
}

// An absolute name as it is, a relative one joined to the base
// directory. Not normalized (see the class comment).
std::string resolve(const std::string& Name)
{
  std::filesystem::path p(Name);
  if(p.is_absolute())
    return Name;
  return (base_directory() / p).string();
}
}

ArchivePath::ArchivePath(const std::string& Name, bool Always_path)
  : written_(Name), resolved_(Name)
{
  if(Name.empty())
    return;
  // An environment style name (e.g. ISIS's $mro/kernels/fk/mro_v16.tf),
  // resolved by its user, not against a directory.
  if(Name.front() == '$')
    return;
  if(Always_path) {
    kind_ = Kind::PATH;
  } else if(Name.front() == '<') {
    return; // Inline VRT XML
  } else {
    static const std::regex quoted(R"(^([A-Za-z0-9_]+:)\"([^\"]+)\"(.*)$)");
    std::smatch m;
    if(std::regex_match(Name, m, quoted)) {
      kind_ = Kind::QUOTED_FILE;
      prefix_ = m[1].str();
      file_written_ = m[2].str();
      suffix_ = m[3].str();
      file_resolved_ = resolve(file_written_);
      resolved_ = prefix_ + "\"" + file_resolved_ + "\"" + suffix_;
      return;
    }
    if(Name.contains(':')) {
      // A name like NETCDF:f.nc:var, unless a file of that name exists.
      std::error_code ec;
      if(!std::filesystem::exists(resolve(Name), ec))
        return;
    }
    kind_ = Kind::PATH;
  }
  resolved_ = resolve(Name);
}

std::string ArchivePath::save_name() const
{
  switch(kind_) {
  case Kind::PATH:
    return archive_save_path(written_, resolved_).string();
  case Kind::QUOTED_FILE:
    return prefix_ + "\"" +
           archive_save_path(file_written_, file_resolved_).string() + "\"" +
           suffix_;
  case Kind::NOT_PATH:
    break;
  }
  return written_;
}

std::string ArchivePath::description() const
{
  if(resolved_ == written_)
    return written_;
  return written_ + " (resolved to " + resolved_ + ")";
}
