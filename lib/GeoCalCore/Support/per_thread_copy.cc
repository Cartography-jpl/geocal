#include "per_thread_copy.h"
#include "serialize_function.h"

using namespace GeoCal;

//-----------------------------------------------------------------------
/// The archive per_thread_copy reads its copies from: Obj in boost's
/// binary format, with file names as absolute paths.
//-----------------------------------------------------------------------

std::string
GeoCal::per_thread_copy_write(const std::shared_ptr<GenericObject>& Obj)
{
  // A string write normally keeps the write directory, so one nested
  // in a file write saves names relative to that file. A copy isn't
  // read from there, so save absolute names.
  const ArchiveWriteDirectory wdir("");
  return serialize_write_binary_string(Obj);
}

//-----------------------------------------------------------------------
/// One copy from the archive per_thread_copy_write made.
//-----------------------------------------------------------------------

std::shared_ptr<GenericObject>
GeoCal::per_thread_copy_read(std::string_view Data)
{
  // The names are absolute, so the base directory isn't used; clear it
  // anyway, so a copy made during a load is the same as any other.
  const ArchiveBaseDirectory bdir("");
  return serialize_read_binary_generic_string(Data);
}
