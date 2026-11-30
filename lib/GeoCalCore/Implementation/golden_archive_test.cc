// Golden serialization archives (Phase 0 step 5 of
// claude_notes/cpp_modernization_and_library_plan.md).
//
// unit_test_data/golden/cxx/ has one XML archive per entry of the table in
// serialize_all_instances.h, written by an earlier build. These tests check
// that the current build
//  * writes exactly the same bytes for a fresh instance (write_identical;
//    not for the entries marked fresh_write_machine_dependent, the
//    results of least squares fits),
//  * reads each golden archive back to something equivalent to a fresh
//    instance (read), and
//  * writes exactly the same bytes again after reading a golden archive
//    (rewrite_identical).
// So a change that alters the archive format, or stops old archives from
// loading, makes a test fail.
//
// To write (or rewrite) the golden files, run "make golden-update" (this
// test with GEOCAL_GOLDEN_UPDATE=1). Only do that for an intended format
// change, and say so in RELEASE_NOTES_2.0.md.
//
// Archives contain absolute paths for the classes that read test data
// files. Those are stored with the test data directory replaced by
// "@GEOCAL_TEST_DATA@/", so the files are the same on every machine.
// Entries that need data that isn't always present (an "available"
// function) are skipped when it is missing, and a missing golden file for
// them is only reported, not an error: the machine that has the data
// writes it.
#include "serialize_all_instances.h"
#include <boost/algorithm/string/replace.hpp>
#include <cctype>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <map>
#include <set>
#include <sstream>

using namespace GeoCal;

namespace GeoCal::GoldenArchive {
const std::string data_token = "@GEOCAL_TEST_DATA@/";

std::string golden_dir()
{
  return serialize_test_data_dir() + "golden/cxx/";
}

bool update_mode()
{
  const char* s = std::getenv("GEOCAL_GOLDEN_UPDATE");
  return s && !std::string(s).empty() && std::string(s) != "0";
}

// File name for a table entry: characters other than letters, digits,
// '_', '-' and '.' become '_'.
std::string file_name(const std::string& Name)
{
  std::string r = Name;
  for(char& c : r)
    if(!(std::isalnum(static_cast<unsigned char>(c)) || c == '_' || c == '-' ||
         c == '.'))
      c = '_';
  return r + ".xml";
}

std::string normalize(const std::string& Xml)
{
  return boost::replace_all_copy(Xml, serialize_test_data_dir(), data_token);
}

std::string denormalize(const std::string& Xml)
{
  return boost::replace_all_copy(Xml, data_token, serialize_test_data_dir());
}

bool read_file(const std::string& Fname, std::string& Res)
{
  std::ifstream in(Fname, std::ios::binary);
  if(!in)
    return false;
  std::stringstream s;
  s << in.rdbuf();
  Res = s.str();
  return true;
}

// The entries a golden archive is written for: available here, and with no
// known round trip failure.
std::vector<const SerializeInstance*> entries()
{
  std::vector<const SerializeInstance*> res;
  for(const auto& e : serialize_instances()) {
    if(!e.known_round_trip_failure.empty())
      continue;
    if(e.available && !e.available())
      continue;
    res.push_back(&e);
  }
  return res;
}
} // namespace GeoCal::GoldenArchive

using namespace GeoCal::GoldenArchive;

BOOST_FIXTURE_TEST_SUITE(golden_archive, GlobalFixture)

BOOST_AUTO_TEST_CASE(file_names_unique)
{
  std::set<std::string> names;
  for(const auto& e : serialize_instances())
    BOOST_CHECK_MESSAGE(names.insert(file_name(e.name)).second,
                        "Two entries have the golden file name "
                            << file_name(e.name));
}

BOOST_AUTO_TEST_CASE(write_identical)
{
  if(!have_serialize_supported())
    return;
  if(update_mode()) {
    std::filesystem::create_directories(golden_dir());
    int n = 0;
    for(auto e : entries()) {
      std::ofstream out(golden_dir() + file_name(e->name), std::ios::binary);
      out << normalize(e->write());
      BOOST_REQUIRE_MESSAGE(
          out.good(), "Trouble writing " << golden_dir() << file_name(e->name));
      ++n;
    }
    BOOST_TEST_MESSAGE("Wrote " << n << " golden archives to " << golden_dir());
    return;
  }
  for(auto e : entries()) {
    std::string golden;
    if(!read_file(golden_dir() + file_name(e->name), golden)) {
      if(e->available) {
        BOOST_TEST_MESSAGE("No golden archive for "
                           << e->name
                           << " (needs data; write it where the data is)");
      } else {
        BOOST_ERROR("No golden archive for "
                    << e->name << " (" << golden_dir() << file_name(e->name)
                    << "). If this is a new class, run make golden-update.");
      }
      continue;
    }
    if(e->fresh_write_machine_dependent)
      continue;
    try {
      BOOST_CHECK_MESSAGE(normalize(e->write()) == golden,
                          "Archive for "
                              << e->name
                              << " differs from its golden archive. If the "
                                 "change is intended, run make golden-update "
                                 "and note it in RELEASE_NOTES_2.0.md.");
    } catch(const std::exception& ex) {
      BOOST_ERROR("Writing " << e->name << " threw: " << ex.what());
    }
  }
}

BOOST_AUTO_TEST_CASE(read)
{
  if(!have_serialize_supported() || update_mode())
    return;
  for(auto e : entries()) {
    std::string golden;
    if(!read_file(golden_dir() + file_name(e->name), golden))
      continue;
    BOOST_TEST_MESSAGE("golden read " << e->name);
    try {
      e->check(denormalize(golden));
    } catch(const std::exception& ex) {
      BOOST_ERROR("Reading the golden archive of " << e->name
                                                   << " threw: " << ex.what());
    }
  }
}

BOOST_AUTO_TEST_CASE(rewrite_identical)
{
  if(!have_serialize_supported() || update_mode())
    return;
  for(auto e : entries()) {
    std::string golden;
    if(!read_file(golden_dir() + file_name(e->name), golden))
      continue;
    try {
      BOOST_CHECK_MESSAGE(normalize(e->rewrite(denormalize(golden))) == golden,
                          "Reading and writing the golden archive of "
                              << e->name << " gives different bytes");
    } catch(const std::exception& ex) {
      BOOST_ERROR("Rewriting the golden archive of "
                  << e->name << " threw: " << ex.what());
    }
  }
}

// Golden files with no entry in the table (a class was removed or renamed).
// Classes that are only in the table when geocal is built with an optional
// library (the AirMSPI classes need MSPI-Shared, HdfOrbit HDF5) are written on a machine
// that has it, so a build without that library has golden files for them
// but no entries.
BOOST_AUTO_TEST_CASE(no_orphan_files)
{
  if(!std::filesystem::exists(golden_dir()))
    return;
  std::set<std::string> names;
  for(const auto& e : serialize_instances())
    names.insert(file_name(e.name));
#ifndef HAVE_MSPI_SHARED
  for(const char* n : {"AirMspiTimeTable", "AirMspiL1b1File", "AirMspiL1b1",
                       "AirMspiIgc", "AirMspiIgcCollection"})
    names.insert(file_name(n));
#endif
  for(const auto& f : std::filesystem::directory_iterator(golden_dir())) {
    std::string n = f.path().filename().string();
#ifndef HAVE_HDF5
    // The HdfOrbit instances are only in the table with HDF5
    if(n.starts_with("HdfOrbit"))
      continue;
#endif
    BOOST_CHECK_MESSAGE(names.count(n) == 1,
                        "Golden archive " << n
                                          << " has no entry in the table in "
                                             "serialize_all_instances.h");
  }
}

BOOST_AUTO_TEST_SUITE_END()
