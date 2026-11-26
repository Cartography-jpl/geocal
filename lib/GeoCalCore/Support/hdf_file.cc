#include "hdf_file.h"
#include <memory>
#include "geocal_serialize_support.h"
using namespace GeoCal;
using namespace H5;

#ifdef GEOCAL_HAVE_BOOST_SERIALIZATION

template<class Archive>
void HdfFile::save(Archive& ar, const unsigned int UNUSED(version)) const
{
  // The name to write for this archive (ArchivePath::save_name).
  std::string fname_save = fname.save_name();
  ar& GEOCAL_NVP(flag) & GEOCAL_NVP2("fname", fname_save);
}

template<class Archive>
void HdfFile::load(Archive& ar, const unsigned int UNUSED(version))
{
  std::string fname_read;
  ar& GEOCAL_NVP(flag) & GEOCAL_NVP2("fname", fname_read);
  // Relative to the archive's directory. HDF5 takes only file names.
  fname = ArchivePath(fname_read, true);
  try {
    h = std::make_shared<H5File>(fname.resolved(), flag);
  } catch(const H5::Exception& e) {
    Exception en;
    en << "While trying to open file '" << fname.description()
       << "' a HDF 5 Exception thrown:\n"
       << "  " << e.getDetailMsg();
    throw en;
  }
}

template<class Archive>
void HdfFile::serialize(Archive& ar, const unsigned int version)
{
  GEOCAL_GENERIC_BASE(HdfFile);
  GEOCAL_SPLIT_SAVE_LOAD(ar, version);
}

GEOCAL_IMPLEMENT(HdfFile);
#endif

//-----------------------------------------------------------------------
/// Open the given file with the given mode.
//-----------------------------------------------------------------------

HdfFile::HdfFile(const std::string& Fname, Mode M) : fname(Fname, true)
{
  switch(M) {
  case READ:
    flag = H5F_ACC_RDONLY;
    break;
  case READ_WRITE:
    flag = H5F_ACC_RDWR;
    break;
  case CREATE:
    flag = H5F_ACC_TRUNC;
    break;
  default:
    throw Exception("This shouldn't happen");
  }
  // We'll report exceptions ourself, don't have the HDF library print
  // warning messages. With a thread safe HDF5 build the setting is per
  // thread (each thread's error stack starts with printing on), so set
  // it once in each thread rather than on every open.
  [[maybe_unused]] static thread_local const bool dont_print = [] {
    H5::Exception::dontPrint();
    return true;
  }();
  try {
    h = std::make_shared<H5File>(fname.resolved(), flag);
  } catch(const H5::Exception& e) {
    Exception en;
    en << "While trying to open file '" << fname.description()
       << "' a HDF 5 Exception thrown:\n"
       << "  " << e.getDetailMsg();
    throw en;
  }
  // If we serialize this, then we want to reopen this as read write.
  if(flag == H5F_ACC_TRUNC)
    flag = H5F_ACC_RDWR;
}

//-----------------------------------------------------------------------
/// Determine of object is a group or dataset.
//-----------------------------------------------------------------------

bool HdfFile::is_group(const std::string& Objname) const
{
  H5G_stat_t statbuf;
  h->getObjinfo(Objname, statbuf);
  return statbuf.type == H5G_GROUP;
}

//-----------------------------------------------------------------------
/// Determine if object is present.
//-----------------------------------------------------------------------

bool HdfFile::is_present(const std::string& Objname,
                         const H5::H5File& Parent) const
{
  try {
    H5G_stat_t statbuf;
    Parent.getObjinfo(Objname, statbuf);
  } catch(const H5::Exception& E) {
    return false;
  }
  return true;
}

//-----------------------------------------------------------------------
/// Determine if attribute is present.
//-----------------------------------------------------------------------

bool HdfFile::has_attribute(const std::string& Aname) const
{
  try {
    open_attribute(Aname);
  } catch(const H5::Exception& E) {
    return false;
  } catch(const GeoCal::Exception& E) {
    return false;
  }
  return true;
}

//-----------------------------------------------------------------------
/// Open an attribute attached to a Group. This should have a name
/// like "Dimensions/Aerosol/Size"
//-----------------------------------------------------------------------

H5::Attribute HdfFile::open_attribute(const std::string& Aname) const
{
  // A name with no group ("Foo" or "/Foo") is an attribute of the root
  // group.
  size_t i = Aname.find_last_of('/');
  std::string gname = (i == std::string::npos || i == 0 ? std::string("/")
                                                        : Aname.substr(0, i));
  std::string aname = (i == std::string::npos ? Aname : Aname.substr(i + 1));
  if(is_group(gname))
    return h->openGroup(gname).openAttribute(aname);
  else
    return h->openDataSet(gname).openAttribute(aname);
}

void HdfFile::print(std::ostream& Os) const
{
  Os << "HdfFile: \n"
     << "  File name: " << file_name() << "\n";
}
