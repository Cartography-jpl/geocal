#include "unit_test_support.h"
#include <csignal>
#include "boost_pcall.h"
#include "geocal_time.h"

using namespace GeoCal;

BOOST_FIXTURE_TEST_SUITE(boost_pcall, GlobalFixture)

// Uses standard unix utilities (cat, true, false), so this doesn't depend
// on anything geocal installs.

BOOST_AUTO_TEST_CASE(round_trip)
{
  // Binary data, including embedded nulls and a larger than pipe buffer
  // size, to make sure we handle all the data.
  std::string in;
  for(int i = 0; i < 1000000; ++i)
    in += static_cast<char>(i % 256);
  std::string out;
  boost_pcall_run("cat", &in, &out);
  BOOST_CHECK(in == out);
}

BOOST_AUTO_TEST_CASE(arguments)
{
  std::string in = "abc";
  std::string out;
  // Arguments are split on whitespace, "-" is cat's stdin
  boost_pcall_run("cat   -", &in, &out);
  BOOST_CHECK_EQUAL(out, "abc");
}

BOOST_AUTO_TEST_CASE(output_only)
{
  std::string out;
  boost_pcall_run("echo hello", nullptr, &out);
  BOOST_CHECK_EQUAL(out, "hello\n");
}

BOOST_AUTO_TEST_CASE(input_only)
{
  // dd discards stdin and writes nothing to stdout, so this is quiet.
  std::string in(1000000, 'x');
  BOOST_CHECK_NO_THROW(
      boost_pcall_run("dd of=/dev/null status=none", &in, nullptr));
}

BOOST_AUTO_TEST_CASE(failure)
{
  std::string out;
  BOOST_CHECK_THROW(boost_pcall_run("false", nullptr, &out), Exception);
  BOOST_CHECK_THROW(boost_pcall_run("", nullptr, &out), Exception);
  BOOST_CHECK_THROW(boost_pcall_run("not_a_real_program_xyz", nullptr, &out),
                    Exception);
}

BOOST_AUTO_TEST_CASE(process_not_reading_input)
{
  // A process that exits without reading its input. With SIGPIPE at its
  // default action this used to kill the whole program; now the exit
  // status is reported as usual.
  void (*old)(int) = std::signal(SIGPIPE, SIG_DFL);
  std::string in(1000000, 'x'), out;
  BOOST_CHECK_THROW(boost_pcall_run("false", &in, &out), Exception);
  BOOST_CHECK_NO_THROW(boost_pcall_run("true", &in, &out));
  std::signal(SIGPIPE, old);
}

BOOST_AUTO_TEST_CASE(serialized_objects)
{
  if(!have_serialize_supported())
    return;
  // cat passes the serialized object straight back
  boost::shared_ptr<Time> t(new Time(Time::parse_time("2010-10-07T19:11:24Z")));
  boost::shared_ptr<Time> t2 = GeoCal::boost_pcall<Time, Time>("cat", t);
  BOOST_CHECK(t2);
  BOOST_CHECK_CLOSE(t2->j2000(), t->j2000(), 1e-12);
  // And no return value
  BOOST_CHECK_NO_THROW(boost_pcall_noret("dd of=/dev/null status=none", t));
  // A failure in the process is reported
  BOOST_CHECK_THROW((GeoCal::boost_pcall<Time, Time>("false", t)), Exception);
  // Garbage back from the process is an error. Boost reads part of the
  // text as a string length, and the allocation of that fails with
  // std::bad_alloc. AddressSanitizer stops the program on such an
  // allocation instead (whatever allocator_may_return_null says), so skip
  // this check there.
#ifndef __SANITIZE_ADDRESS__
  BOOST_CHECK_THROW((GeoCal::boost_pcall<Time>("echo not a serialized object")),
                    std::exception);
#endif
}

BOOST_AUTO_TEST_SUITE_END()
