// Generic serialization round trip and printing tests, for every class in
// the table in serialize_all_instances.h
#include "serialize_all_instances.h"
#include <chrono>
#include <set>

using namespace GeoCal;

BOOST_FIXTURE_TEST_SUITE(serialize_all, GlobalFixture)

BOOST_AUTO_TEST_CASE(table_sanity)
{
  // Names are unique, and the table isn't empty
  std::set<std::string> names;
  for(const auto& e : serialize_instances()) {
    BOOST_CHECK_MESSAGE(names.insert(e.name).second,
                        "Duplicate name " << e.name);
  }
  BOOST_CHECK(names.size() > 20);
}

BOOST_AUTO_TEST_CASE(print)
{
  for(const auto& e : serialize_instances()) {
    if(e.available && !e.available())
      continue;
    BOOST_TEST_MESSAGE("print " << e.name);
    try {
      std::string s = e.print();
      BOOST_CHECK_MESSAGE(!s.empty(), "Empty print for " << e.name);
    } catch(const std::exception& ex) {
      BOOST_ERROR("Printing " << e.name << " threw: " << ex.what());
    }
  }
}

BOOST_AUTO_TEST_CASE(round_trip)
{
  if(!have_serialize_supported())
    return;
  for(const auto& e : serialize_instances()) {
    if(e.available && !e.available())
      continue;
    auto start = std::chrono::steady_clock::now();
    bool threw = false;
    try {
      std::string xml = e.write();
      BOOST_CHECK_MESSAGE(!xml.empty(), "Empty archive for " << e.name);
      e.check(xml);
    } catch(const std::exception& ex) {
      threw = true;
      if(e.known_round_trip_failure.empty())
        BOOST_ERROR("Round trip of " << e.name << " threw: " << ex.what());
    }
    BOOST_TEST_MESSAGE("round trip "
                       << e.name << " "
                       << std::chrono::duration<double>(
                              std::chrono::steady_clock::now() - start)
                              .count()
                       << " s");
    if(!e.known_round_trip_failure.empty())
      BOOST_CHECK_MESSAGE(
          threw, "Round trip of " << e.name << " is marked as a known failure ("
                                  << e.known_round_trip_failure
                                  << "), but it worked. Remove the marker.");
  }
}

BOOST_AUTO_TEST_SUITE_END()
