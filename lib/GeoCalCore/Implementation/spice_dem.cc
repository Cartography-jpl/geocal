#include "spice_dem.h"
#include "geocal_serialize_support.h"
#include "spice_helper.h"
#include "planet_coordinate.h"
#include "constant.h"
#include <array>
#include <cmath>

using namespace GeoCal;

#ifdef GEOCAL_HAVE_BOOST_SERIALIZATION

template<class Archive>
void SpiceDem::serialize(Archive& ar,
                         [[maybe_unused]] const unsigned int version)
{
  ar& GEOCAL_BASE_OBJECT_NVP(Dem) & GEOCAL_NVP_(naif_code) & GEOCAL_NVP_(time) &
      GEOCAL_NVP_(kernel_list);
}

GEOCAL_IMPLEMENT(SpiceDem);
#endif

std::shared_ptr<GroundCoordinate>
SpiceDem::surface_point(const GroundCoordinate& Gp) const
{
  kernel_list_.load_kernel();
  if(Gp.naif_code() != naif_code_) {
    Exception e;
    e << "Gp has the wrong naif_code(). Got " << Gp.naif_code()
      << " but expected " << naif_code_;
    throw e;
  }
  // latsrf takes SPICE's latitudinal coordinates: the planetocentric
  // latitude, geocentric for the earth. Gp.latitude() is that of Gp's
  // class (geodetic for a Geodetic), so take it from the position
  // (finding 59).
  std::shared_ptr<CartesianFixed> cf = Gp.convert_to_cf();
  const std::array<double, 3>& p = cf->position;
  double lat = std::atan2(p[2], std::hypot(p[0], p[1])) * Constant::rad_to_deg;
  double lon = std::atan2(p[1], p[0]) * Constant::rad_to_deg;
  return SpiceHelper::latsrf(naif_code_, time_, lat, lon);
}
