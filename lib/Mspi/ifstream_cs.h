#pragma once
#include "filtering_fstream.h"

namespace GeoCal {
/****************************************************************/ /**
   It can be convenient to allow comments in a text data file that are
   ignored by the program reading it. This class supports that, by
   reading files as a normal ifstream, except comment beginning with
   "#" (or another specified character) are stripped out to the end of
   the line. A comment character inside a double quoted part of a line
   ("band #1") is kept as text; a line end closes an unclosed quote.

   We also handle automatic decompression. If the file ends with
   ".gz", then we gunzip the file.
*******************************************************************/

class IfstreamCs : public FilteringIstream {
public:
  explicit IfstreamCs(const std::string& Fname,
                      const std::string& Comment_start = "#");
};
}
