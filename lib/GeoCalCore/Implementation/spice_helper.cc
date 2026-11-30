#include "geocal_build_config.h"
#include "string_to_number.h"
#include "spice_helper.h"
#include "geocal_time.h"
#include "geocal_exception.h"
#include "geocal_matrix.h"
#include "geocal_quaternion.h"
#include "ground_coordinate.h"
#include "planet_coordinate.h"
#include <regex>
#include <memory>
#include <iostream>
#include <fstream>
#include <sstream>
#include <map>
#include <array>
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cerrno>
#include <cstring>
#include <cstdlib>
#include <sys/types.h>
#include <dirent.h>
#include <filesystem>
#include <unistd.h>
#include <pthread.h>
#ifdef HAVE_SPICE
extern "C" {
#include "SpiceUsr.h"
}
#endif

using namespace GeoCal;

std::vector<std::filesystem::path> SpiceHelper::kernel_list;
// -1 triggers spice_setup to run the first time.
pid_t SpiceHelper::pid = -1;

//-----------------------------------------------------------------------
/// The lock that serializes all CSPICE calls (see the class comment).
/// Hold the returned lock for the CSPICE calls and the
/// spice_error_check() after them. It is recursive, so a function
/// holding it can call the other SpiceHelper functions.
//-----------------------------------------------------------------------

std::unique_lock<std::recursive_mutex> SpiceHelper::spice_lock()
{
  // Never destroyed, since the fork handlers below use it for the
  // life of the process.
  static auto* m = new std::recursive_mutex;
  // A fork waits for a thread holding the lock to release it, so
  // SPICE isn't in the middle of a call in the child. The child can't
  // unlock the mutex it inherits (a recursive mutex records its owner's
  // thread id, and the child's thread has a new one), so it starts
  // with a new, unlocked mutex in the same place.
  [[maybe_unused]] static const int atfork_registered = [] {
    return pthread_atfork([] { m->lock(); }, [] { m->unlock(); },
                          [] { new(m) std::recursive_mutex; });
  }();
  return std::unique_lock<std::recursive_mutex>(*m);
}

//-----------------------------------------------------------------------
// SPICE stores file names in FORTRAN CHARACTER*255 variables, so it
// can't load a kernel whose path is longer than 255 characters
// (SPICE(FILENAMETOOLONG)), or a meta-kernel with a PATH_VALUES entry
// longer than 255 characters (SPICE(PATHTOOLONG)). We can't just pass
// SPICE a relative name: SPICE keeps the name, and reopens binary
// kernels by name later (it keeps at most 23 open at a time), when the
// current directory may be different.
//
// So for a long path we instead create a temporary directory (once per
// process), with a symbolic link to the kernel's directory, and give
// SPICE the short path through that link. A meta-kernel (e.g.,
// $SPICEDATA/geocal.ker) whose PATH_VALUES are too long, or that has
// relative file names, gets copied to a temporary file with absolute
// names, through links where they are too long (see meta_kernel_copy).
// The temporary directory is only created when we need a link. Nothing
// changes for other kernels. See
// claude_notes/spice_dir_length.md.
//
// All of this is used only while holding SpiceHelper::spice_lock().
//-----------------------------------------------------------------------

#ifdef HAVE_SPICE
namespace {
constexpr size_t spice_max_path_length = 255;

// Directory for our temporary files. The whole point is a short path,
// so don't use a long TMPDIR.
std::filesystem::path spice_temp_root()
{
  std::error_code ec;
  std::filesystem::path t = std::filesystem::temp_directory_path(ec);
  if(ec || t.string().size() > 100)
    t = "/tmp";
  return t;
}

class SpiceShortPath {
public:
  SpiceShortPath() = default;
  SpiceShortPath(const SpiceShortPath&) = delete;
  SpiceShortPath& operator=(const SpiceShortPath&) = delete;
  ~SpiceShortPath()
  {
    // A forked child shares the directory with its parent, so only
    // the process that created it removes it.
    if(!tdir.empty() && creator_pid == getpid()) {
      std::error_code ec;
      std::filesystem::remove_all(tdir, ec);
    }
  }

  //-----------------------------------------------------------------------
  /// Short path for the directory Dir, a symbolic link in our
  /// temporary directory. Dir should be absolute.
  //-----------------------------------------------------------------------

  std::string short_dir(const std::string& Dir)
  {
    // A forked child uses the directory of the process it was forked
    // from while that exists. Once that process has exited (and removed
    // it), the child makes its own (finding 87), which it removes when it
    // exits.
    if(!tdir.empty() && creator_pid != getpid()) {
      std::error_code ec;
      if(!std::filesystem::is_directory(tdir, ec)) {
        tdir.clear();
        dir_link.clear();
        creator_pid = -1;
      }
    }
    auto i = dir_link.find(Dir);
    if(i != dir_link.end())
      return i->second;
    for(int n = 0;; ++n) {
      std::filesystem::path lnk = temp_dir() / ("d" + std::to_string(n));
      std::error_code ec;
      std::filesystem::create_directory_symlink(Dir, lnk, ec);
      if(ec) {
        // The link may already exist, made by a process we were
        // forked from (or that was forked from us). Use it if it
        // points to the same directory, otherwise try the next
        // name. Any other error is reported (looping on it would
        // never end).
        if(ec != std::errc::file_exists)
          throw Exception("Could not create the symbolic link " + lnk.string() +
                          " to the SPICE kernel directory " + Dir + ": " +
                          ec.message());
        std::error_code ec2;
        if(std::filesystem::read_symlink(lnk, ec2).string() != Dir)
          continue;
      }
      dir_link[Dir] = lnk.string();
      return lnk.string();
    }
  }

  //-----------------------------------------------------------------------
  /// Map from the absolute path of a kernel to the name we gave SPICE,
  /// for the kernels where these are different.
  //-----------------------------------------------------------------------

  std::map<std::string, std::string> spice_name;

private:
  std::filesystem::path temp_dir()
  {
    if(tdir.empty()) {
      std::filesystem::path t = spice_temp_root();
      std::string tmpl = (t / "geocal-spice-XXXXXX").string();
      if(!mkdtemp(tmpl.data()))
        throw Exception("Could not create a temporary directory " +
                        (t / "geocal-spice-XXXXXX").string() +
                        " for the SPICE kernel links: " + std::strerror(errno));
      tdir = tmpl;
      creator_pid = getpid();
    }
    return tdir;
  }
  std::filesystem::path tdir;
  pid_t creator_pid = -1;
  std::map<std::string, std::string> dir_link;
};

SpiceShortPath& short_path()
{
  static SpiceShortPath s;
  return s;
}

std::string trim(const std::string& S)
{
  auto b = S.find_first_not_of(" \t\r\n");
  if(b == std::string::npos)
    return "";
  return S.substr(b, S.find_last_not_of(" \t\r\n") - b + 1);
}

//-----------------------------------------------------------------------
// An assignment to a string valued variable in the data section of a
// SPICE text kernel, e.g. PATH_VALUES = ( '/a/b+', 'c' ).
//-----------------------------------------------------------------------

struct KernelVariable {
  // Start and end of the whole assignment in the kernel text
  size_t start = 0, end = 0;
  // True for "+=", false for "="
  bool append = false;
  // Values, with "+" continuations joined
  std::vector<std::string> value;
};

// Read the quoted string starting at Text[I] (a "'"), "''" is an
// embedded quote. Returns false if the string isn't terminated.
bool read_quoted(const std::string& Text, size_t& I, std::string& Res)
{
  Res.clear();
  for(++I; I < Text.size() && Text[I] != '\n'; ++I) {
    if(Text[I] == '\'') {
      if(I + 1 < Text.size() && Text[I + 1] == '\'')
        ++I;
      else {
        ++I;
        return true;
      }
    }
    Res += Text[I];
  }
  return false;
}

bool is_space(char C)
{
  return std::isspace(static_cast<unsigned char>(C));
}

bool is_name_char(char C)
{
  return !(is_space(C) || C == '=' || C == '(' || C == ')' || C == ',' ||
           C == '\'' || C == '+');
}

//-----------------------------------------------------------------------
// Parse the rest of an assignment, from Text[I] just after the
// variable name. Fills in everything in V but start. Returns false if
// we can't parse it.
//-----------------------------------------------------------------------

bool parse_assignment(const std::string& Text, size_t I, KernelVariable& V)
{
  V.value.clear();
  while(I < Text.size() && is_space(Text[I]))
    ++I;
  V.append = (I < Text.size() && Text[I] == '+');
  if(V.append)
    ++I;
  if(I >= Text.size() || Text[I] != '=')
    return false;
  ++I;
  while(I < Text.size() && is_space(Text[I]))
    ++I;
  std::vector<std::string> vlist;
  std::string s;
  if(I < Text.size() && Text[I] == '\'') {
    if(!read_quoted(Text, I, s))
      return false;
    vlist.push_back(s);
  } else if(I < Text.size() && Text[I] == '(') {
    for(++I; I < Text.size() && Text[I] != ')';) {
      if(is_space(Text[I]) || Text[I] == ',')
        ++I;
      else if(Text[I] == '\'') {
        if(!read_quoted(Text, I, s))
          return false;
        vlist.push_back(s);
      } else
        return false;
    }
    if(I >= Text.size())
      return false;
    ++I;
  } else
    return false;
  V.end = I;
  // Join continued values, which have a "+" as the last
  // nonblank character.
  std::string cur;
  bool continued = false;
  for(std::string v : vlist) {
    v.erase(v.find_last_not_of(" \t\r") + 1);
    continued = (!v.empty() && v.back() == '+');
    if(continued)
      v.pop_back();
    cur += v;
    if(!continued) {
      V.value.push_back(cur);
      cur.clear();
    }
  }
  if(continued)
    V.value.push_back(cur);
  return true;
}

//-----------------------------------------------------------------------
// Find the assignments (= or +=) to Name in the data sections of the
// text kernel Text, in order. Set Ok to false if we can't parse one.
//-----------------------------------------------------------------------

std::vector<KernelVariable> find_kernel_variables(const std::string& Text,
                                                  const std::string& Name,
                                                  bool& Ok)
{
  Ok = true;
  std::vector<KernelVariable> res;
  bool in_data = false;
  bool at_line_start = true;
  size_t i = 0;
  while(i < Text.size()) {
    if(at_line_start) {
      size_t line_end = Text.find('\n', i);
      if(line_end == std::string::npos)
        line_end = Text.size();
      std::string line = trim(Text.substr(i, line_end - i));
      if(line == "\\begindata" || line == "\\begintext" || !in_data) {
        if(line == "\\begindata")
          in_data = true;
        else if(line == "\\begintext")
          in_data = false;
        i = line_end + 1;
        continue;
      }
      at_line_start = false;
    }
    if(Text[i] == '\n') {
      ++i;
      at_line_start = true;
    } else if(Text[i] == '\'') {
      std::string dummy;
      read_quoted(Text, i, dummy);
    } else if(Text.compare(i, Name.size(), Name) == 0 &&
              (i == 0 || !is_name_char(Text[i - 1])) &&
              (i + Name.size() >= Text.size() ||
               !is_name_char(Text[i + Name.size()]))) {
      KernelVariable v;
      v.start = i;
      if(!parse_assignment(Text, i + Name.size(), v)) {
        Ok = false;
        return res;
      }
      i = v.end;
      res.push_back(std::move(v));
    } else
      ++i;
  }
  return res;
}

//-----------------------------------------------------------------------
// Write Name = ( ... ) (or +=) for the given values. A string value in
// a text kernel can't be longer than 80 characters, so we break long
// values up using the "+" continuation.
//-----------------------------------------------------------------------

std::string kernel_variable_text(const std::string& Name,
                                 const std::vector<std::string>& Value,
                                 bool Append)
{
  const size_t chunk = 60;
  std::string res = Name + (Append ? " += (\n" : " = (\n");
  for(const std::string& v : Value) {
    // SPICE drops the blanks before a "+", so don't split just after
    // a blank.
    for(size_t i = 0; i < v.size() || i == 0;) {
      size_t n = std::min(chunk, v.size() - i);
      while(i + n < v.size() && n > 1 && v[i + n - 1] == ' ')
        --n;
      std::string c;
      for(char ch : v.substr(i, n))
        c += (ch == '\'' ? std::string("''") : std::string(1, ch));
      res += "   '" + c + (i + n < v.size() ? "+'\n" : "'\n");
      i += std::max<size_t>(n, 1);
    }
  }
  return res + ")";
}

//-----------------------------------------------------------------------
// Return true if the file is a binary DAF or DAS kernel.
//-----------------------------------------------------------------------

bool is_binary_kernel(const std::string& Fname)
{
  std::ifstream in(Fname, std::ios::binary);
  std::array<char, 8> buf{};
  in.read(buf.data(), buf.size());
  std::string id(buf.data(), static_cast<size_t>(in.gcount()));
  return id.starts_with("DAF/") || id.starts_with("DAS/") ||
         id.starts_with("NAIF/DAF");
}

//-----------------------------------------------------------------------
// Read a text kernel that may be a meta-kernel into Text. Returns false
// for a binary kernel, a file we can't read, or one too large to be a
// meta-kernel (e.g., a transfer format SPK), which we don't read.
//-----------------------------------------------------------------------

bool read_possible_meta_kernel(const std::string& Fname, std::string& Text)
{
  const std::uintmax_t max_meta_kernel_size = 10'000'000;
  Text.clear();
  std::error_code ec;
  std::uintmax_t sz = std::filesystem::file_size(Fname, ec);
  if(ec || sz > max_meta_kernel_size || is_binary_kernel(Fname))
    return false;
  std::ifstream in(Fname);
  if(!in)
    return false;
  std::stringstream buf;
  buf << in.rdbuf();
  Text = buf.str();
  return Text.contains("KERNELS_TO_LOAD") || Text.contains("PATH_VALUES");
}

// True if Name starts with a PATH_VALUES symbol (SPICE only
// substitutes a symbol at the start of a name).
bool uses_path_symbol(const std::string& Name)
{
  return Name.starts_with('$');
}

//-----------------------------------------------------------------------
// True if Fname is a meta-kernel with relative file names (other than
// ones starting with a path symbol, whose PATH_VALUES we check), or one
// we can't parse.
//-----------------------------------------------------------------------

bool has_relative_kernel_names(const std::string& Fname)
{
  std::string text;
  if(!read_possible_meta_kernel(Fname, text))
    return false;
  bool ok_ktl, ok_pv;
  std::vector<KernelVariable> ktl =
      find_kernel_variables(text, "KERNELS_TO_LOAD", ok_ktl);
  std::vector<KernelVariable> pv =
      find_kernel_variables(text, "PATH_VALUES", ok_pv);
  if(!ok_ktl || !ok_pv)
    return true;
  for(const KernelVariable& v : pv)
    for(const std::string& d : v.value)
      if(std::filesystem::path(d).is_relative())
        return true;
  for(const KernelVariable& v : ktl)
    for(const std::string& f : v.value)
      if(!uses_path_symbol(f) && std::filesystem::path(f).is_relative())
        return true;
  return false;
}

//-----------------------------------------------------------------------
// If Full_path is a meta-kernel whose file names SPICE can't use as
// they are, write a temporary copy that it can use and return its
// name. Otherwise return "".
//
// SPICE takes a relative name in KERNELS_TO_LOAD or PATH_VALUES as
// relative to the current directory, when it loads the meta-kernel and
// again when it reopens a binary kernel later. We want it relative to
// the meta-kernel's directory, and we don't change the current
// directory (it is process wide, see add_kernel). So the copy has
// absolute names, through links in our temporary directory where they
// would be too long for SPICE.
//
// SPICE reads a text kernel completely when it loads it and doesn't
// reopen it, so add_kernel removes the copy right after loading it.
//
// We don't copy a meta-kernel loaded by this one, so its relative
// names would be relative to the current directory (they used to be
// relative to this meta-kernel's directory). We throw an exception for
// that case rather than leave SPICE to fail on some inner name. An
// entry that starts with a path symbol isn't checked.
//-----------------------------------------------------------------------

std::string meta_kernel_copy(const std::string& Full_path)
{
  std::string text;
  if(!read_possible_meta_kernel(Full_path, text))
    return "";
  bool ok_ktl, ok_pv;
  std::vector<KernelVariable> ktl =
      find_kernel_variables(text, "KERNELS_TO_LOAD", ok_ktl);
  std::vector<KernelVariable> pv =
      find_kernel_variables(text, "PATH_VALUES", ok_pv);
  if(!ok_ktl || !ok_pv)
    throw Exception("Could not parse KERNELS_TO_LOAD or PATH_VALUES in the "
                    "SPICE meta-kernel " +
                    Full_path +
                    ". We need to, to give SPICE its file names as absolute "
                    "names.");
  std::filesystem::path meta_dir =
      std::filesystem::path(Full_path).parent_path();
  // Longest file name in KERNELS_TO_LOAD. This includes the path symbol
  // itself, so it is slightly conservative.
  size_t kmax = 0;
  for(const KernelVariable& v : ktl)
    for(const std::string& f : v.value)
      kmax = std::max(kmax, f.size());
  bool changed = false;
  for(KernelVariable& v : pv)
    for(std::string& d : v.value) {
      std::filesystem::path p(d);
      if(p.is_relative()) {
        p = meta_dir / p;
        changed = true;
      }
      d = p.string();
      if(d.size() + kmax > spice_max_path_length) {
        d = short_path().short_dir(d);
        changed = true;
      }
    }
  for(KernelVariable& v : ktl)
    for(std::string& f : v.value) {
      // A name starting with a PATH_VALUES symbol was handled above
      if(uses_path_symbol(f))
        continue;
      std::filesystem::path p(f);
      if(p.is_relative()) {
        p = meta_dir / p;
        changed = true;
      }
      if(has_relative_kernel_names(p.string()))
        throw Exception("The SPICE meta-kernel " + Full_path +
                        " loads the meta-kernel " + p.string() +
                        ", which has relative file names. A meta-kernel "
                        "loaded by another one needs absolute names.");
      f = p.string();
      if(f.size() > spice_max_path_length) {
        f = short_path().short_dir(p.parent_path().string()) + "/" +
            p.filename().string();
        changed = true;
      }
    }
  if(!changed)
    return "";
  // Replace the assignments from the last one back, so the positions of
  // the earlier ones stay the same.
  std::vector<std::pair<const KernelVariable*, std::string>> assign;
  assign.reserve(ktl.size() + pv.size());
  for(const KernelVariable& v : ktl)
    assign.emplace_back(&v, "KERNELS_TO_LOAD");
  for(const KernelVariable& v : pv)
    assign.emplace_back(&v, "PATH_VALUES");
  std::ranges::sort(assign, [](const auto& A, const auto& B) {
    return A.first->start > B.first->start;
  });
  for(const auto& [v, name] : assign)
    text.replace(v->start, v->end - v->start,
                 kernel_variable_text(name, v->value, v->append));
  std::string res = (spice_temp_root() / "geocal-spice-XXXXXX.mk").string();
  int fd = mkstemps(res.data(), 3);
  if(fd < 0)
    throw Exception("Could not create a temporary file " + res +
                    " for a copy of the SPICE meta-kernel " + Full_path + ": " +
                    std::strerror(errno));
  close(fd);
  std::ofstream out(res);
  out << text;
  out.close();
  if(!out) {
    std::error_code ec;
    std::filesystem::remove(res, ec);
    throw Exception("Could not write " + res);
  }
  return res;
}

//-----------------------------------------------------------------------
// The name to pass to SPICE for loading the kernel with absolute path
// Full_path.
//-----------------------------------------------------------------------

struct SpiceKernelName {
  std::string name;
  // True if name is a temporary copy, to remove after loading it
  bool remove_after_load = false;
};

SpiceKernelName spice_kernel_name(const std::string& Full_path)
{
  SpiceKernelName res;
  res.name = meta_kernel_copy(Full_path);
  res.remove_after_load = !res.name.empty();
  if(res.name.empty() && Full_path.size() > spice_max_path_length) {
    std::filesystem::path p(Full_path);
    res.name = short_path().short_dir(p.parent_path().string()) + "/" +
               p.filename().string();
  }
  if(res.name.empty())
    res.name = Full_path;
  else
    short_path().spice_name[Full_path] = res.name;
  return res;
}

} // namespace
#endif

//-----------------------------------------------------------------------
/// Spice exception. This automatically gets the SPICE error message.
/// As a side effect, we also clear the error status of the SPICE library.
//-----------------------------------------------------------------------

SpiceException::SpiceException()
{
#ifdef HAVE_SPICE
  auto lck = SpiceHelper::spice_lock();
  static const int maxlen = 2000;
  std::array<char, maxlen> msg{};
  getmsg_c("LONG", maxlen, msg.data());
  long_message = std::string(msg.data());
  getmsg_c("SHORT", maxlen, msg.data());
  short_message = std::string(msg.data());
  getmsg_c("EXPLAIN", maxlen, msg.data());
  explain = std::string(msg.data());
  *this << "SPICE toolkit error:\n"
        << "  " << short_message << " -- " << explain << "\n\n"
        << "  " << long_message << "\n";
  reset_c();
#else
  throw SpiceNotAvailableException();
#endif
}

//-----------------------------------------------------------------------
/// Check if a given kernel file has already been loaded.
///
/// Note that this is a bit limited, this checks against the exact
/// name that was loaded. So if you load "dir/bar/foo.ker" and then
/// check against "dir/./bar/foo.ker" will return false even though
/// this is the same file. This is just a limitation of the spice
/// function call.
//-----------------------------------------------------------------------

bool SpiceHelper::kernel_loaded(const std::string& Kernel)
{
#ifdef HAVE_SPICE
  auto lck = spice_lock();
  spice_setup();
  std::array<char, 1000> filetype{}, source{};
  int handle;
  SpiceBoolean found;
  kinfo_c(Kernel.c_str(), 1000, 1000, filetype.data(), source.data(), &handle,
          &found);
  spice_error_check();
  if(!found) {
    // Try using the full path
    std::string full_path = std::filesystem::absolute(Kernel).string();
    kinfo_c(full_path.c_str(), 1000, 1000, filetype.data(), source.data(),
            &handle, &found);
    spice_error_check();
    // Or the shorter name we used for a long path
    auto i = short_path().spice_name.find(full_path);
    if(!found && i != short_path().spice_name.end()) {
      kinfo_c(i->second.c_str(), 1000, 1000, filetype.data(), source.data(),
              &handle, &found);
      spice_error_check();
    }
  }
  // if(found)
  //   std::cerr << "Kernel was found\n";
  // else
  //   std::cerr << "Kernel was not found\n";
  return found;
#else
  throw SpiceNotAvailableException();
#endif
}

//-----------------------------------------------------------------------
/// Add an additional kernel, after the one we automatically get
/// (i.e., $SPICEDATA/geocal.ker).
///
/// Skip_save is really meant for internal use, it skips saving the
/// kernel in our list of kernels to reload on forking (see
/// spice_setup comments for a description of this).
//-----------------------------------------------------------------------

void SpiceHelper::add_kernel(const std::string& Kernel, bool Skip_save)
{
#ifdef HAVE_SPICE
  //std::cerr << "Adding kernel: " << Kernel << "\n";
  auto lck = spice_lock();
  std::filesystem::path p(Kernel);
  if(!Skip_save)
    spice_setup();
  std::string full_path = std::filesystem::absolute(p).string();
  // Give SPICE an absolute name, shorter if the path is too long
  // for SPICE, and a copy with absolute names for a meta-kernel
  // with relative ones (see SpiceShortPath above). We don't change
  // the current directory, which other threads may be using.
  SpiceKernelName sname = spice_kernel_name(full_path);
  furnsh_c(sname.name.c_str());
  // SPICE has read all of a text kernel, so we can remove a copy now
  // (a process that doesn't exit normally, e.g. a multiprocessing
  // worker, wouldn't remove it later). kernel_loaded still finds it by
  // name.
  if(sname.remove_after_load) {
    std::error_code ec;
    std::filesystem::remove(sname.name, ec);
  }
  spice_error_check();
  // Only a kernel that loaded goes in the list a forked child reloads
  // (bug hunt finding 150: a failed one stopped the child's reload).
  if(!Skip_save)
    SpiceHelper::kernel_list.push_back(std::filesystem::absolute(p));
#else
  throw SpiceNotAvailableException();
#endif
}

//-----------------------------------------------------------------------
/// Set SPICE errors to just return, rather than aborting.
/// If Force_kernel_pool_reset is true, then reset the kernel pool and
/// start over.
///
/// Note a special issue when using with python multiprocessor. In a
/// way I've never been able to track down, the spice kernels are
/// somehow mangled in the forked processes. I'm not sure what is not
/// getting copied, we would regularly we get errors that looked like
/// a corrupt kernel. For example:
///
/// SPICE(BADSUBSCRIPT): Subscript out of range on file line 412,
/// procedure "zzdafgsr". Attempt to access element 129 of variable
/// "dpbuf".
///
/// RuntimeError: SPICE toolkit error:
///  SPICE(DAFBEGGTEND) --
///
///  Beginning address (8889045) greater than ending address (8889044).
///
/// Not sure what the source of this is, but as a workaround we:
///
/// 1. Keep track of the process ID
/// 2. Keep a list of kernels loaded
/// 3. Check the process ID on each call to spice_setup.
/// 4. If it doesn't match, clear all the kernels and reload them.
///
/// This happens transparently, and hopefully this will remove all the
/// problems with forking. If not, we may need to look into this
/// further, and perhaps track down the actual underlying issue with
/// forking
//-----------------------------------------------------------------------

void SpiceHelper::spice_setup(const std::string& Kernel,
                              bool Force_kernel_pool_reset)
{
#ifdef HAVE_SPICE
  auto lck = spice_lock();
  if(Force_kernel_pool_reset) {
    SpiceHelper::pid = -1;
    kernel_list.clear();
  }
  if(SpiceHelper::pid != getpid()) {
    SpiceHelper::pid = getpid();
    kclear_c();
    clpool_c();
    errprt_c(const_cast<char*>("SET"), 10, const_cast<char*>("NONE"));
    erract_c(const_cast<char*>("SET"), 10, const_cast<char*>("RETURN"));
    if(!getenv("SPICEDATA"))
      throw Exception(
          "Must have environment variable SPICEDATA set to use SPICE library");
    add_kernel(std::string(getenv("SPICEDATA")) + "/" + Kernel, true);
    // Load every kernel of the list, even if one fails now (e.g. it was
    // removed after the parent loaded it), then report the first
    // failure.
    std::string first_error;
    for(std::filesystem::path& p : kernel_list) {
      try {
        add_kernel(p.string(), true);
      } catch(const std::exception& E) {
        if(first_error.empty())
          first_error = "Reloading the SPICE kernel " + p.string() +
                        " in a new process failed:\n" + E.what();
      }
    }
    if(!first_error.empty())
      throw Exception(first_error);
  }
#else
  throw SpiceNotAvailableException();
#endif
}

//-----------------------------------------------------------------------
/// Check if an error occurred in a SPICE call, and if so throw an
/// exception.
//-----------------------------------------------------------------------

void SpiceHelper::spice_error_check()
{
#ifdef HAVE_SPICE
  auto lck = spice_lock();
  if(failed_c())
    throw SpiceException();
#else
  throw SpiceNotAvailableException();
#endif
}

//-----------------------------------------------------------------------
/// This routine is no longer used, instead we read one master kernel
/// file (e.g., "geocal.ker") that points to all the others. However
/// it is possible that we will to change this at some point in the
/// future, so I'll leave this old function in place even though it
/// isn't currently used.
///
/// This searchs through the directory $(SPICEDATA)/D for all files
/// matching the regular expression F_reg. The version is extracted as
/// $1 of the regular expression, and the largest version number is
/// selected. If no match is found, the empty string "" is returned.
//-----------------------------------------------------------------------

std::string SpiceHelper::max_version_find(const std::string& D,
                                          const std::regex& F_reg)
{
#ifdef HAVE_SPICE
  if(!getenv("SPICEDATA"))
    throw Exception(
        "Must have environment variable SPICEDATA set to use SPICE library");

  std::string path = std::string(getenv("SPICEDATA")) + "/" + D;
  DIR* dir = opendir(path.c_str());
  if(!dir)
    return "";
  int maxi = -1;
  std::string res;
  while(struct dirent* dp = readdir(dir)) {
    std::cmatch mt;
    if(std::regex_match(dp->d_name, mt, F_reg)) {
      std::string t = mt[1];
      int i = parse_int(t.c_str());
      if(i > maxi) {
        maxi = i;
        res = path + "/" + dp->d_name;
      }
    }
  }
  closedir(dir);
  return res;
#else
  throw SpiceNotAvailableException();
#endif
}

//-----------------------------------------------------------------------
/// This is a wrapper around the SPICE call str2et_c that parses a
/// string to produce a time. We convert the spice time to
/// GeoCal::Time. See the spice documentation for detailed information
/// on the parse strings (see
/// http://naif.jpl.nasa.gov/pub/naif/toolkit_docs/C/cspice/str2et_c.html)
///
/// Note that str2et_c doesn't support the CCSDS ASCII time format
/// (e.g., "1996-07-03T04:13:57.987654Z"). Because this is a format
/// commonly used in EOS missions, we add support for this format.
/// This is little more than a slight reformatting before calling
/// str2et_c (e.g., "1996-07-03 04:13:57.987654 UTC" which the toolkit
/// does support).
//-----------------------------------------------------------------------

Time SpiceHelper::parse_time(const std::string& Time_string)
{
#ifdef HAVE_SPICE
  auto lck = spice_lock();
  spice_setup();
  double et;

  //-----------------------------------------------------------------------
  // Change CCSDS ASCII format to one that str2et_c can parse. This
  // changes something like "1996-07-03T04:13:57.987654Z" to
  // "1996-07-03 04:13:57.987654 UTC"
  // We strip off the fractional part of the seconds, and treat it
  // separately. This is to avoid minor roundoff problems that occur
  // since we generate the data as et, but store internally as pgs.
  // Only a fraction that follows a seconds field (hh:mm:ss.ddd) is
  // taken: any other (a Julian date, "JD 2457056.5", or minutes,
  // "10:30.5") is left for str2et_c. (This took the first ".ddd" in the
  // string, whatever field it was in.)
  //-----------------------------------------------------------------------

  std::string t = std::regex_replace(
      Time_string,
      std::regex("(\\d{4}-\\d{2}-\\d{2})T(\\d{2}:\\d{2}:\\d{2}(\\.\\d+)?)Z"),
      "$1 $2 UTC");
  double frac = 0.0;
  std::smatch mt;
  if(std::regex_search(t, mt,
                       std::regex("(\\d{1,2}:\\d{1,2}:\\d{1,2})(\\.\\d+)"))) {
    frac = string_to<double>(mt[2].str());
    t = mt.prefix().str() + mt[1].str() + mt.suffix().str();
  }
  str2et_c(t.c_str(), &et);
  spice_error_check();
  return Time::time_et(et) + frac;
#else
  throw SpiceNotAvailableException();
#endif
}

//-----------------------------------------------------------------------
/// Convert from the given coordinate to the given coordinate.
//-----------------------------------------------------------------------

void SpiceHelper::conversion(const std::string& From, const std::string& To,
                             const Time& T, const std::array<double, 3>& pin,
                             std::array<double, 3>& pout)
{
  mul(conversion_matrix(From, To, T), pin, pout);
}

//-----------------------------------------------------------------------
/// Convert from the given coordinate to the given coordinate.
//-----------------------------------------------------------------------

void SpiceHelper::conversion(const std::string& From, const std::string& To,
                             const Time& T, const std::array<double, 6>& pin,
                             std::array<double, 6>& pout)
{
  mul(conversion_matrix2(From, To, T), pin, pout);
}

//-----------------------------------------------------------------------
/// Calculate the sub solar point, and also the vector from the Sun to
/// the sub solar point.
//-----------------------------------------------------------------------

void SpiceHelper::sub_solar_point_calc(const std::string& Body,
                                       const std::string& Ref_frame,
                                       const Time& T,
                                       std::array<double, 3>& pout,
                                       std::array<double, 3>& pout2)
{
#ifdef HAVE_SPICE
  auto lck = spice_lock();
  spice_setup();
  double trgepc;
  // Note that we really do *not* want to correct for light travel
  // time and aberration. This is for the *observer*, or in this case
  // the Sun. We don't want to correct the time we looking at the
  // earth by when the Sun happens to see it.
  //
  // It is possible that if we were working with something in mid or
  // high orbit we might care, but in that case we would need the
  // satellite available through a spice kernel, and we would need to
  // make a different call. We just ignore the light travel time
  // (which is small), and report the subsolar point at the instance
  // in time at the surface.
  //
  // Note that we use the Sun here as the observer because we are also
  // often interested in the sun distance. We can get that through pout
  // (vector from center of earth to subsolar point) and pout2 (vector
  // from observer to subsolar point, or in this case sun to subsolar
  // point).
  subslr_c(const_cast<char*>("Intercept: ellipsoid"),
           const_cast<char*>(Body.c_str()), T.et(),
           const_cast<char*>(Ref_frame.c_str()),
           //const_cast<char*>("lt+s"),
           const_cast<char*>("NONE"), const_cast<char*>("SUN"), &pout[0],
           &trgepc, &pout2[0]);
  spice_error_check();
#else
  throw SpiceNotAvailableException();
#endif
}

//-----------------------------------------------------------------------
/// Calculate the sub body2 point, and also the vector from the body2 to
/// the sub body2 point. This is a generalization of
/// sub_solar_point_calc, if Body2 is SUN this should return the same
/// as sub_solar_point_calc.
//-----------------------------------------------------------------------

void SpiceHelper::sub_body_point_calc(const std::string& Body,
                                      const std::string& Body2,
                                      const std::string& Ref_frame,
                                      const Time& T,
                                      std::array<double, 3>& pout,
                                      std::array<double, 3>& pout2)
{
#ifdef HAVE_SPICE
  auto lck = spice_lock();
  spice_setup();
  double trgepc;
  // Note that we really do *not* want to correct for light travel
  // time and aberration. This is for the *observer*, or in this case
  // the Sun. We don't want to correct the time we looking at the
  // earth by when the Sun happens to see it.
  //
  // It is possible that if we were working with something in mid or
  // high orbit we might care, but in that case we would need the
  // satellite available through a spice kernel, and we would need to
  // make a different call. We just ignore the light travel time
  // (which is small), and report the subsolar point at the instance
  // in time at the surface.
  //
  // Note that we use the Sun here as the observer because we are also
  // often interested in the sun distance. We can get that through pout
  // (vector from center of earth to subsolar point) and pout2 (vector
  // from observer to subsolar point, or in this case sun to subsolar
  // point).
  subpnt_c(const_cast<char*>("Intercept: ellipsoid"),
           const_cast<char*>(Body.c_str()), T.et(),
           const_cast<char*>(Ref_frame.c_str()),
           //const_cast<char*>("lt+s"),
           const_cast<char*>("NONE"), const_cast<char*>(Body2.c_str()),
           &pout[0], &trgepc, &pout2[0]);
  spice_error_check();
#else
  throw SpiceNotAvailableException();
#endif
}

//-----------------------------------------------------------------------
/// Get the state vector (position and velocity, in meters), in the
/// fixed coordinates for the given Body_id, and the given Time. The
/// Target name can be anything spice recognizes.
///
/// The Abcorr should be any of the strings spkezp
/// (https://naif.jpl.nasa.gov/pub/naif/toolkit_docs/C/cspice/spkezp_c.html)
/// accepts (e.g., "LT").
///
/// Note that if you include the stellar correction (e.g., "LT+S") you
/// should *not* also include the velocity aberration correction in
/// e.g., QuaternionOrbitData. Stellar correction gives the "apparent"
/// position, which already accounts for the aberration angle
/// correction.
///
/// Also, it is important to note that the light time calculated is
/// to the center of the Body, not the surface. If you are trying to
/// find a intercept with something near the surface this can be
/// considerably different (see sincpt_c vs spkezp_c in the SPICE
/// documentation). So generally you don't want anything other than
/// the default "NONE".
//-----------------------------------------------------------------------

void SpiceHelper::state_vector(int Body_id, const std::string& Target_name,
                               const Time& T, std::array<double, 3>& Pos,
                               std::array<double, 3>& Vel,
                               const std::string& Abcorr)
{
#ifdef HAVE_SPICE
  auto lck = spice_lock();
  spice_setup();
  std::array<double, 6> state{};
  double lt = 0;
  spkezr_c(Target_name.c_str(), T.et(), fixed_frame_name(Body_id).c_str(),
           Abcorr.c_str(), body_name(Body_id).c_str(), state.data(), &lt);
  spice_error_check();
  // A failed read of a binary kernel can give a state of NaN with no
  // SPICE error (bug hunt finding 86, CSPICE's I/O library): refuse it.
  for(double v : state)
    if(!std::isfinite(v)) {
      Exception e;
      e << "SPICE returned a state that isn't finite for " << Target_name
        << " at " << T
        << " (spkezr_c gave no error; perhaps a kernel couldn't be read)";
      throw e;
    }
  for(std::size_t i = 0; i < 3; ++i) {
    Pos[i] = state[i] * 1000.0;
    Vel[i] = state[i + 3] * 1000.0;
  }
#else
  throw SpiceNotAvailableException();
#endif
}

//-----------------------------------------------------------------------
/// Return a surface point from latsrf. Note that although spice takes
/// radians this function takes degrees. This does a single point, we
/// can add something taking an array in the future if needed.
//-----------------------------------------------------------------------

std::shared_ptr<GroundCoordinate>
SpiceHelper::latsrf(int Body_id, const Time& T, double Lat_deg, double Lon_deg)
{
#ifdef HAVE_SPICE
  auto lck = spice_lock();
  spice_setup();
  std::string body_name = SpiceHelper::body_name(Body_id);
  std::string fixed_frame_name = SpiceHelper::fixed_frame_name(Body_id);
  // One point, so 1 x 2 and 1 x 3 arrays
  std::array<std::array<double, 2>, 1> lonlat{
      {{Lon_deg * Constant::deg_to_rad, Lat_deg * Constant::deg_to_rad}}};
  std::array<std::array<double, 3>, 1> res{};
  latsrf_c("DSK/UNPRIORITIZED", const_cast<char*>(body_name.c_str()), T.et(),
           const_cast<char*>(fixed_frame_name.c_str()), 1, as_c_array(lonlat),
           as_c_array(res));
  spice_error_check();
  return std::make_shared<PlanetFixed>(res[0][0] * 1000.0, res[0][1] * 1000.0,
                                       res[0][2] * 1000.0, Body_id);
#else
  throw SpiceNotAvailableException();
#endif
}

//-----------------------------------------------------------------------
/// Return quaternion that converts between the two named coordinate
/// systems.
//-----------------------------------------------------------------------

boost::math::quaternion<double>
SpiceHelper::conversion_quaternion(const std::string& From,
                                   const std::string& To, const Time& T)
{
  return matrix_to_quaternion(conversion_matrix(From, To, T));
}

//-----------------------------------------------------------------------
/// Return matrix that converts between the two named coordinate
/// system.
//-----------------------------------------------------------------------

Matrix<double, 3> SpiceHelper::conversion_matrix(const std::string& From,
                                                 const std::string& To,
                                                 const Time& T)
{
#ifdef HAVE_SPICE
  auto lck = spice_lock();
  spice_setup();
  Matrix<double, 3> res;
  pxform_c(const_cast<char*>(From.c_str()), const_cast<char*>(To.c_str()),
           T.et(), as_c_array(res));
  spice_error_check();
  return res;
#else
  throw SpiceNotAvailableException();
#endif
}

//-----------------------------------------------------------------------
/// Return matrix that converts between the two named coordinate
/// system, including velocity.
//-----------------------------------------------------------------------

Matrix<double, 6> SpiceHelper::conversion_matrix2(const std::string& From,
                                                  const std::string& To,
                                                  const Time& T)
{
#ifdef HAVE_SPICE
  auto lck = spice_lock();
  spice_setup();
  Matrix<double, 6> res;
  sxform_c(const_cast<char*>(From.c_str()), const_cast<char*>(To.c_str()),
           T.et(), as_c_array(res));
  spice_error_check();
  return res;
#else
  throw SpiceNotAvailableException();
#endif
}

//-----------------------------------------------------------------------
/// Get ID given a name.
//-----------------------------------------------------------------------
int SpiceHelper::name_to_body(const std::string& Name)
{
  // Handle some special cases for speed.
  if(Name == "EARTH")
    return 399;
  if(Name == "MARS")
    return 499;
  if(Name == "EUROPA")
    return 502;
  if(Name == "MOON")
    return 301;
#ifdef HAVE_SPICE
  auto lck = spice_lock();
  spice_setup();
  int res;
  SpiceBoolean found;
  bodn2c_c(Name.c_str(), &res, &found);
  spice_error_check();
  // We sometimes have bodies that don't have a name. Useful to just
  // pass a string with an int value in it (so we don't otherwise need
  // special handling). Check for this case if we didn't otherwise
  // find the body.
  if(!found) {
    try {
      res = string_to<int>(Name);
      return res;
    } catch(const Exception&) {
      // Ignore error, we'll drop through to the next error report
    }
  }
  if(!found) {
    Exception e;
    e << "Could not find NAIF Code for " << Name;
    throw e;
  }
  return res;
#else
  throw SpiceNotAvailableException();
#endif
}

//-----------------------------------------------------------------------
/// Return the body name for the given id.
//-----------------------------------------------------------------------

std::string SpiceHelper::body_name(int Body_id)
{
  // Handle some special cases for speed.
  switch(Body_id) {
  case 399:
    return "EARTH";
    break;
  case 499: // Mars
    return "MARS";
    break;
  case 502: // Europa
    return "EUROPA";
    break;
  case 301: // Moon
    return "MOON";
    break;
  default:
    break;
  }
#ifdef HAVE_SPICE
  auto lck = spice_lock();
  spice_setup();
  const int maxlen = 100;
  std::array<char, maxlen> name{};
  SpiceBoolean found;
  bodc2n_c(Body_id, maxlen, name.data(), &found);
  spice_error_check();
  if(!found) {
    Exception e;
    e << "Could not find name for the Body id " << Body_id;
    throw e;
  }
  return name.data();
#else
  throw SpiceNotAvailableException();
#endif
}

//-----------------------------------------------------------------------
/// Return the fixed frame name for the given body. We pull this out
/// so we don't have lots of switch statements elsewhere.
//-----------------------------------------------------------------------

std::string SpiceHelper::fixed_frame_name(int Body_id)
{
  // Handle some special cases for speed.
  switch(Body_id) {
  case 399:
    return "ITRF93";
    break;
  case 499: // Mars
    return "IAU_MARS";
    break;
  case 502: // Europa
    return "IAU_EUROPA";
    break;
  case 301: // Moon
    return "IAU_MOON";
    break;
  case 2000001: // Ceres
    return "CERES_FIXED";
    break;
  default:
    break;
  }
  // Default to IAU_ + the name of the body
  return "IAU_" + body_name(Body_id);
}

//-----------------------------------------------------------------------
/// Return matrix that converts from CartesianInertial to
/// CartesianFixed.
//-----------------------------------------------------------------------

Matrix<double, 3>
SpiceHelper::cartesian_inertial_to_cartesian_fixed(int Body_id, const Time& T)
{
  return conversion_matrix("J2000", fixed_frame_name(Body_id), T);
}

//-----------------------------------------------------------------------
/// Return matrix that converts from CartesianInertial to
/// CartesianFixed including velocity.
//-----------------------------------------------------------------------

Matrix<double, 6>
SpiceHelper::cartesian_inertial_to_cartesian_fixed2(int Body_id, const Time& T)
{
  return conversion_matrix2("J2000", fixed_frame_name(Body_id), T);
}

//-----------------------------------------------------------------------
/// Return matrix that converts from CartesianFixed to
/// CartesianInertial including velocity.
//-----------------------------------------------------------------------

Matrix<double, 6>
SpiceHelper::cartesian_fixed_to_cartesian_inertial2(int Body_id, const Time& T)
{
  return conversion_matrix2(fixed_frame_name(Body_id), "J2000", T);
}

//-----------------------------------------------------------------------
/// Convert from GeoCal::Time to Spice ET time.
//-----------------------------------------------------------------------

double SpiceHelper::geocal_to_et(const Time& T)
{
#ifdef HAVE_SPICE
  auto lck = spice_lock();
  spice_setup();
  // The number 220881573 is the number of seconds between the J2000
  // epoch and the pgs epoch (note that this is UTC J2000, not the
  // more commonly used TT J2000. unitim_c takes care of the
  // difference to TT used by et.

  double res = unitim_c(T.pgs() - 220881573.0, "TAI", "TDB");
  spice_error_check();
  return res;
#else
  throw SpiceNotAvailableException();
#endif
}

//-----------------------------------------------------------------------
/// Convert from Spice ET time to GeoCal::Time.
//-----------------------------------------------------------------------

Time SpiceHelper::et_to_geocal(double Et)
{
#ifdef HAVE_SPICE
  auto lck = spice_lock();
  spice_setup();
  // The number 220881573 is the number of seconds between the J2000
  // epoch and the pgs epoch (note that this is UTC J2000, not the
  // more commonly used TT J2000. unitim_c takes care of the
  // difference to TT used by et.
  Time res = Time::time_pgs(unitim_c(Et, "TDB", "TAI") + 220881573.0);
  spice_error_check();
  return res;
#else
  throw SpiceNotAvailableException();
#endif
}

//-----------------------------------------------------------------------
/// This converts Time to CCSDS ASCII time format (e.g.,
/// "1996-07-03T04:13:57.987654Z").
//-----------------------------------------------------------------------

std::string SpiceHelper::to_string(const Time& T)
{
#ifdef HAVE_SPICE
  auto lck = spice_lock();
  spice_setup();
  std::array<char, 28> temp{};
  timout_c(T.et(), "YYYY-MM-DDTHR:MN:SC.######::RNDZ", 28, temp.data());
  spice_error_check();
  return temp.data();
#else
  throw SpiceNotAvailableException();
#endif
}

Time SpiceToolkitTimeInterface::parse_time(const std::string Time_string) const
{
  return SpiceHelper::parse_time(Time_string);
}

std::string SpiceToolkitTimeInterface::to_string(const Time& T) const
{
  return SpiceHelper::to_string(T);
}

//-----------------------------------------------------------------------
/// This converts from CartesianFixed to CartesianInertial for the
/// given body. We use the NAIF coding for the bodies (see the SPICE
/// documentation for details).
//-----------------------------------------------------------------------

void SpiceToolkitCoordinateInterface::to_inertial(int Body_id, const Time& T,
                                                  const CartesianFixed& From,
                                                  CartesianInertial& To)
{
  mul_t(SpiceHelper::cartesian_inertial_to_cartesian_fixed(Body_id, T),
        From.position, To.position);
}

//-----------------------------------------------------------------------
/// This converts from CartesianFixed to CartesianInertial for the
/// given body, including velocity. We use the NAIF coding for the
/// bodies (see the SPICE documentation for details). We use this
/// because it is a unique  coding, the underlying toolkit doesn't
/// need to be SPICE.
//-----------------------------------------------------------------------

void SpiceToolkitCoordinateInterface::to_inertial(
    int Body_id, const Time& T, const CartesianFixed& From,
    const std::array<double, 3>& Vel_cf, CartesianInertial& To,
    std::array<double, 3>& Vel_ci)
{
  // Need the 6x6 state transformation (the one with velocity).
  Matrix<double, 6> m =
      SpiceHelper::cartesian_fixed_to_cartesian_inertial2(Body_id, T);
  std::array<double, 6> from{}, to{};
  from[0] = From.position[0];
  from[1] = From.position[1];
  from[2] = From.position[2];
  from[3] = Vel_cf[0];
  from[4] = Vel_cf[1];
  from[5] = Vel_cf[2];
  mul(m, from, to);
  To.position[0] = to[0];
  To.position[1] = to[1];
  To.position[2] = to[2];
  Vel_ci[0] = to[3];
  Vel_ci[1] = to[4];
  Vel_ci[2] = to[5];
}

//-----------------------------------------------------------------------
/// This calculates a matrix from converting from CartesianInertial to
/// CartesianFixed for the  given body. We use the NAIF coding for
/// the bodies (see the SPICE documentation for details).
//-----------------------------------------------------------------------

Matrix<double, 3> SpiceToolkitCoordinateInterface::to_fixed(int Body_id,
                                                            const Time& T)
{
  return SpiceHelper::cartesian_inertial_to_cartesian_fixed(Body_id, T);
}

//-----------------------------------------------------------------------
/// This calculates a matrix from converting from CartesianInertial to
/// CartesianFixed with velocity for the  given body. We use the NAIF
/// coding for the bodies (see the SPICE documentation for details).
//-----------------------------------------------------------------------

Matrix<double, 6>
SpiceToolkitCoordinateInterface::to_fixed_with_vel(int Body_id, const Time& T)
{
  return SpiceHelper::cartesian_inertial_to_cartesian_fixed2(Body_id, T);
}

//-----------------------------------------------------------------------
/// This calculates a matrix from converting from CartesianFixed to
/// CartesianInertial with velocity for the  given body. We use the NAIF
/// coding for the bodies (see the SPICE documentation for details).
//-----------------------------------------------------------------------

Matrix<double, 6>
SpiceToolkitCoordinateInterface::to_inertial_with_vel(int Body_id,
                                                      const Time& T)
{
  return SpiceHelper::cartesian_fixed_to_cartesian_inertial2(Body_id, T);
}

void SpiceToolkitCoordinateInterface::sub_solar_point(int Body_id,
                                                      const Time& T,
                                                      CartesianFixed& P)
{
  std::array<double, 3> ign{};
  SpiceHelper::sub_solar_point_calc(SpiceHelper::body_name(Body_id),
                                    SpiceHelper::fixed_frame_name(Body_id), T,
                                    P.position, ign);
  // sub_solar_point_calc returns km, *not* meter. Since
  // CartesianFixed expected meter convert this.
  P.position[0] *= 1000.0;
  P.position[1] *= 1000.0;
  P.position[2] *= 1000.0;
}

void SpiceToolkitCoordinateInterface::sub_body_point(int Body_id, int Body2_id,
                                                     const Time& T,
                                                     CartesianFixed& P)
{
  std::array<double, 3> ign{};
  SpiceHelper::sub_body_point_calc(
      SpiceHelper::body_name(Body_id), SpiceHelper::body_name(Body2_id),
      SpiceHelper::fixed_frame_name(Body_id), T, P.position, ign);
  // sub_solar_point_calc returns km, *not* meter. Since
  // CartesianFixed expected meter convert this.
  P.position[0] *= 1000.0;
  P.position[1] *= 1000.0;
  P.position[2] *= 1000.0;
}

double SpiceToolkitCoordinateInterface::solar_distance(int Body_id,
                                                       const Time& T)
{
  std::array<double, 3> pout1{}, pout2{};
  SpiceHelper::sub_solar_point_calc(SpiceHelper::body_name(Body_id),
                                    SpiceHelper::fixed_frame_name(Body_id), T,
                                    pout1, pout2);
  // pout1 takes us from the center of the body to the subsolar
  // point, and then pout2 takes us to the sun. So together they are
  // the distance from the center of body to the sun. This is in km,
  // so we convert to meters.
  return (norm(pout1) + norm(pout2)) * 1000.0;
}

double SpiceToolkitCoordinateInterface::body_distance(int Body_id, int Body2_id,
                                                      const Time& T)
{
  std::array<double, 3> pout1{}, pout2{};
  SpiceHelper::sub_body_point_calc(
      SpiceHelper::body_name(Body_id), SpiceHelper::body_name(Body2_id),
      SpiceHelper::fixed_frame_name(Body_id), T, pout1, pout2);
  // pout1 takes us from the center of the body to the subsolar
  // point, and then pout2 takes us to the sun. So together they are
  // the distance from the center of body to the sun. This is in km,
  // so we convert to meters.
  return (norm(pout1) + norm(pout2)) * 1000.0;
}

//-----------------------------------------------------------------------
/// This converts from CartesianInertial to CartesianFixed for the
/// given body. We use the NAIF coding for the bodies (see the SPICE
/// documentation for details).
//-----------------------------------------------------------------------

void SpiceToolkitCoordinateInterface::to_fixed(int Body_id, const Time& T,
                                               const CartesianInertial& From,
                                               CartesianFixed& To)
{
  mul(SpiceHelper::cartesian_inertial_to_cartesian_fixed(Body_id, T),
      From.position, To.position);
}

//-----------------------------------------------------------------------
/// This converts from CartesianInertial to CartesianFixed for the
/// given body, including velocity. We use the NAIF coding for the
/// bodies (see the SPICE documentation for details). We use this
/// because it is a unique  coding, the underlying toolkit doesn't
/// need to be SPICE.
//-----------------------------------------------------------------------

void SpiceToolkitCoordinateInterface::to_fixed(
    int Body_id, const Time& T, const CartesianInertial& From,
    const std::array<double, 3>& Vel_ci, CartesianFixed& To,
    std::array<double, 3>& Vel_cf)
{
  // Need the 6x6 state transformation (the one with velocity).
  Matrix<double, 6> m =
      SpiceHelper::cartesian_inertial_to_cartesian_fixed2(Body_id, T);
  std::array<double, 6> from{}, to{};
  from[0] = From.position[0];
  from[1] = From.position[1];
  from[2] = From.position[2];
  from[3] = Vel_ci[0];
  from[4] = Vel_ci[1];
  from[5] = Vel_ci[2];
  mul(m, from, to);
  To.position[0] = to[0];
  To.position[1] = to[1];
  To.position[2] = to[2];
  Vel_cf[0] = to[3];
  Vel_cf[1] = to[4];
  Vel_cf[2] = to[5];
}

//-----------------------------------------------------------------------
/// Return true if we have SPICE functionality available, false otherwise.
//-----------------------------------------------------------------------

bool SpiceHelper::spice_available()
{
#ifdef HAVE_SPICE
  return true;
#else
  return false;
#endif
}

//-----------------------------------------------------------------------
/// Read the planet constants from SPICE.
//-----------------------------------------------------------------------

SpicePlanetConstant::SpicePlanetConstant(int Naif_code) : naif_code(Naif_code)
{
#ifdef HAVE_SPICE
  auto lck = SpiceHelper::spice_lock();
  SpiceHelper::spice_setup();
  std::array<char, 100> name_buf{};
  SpiceBoolean found;
  bodc2n_c(naif_code, 100, name_buf.data(), &found);
  SpiceHelper::spice_error_check();
  if(found)
    name = std::string(name_buf.data());
  else
    name = "Unknown";
  std::string bname = std::to_string(naif_code);
  int dim;
  std::array<double, 3> values{};
  bodvrd_c(bname.c_str(), "RADII", 3, &dim, values.data());
  SpiceHelper::spice_error_check();
  if(dim != 3)
    throw Exception("Call to bodvrd_c didn't returned expected values");
  // 1000.0 is to convert from km returned by bodvrd_c and meter we
  // use everywhere else.
  a = (values[0] + values[1]) / 2.0 * 1000.0;
  b = values[2] * 1000.0;
  esq = (a * a - b * b) / (a * a);
  // Eccentricity squared. From CRC.
#else
  throw SpiceNotAvailableException();
#endif
}

//-----------------------------------------------------------------------
/// SPICE does not directly work with a full camera. However it can
/// calculate boresight and footprint for instruments. This can be
/// very useful to check a full ImageGroundConnection by checking that
/// it agrees with SPICE on the boresight and footprint.
///
/// The Corr_type is what is used by sincpt_c, check the SPICE
/// documentation for this. You generally will want to use the
/// default, but you can use some of the other possible values if you
/// want to see if things we normally ignore are important (e.g.,
/// light travel time).
///
/// Satellite_name is something like "MEX" (for mars express), and
/// Camera_name is something like "MEX_HRSC_NADIR".
///
/// We return a vector of GroundCoordinate. The first is the
/// boresight, and the remaining are the footprint bounds in the order
/// than spice returns them.
//-----------------------------------------------------------------------

std::vector<std::shared_ptr<GroundCoordinate>>
SpiceHelper::boresight_and_footprint(const Time& T, int Body_id,
                                     const std::string& Satellite_name,
                                     const std::string& Camera_name,
                                     const std::string& Corr_type)
{
#ifdef HAVE_SPICE
  auto lck = spice_lock();
  spice_setup();
  std::array<char, 1000> shape{}, frame{};
  int n = 0;
  std::array<double, 3> bsight{};
  std::array<std::array<double, 3>, 10> bounds{};

  getfov_c(SpiceHelper::name_to_body(Camera_name), 10, 1000, 1000, shape.data(),
           frame.data(), bsight.data(), &n, as_c_array(bounds));
  spice_error_check();
  std::array<double, 3> spoint{}, srfvec{};
  double trgepc = 0;
  SpiceBoolean found;
  sincpt_c("Ellipsoid", body_name(Body_id).c_str(), T.et(),
           fixed_frame_name(Body_id).c_str(), Corr_type.c_str(),
           Satellite_name.c_str(), frame.data(), bsight.data(), spoint.data(),
           &trgepc, srfvec.data(), &found);
  SpiceHelper::spice_error_check();
  if(!found)
    throw Exception("Spice did not find a solution");
  std::vector<std::shared_ptr<GroundCoordinate>> res;
  res.emplace_back(std::make_shared<PlanetFixed>(
      spoint[0] * 1000.0, spoint[1] * 1000.0, spoint[2] * 1000.0, Body_id));
  for(std::size_t i = 0; i < static_cast<std::size_t>(n); ++i) {
    sincpt_c("Ellipsoid", body_name(Body_id).c_str(), T.et(),
             fixed_frame_name(Body_id).c_str(), Corr_type.c_str(),
             Satellite_name.c_str(), frame.data(), bounds[i].data(),
             spoint.data(), &trgepc, srfvec.data(), &found);
    SpiceHelper::spice_error_check();
    if(!found)
      throw Exception("Spice did not find a solution");
    res.emplace_back(std::make_shared<PlanetFixed>(
        spoint[0] * 1000.0, spoint[1] * 1000.0, spoint[2] * 1000.0, Body_id));
  }
  return res;
#else
  throw SpiceNotAvailableException();
#endif
}

//-----------------------------------------------------------------------
/// Use SPICE to find the intersection with the surface for a given
/// ScLookVector.
///
/// The Corr_type is what is used by sincpt_c, check the SPICE
/// documentation for this.
///
/// Satellite_name is something like "MEX" (for mars express), and
/// Camera_name is something like "MEX_HRSC_NADIR".
///
/// We return the GroundCoordinate on the surface ellipsoid, and the
/// light time calculated (if applicable).
//-----------------------------------------------------------------------

void SpiceHelper::surface_intersect(
    const Time& T, int Body_id, const std::string& Satellite_name,
    const std::string& Camera_name, const ScLookVector& Slv,
    std::shared_ptr<GroundCoordinate>& Gc, double& Light_time,
    const std::string& Corr_type, const std::string& Method)
{
#ifdef HAVE_SPICE
  auto lck = spice_lock();
  spice_setup();
  std::array<double, 3> spoint{}, srfvec{};
  double trgepc = 0;
  SpiceBoolean found;
  std::array<double, 3> dvec{};
  dvec[0] = Slv.direction()[0];
  dvec[1] = Slv.direction()[1];
  dvec[2] = Slv.direction()[2];
  sincpt_c(Method.c_str(), body_name(Body_id).c_str(), T.et(),
           fixed_frame_name(Body_id).c_str(), Corr_type.c_str(),
           Satellite_name.c_str(), Camera_name.c_str(), dvec.data(),
           spoint.data(), &trgepc, srfvec.data(), &found);
  SpiceHelper::spice_error_check();
  if(!found)
    throw Exception("Spice did not find a solution");
  Gc = std::make_shared<PlanetFixed>(spoint[0] * 1000.0, spoint[1] * 1000.0,
                                     spoint[2] * 1000.0, Body_id);
  Light_time = T.et() - trgepc;
#else
  throw SpiceNotAvailableException();
#endif
}

//-----------------------------------------------------------------------
/// Return a specific kernel value. This returns a single double value.
//-----------------------------------------------------------------------

double SpiceHelper::kernel_data_double(const std::string& Dname)
{
#ifdef HAVE_SPICE
  auto lck = spice_lock();
  spice_setup();
  int n;
  double v;
  SpiceBoolean found;
  gdpool_c(Dname.c_str(), 0, 1, &n, &v, &found);
  SpiceHelper::spice_error_check();
  if(!found) {
    Exception e;
    e << "Did not find spice kernel data " << Dname;
    throw e;
  }
  return v;
#else
  throw SpiceNotAvailableException();
#endif
}

//-----------------------------------------------------------------------
/// Return a specific kernel value. This returns a single integer value.
//-----------------------------------------------------------------------

int SpiceHelper::kernel_data_int(const std::string& Dname)
{
#ifdef HAVE_SPICE
  auto lck = spice_lock();
  spice_setup();
  int n;
  int v;
  SpiceBoolean found;
  gipool_c(Dname.c_str(), 0, 1, &n, &v, &found);
  SpiceHelper::spice_error_check();
  if(!found) {
    Exception e;
    e << "Did not find spice kernel data " << Dname;
    throw e;
  }
  return v;
#else
  throw SpiceNotAvailableException();
#endif
}

//-----------------------------------------------------------------------
/// Return a specific kernel value. This returns a array value.
//-----------------------------------------------------------------------

blitz::Array<double, 1>
SpiceHelper::kernel_data_array_double(const std::string& Dname)
{
#ifdef HAVE_SPICE
  auto lck = spice_lock();
  spice_setup();
  // Ask the size first, so a variable of any length is read whole
  // (bug hunt finding 185: this stopped at 1000 values with no error).
  SpiceBoolean found = SPICEFALSE;
  SpiceInt size = 0;
  SpiceChar type = 0;
  dtpool_c(Dname.c_str(), &found, &size, &type);
  SpiceHelper::spice_error_check();
  if(!found) {
    Exception e;
    e << "Did not find spice kernel data " << Dname;
    throw e;
  }
  if(type != 'N') {
    Exception e;
    e << "Spice kernel data " << Dname << " isn't numeric";
    throw e;
  }
  blitz::Array<double, 1> res(static_cast<int>(size));
  SpiceInt n = 0;
  if(size > 0)
    gdpool_c(Dname.c_str(), 0, size, &n, res.data(), &found);
  SpiceHelper::spice_error_check();
  if(n != size) {
    Exception e;
    e << "Read " << n << " of the " << size << " values of spice kernel data "
      << Dname;
    throw e;
  }
  return res;
#else
  throw SpiceNotAvailableException();
#endif
}

//-----------------------------------------------------------------------
/// Return true if we have spice available, false otherwise.
//-----------------------------------------------------------------------

bool SpiceHelper::have_spice()
{
#ifdef HAVE_SPICE
  return true;
#else
  return false;
#endif
}
