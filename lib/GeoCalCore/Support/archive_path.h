#pragma once
#include <string>

namespace GeoCal {
/****************************************************************/ /**
  A file name an object opens, kept both as written and as resolved.

  "Written" is the name as a caller gave it to a constructor, or as it
  was read from an archive; file_name() style functions return it, and
  it may be relative. "Resolved" is what the object opens (and
  reopens): an absolute name as it is, and a relative one joined to a
  base directory. The base is the directory of the archive being read
  on this thread (archive_base_directory), if one is being read, and
  otherwise the current directory. So a name read from an archive, or
  given to a constructor called while an archive is read, is relative
  to the archive's directory, as when loading changed the current
  directory; and an object doesn't depend on the current directory
  after it is made. Loading doesn't need to change the current
  directory, which would break relative names on every other thread.

  The name isn't normalized: a ".." is left for the operating system,
  which follows symlinks, and GDAL's "/vsizip//abs/a.zip/x" keeps its
  "//".

  Saving writes save_name() (archive_save_path): the written name if it
  is absolute, or still names the same file from the directory of the
  archive being written; otherwise a name relative to that directory,
  or the absolute path when writing to a string at the top level (e.g.
  a copy made through serialization). Classes save and load it as a
  plain string, so the archive format is the same as for a std::string
  member.

  What counts as a path. GDAL takes names that aren't files, so for a
  GDAL name:
  - DRIVER:"file"rest (e.g. HDF5:"f.h5"://x): the quoted file part is
    the path.
  - A name starting with '<' (inline VRT XML) isn't a path.
  - Other names with a ':' (e.g. NETCDF:f.nc:var) aren't paths, unless
    a file of that name exists (GDAL tries the file first too, e.g. a
    product name with a time stamp).
  - Everything else is a path. "/vsi..." names are absolute, so they
    are kept as they are.
  A class whose library takes only file names (e.g. libtiff) passes
  Always_path, so every name is a path. In every case a name starting
  with '$' (an environment style name, e.g. ISIS's
  $mro/kernels/fk/mro_v16.tf, resolved by the class that uses it) isn't
  a path.

  Thread safety: a value type, not changed after it is made.
*******************************************************************/

class ArchivePath {
public:
  ArchivePath() = default;

  //-----------------------------------------------------------------------
  /// A name, resolved against the directory of the archive being read
  /// on this thread, or the current directory if none is being read.
  /// With Always_path, every name is a file name (see the class comment).
  //-----------------------------------------------------------------------

  explicit ArchivePath(const std::string& Name, bool Always_path = false);

  //-----------------------------------------------------------------------
  /// A name that isn't a file (e.g. VicarFile's "INP Instance: 2"):
  /// kept as it is, and saved as it is.
  //-----------------------------------------------------------------------

  static ArchivePath not_path(const std::string& Name)
  {
    ArchivePath res;
    res.written_ = Name;
    res.resolved_ = Name;
    return res;
  }

  //-----------------------------------------------------------------------
  /// The name as written.
  //-----------------------------------------------------------------------

  const std::string& written() const { return written_; }

  //-----------------------------------------------------------------------
  /// What to open: an absolute path, or the name itself if it isn't a
  /// path (with its file part resolved for DRIVER:"file"rest).
  //-----------------------------------------------------------------------

  const std::string& resolved() const { return resolved_; }

  //-----------------------------------------------------------------------
  /// The name to write in an archive being written now.
  //-----------------------------------------------------------------------

  std::string save_name() const;

  //-----------------------------------------------------------------------
  /// For error messages: the written name, and the resolved one if it is
  /// different.
  //-----------------------------------------------------------------------

  std::string description() const;

  bool empty() const { return written_.empty(); }

  enum class Kind { NOT_PATH, PATH, QUOTED_FILE };

  //-----------------------------------------------------------------------
  /// How the name was taken (see the class comment).
  //-----------------------------------------------------------------------

  Kind kind() const { return kind_; }
private:
  std::string written_;
  std::string resolved_;
  Kind kind_ = Kind::NOT_PATH;
  // For QUOTED_FILE: the parts around the quoted file, and the file.
  std::string prefix_, suffix_, file_written_, file_resolved_;
};
}
