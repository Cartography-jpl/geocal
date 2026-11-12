#include "ifstream_cs.h"
#include <boost/iostreams/filter/aggregate.hpp>
#include <boost/iostreams/filter/gzip.hpp>

using namespace GeoCal;

namespace GeoCal::IfstreamCsDetail {
//-----------------------------------------------------------------------
/// Filter that removes everything from Comment_start to the end of the
/// line (the line break itself is kept). A line ends at '\n', '\r' or
/// '\f'. This is what boost::iostreams::regex_filter did before with the
/// regular expression Comment_start + ".*" and match_not_dot_newline,
/// except that Comment_start is now plain text rather than a regular
/// expression (geocal only uses "#" and ";"). We don't use Boost.Regex:
/// see RELEASE_NOTES_2.0.md.
//-----------------------------------------------------------------------

class CommentFilter : public boost::iostreams::aggregate_filter<char> {
public:
  explicit CommentFilter(const std::string& Comment_start)
    : comment_start(Comment_start)
  {
  }
private:
  void do_filter(const vector_type& Src, vector_type& Dest) override
  {
    std::string s(Src.begin(), Src.end());
    std::size_t p = 0;
    while(p < s.size()) {
      std::size_t c =
          comment_start.empty() ? std::string::npos : s.find(comment_start, p);
      if(c == std::string::npos) {
        Dest.insert(Dest.end(), s.begin() + static_cast<std::ptrdiff_t>(p),
                    s.end());
        break;
      }
      Dest.insert(Dest.end(), s.begin() + static_cast<std::ptrdiff_t>(p),
                  s.begin() + static_cast<std::ptrdiff_t>(c));
      p = s.find_first_of("\n\r\f", c);
      if(p == std::string::npos)
        break;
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
                       const std::string& Comment_char)
  : FilteringIstream(Fname)
{
  sb.push(IfstreamCsDetail::CommentFilter(Comment_char));
  const std::string gz = ".gz";
  if(Fname.size() >= gz.size() &&
     Fname.compare(Fname.size() - gz.size(), gz.size(), gz) == 0)
    sb.push(boost::iostreams::gzip_decompressor());
  sb.push(f);
  // Set initial state to whatever underlying file has
  setstate(f.rdstate());
}
