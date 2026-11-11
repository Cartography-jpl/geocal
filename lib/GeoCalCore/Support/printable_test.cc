#include "unit_test_support.h"
#include "printable.h"
#include <format>

using namespace GeoCal;

BOOST_FIXTURE_TEST_SUITE(printable, GlobalFixture)

class Test : public Printable<Test> {
public:
  void print(std::ostream& Os) const { Os << "Test"; }
};

BOOST_AUTO_TEST_CASE(basic_test)
{
  Test t;
  std::ostringstream os;
  os << t;
  BOOST_CHECK_EQUAL(os.str(), "Test");
  BOOST_CHECK_EQUAL(t.print_to_string(), "Test");
}

class Short : public Printable<Short> {
public:
  void print(std::ostream& Os) const { Os << "A"; }
};

BOOST_AUTO_TEST_CASE(short_output)
{
  // print_to_string used to seed its stream with "blah" and write over
  // it, so output shorter than 4 characters kept the tail ("Alah").
  Short t;
  BOOST_CHECK_EQUAL(t.print_to_string(), "A");
}

BOOST_AUTO_TEST_CASE(format)
{
  // std::format gives the same text as <<, with the string options
  Test t;
  BOOST_CHECK_EQUAL(std::format("{}", t), "Test");
  BOOST_CHECK_EQUAL(std::format("[{:>6}]", t), "[  Test]");
  static_assert(PrintableObject<Test>);
  static_assert(!PrintableObject<int>);
}

BOOST_AUTO_TEST_SUITE_END()
