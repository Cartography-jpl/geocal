#include "ifstream_cs.h"
#include <boost/iostreams/filter/aggregate.hpp>
#include <boost/iostreams/filter/gzip.hpp>
#include <utility>

using namespace GeoCal;

namespace GeoCal::IfstreamCsDetail {
//-----------------------------------------------------------------------
/// Filter that removes everything from Comment_start to the end of the
/// line (the line break itself is kept). A line ends at a newline,
/// carriage return or form feed ('\\n', '\\r' or '\\f'). This is
/// what boost::iostreams::regex_filter did before with the regular
/// expression Comment_start + ".*" and match_not_dot_newline,
/// except that Comment_start is now plain text rather than a regular
/// expression (geocal only uses "#" and ";"). We don't use Boost.Regex:
/// see RELEASE_NOTES_2.0.md.
///
/// Comment_start inside a double quoted part of a line ("band #1") is
/// text, not a comment (bug hunt finding 185: the value lost everything
/// from the '#'). A quote is closed by the next '"' on the same line;
/// a line end closes an unclosed quote.
//-----------------------------------------------------------------------

class CommentFilter : public boost::iostreams::aggregate_filter<char> {
public:
  explicit CommentFilter(std::string Comment_start)
    : comment_start(std::move(Comment_start))
  {
  }
private:
  void do_filter(const vector_type& Src, vector_type& Dest) override
  {
    std::string s(Src.begin(), Src.end());
    bool in_quote = false;
    std::size_t p = 0;
    while(p < s.size()) {
      char c = s[p];
      if(c == '\n' || c == '\r' || c == '\f')
        in_quote = false;
      else if(c == '"')
        in_quote = !in_quote;
      else if(!in_quote && !comment_start.empty() &&
              s.compare(p, comment_start.size(), comment_start) == 0) {
        // Skip to the end of the line, keeping the line break
        p = s.find_first_of("\n\r\f", p);
        if(p == std::string::npos)
          break;
        continue;
      }
      Dest.push_back(c);
      ++p;
    }
  }
  std::string comment_start;
};
} // namespace GeoCal::IfstreamCsDetail

//-----------------------------------------------------------------------
/// Open file to read, decompressing if necessary and filtering
/// comments.
//-----------------------------------------------------------------------

IfstreamCs::IfstreamCs(const std::string& Fname,
                       const std::string& Comment_start)
  : FilteringIstream(Fname)
{
  sb.push(IfstreamCsDetail::CommentFilter(Comment_start));
  if(Fname.ends_with(".gz"))
    sb.push(boost::iostreams::gzip_decompressor());
  sb.push(f);
  // Set initial state to whatever underlying file has
  setstate(f.rdstate());
}
