#pragma once
#include "orbit.h"
#include <atomic>

namespace GeoCal {
/****************************************************************/ /**
  This is a class that handles correcting an orbit. This handles the
  common behavior for having an independent position and attitude
  correction, derived classes need to supply the actual corrections 
  to use.

  Thread safety: the const functions can be called from several threads
  at once if the uncorrected orbit and the derived class allow it.
  (Whether the uncorrected orbit uses CartesianFixed is found the first
  time it's needed and kept in an atomic.) Changing the parameters
  isn't thread safe.

  We observe the uncorrected orbit, and pass its changes on to our own
  observers (an image ground connection on us follows a change of the
  orbit under us).
*******************************************************************/
class OrbitCorrection : public Orbit, public Observer<Orbit> {
public:
  void
  thread_safety_members(std::vector<const GenericObject*>& Res) const override
  {
    Orbit::thread_safety_members(Res);
    thread_safety_add(Res, orb_uncorr);
  }
  //-----------------------------------------------------------------------
  /// The uncorrected orbit.
  //-----------------------------------------------------------------------
  std::shared_ptr<Orbit> orbit_uncorrected() const { return orb_uncorr; }

  std::shared_ptr<OrbitData> orbit_data(Time T) const override;
  std::shared_ptr<OrbitData>
  orbit_data(const TimeWithDerivative& T) const override;
  std::shared_ptr<CartesianInertial> position_ci(Time T) const override;
  std::array<AutoDerivative<double>, 3>
  position_ci_with_derivative(const TimeWithDerivative& T) const override;
  std::shared_ptr<CartesianFixed> position_cf(Time T) const override;
  std::array<AutoDerivative<double>, 3>
  position_cf_with_derivative(const TimeWithDerivative& T) const override;
  explicit OrbitCorrection(const std::shared_ptr<Orbit>& Orb_uncorr)
    : Orbit(Orb_uncorr->min_time(), Orb_uncorr->max_time()),
      orb_uncorr(Orb_uncorr)
  {
    orb_uncorr->add_observer(*this);
  }
  OrbitCorrection() = default;

  //-----------------------------------------------------------------------
  /// The uncorrected orbit changed: tell our observers.
  //-----------------------------------------------------------------------

  void notify_update(const Orbit& UNUSED(Orb)) override { notify_update(); }
  virtual std::array<AutoDerivative<double>, 3>
  pcorr_with_derivative(const TimeWithDerivative& Tm,
                        const CartesianFixed& Pos_uncorr) const = 0;
  virtual std::array<double, 3>
  pcorr(const Time& Tm, const CartesianFixed& Pos_uncorr) const = 0;
  virtual boost::math::quaternion<AutoDerivative<double>>
  acorr_with_derivative(const TimeWithDerivative& T) const = 0;
  virtual boost::math::quaternion<double> acorr(const Time& T) const = 0;
  bool pos_corr_is_cf() const;
protected:
  using Orbit::notify_update;
private:
  std::shared_ptr<Orbit> orb_uncorr;
  // pos_corr_is_cf(), found on first use: -1 until then, else 0 or 1.
  // Threads finding it at once all get the same value, so relaxed
  // atomics are enough.
  mutable std::atomic<signed char> pos_corr_is_cf_cache_{-1};
  GEOCAL_SERIALIZABLE();
};
}

GEOCAL_EXPORT_KEY(OrbitCorrection);
