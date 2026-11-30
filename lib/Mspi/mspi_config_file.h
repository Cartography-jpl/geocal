#pragma once
#include "geocal_exception.h"
#include "string_to_number.h"
#include "auto_derivative.h" // We don't actually use
                             // AutoDerivative here, but this has
                             // the serialization for blitz arrays
                             // that we need.
#include "printable.h"
#include <iterator>
#include <string>
#include <map>
#include <cstdlib>
#include <regex>
#include <blitz/array.h>
#include <boost/algorithm/string.hpp>

namespace GeoCal {
/****************************************************************/ /**
  MSPI uses ASCII configuration files.

  The files can contain comments, which start with a "#" and go to
  the end of the line. A "#" inside a double quoted part of a line
  ("band #1" : name) is part of the value, not a comment.

  Everything else should be in a form like:
  value_1 value_2 ... : keyword_name

  It is perfectly ok for there to be multiple lines before the 
  variable name, so something like:

  value_1 value_2
  value_3 value_4 : keyword_name

  Anything at the end of the file is ignored.
*******************************************************************/

class MspiConfigFile : public Printable<MspiConfigFile> {
public:
  //-----------------------------------------------------------------------
  /// Create empty object, which we can then add files and values to.
  //-----------------------------------------------------------------------

  MspiConfigFile() = default;
  explicit MspiConfigFile(const std::string& Fname);

  template<class T> T value(const std::string& Keyword) const;

  //-----------------------------------------------------------------------
  /// Add or replace a value.
  //-----------------------------------------------------------------------

  void add(const std::string& Keyword, const std::string& Value)
  {
    key_to_value[Keyword] = Value;
  }

  //-----------------------------------------------------------------------
  /// True if we have a value for the given keyword.
  //-----------------------------------------------------------------------
  bool have_key(const std::string& K) const { return key_to_value.contains(K); }
  virtual void print(std::ostream& Os) const;

  void add_file(const std::string& Fname);
private:
  std::map<std::string, std::string>
  add_file_skip_base_version(const std::string& Fname);
  const std::string& value_string(const std::string& Keyword) const;
  std::map<std::string, std::string> key_to_value;
  GEOCAL_SERIALIZABLE();
};

/****************************************************************/ /**
  Small adapter that lets you refer to a table by column name. The
  convention is that the table "FOO" has a config entry of FOO.columns
  giving the column names, and FOO.table giving the actual values. We 
  look of a value by doing "value<Type>(index, column_name)".
*******************************************************************/

class MspiConfigTable : public Printable<MspiConfigTable> {
public:
  MspiConfigTable(const MspiConfigFile& Config, const std::string& Table_name);
  virtual void print(std::ostream& Os) const { Os << "MspiConfigTable"; }
  int number_row() const { return data.rows(); }
  bool has_column(const std::string& Column) const
  {
    return column_to_index_.contains(Column);
  }
  template<class T> T value(int Index, const std::string& Column) const;
  template<class T> std::vector<T> value_column(const std::string& Column) const
  {
    std::vector<T> res;
    for(int i = 0; i < number_row(); ++i)
      res.push_back(value<T>(i, Column));
    return res;
  }
private:
  std::map<std::string, int> column_to_index_;
  int column_to_index(const std::string& Column) const
  {
    if(!has_column(Column))
      throw Exception(Column + " is not found in table");
    return column_to_index_.find(Column)->second;
  }
  blitz::Array<std::string, 2> data;
  MspiConfigTable() = default;
  GEOCAL_SERIALIZABLE();
};

/****************************************************************/ /**
  C++ doesn't allow function partial specialization. We introduce a 
  class as a way around this, since we can do partial specialization
  on a class.
*******************************************************************/

template<class T> class MspiConfigFilePartialHelper {
public:
  T parse_string(const std::string& S) const
  {
    // Default: the whole string as a number (or the string itself)
    return string_to<T>(S);
  }
};

//-----------------------------------------------------------------------
/// Return value for given keyword
//-----------------------------------------------------------------------

template<class T>
inline T MspiConfigFile::value(const std::string& Keyword) const
{
  try {
    // Forward to helper class
    return MspiConfigFilePartialHelper<T>().parse_string(value_string(Keyword));
  } catch(std::exception& eoriginal) {
    Exception e;
    e << "Error occurred while trying to parse a keyword in MspiConfigFile.\n"
      << "  Keyword: " << Keyword << "\n"
      << "  Error:\n"
      << eoriginal.what() << "\n";
    throw e;
  }
}

//-----------------------------------------------------------------------
/// Return value for index and column
//-----------------------------------------------------------------------

template<class T>
inline T MspiConfigTable::value(int Index, const std::string& Column) const
{
  try {
    range_check(Index, 0, number_row());
    // Forward to helper class
    return MspiConfigFilePartialHelper<T>().parse_string(
        data(Index, column_to_index(Column)));
  } catch(std::exception& eoriginal) {
    Exception e;
    e << "Error occurred while trying to parse a table in MspiConfigTable.\n"
      << "  Index:  " << Index << "\n"
      << "  Column: " << Column << "\n"
      << "  Error:\n"
      << eoriginal.what() << "\n";
    throw e;
  }
}

//-----------------------------------------------------------------------
/// Specialization for bool.
//-----------------------------------------------------------------------

template<> class MspiConfigFilePartialHelper<bool> {
public:
  bool parse_string(const std::string& S) const
  {
    std::string scopy(S);
    boost::to_lower(scopy);
    if(scopy == "t" || scopy == "true" || scopy == ".true." || scopy == "1")
      return true;
    if(scopy == "f" || scopy == "false" || scopy == ".false." || scopy == "0")
      return false;
    throw Exception("Can't convert to boolean.");
  }
};

//-----------------------------------------------------------------------
/// Specialization for signed long long.
//-----------------------------------------------------------------------

template<> class MspiConfigFilePartialHelper<signed long long> {
public:
  signed long long parse_string(const std::string& S) const
  {
    return parse_long_long(S.c_str());
  }
};

//-----------------------------------------------------------------------
/// Specialization for vectors.
//-----------------------------------------------------------------------

template<class T> class MspiConfigFilePartialHelper<std::vector<T>> {
public:
  std::vector<T> parse_string(const std::string& S) const
  {
    std::vector<T> res;
    static const std::regex sep("\\s+");
    std::sregex_token_iterator i(S.begin(), S.end(), sep, -1);
    std::sregex_token_iterator iend;
    if(i == iend || *i == "") // Handle special case of an empty list
      return res;
    for(; i != iend; ++i)
      res.push_back(MspiConfigFilePartialHelper<T>().parse_string(*i));
    return res;
  }
};

//-----------------------------------------------------------------------
/// Specialization for blitz Array.
//-----------------------------------------------------------------------

template<class T> class MspiConfigFilePartialHelper<blitz::Array<T, 1>> {
public:
  blitz::Array<T, 1> parse_string(const std::string& S) const
  {
    static const std::regex sep("\\s+");
    std::sregex_token_iterator i(S.begin(), S.end(), sep, -1);
    std::sregex_token_iterator iend;
    blitz::Array<T, 1> res(static_cast<int>(std::distance(i, iend)));
    if(i == iend || *i == "") // Handle special case of an empty list
      return res;
    typename blitz::Array<T, 1>::iterator rit = res.begin();
    for(; i != iend; ++i, ++rit)
      *rit = MspiConfigFilePartialHelper<T>().parse_string(*i);
    return res;
  }
};

//-----------------------------------------------------------------------
/// Specialization for vectors of vectors.
//-----------------------------------------------------------------------

template<class T>
class MspiConfigFilePartialHelper<std::vector<std::vector<T>>> {
public:
  std::vector<std::vector<T>> parse_string(const std::string& S) const
  {
    std::vector<std::vector<T>> res;
    static const std::regex sep("\\n+\\s*");
    std::sregex_token_iterator i(S.begin(), S.end(), sep, -1);
    std::sregex_token_iterator iend;
    if(i == iend || *i == "") // Handle special case of an empty list
      return res;
    for(; i != iend; ++i) {
      std::vector<T> ln =
          MspiConfigFilePartialHelper<std::vector<T>>().parse_string(*i);
      // If ln is empty, don't add it. This allows for things like
      // comment lines in the middle of an array.
      if(!ln.empty())
        res.push_back(ln);
    }
    return res;
  }
};

//-----------------------------------------------------------------------
/// Specialization for 2d blitz Array
//-----------------------------------------------------------------------

template<class T> class MspiConfigFilePartialHelper<blitz::Array<T, 2>> {
public:
  blitz::Array<T, 2> parse_string(const std::string& S) const
  {
    // Leverage off of vector of vectors. This lets us defer the check
    // on every line being the same size.
    std::vector<std::vector<T>> v =
        MspiConfigFilePartialHelper<std::vector<std::vector<T>>>().parse_string(
            S);
    int nrow = static_cast<int>(v.size());
    if(nrow == 0)
      throw Exception("Zero sized array isn't support by blitz");
    int ncol = static_cast<int>(v[0].size());
    blitz::Array<T, 2> res(nrow, ncol);
    for(int i = 0; i < res.rows(); ++i) {
      if(static_cast<int>(v[static_cast<std::size_t>(i)].size()) != res.cols())
        throw Exception("Uneven size array isn't support by blitz");
      for(int j = 0; j < res.cols(); ++j)
        res(i, j) = v[static_cast<std::size_t>(i)][static_cast<std::size_t>(j)];
    }
    return res;
  }
};

}

GEOCAL_EXPORT_KEY(MspiConfigFile);
GEOCAL_EXPORT_KEY(MspiConfigTable);
