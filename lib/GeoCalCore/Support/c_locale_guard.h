#ifndef C_LOCALE_GUARD_H
#define C_LOCALE_GUARD_H
#include <clocale>
#include <locale.h> // NOLINT(modernize-deprecated-headers): newlocale, uselocale (POSIX)
#ifdef __APPLE__
#include <xlocale.h>
#endif

namespace GeoCal {

/****************************************************************/ /**
  Switch the calling thread to the "C" locale while this object
  exists, then back to the locale it had.

  For calls into C libraries that format or parse numbers with the
  process's locale, where the file format fixes the decimal point. A
  VICAR label always writes 1.5 as "1.5": under a decimal comma
  locale (a python script's locale.setlocale, a GUI toolkit) the VICAR
  library wrote "1,5", which no reader takes as a real number (Phase 10
  finding 11). uselocale changes only this thread, so other threads
  keep their locale.
*******************************************************************/

class CLocaleGuard {
public:
  CLocaleGuard() : old_(uselocale(c_locale())) {}
  ~CLocaleGuard() { uselocale(old_); }
  CLocaleGuard(const CLocaleGuard&) = delete;
  CLocaleGuard& operator=(const CLocaleGuard&) = delete;
  CLocaleGuard(CLocaleGuard&&) = delete;
  CLocaleGuard& operator=(CLocaleGuard&&) = delete;
private:
  // Made once and kept for the life of the process.
  static locale_t c_locale()
  {
    static const locale_t c = newlocale(LC_ALL_MASK, "C", nullptr);
    return c;
  }
  locale_t old_;
};

} // namespace GeoCal
#endif
