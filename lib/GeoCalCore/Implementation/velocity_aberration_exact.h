#pragma once
#include "velocity_aberration.h"

namespace GeoCal {
/****************************************************************/ /**
  This does an exact velocity aberration correction, rather than
  the first order correction we do in QuaternionOrbitData. This
  matches what the MSP library does.

  Thread safety: marked thread safe (GEOCAL_THREAD_SAFE): the const functions
  can be called from several threads at once, if the objects it
  holds can (thread_safety() checks the whole object).
*******************************************************************/
class VelocityAberrationExact : public VelocityAberration {
public:
  GEOCAL_THREAD_SAFE(VelocityAberrationExact)
  VelocityAberrationExact() = default;

  CartesianFixedLookVector
  aberration_calc(const GroundCoordinate& Spacecraft_pos,
                  const GroundCoordinate& Gc_uncorrected,
                  const std::array<double, 3>& Velocity_cf,
                  bool Forward_calc = true) const;
  CartesianFixedLookVector velocity_aberration_apply(
      const GroundCoordinate& Spacecraft_pos,
      const GroundCoordinate& Gc_no_aberration,
      const std::array<double, 3>& Velocity_cf) const override
  {
    return aberration_calc(Spacecraft_pos, Gc_no_aberration, Velocity_cf, true);
  }
  CartesianFixedLookVector velocity_aberration_reverse(
      const GroundCoordinate& Spacecraft_pos,
      const GroundCoordinate& Gc_with_aberration,
      const std::array<double, 3>& Velocity_cf) const override
  {
    return aberration_calc(Spacecraft_pos, Gc_with_aberration, Velocity_cf,
                           false);
  }
  void print(std::ostream& Os) const override
  {
    Os << "VelocityAberrationExact\n";
  }
private:
  GEOCAL_SERIALIZABLE();
};
}

GEOCAL_EXPORT_KEY(VelocityAberrationExact);
