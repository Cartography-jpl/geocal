#pragma once
#include "ground_coordinate.h"

namespace GeoCal {
/****************************************************************/ /**
  Base class for a refraction correction.

  Thread safety: depends on the derived class (RefractionMsp isn't).
*******************************************************************/

class Refraction : public Printable<Refraction> {
public:
  Refraction() = default;

  //-----------------------------------------------------------------------
  /// Apply a refraction correction, taking a ground coordinate w/o
  /// refraction. We return the CartesianFixedLookVector including
  /// refraction.
  //-----------------------------------------------------------------------

  virtual CartesianFixedLookVector
  refraction_apply(const GroundCoordinate& Spacecraft_pos,
                   const GroundCoordinate& Gc_no_refraction) const = 0;

  //-----------------------------------------------------------------------
  /// Reverse of refraction_apply.
  //-----------------------------------------------------------------------

  virtual CartesianFixedLookVector
  refraction_reverse(const GroundCoordinate& Spacecraft_pos,
                     const GroundCoordinate& Gc_with_refraction) const = 0;

  //-----------------------------------------------------------------------
  /// Print to a stream.
  //-----------------------------------------------------------------------

  virtual void print(std::ostream& Os) const { Os << "Refraction\n"; }
private:
  GEOCAL_SERIALIZABLE();
};
}

GEOCAL_EXPORT_KEY(Refraction);
