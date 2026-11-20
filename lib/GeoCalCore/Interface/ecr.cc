// This is gcc specific, but turns on fast math for this class. This
// is important because the latlon function here is a bit of a
// bottleneck, and it math intensive
#define _FAST_MATH_
#include "ecr.h"
#include "eci.h"
#include "constant.h"
#include "wgs84_constant.h"
#include "geodetic.h"
#include "geocal_matrix.h"
#include "geocal_serialize_support.h"
#include <cmath>
using namespace GeoCal;

#ifdef GEOCAL_HAVE_BOOST_SERIALIZATION
template<class Archive>
void Ecr::serialize(Archive & ar, const unsigned int UNUSED(version))
{
  ar & BOOST_SERIALIZATION_BASE_OBJECT_NVP(CartesianFixed);
}

GEOCAL_IMPLEMENT(Ecr);
#endif

//-----------------------------------------------------------------------
/// This code is from the paper D. K. Olson "Converting Earth-Centered,
/// Earth-Fixed Coordinates to Geodetic Coordinates.", IEEE
/// Transactions on Aerospace and Electronic Systems, 32 (1996)
/// 473-476. 
///
/// The claim of the paper is that this runs faster than all the other
/// methods he compared to. We have cut and pasted the code from that
/// paper here, and then slightly adapted this.
//-----------------------------------------------------------------------

void latlon(double x, double y, double z, double& lat, double& lon, double& ht)
{
  const double a = Constant::wgs84_a;
  const double e2 = Constant::wgs84_esq;
  const double a1 = a * e2;
  const double a2 = a1 * a1;
  const double a3 = a1 * e2 / 2;
  const double a4 = 2.5 * a2;
  const double a5 = a1 + a3;
  const double a6 = 1 - e2;
  double zp = fabs(z);
  double w2 = x * x + y * y;
  double w = sqrt(w2);
  double z2 = z * z;
  double r2 = w2 + z2;
  double r = sqrt(r2);
  if(r < 1e5) {
    lat = 0;
    lon = 0;
    ht = -1e7;
    return;
  }
  lon = atan2(y, x);
  double s2 = z2 / r2;
  double c2 = w2 / r2;
  double u = a2 / r;
  double v = a3 - a4 / r;
  double s, ss, c;
  if(c2 > 0.3) {
    s = (zp / r) * (1 + c2 * (a1 + u + s2 * v) / r);
    lat = asin(s);
    ss = s * s;
    c = sqrt(1 - ss);
  } else {
    c = (w / r) * (1 - s2 * (a5 - u - c2 * v) / r);
    lat = acos(c);
    ss = 1 - c * c;
    s = sqrt(ss);
  }
  double g = 1 - e2 * ss;
  double rg = a / sqrt(g);
  double rf = a6 * rg;
  u = w - rg * c;
  v = zp - rf * s;
  double f = c * u + s * v;
  double m = c * v - s * u;
  double p = m / (rf / g + f);
  lat = lat + p;
  ht = f + m * p / 2;
  if(z < 0)
    lat = -lat;
}

//-----------------------------------------------------------------------
/// Convert from GroundCoor.
//-----------------------------------------------------------------------

Ecr::Ecr(const GroundCoordinate& Gc)
{
  boost::shared_ptr<CartesianFixed> cf = Gc.convert_to_cf();
  Ecr* ecr = dynamic_cast<Ecr*>(cf.get());
  if(!ecr)
    throw Exception("Ground coordinate cannot be converted to an Ecr");
  position = ecr->position;
}

inline double sqr(double x) {return x * x;}

//-----------------------------------------------------------------------
/// Convert to CartesianInertial.
//-----------------------------------------------------------------------

boost::shared_ptr<CartesianInertial> Ecr::convert_to_ci(const Time& T) const
{ 
  boost::shared_ptr<CartesianInertial> res(new Eci);
  CartesianFixed::toolkit_coordinate_interface->
    to_inertial((int) EARTH_NAIF_CODE, T, *this, *res);
  return res;
}

//-----------------------------------------------------------------------
/// Convert to latitude, longitude, and height.
//-----------------------------------------------------------------------

void Ecr::lat_lon_height(double& Latitude, double& Longitude, 
			      double& Height_reference_surface) const
{
  latlon(position[0], position[1], position[2], Latitude, Longitude,
	 Height_reference_surface);
  Latitude *= Constant::rad_to_deg;
  Longitude *= Constant::rad_to_deg;
}

//-----------------------------------------------------------------------
/// Convert to Geodetic coordinates.
//-----------------------------------------------------------------------

Geodetic Ecr::convert_to_geodetic() const
{
  Geodetic g;
  lat_lon_height(g.lat_, g.lon_, g.height_ellipsoid_);
  return g;
}

//-----------------------------------------------------------------------
/// Return height above/below the reference surface (e.g., WGS-84
/// for the earth). Positive means above, negative below. This is 
/// in meters.
//-----------------------------------------------------------------------

double Ecr::height_reference_surface() const
{
  return convert_to_geodetic().height_reference_surface();
}

//-----------------------------------------------------------------------
/// This is the radius of the largest sphere that fits completely
/// into the reference surface (e.g., radius for a reference
/// sphere, minimum of a and b for a ellipsoid).
//-----------------------------------------------------------------------

double Ecr::min_radius_reference_surface() const
{
  return Constant::wgs84_a;
}
  
//-----------------------------------------------------------------------
/// Return latitude in degrees. By default we just convert to 
/// CartesianFixed and then to latitude, but derived classes can supply
/// more efficient versions of these if needed. Latitude is -90 to 90.
//-----------------------------------------------------------------------

double Ecr::latitude() const
{
  return convert_to_geodetic().latitude();
}

//-----------------------------------------------------------------------
/// Return longitude in degrees. By default we just convert to 
/// CartesianFixed and then to longitude, but derived classes can supply
/// more efficient versions of these if needed. Longitude is -180 to 180.
//-----------------------------------------------------------------------

double Ecr::longitude() const
{
  return convert_to_geodetic().longitude();
}

//-----------------------------------------------------------------------
/// Print to given stream.
//-----------------------------------------------------------------------

void Ecr::print(std::ostream& Os) const
{
  Os << "Ecr: (" << position[0] << " m, " << position[1] << " m, "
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

boost::shared_ptr<CartesianFixed>
Ecr::reference_surface_intersect_approximate(
  const CartesianFixedLookVector& Cl, double Height_reference_surface) 
  const
{
  double aph = Constant::wgs84_a + Height_reference_surface;
  double bph = Constant::wgs84_b + Height_reference_surface;
  boost::array<double, 3> dirci;
  dirci[0] = Cl.look_vector[0]/ aph;
  dirci[1] = Cl.look_vector[1]/ aph;
  dirci[2] = Cl.look_vector[2]/ bph;
  double t = norm(dirci);
  dirci[0] /= t;
  dirci[1] /= t;
  dirci[2] /= t;
  boost::array<double, 3> pci;
  pci[0] = position[0] / aph;
  pci[1] = position[1] / aph;
  pci[2] = position[2] / bph;
  double ddotp = dot(dirci, pci);
  t = ddotp * ddotp + (1 - dot(pci, pci));
  if(t < 0)
    throw ConvergenceFailure("Ecr::reference_surface_intersect_approximate failed to find a solution, often this is cause from a look vector that doesn't intersect the surface");
  double dl = -ddotp - sqrt(t);
  // An observer outside the surface looking away from it: the only
  // intersection is behind the observer (geocal 2.0 Phase 10 finding 9).
  if(dot(pci, pci) > 1 && dl < 0)
    throw ConvergenceFailure("Ecr::reference_surface_intersect_approximate: the look vector points away from the surface, so it doesn't intersect it");
  boost::array<double, 3> res;
  res[0] = (pci[0] + dirci[0] * dl) * aph;
  res[1] = (pci[1] + dirci[1] * dl) * aph;
  res[2] = (pci[2] + dirci[2] * dl) * bph;
  return create(res);
}

//-----------------------------------------------------------------------
/// Return the subsolar point for the given time. This is the point on
/// the surface of the reference ellipsoid that lies on the line
/// from the center of the earth to the sun.
//-----------------------------------------------------------------------

Ecr Ecr::sub_solar_point(const Time& T)
{
  Ecr res;
  CartesianFixed::toolkit_coordinate_interface->
    sub_solar_point((int) EARTH_NAIF_CODE, T, res);
  return res;
}

//-----------------------------------------------------------------------
/// Return the subbody point for the given time. This is the point on
/// the surface of the reference ellipsoid that lies on the line
/// from the center of the earth to the sun.
//-----------------------------------------------------------------------

Ecr Ecr::sub_body_point(int Body_id, const Time& T)
{
  Ecr res;
  CartesianFixed::toolkit_coordinate_interface->
    sub_body_point((int) EARTH_NAIF_CODE, Body_id, T, res);
  return res;
}

//-----------------------------------------------------------------------
/// Solar distance at given time. This is AU (which is defined to be
/// exactly 149597870700 meter).
//-----------------------------------------------------------------------

double Ecr::solar_distance(const Time& T)
{
  const double one_au = 149597870700;
  return CartesianFixed::toolkit_coordinate_interface->
    solar_distance((int) EARTH_NAIF_CODE, T) / one_au;
}

//-----------------------------------------------------------------------
/// Body distance at given time. This is AU (which is defined to be
/// exactly 149597870700 meter).
//-----------------------------------------------------------------------

double Ecr::body_distance(int Body_id, const Time& T)
{
  // Not really clear if we actually want this in AU, but for now do
  // that to match the solar_distance.
  const double one_au = 149597870700;
  return CartesianFixed::toolkit_coordinate_interface->
    body_distance((int) EARTH_NAIF_CODE, Body_id, T) / one_au;
}
