#include "memory_dem.h"
#include "geocal_serialize_support.h"
#include <algorithm>
#include <vector>

using namespace GeoCal;

#ifdef GEOCAL_HAVE_BOOST_SERIALIZATION
// We save the shape and the values.
template<class Archive>
void MemoryDem::save(Archive& ar,
                     [[maybe_unused]] const unsigned int version) const
{
  ar& GEOCAL_BASE_OBJECT_NVP(DemMapInfo);
  int nrow = elevation_data.rows();
  int ncol = elevation_data.cols();
  // elevation_data is always our own C ordered array, so its data is
  // contiguous.
  std::vector<double> v(elevation_data.data(),
                        elevation_data.data() + elevation_data.size());
  ar& GEOCAL_NVP(nrow) & GEOCAL_NVP(ncol) & GEOCAL_NVP2("elevation_data", v);
}

template<class Archive>
void MemoryDem::load(Archive& ar, [[maybe_unused]] const unsigned int version)
{
  ar& GEOCAL_BASE_OBJECT_NVP(DemMapInfo);
  int nrow, ncol;
  std::vector<double> v;
  ar& GEOCAL_NVP(nrow) & GEOCAL_NVP(ncol) & GEOCAL_NVP2("elevation_data", v);
  if(v.size() !=
     static_cast<std::size_t>(nrow) * static_cast<std::size_t>(ncol))
    throw Exception("MemoryDem elevation_data is the wrong size");
  elevation_data.resize(nrow, ncol);
  std::ranges::copy(v, elevation_data.data());
}

GEOCAL_SPLIT_IMPLEMENT(MemoryDem);
#endif
