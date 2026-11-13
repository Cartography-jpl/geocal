#include "unit_test_support.h"
#include "geocal_exception.h"

using namespace GeoCal;

BOOST_FIXTURE_TEST_SUITE(geocal_exception, GlobalFixture)

BOOST_AUTO_TEST_CASE(basic_test)
{
  Exception e("test");
  BOOST_CHECK(std::string(e.what()) =="test");
  Exception e2;
  e2 << "Test " << 5;
  BOOST_CHECK(std::string(e2.what()) =="Test 5");
}

BOOST_AUTO_TEST_CASE(range)
{
  range_check(2, 1, 3);
  try {
    range_check(4, 1, 3);
    BOOST_ERROR("Should have thrown exception");
  } catch(const Exception& e) {
    BOOST_CHECK(true);
  }
  try {
    range_check(0, 1, 3);
    BOOST_ERROR("Should have thrown exception");
  } catch(const Exception& e) {
    BOOST_CHECK(true);
  }
  range_min_check(4, 1);
  try {
    range_min_check(0, 1);
    BOOST_ERROR("Should have thrown exception");
  } catch(const Exception& e) {
    BOOST_CHECK(true);
  }
  range_max_check(4, 5);
  try {
    range_max_check(6, 5);
    BOOST_ERROR("Should have thrown exception");
  } catch(const Exception& e) {
    BOOST_CHECK(true);
  }
}

BOOST_AUTO_TEST_CASE(copy_and_append)
{
  // A copy of an Exception lost its message when more text was appended
  // (backport of the develop_2_0 fix).
  Exception e("message");
  e << " more " << 3.5;
  Exception e2(e);
  BOOST_CHECK_EQUAL(std::string(e2.what()), "message more 3.5");
  // The copy is independent of the original
  e2 << "!";
  BOOST_CHECK_EQUAL(std::string(e.what()), "message more 3.5");
  BOOST_CHECK_EQUAL(std::string(e2.what()), "message more 3.5!");
}

BOOST_AUTO_TEST_CASE(short_message)
{
  // The message stream used to be seeded with "blah" and written over,
  // so messages shorter than 4 characters kept the tail ("Alah").
  BOOST_CHECK_EQUAL(std::string(Exception("A").what()), "A");
  Exception e("A");
  e << "b";
  BOOST_CHECK_EQUAL(std::string(e.what()), "Ab");
  Exception e2(e);
  e2 << "c";
  BOOST_CHECK_EQUAL(std::string(e2.what()), "Abc");
}

namespace {
class ShortPrint : public Printable<ShortPrint> {
public:
  void print(std::ostream& Os) const { Os << "A"; }
};
}

BOOST_AUTO_TEST_CASE(short_print_to_string)
{
  // print_to_string used to seed its stream with "blah" and write over
  // it, so output shorter than 4 characters kept the tail ("Alah").
  ShortPrint t;
  BOOST_CHECK_EQUAL(t.print_to_string(), "A");
}

BOOST_AUTO_TEST_SUITE_END()
