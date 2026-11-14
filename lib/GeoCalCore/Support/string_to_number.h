#pragma once
#include "geocal_exception.h"
#include <cerrno>
#include <charconv>
#include <climits>
#include <cstdlib>
#include <string>
#include <string_view>
#include <system_error>
#include <type_traits>

namespace GeoCal {
//-----------------------------------------------------------------------
/// Read the number at the start of S, like atof: leading whitespace is
/// skipped, and anything after the number is ignored. Unlike atof,
/// throw an Exception if S doesn't start with a number (atof returns
/// 0).
//-----------------------------------------------------------------------

inline double parse_double(const char* S, const char** End = nullptr)
{
  // std::from_chars rather than strtod, which follows the process's
  // locale: with a decimal comma it reads "1.5" as 1.
  const char* p = S;
  while(*p == ' ' || (*p >= '\t' && *p <= '\r'))
    ++p;
  // from_chars doesn't take a leading "+".
  if(*p == '+' && p[1] != '-')
    ++p;
  double res = 0;
  auto [ptr, ec] =
      std::from_chars(p, p + std::char_traits<char>::length(p), res);
  if(ec == std::errc::result_out_of_range)
    throw Exception("Number out of range in \"" + std::string(S) + "\"");
  if(ec != std::errc())
    throw Exception("Can't read a number from \"" + std::string(S) + "\"");
  if(End)
    *End = ptr;
  return res;
}

inline double parse_double(const std::string& S)
{
  return parse_double(S.c_str());
}

//-----------------------------------------------------------------------
/// Read the integer at the start of S, like atoll: leading whitespace
/// is skipped, and anything after the number is ignored. Unlike atoll,
/// throw an Exception if S doesn't start with an integer or it is out
/// of range.
//-----------------------------------------------------------------------

inline long long parse_long_long(const char* S)
{
  char* end;
  errno = 0;
  long long res = std::strtoll(S, &end, 10);
  if(end == S)
    throw Exception("Can't read an integer from \"" + std::string(S) + "\"");
  if(errno == ERANGE)
    throw Exception("Integer out of range in \"" + std::string(S) + "\"");
  return res;
}

inline long long parse_long_long(const std::string& S)
{
  return parse_long_long(S.c_str());
}

//-----------------------------------------------------------------------
/// Read the integer at the start of S, like atoi, but throw an
/// Exception if S doesn't start with an integer or it doesn't fit in
/// an int.
//-----------------------------------------------------------------------

inline int parse_int(const char* S)
{
  long long res = parse_long_long(S);
  if(res < INT_MIN || res > INT_MAX)
    throw Exception("Integer out of range in \"" + std::string(S) + "\"");
  return static_cast<int>(res);
}

inline int parse_int(const std::string& S)
{
  return parse_int(S.c_str());
}

//-----------------------------------------------------------------------
/// Convert the whole of S to a T, an integer or floating point type
/// (or std::string, which gets S back), with the rules of
/// boost::lexical_cast, which this replaced: no whitespace, nothing
/// after the number, and an optional leading "+" or "-". "inf" and
/// "nan" are accepted for floating point. Throws an Exception if S
/// isn't a number of that type, or it is out of range.
///
/// Unlike parse_double and parse_int, which read the number at the
/// start of a string like atof and atoi.
//-----------------------------------------------------------------------

template<class T> inline T string_to(std::string_view S)
{
  if constexpr(std::is_same_v<T, std::string>) {
    return std::string(S);
  } else {
    static_assert(std::is_arithmetic_v<T> && !std::is_same_v<T, bool>,
                  "string_to is for integer and floating point types");
    std::string_view v = S;
    // from_chars doesn't take a leading "+".
    if(!v.empty() && v.front() == '+' && (v.size() == 1 || v[1] != '-'))
      v.remove_prefix(1);
    T res{};
    auto [ptr, ec] = std::from_chars(v.data(), v.data() + v.size(), res);
    if(ec == std::errc::result_out_of_range)
      throw Exception("Number out of range in \"" + std::string(S) + "\"");
    if(ec != std::errc() || ptr != v.data() + v.size() || v.empty())
      throw Exception("Can't convert \"" + std::string(S) + "\" to " +
                      (std::is_integral_v<T> ? "an integer" : "a number"));
    return res;
  }
}
}
