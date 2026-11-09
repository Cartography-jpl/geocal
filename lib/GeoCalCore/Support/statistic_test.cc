#include "unit_test_support.h"
#include "statistic.h"
#include <iostream>
#include <cmath>
#include <sstream>

using namespace GeoCal;

BOOST_FIXTURE_TEST_SUITE(statistic, GlobalFixture)

BOOST_AUTO_TEST_CASE(basic_test)
{
  Statistic stat;
  BOOST_CHECK_CLOSE(stat.min(), 0.0, 1e-8);
  BOOST_CHECK_CLOSE(stat.max(), 0.0, 1e-8);
  BOOST_CHECK_CLOSE(stat.mean(), 0.0, 1e-8);
  BOOST_CHECK_CLOSE(stat.mean_abs(), 0.0, 1e-8);
  BOOST_CHECK_CLOSE(stat.sigma(), 0.0, 1e-8);
  BOOST_CHECK_EQUAL(stat.min_index(), 0);
  BOOST_CHECK_EQUAL(stat.max_index(), 0);
  BOOST_CHECK_EQUAL(stat.count(), 0);
  stat += 10;
  BOOST_CHECK_CLOSE(stat.min(), 10.0, 1e-8);
  BOOST_CHECK_CLOSE(stat.max(), 10.0, 1e-8);
  BOOST_CHECK_CLOSE(stat.mean(), 10.0, 1e-8);
  BOOST_CHECK_CLOSE(stat.mean_abs(), 10.0, 1e-8);
  BOOST_CHECK_CLOSE(stat.sigma(), 0.0, 1e-8);
  BOOST_CHECK_EQUAL(stat.min_index(), 0);
  BOOST_CHECK_EQUAL(stat.max_index(), 0);
  BOOST_CHECK_EQUAL(stat.count(), 1);
  for(int i = -100; i > -110; i--)
    stat += i;
  BOOST_CHECK_CLOSE(stat.min(), -109.0, 1e-8);
  BOOST_CHECK_CLOSE(stat.max(), 10.0, 1e-8);
  BOOST_CHECK_CLOSE(stat.mean(), -94.09090909090909300000, 1e-8);
  BOOST_CHECK_CLOSE(stat.mean_abs(), 95.90909090909090909090, 1e-8);
  BOOST_CHECK_CLOSE(stat.sigma(), 34.64232828622967700000, 1e-8);
  BOOST_CHECK_EQUAL(stat.min_index(), 10);
  BOOST_CHECK_EQUAL(stat.max_index(), 0);
  BOOST_CHECK_EQUAL(stat.count(), 11);
}

BOOST_AUTO_TEST_CASE(print_and_ordering)
{
  Statistic stat;
  // Values: 3, -1, 5, 5, 2. Min at index 1, max first reached at index 2
  // (a later equal value doesn't move the index).
  for(double v : {3.0, -1.0, 5.0, 5.0, 2.0})
    stat += v;
  BOOST_CHECK_EQUAL(stat.min_index(), 1);
  BOOST_CHECK_EQUAL(stat.max_index(), 2);
  BOOST_CHECK_CLOSE(stat.mean(), 14.0 / 5, 1e-8);
  BOOST_CHECK_CLOSE(stat.mean_abs(), 16.0 / 5, 1e-8);
  // Sample (n - 1) standard deviation from hand calculation.
  double m = 14.0 / 5;
  double ss = 0;
  for(double v : {3.0, -1.0, 5.0, 5.0, 2.0})
    ss += (v - m) * (v - m);
  BOOST_CHECK_CLOSE(stat.sigma(), std::sqrt(ss / 4), 1e-6);
  std::ostringstream os;
  os << stat;
  std::string s = os.str();
  BOOST_CHECK(s.find("Statistic:") != std::string::npos);
  BOOST_CHECK(s.find("count:     5") != std::string::npos);
  BOOST_CHECK(s.find("min_index: 1") != std::string::npos);
  BOOST_CHECK(s.find("max_index: 2") != std::string::npos);
}

BOOST_AUTO_TEST_CASE(serialization)
{
  if(!have_serialize_supported())
    return;
  boost::shared_ptr<Statistic> stat(new Statistic);
  *stat += 10;
  for(int i = -100; i > -110; i--)
    *stat += i;
  std::string d = serialize_write_string(stat);
  if(false)
    std::cerr << d;
  boost::shared_ptr<Statistic> statr = serialize_read_string<Statistic>(d);
  BOOST_CHECK_CLOSE(statr->min(), -109.0, 1e-8);
  BOOST_CHECK_CLOSE(statr->max(), 10.0, 1e-8);
  BOOST_CHECK_CLOSE(statr->mean(), -94.09090909090909300000, 1e-8);
  BOOST_CHECK_CLOSE(statr->mean_abs(), 95.90909090909090909090, 1e-8);
  BOOST_CHECK_CLOSE(statr->sigma(), 34.64232828622967700000, 1e-8);
  BOOST_CHECK_EQUAL(statr->min_index(), 10);
  BOOST_CHECK_EQUAL(statr->max_index(), 0);
  BOOST_CHECK_EQUAL(statr->count(), 11);
}

BOOST_AUTO_TEST_SUITE_END()
