#ifndef LOCALE_NUMBER_H
#define LOCALE_NUMBER_H
#include <cctype>
#include <charconv>
#include <cstring>
#include <string>

namespace GeoCal {
/****************************************************************//**
  Conversion between double and text that doesn't depend on the
  process's locale. atof, strtod and snprintf follow LC_NUMERIC, so
  under a locale with a decimal comma "1.5" reads as 1, and numbers
  are written with a comma. The numbers in VICAR labels, GDAL
  metadata and other files always use a decimal point.
*******************************************************************/

//-----------------------------------------------------------------------
/// Like strtod, but always with a decimal point: leading white space
/// and a "+" are skipped, 0 is returned if there is no number (with
/// End, if given, set to S).
//-----------------------------------------------------------------------

inline double c_strtod(const char* S, const char** End = 0)
{
  const char* p = S;
  while(std::isspace(static_cast<unsigned char>(*p)))
    ++p;
  // from_chars doesn't take a leading "+".
  if(*p == '+' && p[1] != '-')
    ++p;
  double res = 0;
  std::from_chars_result r = std::from_chars(p, p + std::strlen(p), res);
  if(r.ec == std::errc::invalid_argument) {
    if(End)
      *End = S;
    return 0;
  }
  if(End)
    *End = r.ptr;
  return res;
}

//-----------------------------------------------------------------------
/// Like atof, but always with a decimal point.
//-----------------------------------------------------------------------

inline double c_atof(const char* S) { return c_strtod(S); }

//-----------------------------------------------------------------------
/// Like snprintf's "%.<Precision>e" (Fmt 'e') or "%.<Precision>g"
/// (Fmt 'g'), but always with a decimal point.
//-----------------------------------------------------------------------

inline std::string c_format(double X, char Fmt, int Precision)
{
  char buf[64];
  std::to_chars_result r =
    std::to_chars(buf, buf + sizeof(buf), X,
		  (Fmt == 'e' ? std::chars_format::scientific :
		   std::chars_format::general), Precision);
  return std::string(buf, r.ptr);
}
}
#endif
