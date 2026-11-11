#ifndef SERIALIZE_ALL_INSTANCES_H
#define SERIALIZE_ALL_INSTANCES_H
// Table of one test instance per serializable class.
//
// Each entry (SerializeInstance) knows how to create a fresh instance of a
// class, print it with operator<<, write it as an XML archive string, and
// check that an archive string reads back to something equivalent to a fresh
// instance (same printed text, plus any per-class behavior checks).
//
// The table is used by serialize_all_test.cc (round trip and printing
// tests). It is kept separate so the "golden archive" step of the
// modernization plan can reuse it: write() each entry to a file once, and
// in later builds read the file and call check() on the contents.
//
// To add a class, add one add_object<Class>() call (every serializable class
// derives from GenericObject, via Printable)
// call in one of the add_*() functions in serialize_all_instances_*.cc. Pass a factory (lambda) that creates the
// instance, and optionally a compare function with a few behavior checks
// (BOOST_CHECK on the original and the read back copy). Entries that need
// data that might not be present pass an "available" function, the test
// skips the entry when it returns false.
#include "geocal_build_config.h"
#include "geocal_serialize_support.h"
#include "unit_test_support.h"
#include <boost/shared_ptr.hpp>
#include <functional>
#include <sstream>
#include <string>
#include <vector>

namespace GeoCal {
struct SerializeInstance {
  std::string name;
  // Text from operator<< of a freshly created instance
  std::function<std::string()> print;
  // XML archive of a freshly created instance
  std::function<std::string()> write;
  // Read the archive, and BOOST_CHECK the result against a freshly created
  // instance. Used for the round trip test and for golden archives.
  std::function<void(const std::string&)> check;
  // Read the archive and write the object again (golden archive rewrite
  // test).
  std::function<std::string(const std::string&)> rewrite;
  // Returns false if the data needed for this entry isn't available.
  // Empty means always available.
  std::function<bool()> available;
  // If not empty, the round trip is known to fail (it throws) because of a
  // bug in the library. This is the reason. The round trip test expects the
  // exception, and complains if the class starts working so the marker gets
  // removed.
  std::string known_round_trip_failure;
  // True if a fresh instance doesn't give the same bytes on every machine:
  // it comes from a least squares fit, whose last bits depend on the BLAS
  // library's thread count and CPU kernels. The golden archive test then
  // only reads and rewrites the golden file, it doesn't compare a fresh
  // write with it.
  bool fresh_write_machine_dependent = false;
};

using SerializeInstanceTable = std::vector<SerializeInstance>;

// All instances. Each of these adds entries to the table
const SerializeInstanceTable& serialize_instances();
void add_serialize_instances_geometry(SerializeInstanceTable& T);
void add_serialize_instances_orbit(SerializeInstanceTable& T);
void add_serialize_instances_image(SerializeInstanceTable& T);
void add_serialize_instances_dem(SerializeInstanceTable& T);
void add_serialize_instances_misc(SerializeInstanceTable& T);
void add_serialize_instances_basic(SerializeInstanceTable& T);
void add_serialize_instances_rsm(SerializeInstanceTable& T);

// Test data directory (unit_test_data/), with trailing slash
std::string serialize_test_data_dir();

// Print with operator<<. A few classes have more than one Printable base,
// which makes operator<< ambiguous, for those call print() directly. A few
// (e.g., AirMspiL1b1File, a TiledFile) can't be printed at all, for those
// we print a placeholder and rely on the Compare function.
template<class T>
auto serialize_instance_print_os(std::ostream& Os, const T& V, int)
    -> decltype(Os << V, void())
{
  Os << V;
}

template<class T>
auto serialize_instance_print_os(std::ostream& Os, const T& V, long)
    -> decltype(V.print(Os), void())
{
  V.print(Os);
}

template<class T>
void serialize_instance_print_os(std::ostream& Os, const T& V, ...)
{
  Os << "(class has no print)";
}

template<class T> std::string serialize_instance_print(const T& V)
{
  std::ostringstream os;
  serialize_instance_print_os(os, V, 0);
  return os.str();
}

//-----------------------------------------------------------------------
/// Add class T. Factory creates a new instance (returns a shared_ptr
/// convertible to boost::shared_ptr<T>). Compare is optional, it is called
/// with the fresh instance and the one read back (both const T&) and does
/// a few BOOST_CHECKs. Available is optional.
//-----------------------------------------------------------------------

template<class T, class Factory, class Compare, class Available>
void add_object(SerializeInstanceTable& Tab, const std::string& Name, Factory F,
                Compare Cmp, Available Avail)
{
  SerializeInstance s;
  s.name = Name;
  auto make = [F]() -> boost::shared_ptr<T> { return F(); };
  s.print = [make]() { return serialize_instance_print(*make()); };
  s.write = [make]() {
    return serialize_write_string(
        boost::dynamic_pointer_cast<GenericObject>(make()));
  };
  s.check = [Name, make, Cmp](const std::string& Xml) {
    boost::shared_ptr<T> orig = make();
    boost::shared_ptr<T> rt = serialize_read_string<T>(Xml);
    BOOST_REQUIRE_MESSAGE(rt, "Read back of " << Name << " failed");
    BOOST_CHECK_MESSAGE(serialize_instance_print(*orig) ==
                            serialize_instance_print(*rt),
                        "Printed text differs after round trip for " << Name);
    Cmp(*orig, *rt);
  };
  s.rewrite = [](const std::string& Xml) {
    return serialize_write_string(boost::dynamic_pointer_cast<GenericObject>(
        serialize_read_string<T>(Xml)));
  };
  s.available = Avail;
  Tab.push_back(s);
}

template<class T, class Factory, class Compare>
void add_object(SerializeInstanceTable& Tab, const std::string& Name, Factory F,
                Compare Cmp)
{
  add_object<T>(Tab, Name, F, Cmp, std::function<bool()>());
}

template<class T, class Factory>
void add_object(SerializeInstanceTable& Tab, const std::string& Name, Factory F)
{
  add_object<T>(Tab, Name, F, [](const T&, const T&) {});
}
}
#endif
