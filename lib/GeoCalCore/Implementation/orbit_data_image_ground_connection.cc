#include "orbit_data_image_ground_connection.h"
#include "geocal_serialize_support.h"

using namespace GeoCal;
using namespace blitz;

#ifdef GEOCAL_HAVE_BOOST_SERIALIZATION
template<class Archive>
void OrbitDataImageGroundConnection::serialize(Archive& ar,
                                               const unsigned int version)
{
  ar& GEOCAL_BASE_OBJECT_NVP(ImageGroundConnection);
  ar& GEOCAL_NVP(orb) & GEOCAL_NVP(od) & GEOCAL_NVP(cam) &
      GEOCAL_NVP_(refraction) & GEOCAL_NVP(res) & GEOCAL_NVP(b) &
      GEOCAL_NVP(max_h);
  // Only on load: each save added the observer again, which made every
  // later orbit update slower (finding 98).
  if constexpr(Archive::is_loading::value) {
    if(orb)
      orb->add_observer(*this);
    observe_replace<Camera>(*this, observed_camera_, cam);
  }
  if(version >= 1)
    // Older versions didn't have this.
    ar& GEOCAL_NVP_(velocity_aberration);
}

GEOCAL_IMPLEMENT(OrbitDataImageGroundConnection);
#endif
