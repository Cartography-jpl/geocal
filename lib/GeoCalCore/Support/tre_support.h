#pragma once
#include "geocal_exception.h"
#include "string_to_number.h"
#include <boost/algorithm/string/trim.hpp>
#include <algorithm>
#include <initializer_list>
#include <optional>
#include <format>
#include <istream>
#include <limits>
#include <string>
#include <cstdint>
#include <vector>

namespace GeoCal {
// We do most of our TRE code in python (see python/lib/nitf),
// however there is a small amount that make more sense to do in our
// C++ code. I don't have a good sense yet at what exactly we need
// to support this, we certainly don't want to duplicate all the
// complicated logic we have in python. So for now, this is just an
// accumulation of routines we use in a few different places.

//-----------------------------------------------------------------------
// Format and check size.
//-----------------------------------------------------------------------

inline std::string str_check_size(const std::string& res, int sz)
{
  if(static_cast<int>(res.size()) != sz) {
    Exception e;
    e << "Formatted string is not the expected size.\n"
      << "Expected size: " << sz << "\n"
      << "Actual size:   " << res.size() << "\n"
      << "String:       '" << res << "'\n";
    throw e;
  }
  return res;
}

//-----------------------------------------------------------------------
// Read a fixed size field. Throws if the stream doesn't have size
// characters left.
//-----------------------------------------------------------------------

inline std::string read_field(std::istream& In, int size)
{
  if(size < 0)
    throw Exception("Field size can't be negative");
  std::string res(static_cast<std::size_t>(size), ' ');
  In.read(res.data(), size);
  if(In.gcount() != size)
    throw Exception("Not enough characters to read");
  return res;
}

// Remove leading and trailing spaces (and other white space) if
// Trim_space, and convert the field to T.
template<class T>
inline T convert_field(const std::string& Field, bool Trim_space)
{
  if(!Trim_space)
    return string_to<T>(Field);
  std::string t(Field);
  boost::algorithm::trim(t);
  return string_to<T>(t);
}

inline bool all_space(const std::string& Field)
{
  return Field.find_first_not_of(' ') == std::string::npos;
}

//-----------------------------------------------------------------------
// Read a fixed size string, and convert to given type. It is unclear
// if having extra spaces if for example a double is valid or not, but
// we do have some files with this property. If requested, we can trim
// spaces.
//-----------------------------------------------------------------------

template<class T>
inline T read_size(std::istream& In, int size, bool trim_space = false)
{
  return convert_field<T>(read_field(In, size), trim_space);
}

template<>
inline std::optional<double>
read_size<std::optional<double>>(std::istream& In, int size, bool trim_space)
{
  std::string f = read_field(In, size);
  if(all_space(f))
    return std::optional<double>();
  return convert_field<double>(f, trim_space);
}

template<>
inline std::optional<int>
read_size<std::optional<int>>(std::istream& In, int size, bool trim_space)
{
  std::string f = read_field(In, size);
  if(all_space(f))
    return std::optional<int>();
  return convert_field<int>(f, trim_space);
}

//-----------------------------------------------------------------------
// Read a count, a field that sizes an array or a loop. A negative count
// is an Exception naming the field (unchecked, it was a std::bad_alloc,
// a crash, or an array read with no error).
//-----------------------------------------------------------------------

inline int read_count(std::istream& In, int size, const char* Name)
{
  int res = read_size<int>(In, size);
  if(res < 0) {
    Exception e;
    e << "Negative " << Name << " in TRE: " << res;
    throw e;
  }
  return res;
}

//-----------------------------------------------------------------------
// Read a field that holds one of a fixed set of codes (an enum written as
// digits). A value not in Allowed is an Exception naming the field and the
// value (unchecked, a CSEPHB or CSATTB interpolation type of 5 was stored
// as an enum outside its values, and nothing was then computed: finding
// 91).
//-----------------------------------------------------------------------

inline int read_code(std::istream& In, int size, const char* Name,
                     std::initializer_list<int> Allowed)
{
  int res = read_size<int>(In, size);
  if(std::find(Allowed.begin(), Allowed.end(), res) == Allowed.end()) {
    Exception e;
    e << Name << " is " << res << ", not one of";
    const char* sep = " ";
    for(int v : Allowed) {
      e << sep << v;
      sep = ", ";
    }
    throw e;
  }
  return res;
}

//-----------------------------------------------------------------------
// Read a 1 based parameter index of Size characters, blank (or 0, which
// was always read as unused) for a parameter that isn't used (returned as
// -1). A present index must be in 1 to Nparm (unchecked, a bad one was
// used to index an array, Phase 10 finding 29).
//-----------------------------------------------------------------------

inline int read_parameter_index(std::istream& In, int Size, int Nparm)
{
  std::string f = read_field(In, Size);
  if(all_space(f))
    return -1;
  int res = convert_field<int>(f, false);
  if(res == 0)
    return -1;
  if(res < 1 || res > Nparm) {
    Exception e;
    e << "Parameter index " << res << " in TRE is not in 1 to the number "
      << "of parameters, " << Nparm;
    throw e;
  }
  return res;
}

//-----------------------------------------------------------------------
// Check the parameter indexes read with read_parameter_index (Ind(i) for
// i from 0 to Ind.rows() - 1, -1 for unused): each of 1 to Nparm is used
// exactly once.
//-----------------------------------------------------------------------

template<class A> inline void check_parameter_index(const A& Ind, int Nparm)
{
  std::vector<bool> seen(static_cast<std::size_t>(Nparm), false);
  int count = 0;
  for(int i = 0; i < Ind.rows(); ++i)
    if(Ind(i) > 0) {
      auto j = static_cast<std::size_t>(Ind(i) - 1);
      if(seen[j]) {
        Exception e;
        e << "Parameter index " << Ind(i) << " is used twice in TRE";
        throw e;
      }
      seen[j] = true;
      ++count;
    }
  if(count != Nparm) {
    Exception e;
    e << "TRE has " << count << " parameter indexes for " << Nparm
      << " parameters";
    throw e;
  }
}

//-----------------------------------------------------------------------
// Check that In has at least N characters left, before making an array
// that size implies (a large count from a bad TRE asked for many GB).
//-----------------------------------------------------------------------

inline void check_characters_left(std::istream& In, std::uintmax_t N,
                                  const char* What)
{
  const auto pos = In.tellg();
  In.seekg(0, std::ios_base::end);
  const auto end = In.tellg();
  In.seekg(pos);
  if(pos < 0 || end < pos || static_cast<std::uintmax_t>(end - pos) < N) {
    Exception e;
    e << "TRE is too short for its " << What << " (" << N
      << " characters needed)";
    throw e;
  }
}

// We use the convention that a missing number (so all spaces) is
// returned as NaN, which we use as a holder for missing data
inline double read_size_nan(std::istream& In, int size, bool trim_space = false)
{
  std::string f = read_field(In, size);
  if(all_space(f))
    return std::numeric_limits<double>::quiet_NaN();
  return convert_field<double>(f, trim_space);
}

// We use the convention that a missing number (so all spaces) is
// returned as fill_value, which we use as a holder for missing data.
// The field is read as a double and truncated to an int, so "12.0"
// (or "12.7") gives 12.
inline int read_size_fill(std::istream& In, int size, int fill_value = -9999,
                          bool trim_space = false)
{
  std::string f = read_field(In, size);
  if(all_space(f))
    return fill_value;
  return static_cast<int>(convert_field<double>(f, trim_space));
}

//-----------------------------------------------------------------------
/// Check end of stream
//-----------------------------------------------------------------------
inline void check_end_of_stream(std::istream& in)
{
  // Try to read more data. This should actually read 0 bytes, but we
  // can't do the "obvious" thing of in.eof() because eof is only set
  // once we try to read past the end of stream
  std::string buf(100, ' ');
  in.read(buf.data(), 100);
  if(in.gcount() > 0) {
    // Only what was read (the rest of the buffer isn't part of the
    // stream).
    buf.resize(static_cast<std::size_t>(in.gcount()));
    Exception e;
    e << "There is unexpected stuff at the end of the TRE string\n"
      << "Stuff: '" << buf << "'\n";
    throw e;
  }
}

// Format V with F if it is set, otherwise Str_length spaces.
template<class T>
inline std::string write_optional(std::format_string<const T&> F,
                                  const std::optional<T>& V, int Str_length)
{
  if(V)
    return str_check_size(std::format(F, *V), Str_length);
  return std::string(static_cast<std::size_t>(Str_length), ' ');
}
}
