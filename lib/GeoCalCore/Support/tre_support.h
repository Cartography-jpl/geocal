#ifndef TRE_SUPPORT_H
#define TRE_SUPPORT_H
#include "geocal_exception.h"
#include <boost/format.hpp> 
#include <boost/lexical_cast.hpp>
#include <boost/algorithm/string/trim.hpp>
#include <boost/optional.hpp>
#include <algorithm>
#include <initializer_list>
#include <istream>
#include <string>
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

inline std::string str_check_size(const boost::basic_format<char>& F, int sz)
{
  std::string res = boost::str(F);
  if((int) res.size() != sz) {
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
// Read a fixed size string, and convert to given type. It is unclear
// if having extra spaces if for example a double is valid or not, but
// we do have some files with this property. If requested, we can trim
// spaces.
//-----------------------------------------------------------------------

// The readers below use a 1000 character buffer. A size outside of it
// is an error (unchecked, a size from a bad file wrote past the buffer).
inline void tre_check_field_size(int size)
{
  if(size < 0 || size > 1000) {
    Exception e;
    e << "Field size " << size << " is not in 0 to 1000";
    throw e;
  }
}

template<class T> inline T read_size(std::istream& In, int size,
				     bool trim_space = false)
{
  char buf[1000];
  tre_check_field_size(size);
  In.read(buf, size);
  if(In.gcount() != size)
    throw Exception("Not enough characters to read");
  if(!trim_space)
    return boost::lexical_cast<T>(buf, size);
  std::string t(buf,size);
  boost::algorithm::trim(t);
  return boost::lexical_cast<T>(t);
}

template<> inline boost::optional<double> read_size<boost::optional<double> > (std::istream& In, int size, bool trim_space)
{
  char buf[1000];
  tre_check_field_size(size);
  In.read(buf, size);
  if(In.gcount() != size)
    throw Exception("Not enough characters to read");
  for(int i = 0; i < size; ++i)
    if(buf[i] != ' ') {
      if(!trim_space)
	return boost::lexical_cast<double>(buf, size);
      else {
	std::string t(buf,size);
	boost::algorithm::trim(t);
	return boost::lexical_cast<double>(t);
      }
    }
  return boost::optional<double>();
}

template<> inline boost::optional<int> read_size<boost::optional<int> >(std::istream& In, int size, bool trim_space)
{
  char buf[1000];
  tre_check_field_size(size);
  In.read(buf, size);
  if(In.gcount() != size)
    throw Exception("Not enough characters to read");
  for(int i = 0; i < size; ++i)
    if(buf[i] != ' ') {
      if(!trim_space)
	return boost::lexical_cast<int>(buf, size);
      else {
	std::string t(buf,size);
	boost::algorithm::trim(t);
	return boost::lexical_cast<int>(t);
      }
    }
  return boost::optional<int>();
}
  

//-----------------------------------------------------------------------
// Read a count, a field that sizes an array or a loop. A negative count
// is an Exception naming the field (unchecked, it was a crash, a
// std::bad_alloc, or an array read with no error). From geocal 2.0.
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
// 91). From geocal 2.0.
//-----------------------------------------------------------------------

inline int read_code(std::istream& In, int size, const char* Name,
		     std::initializer_list<int> Allowed)
{
  int res = read_size<int>(In, size);
  if(std::find(Allowed.begin(), Allowed.end(), res) == Allowed.end()) {
    Exception e;
    e << Name << " is " << res << ", not one of";
    const char* sep = " ";
    for(std::initializer_list<int>::const_iterator i = Allowed.begin();
	i != Allowed.end(); ++i) {
      e << sep << *i;
      sep = ", ";
    }
    throw e;
  }
  return res;
}

//-----------------------------------------------------------------------
// Read a 1 based parameter index of Size characters, blank (or 0) for a
// parameter that isn't used (returned as -1). A present index must be in
// 1 to Nparm (unchecked, a bad one was used to index an array).
//-----------------------------------------------------------------------

inline int read_parameter_index(std::istream& In, int Size, int Nparm)
{
  boost::optional<int> ind = read_size<boost::optional<int> >(In, Size);
  if(!ind || *ind == 0)
    return -1;
  if(*ind < 1 || *ind > Nparm) {
    Exception e;
    e << "Parameter index " << *ind << " in TRE is not in 1 to the number "
      << "of parameters, " << Nparm;
    throw e;
  }
  return *ind;
}

//-----------------------------------------------------------------------
// Check the parameter indexes read with read_parameter_index (Ind(i) for
// i from 0 to Ind.rows() - 1, -1 for unused): each of 1 to Nparm is used
// exactly once.
//-----------------------------------------------------------------------

template<class A> inline void check_parameter_index(const A& Ind, int Nparm)
{
  std::vector<bool> seen((std::size_t) Nparm, false);
  int count = 0;
  for(int i = 0; i < Ind.rows(); ++i)
    if(Ind(i) > 0) {
      if(seen[(std::size_t) (Ind(i) - 1)]) {
	Exception e;
	e << "Parameter index " << Ind(i) << " is used twice in TRE";
	throw e;
      }
      seen[(std::size_t) (Ind(i) - 1)] = true;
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

inline void check_characters_left(std::istream& In, double N,
				  const char* What)
{
  std::streampos pos = In.tellg();
  In.seekg(0, std::ios_base::end);
  std::streampos end = In.tellg();
  In.seekg(pos);
  if(pos < 0 || end < pos || (double) (end - pos) < N) {
    Exception e;
    e << "TRE is too short for its " << What << " (" << N
      << " characters needed)";
    throw e;
  }
}

// We use the convention that a missing number (so all spaces) is
// returned as NaN, which we use as a holder for missing data
inline double read_size_nan(std::istream& In, int size, bool trim_space=false)
{
  char buf[1000];
  tre_check_field_size(size);
  In.read(buf, size);
  if(In.gcount() != size)
    throw Exception("Not enough characters to read");
  for(int i = 0; i < size; ++i)
    if(buf[i] != ' ') {
      if(!trim_space)
	return boost::lexical_cast<double>(buf, size);
      else {
	std::string t(buf,size);
	boost::algorithm::trim(t);
	return boost::lexical_cast<double>(t);
      }
    }
  return std::numeric_limits<double>::quiet_NaN();
}

// We use the convention that a missing number (so all spaces) is
// returned as fill_value, which we use as a holder for missing data
inline int read_size_fill(std::istream& In, int size, int fill_value = -9999, bool trim_space=false)
{
  char buf[1000];
  tre_check_field_size(size);
  In.read(buf, size);
  if(In.gcount() != size)
    throw Exception("Not enough characters to read");
  for(int i = 0; i < size; ++i)
    if(buf[i] != ' ') {
      if(!trim_space)
	return boost::lexical_cast<double>(buf, size);
      else {
	std::string t(buf,size);
	boost::algorithm::trim(t);
	return boost::lexical_cast<double>(t);
      }
    }
  return fill_value;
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
  in.read(&buf[0], 100);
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

template<class T> inline std::string write_optional
(boost::format& F, const boost::optional<T> & V, int Str_length)
{
  if(V)
    return str_check_size(F % *V, Str_length);
  std::string res;
  for(int i = 0; i < Str_length ; ++i)
    res += " ";
  return res;
}
}
#endif
