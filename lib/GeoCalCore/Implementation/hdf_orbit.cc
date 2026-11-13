#include "hdf_orbit.h"
#include "geocal_serialize_support.h"
using namespace GeoCal;

#ifdef GEOCAL_HAVE_BOOST_SERIALIZATION
template<class PositionType, class TimeCreatorType>
template<class Archive>
void HdfOrbit<PositionType, TimeCreatorType>::save(
    Archive& ar, [[maybe_unused]] const unsigned int version) const
{
  using OrbitArrayBase = OrbitArray<PositionType, TimeCreatorType>;
  ar& GEOCAL_NVP2("OrbitArray", GEOCAL_BASE_OBJECT(OrbitArrayBase));
  ar& GEOCAL_NVP(fname) & GEOCAL_NVP(bgroup) & GEOCAL_NVP(eph_time) &
      GEOCAL_NVP(eph_pos) & GEOCAL_NVP(eph_vel) & GEOCAL_NVP(att_time) &
      GEOCAL_NVP(att_quat);
}

template<class PositionType, class TimeCreatorType>
template<class Archive>
void HdfOrbit<PositionType, TimeCreatorType>::load(Archive& ar,
                                                   const unsigned int version)
{
  // We introduced OrbitArray in version 3. Older versions can easily
  // be read, so just generate an error message
  if(version < 3)
    throw Exception("We can't read the older HdfOrbit version (< 3). "
                    "Regenerate your serialized data.");

  using OrbitArrayBase = OrbitArray<PositionType, TimeCreatorType>;
  ar& GEOCAL_NVP2("OrbitArray", GEOCAL_BASE_OBJECT(OrbitArrayBase));
  ar& GEOCAL_NVP(fname) & GEOCAL_NVP(bgroup) & GEOCAL_NVP(eph_time) &
      GEOCAL_NVP(eph_pos) & GEOCAL_NVP(eph_vel) & GEOCAL_NVP(att_time) &
      GEOCAL_NVP(att_quat);
  init();
}

GEOCAL_EXPORT_IMPLEMENT(HdfOrbit_EciTod_TimeAcs);

template void
HdfOrbit<EciTod, TimeAcsCreator>::save(polymorphic_oarchive& ar,
                                       const unsigned version) const;

template void HdfOrbit<EciTod, TimeAcsCreator>::load(polymorphic_iarchive& ar,
                                                     const unsigned version);

GEOCAL_EXPORT_IMPLEMENT(HdfOrbit_Eci_TimePgs);

template void HdfOrbit<Eci, TimePgsCreator>::save(polymorphic_oarchive& ar,
                                                  const unsigned version) const;

template void HdfOrbit<Eci, TimePgsCreator>::load(polymorphic_iarchive& ar,
                                                  const unsigned version);

GEOCAL_EXPORT_IMPLEMENT(HdfOrbit_Eci_TimeJ2000);

template void
HdfOrbit<Eci, TimeJ2000Creator>::save(polymorphic_oarchive& ar,
                                      const unsigned version) const;

template void HdfOrbit<Eci, TimeJ2000Creator>::load(polymorphic_iarchive& ar,
                                                    const unsigned version);

GEOCAL_EXPORT_IMPLEMENT(HdfOrbit_EciTod_TimeJ2000);

template void
HdfOrbit<EciTod, TimeJ2000Creator>::save(polymorphic_oarchive& ar,
                                         const unsigned version) const;

template void HdfOrbit<EciTod, TimeJ2000Creator>::load(polymorphic_iarchive& ar,
                                                       const unsigned version);
GEOCAL_EXPORT_IMPLEMENT(HdfOrbit_EciTodBurl_TimeAcs);

template void
HdfOrbit<EciTodBurl, TimeAcsCreator>::save(polymorphic_oarchive& ar,
                                           const unsigned version) const;

template void
HdfOrbit<EciTodBurl, TimeAcsCreator>::load(polymorphic_iarchive& ar,
                                           const unsigned version);
#endif
