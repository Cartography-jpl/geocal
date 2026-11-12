#pragma once
#include "orbit.h"

namespace GeoCal {
/****************************************************************/ /**
  This combines multiple orbits into one virtual orbit.

  Thread safety: not thread safe, even through the const functions:
  orbit_data() caches the last orbit used in mutable members without a
  lock.
*******************************************************************/

class CombineOrbit : public GeoCal::Orbit {
public:
  //-------------------------------------------------------------------------
  /// Constructor.
  //-------------------------------------------------------------------------
  CombineOrbit() = default;

  //-------------------------------------------------------------------------
  /// Add an orbit to the list
  ///
  /// IMPORTANT: Each orbit may have at most one overlap at its min_time
  /// and at most one overlap at its max_time (up to 2 overlaps total).
  /// When multiple orbits contain a time, the orbit with earliest min_time
  /// is preferred. This function validates the overlap constraints
  /// and throws an exception if violated.
  //-------------------------------------------------------------------------

  void add_orbit(const boost::shared_ptr<GeoCal::Orbit>& orb);

  //-------------------------------------------------------------------------
  /// List of orbits
  //-------------------------------------------------------------------------

  const std::vector<boost::shared_ptr<GeoCal::Orbit>>& orbit_list() const
  {
    return orb_list_;
  }

  boost::shared_ptr<GeoCal::OrbitData>
  orbit_data(GeoCal::Time T) const override;
  boost::shared_ptr<GeoCal::OrbitData>
  orbit_data(const GeoCal::TimeWithDerivative& T) const override;
  void print(std::ostream& Os) const override;
private:
  std::vector<boost::shared_ptr<Orbit>> orb_list_;
  mutable int last_used_index_{-1}; ///< Cache last successful orbit index
  mutable boost::shared_ptr<Orbit>
      last_used_orbit_; ///< Cache pointer for temporal locality

  void sort_orbit_list();

  GEOCAL_SERIALIZABLE();
};
}

GEOCAL_EXPORT_KEY(CombineOrbit);
