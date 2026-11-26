#include "hdf_orbit.h"
#include "geocal_serialize_support.h"
using namespace GeoCal;

#ifdef GEOCAL_HAVE_BOOST_SERIALIZATION
template<class PositionType, class TimeCreatorType>
template<class Archive>
void HdfOrbit<PositionType, TimeCreatorType>::save(
    Archive& ar, [[maybe_unused]] const unsigned int version) const
{
  // The name to write for this archive (ArchivePath::save_name).
  std::string fname_s = fname.save_name();
  using OrbitArrayBase = OrbitArray<PositionType, TimeCreatorType>;
  ar& GEOCAL_NVP2("OrbitArray", GEOCAL_BASE_OBJECT(OrbitArrayBase));
  ar& GEOCAL_NVP2("fname", fname_s) & GEOCAL_NVP(bgroup) &
      GEOCAL_NVP(eph_time) & GEOCAL_NVP(eph_pos) & GEOCAL_NVP(eph_vel) &
      GEOCAL_NVP(att_time) & GEOCAL_NVP(att_quat);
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
  std::string fname_s;
  ar& GEOCAL_NVP2("OrbitArray", GEOCAL_BASE_OBJECT(OrbitArrayBase));
  ar& GEOCAL_NVP2("fname", fname_s) & GEOCAL_NVP(bgroup) &
      GEOCAL_NVP(eph_time) & GEOCAL_NVP(eph_pos) & GEOCAL_NVP(eph_vel) &
      GEOCAL_NVP(att_time) & GEOCAL_NVP(att_quat);
  // Relative to the archive's directory. HDF5 takes only file names.
  fname = ArchivePath(fname_s, true);
  init();
}

GEOCAL_EXPORT_IMPLEMENT(HdfOrbit_EciTod_TimeAcs);

GEOCAL_SPLIT_INSTANTIATE(HdfOrbit<EciTod, TimeAcsCreator>);

GEOCAL_EXPORT_IMPLEMENT(HdfOrbit_Eci_TimePgs);

GEOCAL_SPLIT_INSTANTIATE(HdfOrbit<Eci, TimePgsCreator>);

GEOCAL_EXPORT_IMPLEMENT(HdfOrbit_Eci_TimeJ2000);

GEOCAL_SPLIT_INSTANTIATE(HdfOrbit<Eci, TimeJ2000Creator>);

GEOCAL_EXPORT_IMPLEMENT(HdfOrbit_EciTod_TimeJ2000);

GEOCAL_SPLIT_INSTANTIATE(HdfOrbit<EciTod, TimeJ2000Creator>);
GEOCAL_EXPORT_IMPLEMENT(HdfOrbit_EciTodBurl_TimeAcs);

GEOCAL_SPLIT_INSTANTIATE(HdfOrbit<EciTodBurl, TimeAcsCreator>);
#endif
