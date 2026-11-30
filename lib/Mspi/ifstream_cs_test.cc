#include "ifstream_cs.h"
#include "unit_test_support.h"
#include <iostream>
#include <fstream>
#include <vector>
#include <iterator>
#include <string>
#include <filesystem>

using namespace GeoCal;

BOOST_FIXTURE_TEST_SUITE(ifstream_cs, GlobalFixture)
BOOST_AUTO_TEST_CASE(basic_test)
{
  IfstreamCs in(test_data_dir() + "ifstream_cs_test.txt");
  int i;
  in >> i;
  BOOST_CHECK_EQUAL(i, 1);
  in >> i;
  BOOST_CHECK_EQUAL(i, 5);
}

BOOST_AUTO_TEST_CASE(compressed_test)
{
  IfstreamCs in(test_data_dir() + "ifstream_cs_test.compressed.txt.gz");
  int i;
  in >> i;
  BOOST_CHECK_EQUAL(i, 1);
  in >> i;
  BOOST_CHECK_EQUAL(i, 5);
}

BOOST_AUTO_TEST_CASE(missing_file)
{
  IfstreamCs in(test_data_dir() + "ifstream_cs_not_there.txt");
  BOOST_CHECK(!in.good());
}

BOOST_AUTO_TEST_CASE(comment_char_and_read_all)
{
  // A different comment character, and reading the whole thing as text
  std::filesystem::create_directories("test_out");
  {
    std::ofstream out("test_out/ifstream_cs_semi.txt");
    out << "10 ; ignored 11\n12\n;whole line\n13 ;trailing\n";
  }
  IfstreamCs in("test_out/ifstream_cs_semi.txt", ";");
  std::vector<int> v;
  int i;
  while(in >> i)
    v.push_back(i);
  BOOST_REQUIRE_EQUAL(v.size(), 3u);
  BOOST_CHECK_EQUAL(v[0], 10);
  BOOST_CHECK_EQUAL(v[1], 12);
  BOOST_CHECK_EQUAL(v[2], 13);
  // The default comment character "#" doesn't strip ";"
  IfstreamCs in2("test_out/ifstream_cs_semi.txt");
  std::string w;
  in2 >> w;
  in2 >> w;
  BOOST_CHECK_EQUAL(w, ";");
}

BOOST_AUTO_TEST_CASE(comment_char_in_quotes)
{
  // Bug hunt finding 185: '#' inside a quoted part is text. A line end
  // closes an unclosed quote, so the next line's comment is still one.
  std::filesystem::create_directories("test_out");
  {
    std::ofstream out("test_out/ifstream_cs_quote.txt");
    out << "\"band #1\" : name # comment\n"
        << "\"open #2\n"
        << "x # gone\n";
  }
  IfstreamCs in("test_out/ifstream_cs_quote.txt");
  std::string all((std::istreambuf_iterator<char>(in)),
                  std::istreambuf_iterator<char>());
  BOOST_CHECK_EQUAL(all, "\"band #1\" : name \n\"open #2\nx \n");
}

BOOST_AUTO_TEST_SUITE_END()
