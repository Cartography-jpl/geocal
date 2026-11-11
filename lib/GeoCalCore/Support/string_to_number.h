#pragma once
#include "geocal_exception.h"
#include <cerrno>
#include <climits>
#include <cstdlib>
#include <string>

namespace GeoCal {
//-----------------------------------------------------------------------
/// Read the number at the start of S, like atof: leading whitespace is
/// skipped, and anything after the number is ignored. Unlike atof,
/// throw an Exception if S doesn't start with a number (atof returns
/// 0).
//-----------------------------------------------------------------------

inline double parse_double(const char* S)
{
  char* end;
  double res = std::strtod(S, &end);
  if(end == S)
    throw Exception("Can't read a number from \"" + std::string(S) + "\"");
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
}
