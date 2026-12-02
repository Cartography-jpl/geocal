#include "geocal_build_config.h"
#include "ibis_file.h"
#include "geocal_serialize_support.h"
#ifdef HAVE_VICAR_RTL
#include "ibisfile.h" // Vicar P1 routines for IBIS access.
#endif
#include <algorithm>
#include <iostream>
#include <array>

// Prototype is not declared in zvproto.h
extern "C" {
int v2_deactivate_a_unit(int unit);
}

using namespace GeoCal;

#ifdef GEOCAL_HAVE_BOOST_SERIALIZATION
template<class Archive>
void IbisFile::save(Archive& ar,
                    [[maybe_unused]] const unsigned int version) const
{
  GEOCAL_GENERIC_BASE(IbisFile);
  // A file open for writing is flushed first, so the file a load opens
  // has the data written so far, and is opened for UPDATE (F5's question,
  // P16: a load opened it for WRITE again, which made a new empty file).
  if(access_ != READ)
    const_cast<IbisFile*>(this)->flush();
  // The name to write for this archive (ArchivePath::save_name).
  std::string fname = fname_.save_name();
  ar& GEOCAL_NVP_(access) & GEOCAL_NVP2("fname", fname);
}

template<class Archive>
void IbisFile::load(Archive& ar, [[maybe_unused]] const unsigned int version)
{
  GEOCAL_GENERIC_BASE(IbisFile);
  std::string fname;
  ar& GEOCAL_NVP_(access) & GEOCAL_NVP2("fname", fname);
  // Relative to the archive's directory, not the current one.
  fname_ = ArchivePath(fname, true);
  unit_ = -1;
  unit_ = VicarFile::file_name_to_unit(fname_.resolved());
  open_after_unit();
}

GEOCAL_SPLIT_IMPLEMENT(IbisFile);
#endif

//-----------------------------------------------------------------------
/// This is a thin wrapper around the p1 function IBISColumnRead. If the
/// VICAR library is installed then we just forward to that library,
/// otherwise we throw an exception saying that it isn't available.
//-----------------------------------------------------------------------

int IbisFile::IBISColumnReadw(int ibis_id, char* buffer, int column, int srow,
                              int nrows)
{
#ifdef HAVE_VICAR_RTL
  return IBISColumnRead(ibis_id, buffer, column, srow, nrows);
#else
  throw VicarNotAvailableException();
#endif
}

//-----------------------------------------------------------------------
/// This is a thin wrapper around the p1 function IBISColumnWrite. If the
/// VICAR library is installed then we just forward to that library,
/// otherwise we throw an exception saying that it isn't available.
//-----------------------------------------------------------------------

int IbisFile::IBISColumnWritew(int ibis_id, char* buffer, int column, int srow,
                               int nrows)
{
#ifdef HAVE_VICAR_RTL
  return IBISColumnWrite(ibis_id, buffer, column, srow, nrows);
#else
  throw VicarNotAvailableException();
#endif
}

//-----------------------------------------------------------------------
/// This is a thin wrapper around the p1 function IBISColumnSet. If the
/// VICAR library is installed then we just forward to that library,
/// otherwise we throw an exception saying that it isn't available.
//-----------------------------------------------------------------------

int IbisFile::IBISColumnSetw(int ibis_id, char* name, void* value, int column)
{
#ifdef HAVE_VICAR_RTL
  return IBISColumnSet(ibis_id, name, value, column);
#else
  throw VicarNotAvailableException();
#endif
}

//-----------------------------------------------------------------------
/// Constructor. The column index is 0 based.
//-----------------------------------------------------------------------

IbisColumnBase::IbisColumnBase(IbisFile& F, int Index, int Size_byte)
  : f(F), index(Index), size_byte_(Size_byte)
{
  if(f.access() == IbisFile::WRITE)
    update = true;
  else
    update = false;
}

//-----------------------------------------------------------------------
/// Open given file for read or update.
///
/// Note for UPDATE, we do *not* write out updated data unless you
/// mark the column or entire file as updated. This is done to prevent
/// writing out unchanged data. You can use the function
/// "mark_updated" to do this.
//-----------------------------------------------------------------------

IbisFile::IbisFile(const std::string& Fname, access_type Access)
  : access_(Access), fname_(Fname, true), unit_(-1)
{
  unit_ = VicarFile::file_name_to_unit(fname_.resolved());
  open_after_unit();
}

//-----------------------------------------------------------------------
/// Open the file once the unit is made, read the metadata and make the
/// columns. If a step throws, the IBIS handle and the unit are
/// released (P16 S30, S31: they leaked, no destructor runs for a
/// constructor that throws).
//-----------------------------------------------------------------------

void IbisFile::open_after_unit(const char* Format, const char* Org)
{
#ifdef HAVE_VICAR_RTL
  ibis_fh_ = -1;
  try {
    unit_open(Format, Org);
    read_metadata();
    create_col();
  } catch(...) {
    release_after_error();
    throw;
  }
#else
  throw VicarNotAvailableException();
#endif
}

//-----------------------------------------------------------------------
/// Release the IBIS handle (if open) and the unit, ignoring errors:
/// used when something already failed.
//-----------------------------------------------------------------------

void IbisFile::release_after_error() noexcept
{
#ifdef HAVE_VICAR_RTL
  if(ibis_fh_ != -1) {
    int fh = ibis_fh_;
    ibis_fh_ = -1;
    IBISFileClose(fh, nullptr);
  }
  if(unit_ != -1) {
    int u = unit_;
    unit_ = -1;
    v2_deactivate_a_unit(u);
  }
#endif
}

//-----------------------------------------------------------------------
/// Create a new IBIS file. We pass in the number of rows and the
/// format for each column. The format is given as a list of strings,
/// with each string being one of the format types taken by the IBIS
/// library - "BYTE", "HALF", "FULL", "REAL", "DOUB", "Ann" (e.g.,
/// "A10" for 10 character ASCII). The organization of the file can be
/// given as "COLUMN" or "ROW".
//-----------------------------------------------------------------------

IbisFile::IbisFile(const std::string& Fname, int Number_row,
                   const std::vector<std::string>& Format,
                   const std::string& Organization)
  : access_(WRITE), fname_(Fname, true), unit_(-1), nrow(Number_row)
{
#ifdef HAVE_VICAR_RTL
  ncol = static_cast<int>(Format.size());
  if(ncol == 0)
    throw Exception("An IbisFile needs at least one column");

  // Massage Format to put it into the form expected by IBISFileOpen.
  std::vector<char> fmt(
      static_cast<size_t>(IFMT_SIZE) * static_cast<std::size_t>(ncol), '\0');
  for(int i = 0; i < ncol; ++i) {
    if(Format[static_cast<std::size_t>(i)].size() + 1 > IFMT_SIZE)
      throw Exception("Format string is too long");
    std::copy(Format[static_cast<std::size_t>(i)].begin(),
              Format[static_cast<std::size_t>(i)].end(),
              fmt.begin() + static_cast<std::ptrdiff_t>(IFMT_SIZE) * i);
  }

  unit_ = VicarFile::file_name_to_unit(fname_.resolved());
  open_after_unit(&fmt[0], Organization.c_str());
#else
  throw VicarNotAvailableException();
#endif
}

//-----------------------------------------------------------------------
/// Close a file. You don't normally need to call this directly, it
/// is done by the destructor. But it is useful to have for use by python.
///
/// The file counts as closed even when this throws. Reading a column
/// that wasn't read yet afterwards then fails in the VICAR library with
/// its own message ("Undefined unit" for unit -1), not a crash: open
/// the file again to read it.
//-----------------------------------------------------------------------

void IbisFile::close()
{
#ifdef HAVE_VICAR_RTL
  if(unit_ == -1)
    return; // Already closed
  // The file is closed even when this fails: flushing or closing it
  // again (the destructor's close, say) writes into a closed file and
  // crashes the VICAR library (finding 83).
  auto mark_closed = [this]() {
    for(auto& c : col)
      c->update = false;
    if(access_ == WRITE)
      access_ = UPDATE; // So a later flush has nothing to write
    ibis_fh_ = -1;
    v2_deactivate_a_unit(unit_); // Can't do this through IBIS close
    // like we can for a vicar file.
    unit_ = -1;
  };
  try {
    flush(); // This closes ibis_fh_, unless the file is open for READ
    if(ibis_fh_ != -1) {
      int fh = ibis_fh_;
      ibis_fh_ = -1;
      int status = IBISFileClose(fh, nullptr);
      if(status != 1)
        throw VicarException(status, "Call to IBISFileClose failed for unit " +
                                         std::to_string(unit()) +
                                         " file name " + file_name());
    }
  } catch(...) {
    // A column write failed: close the IBIS handle too (P16 S31: it
    // leaked), ignoring a second error
    if(ibis_fh_ != -1) {
      int fh = ibis_fh_;
      ibis_fh_ = -1;
      IBISFileClose(fh, nullptr);
    }
    mark_closed();
    throw;
  }
  mark_closed();
#else
  throw VicarNotAvailableException();
#endif
}

//-----------------------------------------------------------------------
/// Read the column data type. Note that the column number is the
/// standard C 0-based, not the 1-based numbering used by some of the
/// VICAR routines.
//-----------------------------------------------------------------------

IbisFile::data_type IbisFile::read_column_data_type(int I) const
{
#ifdef HAVE_VICAR_RTL
  range_check(I, 0, number_col());
  std::array<char, I2_MAX_TYPE_NAME> tname{};
  // +1 is because this is 1-based rather than 0-based.
  int status = IBISColumnGet(ibis_fh(), const_cast<char*>(ICOLUMN_FORMAT),
                             tname.data(), I + 1);
  if(status != 1)
    throw VicarException(status, "Call to IBISColumnGet failed for file " +
                                     fname_.description());
  if(tname.data() == VicarType::vicar_type<VicarByte>())
    return VICAR_BYTE;
  if(tname.data() == VicarType::vicar_type<VicarHalf>())
    return VICAR_HALF;
  if(tname.data() == VicarType::vicar_type<VicarFull>())
    return VICAR_FULL;
  if(tname.data() == VicarType::vicar_type<VicarFloat>())
    return VICAR_FLOAT;
  if(tname.data() == VicarType::vicar_type<VicarDouble>())
    return VICAR_DOUBLE;
  if(tname[0] == 'A')
    return VICAR_ASCII;
  throw VicarException(
      status, "Call to IBISColumnGet returned an unrecognized type '" +
                  std::string(tname.data()) + "' for file " +
                  fname_.description() + " column " + std::to_string(I));
#else
  throw VicarNotAvailableException();
#endif
}

//-----------------------------------------------------------------------
/// Read the column size.
//-----------------------------------------------------------------------

int IbisFile::read_column_size(int I) const
{
#ifdef HAVE_VICAR_RTL
  range_check(I, 0, number_col());
  int res;
  // +1 is because this is 1-based rather than 0-based.
  int status = IBISColumnGet(ibis_fh(), const_cast<char*>(ICOLUMN_SIZE),
                             reinterpret_cast<char*>(&res), I + 1);
  if(status != 1)
    throw VicarException(status, "Call to IBISColumnGet failed for file " +
                                     fname_.description());
  return res;
#else
  throw VicarNotAvailableException();
#endif
}

//-----------------------------------------------------------------------
/// Destructor.
//-----------------------------------------------------------------------

IbisFile::~IbisFile()
{
  // A destructor can't throw. Call close() first to get its errors.
  try {
    close();
  } catch(const std::exception& e) {
    std::cerr << "Error closing IbisFile in its destructor: " << e.what()
              << "\n";
  }
}

//-----------------------------------------------------------------------
/// Open a file once the unit number has been assigned.
//-----------------------------------------------------------------------

void IbisFile::unit_open(const char* Format, const char* Org) const
{
#ifdef HAVE_VICAR_RTL
  const char* a =
      (access_ == READ ? IMODE_READ
                       : (access_ == UPDATE ? IMODE_UPDATE : IMODE_WRITE));
  int status = IBISFileOpen(unit_, &ibis_fh_, const_cast<char*>(a), ncol, nrow,
                            const_cast<char*>(Format), const_cast<char*>(Org));
  if(status != 1) {
    // IBISFileOpen can fail after it made the IBIS handle (its file open
    // step): free the handle, or IBIS runs out of them (P16 S31)
    if(ibis_fh_ > 0)
      IBISFileClose(ibis_fh_, nullptr);
    ibis_fh_ = -1; // Not open
    throw VicarException(status, "Call to IBISFileOpen failed for file " +
                                     fname_.description());
  }
#else
  throw VicarNotAvailableException();
#endif
}

//-----------------------------------------------------------------------
/// Read the metadata in the file once it has been opened.
//-----------------------------------------------------------------------

void IbisFile::read_metadata()
{
#ifdef HAVE_VICAR_RTL
  int status =
      IBISFileGet(ibis_fh(), const_cast<char*>(IFILE_NR), &nrow, 1, 1, 0);
  if(status != 1)
    throw VicarException(status, "Call to IBISFileGet failed for file " +
                                     fname_.description());
  status = IBISFileGet(ibis_fh(), const_cast<char*>(IFILE_NC), &ncol, 1, 1, 0);
  if(status != 1)
    throw VicarException(status, "Call to IBISFileGet failed for file " +
                                     fname_.description());
#else
  throw VicarNotAvailableException();
#endif
}

//-----------------------------------------------------------------------
/// Fill in col with IbisColumn data.
//-----------------------------------------------------------------------

void IbisFile::create_col()
{
  col.resize(static_cast<std::size_t>(number_col()));
  col_type.resize(static_cast<std::size_t>(number_col()));
  for(int i = 0; i < number_col(); ++i) {
    col_type[static_cast<std::size_t>(i)] = read_column_data_type(i);
    int bs = read_column_size(i);
    switch(col_type[static_cast<std::size_t>(i)]) {
    case VICAR_BYTE:
      col[static_cast<std::size_t>(i)].reset(
          new IbisColumn<VicarByte>(*this, i, bs));
      break;
    case VICAR_HALF:
      col[static_cast<std::size_t>(i)].reset(
          new IbisColumn<VicarHalf>(*this, i, bs));
      break;
    case VICAR_FULL:
      col[static_cast<std::size_t>(i)].reset(
          new IbisColumn<VicarFull>(*this, i, bs));
      break;
    case VICAR_FLOAT:
      col[static_cast<std::size_t>(i)].reset(
          new IbisColumn<VicarFloat>(*this, i, bs));
      break;
    case VICAR_DOUBLE:
      col[static_cast<std::size_t>(i)].reset(
          new IbisColumn<VicarDouble>(*this, i, bs));
      break;
    case VICAR_ASCII:
      col[static_cast<std::size_t>(i)].reset(
          new IbisColumn<std::string>(*this, i, bs));
      break;
    default:
      throw Exception("This shouldn't be able to happen");
    }
  }
}

//-----------------------------------------------------------------------
/// IBIS file handle number used in IBIS calls
//-----------------------------------------------------------------------

int IbisFile::ibis_fh() const
{
  if(ibis_fh_ == -1) {
    unit_open();
    // The column types set by set_column_type (IBIS keeps them only
    // while the file is open: finding 131)
    for(const auto& [i, val] : u_format_) {
      int status =
          IbisFile::IBISColumnSetw(ibis_fh_, const_cast<char*>("U_FORMAT"),
                                   const_cast<char*>(val.c_str()), i + 1);
      if(status != 1)
        throw VicarException(status, "IBISColumnSet call failed");
    }
  }
  return ibis_fh_;
}

//-----------------------------------------------------------------------
/// Flush data to disk, including any changes. This is automatically
/// called by the destructor.
//-----------------------------------------------------------------------

void IbisFile::flush()
{
#ifdef HAVE_VICAR_RTL
  if(access() == READ)
    return; // Nothing to do
  using c_ref = std::shared_ptr<IbisColumnBase>;
  for(c_ref& i : col) {
    i->flush();
  }
  if(ibis_fh_ != -1) {
    int fh = ibis_fh_;
    ibis_fh_ = -1;
    int status = IBISFileClose(fh, nullptr);
    if(status != 1) {
      // The handle is gone even when IBISFileClose fails, and the
      // columns aren't written again into it (finding 83).
      access_ = UPDATE;
      for(c_ref& i : col)
        i->update = false;
      throw VicarException(status, "Call to IBISFileClose failed for unit " +
                                       std::to_string(unit()) + " file name " +
                                       file_name());
    }
  }

  // Even if we opened this with WRITE, after flushing we are updating
  // an existing file.

  access_ = UPDATE;
#else
  throw VicarNotAvailableException();
#endif
}

//-----------------------------------------------------------------------
/// Print to a stream.
//-----------------------------------------------------------------------

void IbisFile::print(std::ostream& Os) const
{
  Os << "IBIS File\n"
     << "  File:       " << file_name() << "\n"
     << "  Number row: " << number_row() << "\n"
     << "  Number col: " << number_col() << "\n";
}

//-----------------------------------------------------------------------
// Special cases for std::string columns
//-----------------------------------------------------------------------

template<>
IbisColumn<std::string>::IbisColumn(IbisFile& F, int Index, int Size_byte)
  : IbisColumnBase(F, Index, Size_byte),
    data(static_cast<std::size_t>(F.number_row()))
{
#ifdef HAVE_VICAR_RTL
  if(F.access() != IbisFile::WRITE) {
    std::vector<char> d(static_cast<size_t>(f.number_row()) *
                            static_cast<std::size_t>(size_byte()),
                        '\0');
    int status =
        IBISColumnRead(f.ibis_fh(), d.data(), index + 1, 0, f.number_row());
    for(int i = 0; i < f.number_row(); ++i) {
      std::string s(d.begin() + static_cast<std::ptrdiff_t>(i) * size_byte(),
                    d.begin() +
                        static_cast<std::ptrdiff_t>(i + 1) * size_byte());
      data[static_cast<std::size_t>(i)] = s.substr(0, s.find_first_of('\0'));
    }
    if(status != 1)
      throw VicarException(status, "IBISColumnRead call failed");
  }
#else
  throw VicarNotAvailableException();
#endif
}

template<> void IbisColumn<std::string>::flush()
{
#ifdef HAVE_VICAR_RTL
  if(f.access() == IbisFile::WRITE ||
     (f.access() == IbisFile::UPDATE && update)) {
    if(static_cast<int>(data.size()) != f.number_row())
      throw Exception("data.size() is no longer f.number_row()");
    std::vector<char> d(static_cast<size_t>(f.number_row()) *
                            static_cast<std::size_t>(size_byte()),
                        '\0');
    for(int i = 0; i < f.number_row(); ++i) {
      // -1 To allow space for trailing '\0'. I'm not sure if this is
      // required by IBIS or not, but it seems safest to do.
      std::string trunc = data[static_cast<std::size_t>(i)].substr(
          0, static_cast<std::size_t>(size_byte() - 1));
      std::ranges::copy(
          trunc, d.begin() + static_cast<std::ptrdiff_t>(size_byte()) * i);
    }
    int status =
        IBISColumnWrite(f.ibis_fh(), d.data(), index + 1, 0, f.number_row());
    if(status != 1)
      throw VicarException(status, "IBISColumnWrite call failed");
    update = false;
  }
#else
  throw VicarNotAvailableException();
#endif
}

template<> void IbisColumn<std::string>::print(std::ostream& Os) const
{
  Os << "IBIS Column\n"
     << "  File:       " << f.file_name() << "\n"
     << "  Index:      " << index << "\n"
     << "  Number row: " << f.number_row() << "\n"
     << "  Type:       " << "A" << size_byte() << "\n";
}

//-----------------------------------------------------------------------
/// IBIS has support for  casting a column type to and from a
/// different type for reading and writing. This changes whatever the
/// native type is to the given type, until the file is closed (a flush
/// keeps it). Values changed in the previous type's column are written
/// first (in UPDATE mode only if the column is marked updated), and
/// the new column reads them. A column object of the old type held
/// elsewhere (e.g. in python) is detached: don't use it afterwards.
//-----------------------------------------------------------------------

void IbisFile::set_column_type(int i, data_type dt)
{
  std::string val;
  switch(dt) {
  case VICAR_BYTE:
    val = "BYTE";
    break;
  case VICAR_HALF:
    val = "HALF";
    break;
  case VICAR_FULL:
    val = "FULL";
    break;
  case VICAR_FLOAT:
    val = "REAL";
    break;
  case VICAR_DOUBLE:
    val = "DOUB";
    break;
  case VICAR_ASCII:
    throw Exception("We don't support changing the type to ASCII");
    break;
  default:
    throw Exception("This shouldn't be able to happen");
  }

  // Write what the old column has (if it is to be written), so the new
  // column reads it (f197: unflushed values were lost). A new file
  // (WRITE) is written out first, as flush does, so the new column can
  // read it; its columns stay marked to be written, as in WRITE.
  const bool was_write = (access_ == WRITE);
  if(was_write) {
    flush();
    mark_updated();
  } else if(access_ == UPDATE)
    col[static_cast<std::size_t>(i)]->flush();
  // The VICAR C API takes char*, but doesn't modify the strings
  int status =
      IbisFile::IBISColumnSetw(ibis_fh(), const_cast<char*>("U_FORMAT"),
                               const_cast<char*>(val.c_str()), i + 1);
  if(status != 1)
    throw VicarException(status, "IBISColumnSet call failed");
  u_format_[i] = val;
  col_type[static_cast<std::size_t>(i)] = dt;
  switch(dt) {
  case VICAR_BYTE:
    col[static_cast<std::size_t>(i)].reset(
        new IbisColumn<VicarByte>(*this, i, 1));
    break;
  case VICAR_HALF:
    col[static_cast<std::size_t>(i)].reset(
        new IbisColumn<VicarHalf>(*this, i, 2));
    break;
  case VICAR_FULL:
    col[static_cast<std::size_t>(i)].reset(
        new IbisColumn<VicarFull>(*this, i, 4));
    break;
  case VICAR_FLOAT:
    col[static_cast<std::size_t>(i)].reset(
        new IbisColumn<VicarFloat>(*this, i, 4));
    break;
  case VICAR_DOUBLE:
    col[static_cast<std::size_t>(i)].reset(
        new IbisColumn<VicarDouble>(*this, i, 8));
    break;
  case VICAR_ASCII:
    throw Exception("We don't support changing the type to ASCII");
    break;
  default:
    throw Exception("This shouldn't be able to happen");
  }
  if(was_write)
    mark_updated(i);
}
