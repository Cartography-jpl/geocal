#pragma once
#include "orbit.h"
#include <utility>
#include <array>

namespace GeoCal {
/****************************************************************/ /**
   This is an orbit that does the calculation based on a two-line
   element set (TLE, see
   https://en.wikipedia.org/wiki/Two-line_element_set).

   You can get TLE for a particular satellite and time from 
   https://www.space-track.org.

  Thread safety: not thread safe: this calls SPICE, which isn't (see
  SpiceHelper), and the const functions read the elements the first time
  they're needed and keep them in mutable members without a lock.
*******************************************************************/
class TleOrbit : public Orbit {
public:
  //-----------------------------------------------------------------------
  /// Constructor. The TLE should be in the standard two-line element
  /// set format (see
  /// https://en.wikipedia.org/wiki/Two-line_element_set).
  //-----------------------------------------------------------------------

  explicit TleOrbit(std::string Tle)
    : tle_(std::move(Tle)), elem_filled_in(false)
  {
  }
  std::shared_ptr<OrbitData> orbit_data(Time T) const override;
  std::shared_ptr<OrbitData>
  orbit_data(const TimeWithDerivative& T) const override
  {
    // Right now don't handle derivatives. We can revisit this if
    // this becomes an issue.
    return orbit_data(T.value());
  }
  void print(std::ostream& Os) const override;

  //-----------------------------------------------------------------------
  /// The TLE that this orbit is using.
  //-----------------------------------------------------------------------

  const std::string& tle() const { return tle_; }

  //-----------------------------------------------------------------------
  /// The epoch for the TLE
  //-----------------------------------------------------------------------

  const Time& epoch() const
  {
    fill_in_elems();
    return epoch_;
  }

  int revolution_number_at_epoch() const;
private:
  static const std::array<double, 8> geophs;
  std::string tle_;
  mutable bool elem_filled_in;
  mutable std::array<double, 10> elems{};
  mutable Time epoch_;
  void fill_in_elems() const;
  TleOrbit() : elem_filled_in(false) {}
  GEOCAL_SERIALIZABLE();
};
}

GEOCAL_EXPORT_KEY(TleOrbit);
