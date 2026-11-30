#pragma once
#include "orbit.h"

namespace GeoCal {
/****************************************************************/ /**
  This combines multiple orbits into one virtual orbit.

  When several orbits contain a time, the one with the earliest
  min_time is used (of two with the same min_time, the one with the
  earlier max_time).

  Thread safety: the const functions can be called from several threads
  at once if the orbits in the list allow it. add_orbit isn't thread
  safe.
*******************************************************************/

class CombineOrbit : public GeoCal::Orbit, public Observer<Orbit> {
public:
  GEOCAL_THREAD_SAFE(CombineOrbit)
  void
  thread_safety_members(std::vector<const GenericObject*>& Res) const override
  {
    Orbit::thread_safety_members(Res);
    for(const auto& o : orb_list_)
      thread_safety_add(Res, o);
  }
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

  void add_orbit(const std::shared_ptr<GeoCal::Orbit>& orb);

  //-------------------------------------------------------------------------
  /// List of orbits
  //-------------------------------------------------------------------------

  const std::vector<std::shared_ptr<GeoCal::Orbit>>& orbit_list() const
  {
    return orb_list_;
  }

  std::shared_ptr<GeoCal::OrbitData> orbit_data(GeoCal::Time T) const override;
  std::shared_ptr<GeoCal::OrbitData>
  orbit_data(const GeoCal::TimeWithDerivative& T) const override;
  void print(std::ostream& Os) const override;

  //-------------------------------------------------------------------------
  /// One of our orbits changed: tell our observers.
  //-------------------------------------------------------------------------

  void notify_update(const Orbit& UNUSED(Orb)) override { notify_update(); }
protected:
  using Orbit::notify_update;
private:
  std::vector<std::shared_ptr<Orbit>> orb_list_;

  void sort_orbit_list();

  GEOCAL_SERIALIZABLE();
};
}

GEOCAL_EXPORT_KEY(CombineOrbit);
