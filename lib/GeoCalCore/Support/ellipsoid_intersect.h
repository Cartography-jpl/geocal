#ifndef ELLIPSOID_INTERSECT_H
#define ELLIPSOID_INTERSECT_H
#include "geocal_exception.h"
#include <array>
#include <cmath>
#include <string>

namespace GeoCal {

//-----------------------------------------------------------------------
/// The point where the ray from Position along Look meets the ellipsoid
/// with equatorial radius Aph and polar radius Bph (both centered on
/// the origin; Position, Look and the result in the same Cartesian
/// frame). This is the calculation of every
/// reference_surface_intersect_approximate.
///
/// Throws ConvergenceFailure if the ray misses the ellipsoid, or if
/// Position is outside the ellipsoid and Look points away from it (the
/// only intersection is then behind Position). A Position inside the
/// ellipsoid always has an intersection; the one returned is behind
/// Position, as before: Dem::intersect asks for the surface at a
/// maximum height an aircraft can be below, and uses only the distance
/// to it (Phase 10 finding 9).
///
/// Name is the caller, for the error message.
//-----------------------------------------------------------------------

inline std::array<double, 3>
ellipsoid_intersect(const std::array<double, 3>& Position,
                    const std::array<double, 3>& Look, double Aph, double Bph,
                    const std::string& Name)
{
  std::array<double, 3> dirci{Look[0] / Aph, Look[1] / Aph, Look[2] / Bph};
  double t = std::sqrt(dirci[0] * dirci[0] + dirci[1] * dirci[1] +
                       dirci[2] * dirci[2]);
  for(double& v : dirci)
    v /= t;
  std::array<double, 3> pci{Position[0] / Aph, Position[1] / Aph,
                            Position[2] / Bph};
  double ddotp = dirci[0] * pci[0] + dirci[1] * pci[1] + dirci[2] * pci[2];
  double pp = pci[0] * pci[0] + pci[1] * pci[1] + pci[2] * pci[2];
  double disc = ddotp * ddotp + (1 - pp);
  // !(disc >= 0) is also true for NaN.
  if(!(disc >= 0))
    throw ConvergenceFailure(
        Name + "::reference_surface_intersect_approximate failed to find a "
               "solution, often this is cause from a look vector that doesn't "
               "intersect the surface");
  double dl = -ddotp - std::sqrt(disc);
  if(pp > 1 && dl < 0)
    throw ConvergenceFailure(
        Name + "::reference_surface_intersect_approximate: the look vector "
               "points away from the surface, so it doesn't intersect it");
  return {(pci[0] + dirci[0] * dl) * Aph, (pci[1] + dirci[1] * dl) * Aph,
          (pci[2] + dirci[2] * dl) * Bph};
}

} // namespace GeoCal
#endif
