#include "mspi_config_file.h"
#include "ifstream_cs.h"
#include <cctype>
#include <sstream>
#include <iterator>
#include <set>
#include <filesystem>
#include "geocal_serialize_support.h"

using namespace GeoCal;

// Break the text of a MSPI config file into (key, value) pairs. Each
// entry is "value : key", the key alone at the end of a line; the value
// starts at the beginning of a line and may span lines, but contains no
// ':', except inside a quoted part at its start ("a:b" ... : key). This
// matches what the regular expression
//   ^((?:".*")?(?:[^:]|\n)*):\s*([[:word:]\-\.]+)\s*$
// found with Boost's defaults ('.' matches a newline, ^ and $ match at
// line breaks), written out by hand: std::regex has no such defaults, and
// libstdc++'s matcher recurses once per character, so a long value
// overflows the stack.
namespace {
bool is_space(char c)
{
  return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\f' ||
         c == '\v';
}
bool is_key_char(char c)
{
  return std::isalnum(static_cast<unsigned char>(c)) || c == '_' || c == '-' ||
         c == '.';
}
} // namespace
// Line boundaries as Boost.Regex has them: '\n', '\r' and '\f' separate
// lines, except that there is no boundary between the '\r' and '\n' of
// "\r\n". ^ matches at a line start, $ at a line end.
namespace {
bool is_sep(char c)
{
  return c == '\n' || c == '\r' || c == '\f';
}
bool is_line_start(const std::string& S, std::size_t P)
{
  if(P == 0)
    return true;
  if(!is_sep(S[P - 1]))
    return false;
  return !(S[P - 1] == '\r' && P < S.size() && S[P] == '\n');
}
bool is_line_end(const std::string& S, std::size_t P)
{
  if(P == S.size())
    return true;
  if(!is_sep(S[P]))
    return false;
  return !(S[P] == '\n' && P > 0 && S[P - 1] == '\r');
}
} // namespace
// Match ":\s*key\s*$" with the ':' at Colon. On success set Key and End
// (where the match ends: the last line end in the trailing white space,
// as the greedy \s* followed by $ does).
namespace {
bool match_tail(const std::string& S, std::size_t Colon, std::string& Key,
                std::size_t& End)
{
  std::size_t n = S.size();
  std::size_t p = Colon + 1;
  while(p < n && is_space(S[p]))
    ++p;
  std::size_t kb = p;
  while(p < n && is_key_char(S[p]))
    ++p;
  if(p == kb)
    return false;
  std::size_t ke = p;
  while(p < n && is_space(S[p]))
    ++p;
  for(std::size_t e = p + 1; e-- > ke;)
    if(is_line_end(S, e)) {
      End = e;
      Key = S.substr(kb, ke - kb);
      return true;
    }
  return false;
}
} // namespace
std::vector<std::pair<std::string, std::string>> scan(const std::string& S)
{
  std::vector<std::pair<std::string, std::string>> res;
  std::size_t n = S.size();
  for(std::size_t p = 0; p < n; ++p) {
    if(!is_line_start(S, p))
      continue;
    std::string key;
    std::size_t end = 0;
    std::size_t vend = std::string::npos;
    // With the quoted part: the last '"' first (greedy), then earlier ones.
    if(S[p] == '"') {
      for(std::size_t q = S.rfind('"'); q != std::string::npos && q > p;
          q = S.rfind('"', q - 1)) {
        std::size_t c = S.find(':', q + 1);
        if(c != std::string::npos && match_tail(S, c, key, end)) {
          vend = c;
          break;
        }
      }
    }
    // Without it.
    if(vend == std::string::npos) {
      std::size_t c = S.find(':', p);
      if(c != std::string::npos && match_tail(S, c, key, end))
        vend = c;
    }
    if(vend == std::string::npos)
      continue;
    res.emplace_back(key, S.substr(p, vend - p));
    // The match is never empty (the key has at least one character), so
    // the search moves on. The loop's ++p is undone, so a line start at
    // end itself is tried.
    p = end - 1;
  }
  return res;
}

#ifdef GEOCAL_HAVE_BOOST_SERIALIZATION
template<class Archive>
void MspiConfigFile::serialize(Archive& ar,
                               [[maybe_unused]] const unsigned int version)
{
  GEOCAL_GENERIC_BASE(MspiConfigFile);
  ar& GEOCAL_NVP(key_to_value);
}

template<class Archive>
void MspiConfigTable::serialize(Archive& ar,
                                [[maybe_unused]] const unsigned int version)
{
  GEOCAL_GENERIC_BASE(MspiConfigTable);
  ar& GEOCAL_NVP_(column_to_index) & GEOCAL_NVP(data);
}

GEOCAL_IMPLEMENT(MspiConfigFile);
GEOCAL_IMPLEMENT(MspiConfigTable);
#endif

//-----------------------------------------------------------------------
/// Read the given configuration file. See the class comments for the
/// details of the format of this string.
//-----------------------------------------------------------------------

MspiConfigFile::MspiConfigFile(const std::string& Fname)
{
  add_file(Fname);
}

//-----------------------------------------------------------------------
/// Add a file, replacing any keywords already in this class from
/// earlier files.
//-----------------------------------------------------------------------

void MspiConfigFile::add_file(const std::string& Fname)
{
  std::map<std::string, std::string> key_to_value_new =
      add_file_skip_base_version(Fname);
  if(key_to_value_new.contains("base_version")) {
    std::filesystem::path p(Fname);
    p = p.parent_path();
    p /= key_to_value_new["base_version"];
    add_file(p.string());
  }
  using itype = std::map<std::string, std::string>::value_type;
  for(const itype& i : key_to_value_new)
    key_to_value[i.first] = i.second;
  if(!key_to_value.contains("__file_list"))
    key_to_value["__file_list"] = Fname;
  else
    key_to_value["__file_list"] = key_to_value["__file_list"] + ", " + Fname;
}

//-----------------------------------------------------------------------
/// Add a file, replacing any keywords already in this class from
/// earlier files. Skips the base version logic.
//-----------------------------------------------------------------------

std::map<std::string, std::string>
MspiConfigFile::add_file_skip_base_version(const std::string& Fname)
{
  // We use this to look for duplicates.
  std::set<std::string> new_key;
  std::map<std::string, std::string> key_to_value_new;

  // Read in the whole file. We could do this line by line, but these
  // files tend to be short and it is easier just to read
  // everything. IfstreamCs strips off all the comments, so we don't
  // need to worry about them.

  IfstreamCs in(Fname);
  if(!in.good())
    throw Exception("Trouble reading file " + Fname);
  // Read through the stream buffer directly, so a read error reaches us
  // as an exception. (Bug hunt finding 85: "buf << in.rdbuf()" catches
  // the error and sets failbit on buf, not in, so a file whose read
  // failed gave an empty configuration, and its values were taken as
  // 0.)
  std::string s;
  try {
    s.assign(std::istreambuf_iterator<char>(in),
             std::istreambuf_iterator<char>());
  } catch(const std::exception& e) {
    throw Exception("Trouble reading file " + Fname + ": " + e.what());
  }
  if(in.bad())
    throw Exception("Trouble reading file " + Fname);

  // Now break up into keyword/value pairs
  for(auto& kv : scan(s)) {
    std::string key = kv.first;
    std::string val = kv.second;
    boost::trim(val);
    // Strip of leading and trailing '"' if this is in the string.
    if(val[0] == '"' && val[val.length() - 1] == '"')
      val = val.substr(1, val.length() - 2);
    // Check to see if this is a duplicate. By convention, this is
    // treated as an error.
    if(new_key.contains(key)) {
      Exception e;
      e << "Duplicate key '" << key << "' found in file '" << Fname << "'";
      throw e;
    }
    new_key.insert(key);
    key_to_value_new[key] = val;
  }
  return key_to_value_new;
}

//-----------------------------------------------------------------------
/// Create a MspiConfigTable for the given table name in the given file.
//-----------------------------------------------------------------------

MspiConfigTable::MspiConfigTable(const MspiConfigFile& Config,
                                 const std::string& Table_name)
  : data(Config.value<blitz::Array<std::string, 2>>(Table_name + ".table"))
{
  std::vector<std::string> column_name =
      Config.value<std::vector<std::string>>(Table_name + ".columns");
  int index = 0;
  for(const std::string& cname : column_name)
    column_to_index_[cname] = index++;
}

//-----------------------------------------------------------------------
/// Find the given keyword, and return string associated with it.
//-----------------------------------------------------------------------

const std::string&
MspiConfigFile::value_string(const std::string& Keyword) const
{
  if(!have_key(Keyword)) {
    Exception e;
    e << "The keyword \"" << Keyword
      << "\" is not found in the MspiConfigFile\n";
    if(!key_to_value.contains("__file_list"))
      e << "No File\n";
    else
      e << "From File(s): " << key_to_value.find("__file_list")->second;
    throw e;
  }
  return key_to_value.find(Keyword)->second;
}

void MspiConfigFile::print(std::ostream& Os) const
{
  Os << "MspiConfigFile";
}
