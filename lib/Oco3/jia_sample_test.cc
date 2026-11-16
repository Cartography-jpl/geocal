#include "unit_test_support.h"
#include "jia_sample.h"
#include <iostream>
#include <memory>
using namespace GeoCal;

// We use the boost unit test framework
BOOST_FIXTURE_TEST_SUITE(jia_sample, GlobalFixture)

BOOST_AUTO_TEST_CASE(basic)
{
  JiaSample js(10);
  BOOST_CHECK_EQUAL(js.blah(), 10);
  if(false) // Normally skip so we don't have unit
    // test output written out.
    js.jia_func();
}

BOOST_AUTO_TEST_CASE(serialization)
{
  if(!have_serialize_supported())
    return;
  std::shared_ptr<JiaSample> js = std::make_shared<JiaSample>(10);
  std::string d = serialize_write_string(js);
  if(false)
    std::cerr << d;
  std::shared_ptr<JiaSample> jsr = serialize_read_string<JiaSample>(d);
  BOOST_CHECK_EQUAL(js->blah(), 10);
}
BOOST_AUTO_TEST_SUITE_END()
