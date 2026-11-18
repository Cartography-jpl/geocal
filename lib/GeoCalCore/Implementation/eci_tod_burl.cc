#include "eci_tod_burl.h"
#include "ecr.h"
#include "wgs84_constant.h"
#include "geocal_matrix.h"
#include "geocal_serialize_support.h"
#include "geocal_build_config.h"
#ifdef HAVE_CARTO
extern "C" {
#include "carto/eos_coords.h"
}
#endif

using namespace GeoCal;

#ifdef GEOCAL_HAVE_BOOST_SERIALIZATION
template<class Archive>
void EciTodBurl::serialize(Archive& ar,
                           [[maybe_unused]] const unsigned int version)
{
  ar& GEOCAL_BASE_OBJECT_NVP(CartesianInertial);
}

GEOCAL_IMPLEMENT(EciTodBurl);
#endif

double EciTodBurl::delta_ut1 = 0;

//-----------------------------------------------------------------------
/// Convert to CartesianFixed.
//-----------------------------------------------------------------------

std::shared_ptr<CartesianFixed> EciTodBurl::convert_to_cf(const Time& T) const
{
  std::shared_ptr<CartesianFixed> res(new Ecr);
  mul(ci_to_cf(T), position, res->position);
  return res;
}

//-----------------------------------------------------------------------
/// Matrix to convert EciTodBurl to Ecr. The transpose of this will convert
/// Ecr to EciTodBurl.
//-----------------------------------------------------------------------

Matrix<double, 3> EciTodBurl::ci_to_cf(const Time& T) const
{
#ifdef HAVE_CARTO
  std::array<double, 9> ci_to_j2000{};
  Matrix<double, 3> res{};
  static_assert(sizeof(res) == 9 * sizeof(double));
  eos_coords(T.et(), T.acs() + delta_ut1, ci_to_j2000.data(),
             res.data()->data());
  return res;
#else
  throw Exception("Need to compile with carto library to use EciTodBurl");
#endif
}

//-----------------------------------------------------------------------
/// Matrix to convert EciTodBurl to Ecr. The transpose of this will convert
/// Ecr to EciTodBurl.
//-----------------------------------------------------------------------

Matrix<double, 6> EciTodBurl::ci_to_cf_with_vel(const Time& T) const
{
  // Mike burl doesn't actually implement this. But we can get the
  // motion of the earth from spice, and then use the rotation matrix
  // from Mike Burl.
  Matrix<double, 6> res{};
  Matrix<double, 3> m = ci_to_cf(T);
  for(std::size_t i = 0; i < 3; ++i)
    for(std::size_t j = 0; j < 3; ++j) {
      res[i][j] = m[i][j];
      res[i + 3][j + 3] = m[i][j];
    }
  Eci e(1, 2, 3);
  Matrix<double, 6> m2 = e.ci_to_cf_with_vel(T);
  for(std::size_t i = 3; i < 6; ++i)
    for(std::size_t j = 0; j < 3; ++j)
      res[i][j] = m2[i][j];
  return res;
}

//-----------------------------------------------------------------------
/// Print to given stream.
//-----------------------------------------------------------------------

void EciTodBurl::print(std::ostream& Os) const
{
  Os << "EciTodBurl: (" << position[0] << " m, " << position[1] << " m, "
     << position[2] << " m)";
}

//-----------------------------------------------------------------------
/// Find the intersection with the surface at the given height
/// starting at this point and looking in the given direction. The
/// intersection is done in an approximate but quicker manner.
///
/// We find the intersection with the ellipsoid that has the given
/// height added to the equatorial and polar axis. This is not the
/// same as the figure with a height h above the ellipsoid (which
/// isn't an ellipsoid), but for many purposes this is close enough.
//-----------------------------------------------------------------------

std::shared_ptr<CartesianInertial>
EciTodBurl::reference_surface_intersect_approximate(
    const CartesianInertialLookVector& Cl,
    double Height_reference_surface) const
{
  double aph = Constant::wgs84_a + Height_reference_surface;
  double bph = Constant::wgs84_b + Height_reference_surface;
  std::array<double, 3> dirci{};
  dirci[0] = Cl.look_vector[0] / aph;
  dirci[1] = Cl.look_vector[1] / aph;
  dirci[2] = Cl.look_vector[2] / bph;
  double t = norm(dirci);
  dirci[0] /= t;
  dirci[1] /= t;
  dirci[2] /= t;
  std::array<double, 3> pci{};
  pci[0] = position[0] / aph;
  pci[1] = position[1] / aph;
  pci[2] = position[2] / bph;
  double ddotp = dot(dirci, pci);
  double dl = -ddotp - sqrt(ddotp * ddotp + (1 - dot(pci, pci)));
  std::array<double, 3> res{};
  res[0] = (pci[0] + dirci[0] * dl) * aph;
  res[1] = (pci[1] + dirci[1] * dl) * aph;
  res[2] = (pci[2] + dirci[2] * dl) * bph;
  return create(res);
}
