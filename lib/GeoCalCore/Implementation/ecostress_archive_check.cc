// Reads the real ECOSTRESS archives in unit_test_data/golden/ecostress
// (see the README.md there, and
// claude_notes/ecostress_golden_archives_plan.md).
//
// These are boost XML archives that ECOSTRESS wrote in production, most of
// them extracted from L1B_GEO_QA files. For each entry of the MANIFEST file
// this checks that the current build
//  * reads the archive,
//  * gets an object of the expected class, and
//  * writes it back as the same bytes, or for an archive that an older
//    version wrote, as the bytes geocal 1.28 writes after reading it.
// So this fails if a change to geocal stops ECOSTRESS data from loading or
// changes what is written.
//
// Most of the archives hold ECOSTRESS classes, which are not part of
// geocal. When configure finds the ecostress-level1 source
// (--with-ecostress-source), the classes are compiled from there and
// linked in (HAVE_ECOSTRESS_SOURCE). Otherwise only the archives of pure
// geocal classes are checked.
//
// This is a program of its own rather than a suite of geocal_test_all so
// it can report that it skipped something: the exit status is 0 if every
// archive was checked, 1 if a check failed and 77 (SKIP for make check) if
// nothing failed but some archives could not be checked here.
//
//   ecostress_archive_check [top source directory]
//
// The directory defaults to the environment variable abs_top_srcdir, which
// make check sets. With GEOCAL_GOLDEN_UPDATE=1 this instead prints the
// MANIFEST "expect" value of each archive from what this build writes, and
// writes the .rewrite.xml files. Only do that for an intended format
// change.
#include "geocal_build_config.h"
#include "geocal_exception.h"
#include "serialize_function.h"
#include <boost/algorithm/string/replace.hpp>
#include <boost/core/demangle.hpp>
#include <boost/iostreams/copy.hpp>
#include <boost/iostreams/filter/gzip.hpp>
#include <boost/iostreams/filtering_streambuf.hpp>
#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <typeinfo>
#include <vector>

using namespace GeoCal;
namespace fs = std::filesystem;

namespace {
struct Entry {
  std::string file;   // Name in the corpus directory.
  std::string cls;    // Class of the object in the archive.
  std::string needs;  // "geocal", "ecostress" or "ecostress+data".
  std::string expect; // "same", "file:<name>" or "fnv:<hash>:<size>".
};

// Where things are. The stand-in directories are put into an archive that
// names production files before reading it, and replaced by the tokens
// after writing it, so what is compared is the same on every machine.
struct Location {
  std::string corpus;           // unit_test_data/golden/ecostress/
  std::string test_data;        // unit_test_data/
  std::string ecostress_source; // Top of ecostress-level1, or empty.
  std::string vdev_data;        // $AFIDS_VDEV_DATA, or empty.
};

bool read_file(const std::string& Fname, std::string& Res)
{
  std::ifstream in(Fname, std::ios::binary);
  if(!in)
    return false;
  std::ostringstream s;
  if(Fname.ends_with(".gz")) {
    boost::iostreams::filtering_streambuf<boost::iostreams::input> b;
    b.push(boost::iostreams::gzip_decompressor());
    b.push(in);
    boost::iostreams::copy(b, s);
  } else
    s << in.rdbuf();
  Res = s.str();
  return true;
}

// The archive version in the header depends on the boost version that
// wrote the archive, so it isn't compared.
std::string normalize_header(const std::string& Xml)
{
  const std::string key = "signature=\"serialization::archive\" version=\"";
  std::string::size_type i = Xml.find(key);
  if(i == std::string::npos)
    return Xml;
  i += key.size();
  std::string::size_type j = Xml.find('"', i);
  if(j == std::string::npos)
    return Xml;
  return Xml.substr(0, i) + "N" + Xml.substr(j);
}

// Replace what follows each Keep, if it begins with Start, up to the next
// End, by To.
void replace_between(std::string& S, const std::string& Keep,
                     const std::string& Start, const std::string& End,
                     const std::string& To)
{
  std::string::size_type i = 0;
  while((i = S.find(Keep + Start, i)) != std::string::npos) {
    i += Keep.size();
    std::string::size_type j = S.find(End, i);
    if(j == std::string::npos)
      return;
    S.replace(i, j - i, To);
    i += To.size() + End.size();
  }
}

// The production archives name files that exist only where ECOSTRESS ran.
// Reading an archive opens them, so point each at a small stand-in:
//  * the orbit (L1A_RAW_ATT) at the one in the ECOSTRESS unit test data,
//  * the EGM96 datum at the AFIDS copy,
//  * the SRTM directory at geocal's synthetic tiles, and
//  * each L1B radiance file at a tiny HDF5 file in the corpus.
// The stand-ins have nothing to do with the scene, but nothing here
// calculates with the objects.
std::string to_stand_in(const std::string& Xml, const Location& Loc)
{
  std::string r = Xml;
  replace_between(
      r, "<fname>", "/input/L1A_RAW_ATT_", "</fname>",
      Loc.ecostress_source +
          "unit_test_data/L1A_RAW_ATT_00049_20180709T214305_0400_01.h5");
  boost::replace_all(
      r, "<fname>/pkg/afids/afids_latest/data/vdev/EGM96_20_x100.HLF</fname>",
      "<fname>" + Loc.vdev_data + "EGM96_20_x100.HLF</fname>");
  boost::replace_all(r, "<dirbase>/ops/ancillary/SRTM/srtm_v3_dem_L2</dirbase>",
                     "<dirbase>" + Loc.test_data + "srtm_synthetic</dirbase>");
  replace_between(r, "<file_name>HDF5:&quot;", "/input/", "&quot;",
                  Loc.corpus + "standin_l1b_rad.h5");
  return r;
}

std::string to_token(const std::string& Xml, const Location& Loc)
{
  std::string r = Xml;
  if(!Loc.ecostress_source.empty())
    boost::replace_all(r, Loc.ecostress_source, "@ECOSTRESS_SOURCE@/");
  if(!Loc.vdev_data.empty())
    boost::replace_all(r, Loc.vdev_data, "@AFIDS_VDEV_DATA@/");
  boost::replace_all(r, Loc.test_data, "@GEOCAL_TEST_DATA@/");
  return r;
}

// 64 bit FNV-1a. The rewrite of the largest archive is 72 MB, too much to
// keep a copy of, so the MANIFEST has its hash and size.
std::string fnv(const std::string& S)
{
  std::uint64_t h = 14695981039346656037ULL;
  for(char c : S) {
    h ^= static_cast<unsigned char>(c);
    h *= 1099511628211ULL;
  }
  std::ostringstream os;
  os << "fnv:" << std::hex << std::setw(16) << std::setfill('0') << h << ":"
     << std::dec << S.size();
  return os.str();
}

std::vector<Entry> read_manifest(const std::string& Fname)
{
  std::ifstream in(Fname);
  if(!in)
    throw Exception("Can't read " + Fname);
  std::vector<Entry> res;
  std::string line;
  while(std::getline(in, line)) {
    if(line.empty() || line[0] == '#')
      continue;
    std::istringstream is(line);
    Entry e;
    if(!(is >> e.file >> e.cls >> e.needs >> e.expect))
      throw Exception("Bad line in " + Fname + ": " + line);
    res.push_back(e);
  }
  return res;
}

// Why an entry can't be checked here, or empty if it can.
std::string skip_reason(const Entry& E, const Location& Loc)
{
  (void)Loc;
  if(E.needs == "geocal")
    return "";
#ifndef HAVE_ECOSTRESS_SOURCE
  return "built without the ECOSTRESS source (configure "
         "--with-ecostress-source)";
#else
  if(E.needs == "ecostress")
    return "";
  if(Loc.vdev_data.empty() || !fs::exists(Loc.vdev_data + "EGM96_20_x100.HLF"))
    return "no EGM96_20_x100.HLF in AFIDS_VDEV_DATA";
#ifndef HAVE_VICAR_RTL
  return "built without the VICAR RTL";
#else
  return "";
#endif
#endif
}

// Checks one entry. Returns a message for a failure, empty if it is ok.
std::string check(const Entry& E, const Location& Loc, bool Update)
{
  std::string orig;
  if(!read_file(Loc.corpus + E.file, orig))
    return "can't read the file";
  bool stand_in = (E.needs == "ecostress+data");
  boost::shared_ptr<GenericObject> obj =
      serialize_read_generic_string(stand_in ? to_stand_in(orig, Loc) : orig);
  if(!obj)
    return "read a null object";
  const GenericObject& o = *obj;
  std::string cls = boost::core::demangle(typeid(o).name());
  if(cls != E.cls)
    return "has a " + cls + ", expected a " + E.cls;
  std::string written = to_token(serialize_write_string(obj), Loc);
  std::string out = normalize_header(written);
  std::string kind = E.expect.substr(0, E.expect.find(':'));
  std::string rewrite_name =
      fs::path(E.file).stem().stem().string() + ".rewrite.xml";
  if(Update) {
    if(out == normalize_header(orig))
      std::cout << "  expect: same\n";
    else if(kind == "fnv")
      std::cout << "  expect: " << fnv(out) << "\n";
    else {
      std::ofstream os(Loc.corpus + rewrite_name, std::ios::binary);
      os << written;
      std::cout << "  expect: file:" << rewrite_name << " (written)\n";
    }
    return "";
  }
  bool ok = false;
  if(kind == "same")
    ok = (out == normalize_header(orig));
  else if(kind == "file") {
    std::string expect;
    if(!read_file(Loc.corpus + E.expect.substr(5), expect))
      return "can't read " + E.expect.substr(5);
    ok = (out == normalize_header(expect));
  } else if(kind == "fnv")
    ok = (fnv(out) == E.expect);
  else
    return "unknown expect value " + E.expect;
  if(ok)
    return "";
  // Leave what was written for a look at the difference.
  std::ofstream os(rewrite_name, std::ios::binary);
  os << out;
  return "was written back differently (expected " + E.expect + ", got " +
         fnv(out) + "; see " + fs::absolute(rewrite_name).string() + ")";
}
} // namespace

int main(int Argc, char** Argv)
{
  try {
    if(!have_serialize_supported()) {
      std::cout << "Built without boost serialization, nothing to check\n";
      return 77;
    }
    std::string top;
    if(Argc > 1)
      top = Argv[1];
    else if(const char* t = getenv("abs_top_srcdir"))
      top = t;
    else {
      std::cerr << "Need the top source directory, as an argument or in "
                   "abs_top_srcdir\n";
      return 1;
    }
    Location loc;
    loc.test_data = top + "/unit_test_data/";
    loc.corpus = loc.test_data + "golden/ecostress/";
#ifdef HAVE_ECOSTRESS_SOURCE
    loc.ecostress_source = std::string(ECOSTRESS_SOURCE_DIR) + "/";
#endif
    if(const char* t = getenv("AFIDS_VDEV_DATA"))
      loc.vdev_data = std::string(t) + "/";
    const char* u = getenv("GEOCAL_GOLDEN_UPDATE");
    bool update = (u && std::string(u) != "" && std::string(u) != "0");
    // Failed rewrites go here rather than into the build directory.
    fs::create_directories("test_runs/ecostress_archive_check");
    fs::current_path("test_runs/ecostress_archive_check");
    int nok = 0, nfail = 0, nskip = 0;
    for(const Entry& e : read_manifest(loc.corpus + "MANIFEST")) {
      std::string skip = skip_reason(e, loc);
      if(!skip.empty()) {
        std::cout << "SKIP " << e.file << ": " << skip << "\n";
        ++nskip;
        continue;
      }
      std::string msg;
      try {
        msg = check(e, loc, update);
      } catch(const std::exception& ex) {
        msg = std::string("threw: ") + ex.what();
      }
      if(msg.empty()) {
        std::cout << "ok   " << e.file << " (" << e.cls << ")\n";
        ++nok;
      } else {
        std::cout << "FAIL " << e.file << ": " << msg << "\n";
        ++nfail;
      }
    }
    std::cout << nok << " ok, " << nfail << " failed, " << nskip
              << " skipped\n";
    if(nfail > 0)
      return 1;
    return nskip > 0 ? 77 : 0;
  } catch(const std::exception& ex) {
    std::cerr << "ecostress_archive_check: " << ex.what() << "\n";
    return 1;
  }
}
