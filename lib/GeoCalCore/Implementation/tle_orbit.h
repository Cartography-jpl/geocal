#pragma once
#include "orbit.h"
#include <utility>
#include <array>
#include <atomic>

namespace GeoCal {
/****************************************************************/ /**
   This is an orbit that does the calculation based on a two-line
   element set (TLE, see
   https://en.wikipedia.org/wiki/Two-line_element_set).

   You can get TLE for a particular satellite and time from 
   https://www.space-track.org.

  Thread safety: the const functions can be called from several threads.
  The SPICE calls (including ev2lin_) are serialized by
  SpiceHelper::spice_lock(), so they run one at a time, and the elements
  are read once, under that lock, the first time they're needed.
*******************************************************************/
class TleOrbit : public Orbit {
public:
  GEOCAL_THREAD_SAFE(TleOrbit)
  //-----------------------------------------------------------------------
  /// Constructor. The TLE should be in the standard two-line element
  /// set format (see
  /// https://en.wikipedia.org/wiki/Two-line_element_set).
  //-----------------------------------------------------------------------

  explicit TleOrbit(std::string Tle) : tle_(std::move(Tle)) {}
  std::shared_ptr<OrbitData> orbit_data(Time T) const override;
  std::shared_ptr<OrbitData>
  orbit_data(const TimeWithDerivative& T) const override
  {
    // The time derivative of the position from the velocity (we
    // have no derivatives of our own)
    return orbit_data_time_derivative_from_velocity(T);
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
  mutable std::atomic<bool> elem_filled_in{false};
  mutable std::array<double, 10> elems{};
  mutable Time epoch_;
  void fill_in_elems() const;
  TleOrbit() = default;
  GEOCAL_SERIALIZABLE();
};
}

GEOCAL_EXPORT_KEY(TleOrbit);
