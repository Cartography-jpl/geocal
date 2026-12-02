#include <iostream>
#include "serialize_function.h"
#include "serialize_shared_ptr.h"
#include "weak_ptr_serialize_support.h"
#include <boost/regex.hpp>
#include <boost/iostreams/filtering_stream.hpp>
#include <boost/iostreams/filter/gzip.hpp>
#include <stdexcept>
#include <fstream>
#include <memory>
#include <system_error>
#include <sstream>
#include <boost/filesystem.hpp>
#include <string>
#include <unistd.h>
#include <errno.h>
#include <string.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <atomic>
#include <cstdio>
#include <new>
#include <iterator>
#include <boost/type_traits/is_same.hpp>
#ifdef SWIG_HAVE_BOOST_SERIALIZATION
#include <boost/archive/polymorphic_xml_iarchive.hpp>
#include <boost/archive/polymorphic_xml_oarchive.hpp>
#include <boost/archive/polymorphic_binary_iarchive.hpp>
#include <boost/archive/polymorphic_binary_oarchive.hpp>
#endif
using namespace SWIG_MAPPER_NAMESPACE;

/****************************************************************//**
   This allows filtering stream to be created on top of an 
   underlying ofstream. See boost::iostream documentation for details
   on how to create these. This class is intended to be used as a base
   class for other classes that assemble the proper filters.
*******************************************************************/

class FilteringOstream : public std::ostream {
public:
  virtual ~FilteringOstream() {}
protected:

//-----------------------------------------------------------------------
/// Constructor. This sets up the stream buffer, but nothing is placed
/// in the filter. The derived class opens the file and sets up the
/// streambuf.
//-----------------------------------------------------------------------

  FilteringOstream() : std::ostream(&sb) {}

//-----------------------------------------------------------------------
/// Underlying ofstream.
//-----------------------------------------------------------------------

  std::ofstream f;

//-----------------------------------------------------------------------
/// Filtering streambuf.
//-----------------------------------------------------------------------

  boost::iostreams::filtering_ostreambuf sb;
};

/****************************************************************//**
   This allows filtering stream to created on top of an 
   underlying ifstream. See boost::iostream documentation for details
   on how to create these. This class is intended to be used as a base
   class for other classes that assemble the proper filters.
*******************************************************************/

class FilteringIstream : public std::istream {
public:
  virtual ~FilteringIstream() {}
protected:

//-----------------------------------------------------------------------
/// Constructor. This opens the given file and sets up the stream
/// buffer, but nothing is placed in the filter. The derived class should
/// set up the streambuf.
//-----------------------------------------------------------------------

  FilteringIstream(const std::string& Fname) 
    : std::istream(&sb), f(Fname.c_str()) {}

//-----------------------------------------------------------------------
/// Underlying ifstream.
//-----------------------------------------------------------------------

  std::ifstream f;

//-----------------------------------------------------------------------
/// Filtering streambuf.
//-----------------------------------------------------------------------

  boost::iostreams::filtering_istreambuf sb;
};

//-----------------------------------------------------------------------
/// The end of OstreamCompress's filter chain: passes the data to the
/// file's buffer, and throws on a short write. A std::ofstream at the
/// end of the chain reports a short write only by the count it returns,
/// and the gzip filter retries such a write forever (a full disk hung
/// the program). Boost.Iostreams swallows a sink's exceptions while
/// flushing and closing the chain, so the sink also records the error
/// (shared, because the chain copies the sink), which
/// OstreamCompress::close checks.
//-----------------------------------------------------------------------

class CheckedSink {
public:
  typedef char char_type;
  typedef boost::iostreams::sink_tag category;
  CheckedSink(std::ofstream& F, const std::shared_ptr<std::string>& Err)
    : f(&F), err(Err)
  {
  }
  std::streamsize write(const char* S, std::streamsize N)
  {
    if(err->empty()) {
      errno = 0;
      if(f->rdbuf()->sputn(S, N) == N)
        return N;
      *err = (errno != 0 ? std::generic_category().message(errno)
                         : std::string("write failed"));
    }
    throw std::runtime_error(*err);
  }
private:
  std::ofstream* f;
  std::shared_ptr<std::string> err;
};

/****************************************************************//**
/// This opens a file for writing, possibly with automatic
/// compression. We look at the File name, and if ends if ".gz" then
/// we automatically gzip the file.
///
/// Call close() after the archive is destroyed (its destructor writes
/// the closing tag): it writes the rest of the data, and throws if any
/// write failed. The destructor only cleans up after an error. The
/// stream has no exception mask on purpose: a failed write in the
/// archive's destructor would then call std::terminate. A write error
/// sets badbit instead, and the recorded error or close() reports it.
*******************************************************************/

class OstreamCompress : public FilteringOstream {
public:
//-----------------------------------------------------------------------
/// This opens a file for writing, possibly with automatic
/// compression. We look at the File name, and if ends if ".gz" then
/// we automatically gzip the file.
///
/// The data goes to a temporary file in the same directory, which
/// close() renames to the file name. So a write that fails (a full
/// disk, an exception part way through) leaves an existing file as it
/// was, rather than a truncated one, and a reader never sees a file
/// that is half written. Exceptions: if the name is something other
/// than a regular file (/dev/stdout, a pipe), or we can't create a
/// file in the directory, we write to the name directly. A symbolic
/// link stays, and the file it points to is replaced.
//-----------------------------------------------------------------------
  OstreamCompress(const std::string& Fname)
    : fname(Fname), dest(Fname), err(std::make_shared<std::string>())
  {
    create_temporary();
    errno = 0;
    f.open(tmp.empty() ? Fname.c_str() : tmp.c_str());
    if(!f) {
      std::string msg = "Trouble opening file " + Fname + " for writing" +
	errno_text();
      remove_temporary();
      throw std::runtime_error(msg);
    }
    if(boost::regex_search(Fname, boost::regex("\\.gz$")))
      sb.push(boost::iostreams::gzip_compressor());
    sb.push(CheckedSink(f, err));
  }    
//-----------------------------------------------------------------------
/// Without a close() that succeeded, the write failed: remove the
/// temporary file.
//-----------------------------------------------------------------------
  virtual ~OstreamCompress() { remove_temporary(); }

//-----------------------------------------------------------------------
/// Write the rest of the data and close the file. Throws if any write
/// failed.
//-----------------------------------------------------------------------
  void close()
  {
    flush();
    sb.reset(); // Closes the filter chain: writes the gzip trailer
    errno = 0;
    f.close();
    throw_if_error();
    if(f.fail() || bad())
      throw std::runtime_error("Trouble writing file " + fname + errno_text());
    if(!tmp.empty()) {
      errno = 0;
      if(std::rename(tmp.c_str(), dest.c_str()) != 0)
	throw std::runtime_error("Trouble writing file " + fname +
				 errno_text());
      tmp.clear();
    }
  }

//-----------------------------------------------------------------------
/// If a write failed, throw an exception naming the file and the
/// reason.
//-----------------------------------------------------------------------
  void throw_if_error() const
  {
    if(!err->empty())
      throw std::runtime_error("Trouble writing file " + fname + ": " + *err);
  }
private:
  static std::string errno_text()
  {
    if(errno == 0)
      return "";
    return ": " + std::generic_category().message(errno);
  }
//-----------------------------------------------------------------------
/// Create the temporary file, setting tmp to its name and dest to the
/// file it will replace. tmp is left empty if we should write to
/// fname directly.
//-----------------------------------------------------------------------
  void create_temporary()
  {
    namespace fs = boost::filesystem;
    boost::system::error_code ec;
    fs::path p(fname);
    fs::file_status st = fs::symlink_status(p, ec);
    if(!ec && fs::is_symlink(st)) {
      // Replace what the link points to, not the link.
      fs::path target = fs::weakly_canonical(p, ec);
      if(ec)
	return;
      p = target;
      st = fs::status(p, ec);
    }
    if(fs::exists(st) && !fs::is_regular_file(st))
      return;
    static std::atomic<unsigned> count(0);
    // The name is unique for this process and call, and O_EXCL makes
    // sure nothing else has it. open() gives the file the permissions a
    // new file gets (the umask applies).
    std::string t = p.string() + ".tmp" + std::to_string(getpid()) + "_" +
      std::to_string(count++);
    int fd = open(t.c_str(), O_WRONLY | O_CREAT | O_EXCL, 0666);
    if(fd == -1)
      return;
    ::close(fd);
    // Keep the permissions of a file we are replacing.
    struct stat old;
    if(fs::exists(st) && stat(p.c_str(), &old) == 0)
      chmod(t.c_str(), old.st_mode & 07777);
    tmp = t;
    dest = p.string();
  }
  void remove_temporary()
  {
    if(tmp.empty())
      return;
    if(f.is_open())
      f.close();
    unlink(tmp.c_str());
    tmp.clear();
  }
  OstreamCompress(const OstreamCompress&) = delete;
  OstreamCompress& operator=(const OstreamCompress&) = delete;
  std::string fname;
  // The temporary file we are writing (empty if we write to fname
  // directly), and the file it replaces.
  std::string tmp, dest;
  std::shared_ptr<std::string> err;
};

/****************************************************************//**
/// This opens a file for reading, possibly with automatic
/// decompression. We look at the File name, and if ends if ".gz" then
/// we automatically gunzip the file.
///
/// See all also IfstreamCs which both handles decompression and
/// stripping out comments.
*******************************************************************/

class IstreamCompress : public FilteringIstream {
public:
//-----------------------------------------------------------------------
/// This opens a file for reading, possibly with automatic
/// decompression. We look at the File name, and if ends if ".gz" then
/// we automatically gunzip the file.
///
/// See all also IfstreamCs which both handles decompression and
/// stripping out comments.
//-----------------------------------------------------------------------
  IstreamCompress(const std::string& Fname)
    : FilteringIstream(Fname)
  {
    // The state of this stream doesn't tell us: it is the filter chain's,
    // not the file's.
    if(!f.is_open())
      throw std::runtime_error("Trouble opening file " + Fname +
			       " for reading: " +
			       std::generic_category().message(errno));
    if(boost::regex_search(Fname, boost::regex("\\.gz$")))
      sb.push(boost::iostreams::gzip_decompressor());
    sb.push(f);
  }
  virtual ~IstreamCompress() {}
};

//-----------------------------------------------------------------------
/// Utility class. This changes to a new directory, and on destruction
/// changes back.
//-----------------------------------------------------------------------

class DirChange {
public:
  DirChange(const std::string& newdir)
  {
    dirhandle = open(".", O_RDONLY);
    if(dirhandle == -1)
      throw std::runtime_error("Open failed");
    int status = chdir(newdir.c_str());
    if(status != 0) {
      close(dirhandle);
      throw std::runtime_error("Could not change to directory");
    }
  }
  ~DirChange()
  {
    int status = fchdir(dirhandle);
    if(status != 0) {
      // Don't throw, because this terminates. Note we still need to
      // close dirhandle below, so just fall through rather than
      // closing here too -- closing the same fd number twice risks
      // closing an unrelated fd that another thread has since reused.
      //      throw std::runtime_error("Call to fchdir failed");
    }
    close(dirhandle);
  }
private:
  int dirhandle;
};

//-----------------------------------------------------------------------
/// Read the object in a file with the archive IArchive. A file that
/// isn't an archive of this kind, or is damaged or cut short, makes
/// boost (or the gzip filter) throw an error that says nothing about
/// the file ("input stream error"), or std::bad_alloc for a binary
/// archive. Throw one that names the file instead. An exception from
/// the code of the class being loaded is passed on as it is.
//-----------------------------------------------------------------------

#ifdef SWIG_HAVE_BOOST_SERIALIZATION
//-----------------------------------------------------------------------
/// boost's xml_iarchive doesn't check the end tag of the top object (it
/// doesn't check the tag names "at highest level"). An archive that has
/// lost that tag is read, the object taking the archive's own end tag,
/// and the archive's destructor then finds the stream at its end and
/// throws: an exception leaving a destructor ends the process (bug hunt
/// finding 76). So the end of an XML archive is checked before the
/// archive is made: the top object's end tag, then boost's, with only
/// white space between and after them.
//-----------------------------------------------------------------------

static bool xml_archive_end_ok(const std::string& Data)
{
  const std::string space = " \t\r\n";
  const std::string archive_end = "</boost_serialization>";
  const std::string top_end = "</geocal_object>";
  std::string::size_type n = Data.find_last_not_of(space);
  if(n == std::string::npos)
    return false;
  n += 1;			// Length of the data without trailing space
  if(n < archive_end.size() ||
     Data.compare(n - archive_end.size(), archive_end.size(), archive_end) != 0)
    return false;
  n -= archive_end.size();
  std::string::size_type m = (n == 0 ? std::string::npos :
			      Data.find_last_not_of(space, n - 1));
  if(m == std::string::npos)
    return false;
  m += 1;
  return m >= top_end.size() &&
    Data.compare(m - top_end.size(), top_end.size(), top_end) == 0;
}

static std::string xml_archive_end_message()
{
  return "the XML archive doesn't end with </geocal_object> and "
    "</boost_serialization>";
}

template<class IArchive>
static boost::shared_ptr<GenericObject> read_file(const std::string& Fname)
{
  IstreamCompress is(Fname);
  struct Fail {
    static std::runtime_error make(const std::string& Fname,
				   const std::string& Why)
    {
      return std::runtime_error("Trouble reading file " + Fname + ": " + Why +
	" (the file isn't an archive of the kind its name says, or it is "
	"damaged or incomplete)");
    }
  };
  try {
    // For an XML archive, the whole archive, so its end can be checked
    // first (see xml_archive_end_ok)
    std::istringstream xml_is;
    std::istream* isp = &is;
    if(boost::is_same<IArchive, 
       boost::archive::polymorphic_xml_iarchive>::value) {
      std::string data((std::istreambuf_iterator<char>(is)),
		       std::istreambuf_iterator<char>());
      if(!xml_archive_end_ok(data))
	throw Fail::make(Fname, xml_archive_end_message());
      xml_is.str(data);
      isp = &xml_is;
    }
    IArchive ia(*isp);
    boost::filesystem::path p(Fname);
    std::string dir = p.parent_path().string();
    if(dir == "")
      dir = ".";
    DirChange d(dir);
    boost::shared_ptr<GenericObject> obj;
    ia >> boost::serialization::make_nvp("geocal_object", obj);
    return obj;
  } catch(const boost::archive::archive_exception& e) {
    throw Fail::make(Fname, e.what());
  } catch(const std::ios_base::failure& e) {
    throw Fail::make(Fname, e.what());
  } catch(const std::bad_alloc&) {
    throw Fail::make(Fname, "out of memory");
  }
}
#endif

//-----------------------------------------------------------------------
/// Return true if we were built with serialization support, false
/// otherwise. 
//-----------------------------------------------------------------------

bool SWIG_MAPPER_NAMESPACE::have_serialize_supported()
{
#ifdef SWIG_HAVE_BOOST_SERIALIZATION
  return true;
#else
  return false;
#endif
}

static bool skip_weak_ptr_handling_val = false;

//-----------------------------------------------------------------------
/// As described in weak_ptr_serialize_support, we can optionally
/// handle boost::weak_ptr for transversing the serialization twice -
/// once to mark pointer we encounter and once to serialize all
/// weak_ptr pointing to objects we encountered.
///
/// If you don't actually need this support for boost::weak_ptr, you
/// can turn this off and avoid the cost of navigating twice through
/// the serialization.
//-----------------------------------------------------------------------

bool SWIG_MAPPER_NAMESPACE::skip_weak_ptr_handling()
{ return skip_weak_ptr_handling_val; }

//-----------------------------------------------------------------------
/// As described in weak_ptr_serialize_support, we can optionally
/// handle boost::weak_ptr for transversing the serialization twice -
/// once to mark pointer we encounter and once to serialize all
/// weak_ptr pointing to objects we encountered.
///
/// If you don't actually need this support for boost::weak_ptr, you
/// can turn this off and avoid the cost of navigating twice through
/// the serialization.
//-----------------------------------------------------------------------

void SWIG_MAPPER_NAMESPACE::skip_weak_ptr_handling(bool Skip)
{ skip_weak_ptr_handling_val = Skip; }

//-----------------------------------------------------------------------
/// Function to go through serialization, marking all pointers we
/// encounter. 
//-----------------------------------------------------------------------

static void mark_pointer(const boost::shared_ptr<GenericObject>& Obj)
{
#ifdef SWIG_HAVE_BOOST_SERIALIZATION
  // The scope's marks start empty, so skipping the first pass means no
  // weak_ptr to a GenericObject is kept (this used to leave the marks of
  // the previous write in place).
  if(skip_weak_ptr_handling())
    return;
  std::ostringstream os_first_pass;
  boost::archive::polymorphic_binary_oarchive oa(os_first_pass);
  oa << boost::serialization::make_nvp("geocal_object", Obj);
  // Don't actually want output, just side effect of marking pointers
#else
  throw std::runtime_error("SWIG_MAPPER_NAMESPACE was not built with boost::serialization support");
#endif
}

#ifdef SWIG_HAVE_BOOST_SERIALIZATION
//-----------------------------------------------------------------------
/// Write Obj to a file with the archive OArchive. If the archive throws
/// because a write failed (boost reports "output stream error"), throw
/// the recorded error instead, which names the file and the reason.
//-----------------------------------------------------------------------

template<class OArchive>
static void write_file(const std::string& Fname,
                       const boost::shared_ptr<GenericObject>& Obj)
{
  OstreamCompress os(Fname);
  try {
    OArchive oa(os);
    oa << boost::serialization::make_nvp("geocal_object", Obj);
  } catch(...) {
    os.throw_if_error();
    throw;
  }
  os.close();
}
#endif

//-----------------------------------------------------------------------
/// Simple function that wraps around writing a boost::serialization
/// to a xml archive. We abstract this
/// away to give a slightly cleaner interface, but mostly so we can 
/// later have the option of changing the underlying serialization. This
/// is a more limited interface, we can only write or read a single
/// object. But this is what we primarily do anyways, and we can easily
/// create higher level container objects if we end up needing multiple
/// objects (e.g., can have a std::map if we end up needing it).
//-----------------------------------------------------------------------

void SWIG_MAPPER_NAMESPACE::serialize_write(const std::string& Fname,
			     const boost::shared_ptr<GenericObject>& Obj)
{
#ifdef SWIG_HAVE_BOOST_SERIALIZATION
  // Marks of our own for the mark pass and the write, so a write nested
  // in this one doesn't disturb them (weak_ptr_serialize_support.h).
  PtrSerializeScope scope;
  mark_pointer(Obj);
  write_file<boost::archive::polymorphic_xml_oarchive>(Fname, Obj);
#else
  throw std::runtime_error("SWIG_MAPPER_NAMESPACE was not built with boost::serialization support");
#endif
}

void SWIG_MAPPER_NAMESPACE::serialize_write_binary(const std::string& Fname,
			     const boost::shared_ptr<GenericObject>& Obj)
{
#ifdef SWIG_HAVE_BOOST_SERIALIZATION
  // Marks of our own for the mark pass and the write, so a write nested
  // in this one doesn't disturb them (weak_ptr_serialize_support.h).
  PtrSerializeScope scope;
  mark_pointer(Obj);
  write_file<boost::archive::polymorphic_binary_oarchive>(Fname, Obj);
#else
  throw std::runtime_error("SWIG_MAPPER_NAMESPACE was not built with boost::serialization support");
#endif
}

//-----------------------------------------------------------------------
/// Variation of serialize_write that writes to a string instead of a file.
//-----------------------------------------------------------------------

std::string SWIG_MAPPER_NAMESPACE::serialize_write_string
(const boost::shared_ptr<GenericObject>& Obj)
{
#ifdef SWIG_HAVE_BOOST_SERIALIZATION
  // Marks of our own for the mark pass and the write, so a write nested
  // in this one doesn't disturb them (weak_ptr_serialize_support.h).
  PtrSerializeScope scope;
  mark_pointer(Obj);
  std::ostringstream os;
  {
    boost::archive::polymorphic_xml_oarchive oa(os);
    oa << boost::serialization::make_nvp("geocal_object", Obj);
  }
  return os.str();
#else
  throw std::runtime_error("SWIG_MAPPER_NAMESPACE was not built with boost::serialization support");
#endif
}

//-----------------------------------------------------------------------
/// Variation of serialize_write that writes to a binary string
/// instead of xml
//-----------------------------------------------------------------------

std::string SWIG_MAPPER_NAMESPACE::serialize_write_binary
(const boost::shared_ptr<GenericObject>& Obj)
{
#ifdef SWIG_HAVE_BOOST_SERIALIZATION
  // Marks of our own for the mark pass and the write, so a write nested
  // in this one doesn't disturb them (weak_ptr_serialize_support.h).
  PtrSerializeScope scope;
  mark_pointer(Obj);
  std::ostringstream os;
  {
    boost::archive::polymorphic_binary_oarchive oa(os);
    oa << boost::serialization::make_nvp("geocal_object", Obj);
  }
  return os.str();
#else
  throw std::runtime_error("SWIG_MAPPER_NAMESPACE was not built with boost::serialization support");
#endif
}

//-----------------------------------------------------------------------
/// Variation of serialize_read_generic that takes a binary string rather
/// than xml
//-----------------------------------------------------------------------

boost::shared_ptr<GenericObject> 
SWIG_MAPPER_NAMESPACE::serialize_read_binary(const std::string& Data)
{
#ifdef SWIG_HAVE_BOOST_SERIALIZATION
  std::istringstream is(Data);
  boost::archive::polymorphic_binary_iarchive ia(is);
  boost::shared_ptr<GenericObject> obj;
  ia >> boost::serialization::make_nvp("geocal_object", obj);
  return obj;
#else
  throw std::runtime_error("SWIG_MAPPER_NAMESPACE was not built with boost::serialization support");
#endif
}

//-----------------------------------------------------------------------
/// Simple function that wraps around reading a boost::serialization
/// to a xml archive. We abstract this
/// away to give a slightly cleaner interface, but mostly so we can 
/// later have the option of changing the underlying serialization. This
/// is a more limited interface, we can only write or read a single
/// object. But this is what we primarily do anyways, and we can easily
/// create higher level container objects if we end up needing multiple
/// objects (e.g., can have a std::map if we end up needing it).
///
/// Note that it can often be useful to have relative pathnames in a
/// xml file (e.g., we have a test xml file that is delivered with the
/// source, where the absolute path might changes). So before doing
/// the object creation, we change to the local directory of the xml
/// file. These means paths are relative to the xml file, *not* our
/// current directory.
//-----------------------------------------------------------------------

boost::shared_ptr<GenericObject> 
SWIG_MAPPER_NAMESPACE::serialize_read_generic(const std::string& Fname)
{
#ifdef SWIG_HAVE_BOOST_SERIALIZATION
  return read_file<boost::archive::polymorphic_xml_iarchive>(Fname);
#else
  throw std::runtime_error("SWIG_MAPPER_NAMESPACE was not built with boost::serialization support");
#endif
}

boost::shared_ptr<GenericObject> 
SWIG_MAPPER_NAMESPACE::serialize_read_binary_generic(const std::string& Fname)
{
#ifdef SWIG_HAVE_BOOST_SERIALIZATION
  return read_file<boost::archive::polymorphic_binary_iarchive>(Fname);
#else
  throw std::runtime_error("SWIG_MAPPER_NAMESPACE was not built with boost::serialization support");
#endif
}

//-----------------------------------------------------------------------
/// Variation of serialize_read_generic that takes a string rather
/// than reading a file.
//-----------------------------------------------------------------------

boost::shared_ptr<GenericObject> 
SWIG_MAPPER_NAMESPACE::serialize_read_generic_string(const std::string& Data)
{
#ifdef SWIG_HAVE_BOOST_SERIALIZATION
  if(!xml_archive_end_ok(Data))
    throw std::runtime_error("Trouble reading an archive string: " +
			     xml_archive_end_message() +
			     " (it is damaged or incomplete)");
  std::istringstream is(Data);
  boost::archive::polymorphic_xml_iarchive ia(is);
  boost::shared_ptr<GenericObject> obj;
  ia >> boost::serialization::make_nvp("geocal_object", obj);
  return obj;
#else
  throw std::runtime_error("SWIG_MAPPER_NAMESPACE was not built with boost::serialization support");
#endif
}
