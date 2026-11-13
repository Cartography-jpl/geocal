#include "memory_dem.h"
#include "geocal_serialize_support.h"
#include <algorithm>
#include <vector>

using namespace GeoCal;

#ifdef GEOCAL_HAVE_BOOST_SERIALIZATION
// boost::multi_array isn't serializable, so we save the shape and the
// values.
template<class Archive>
void MemoryDem::save(Archive& ar,
                     [[maybe_unused]] const unsigned int version) const
{
  ar& GEOCAL_BASE_OBJECT_NVP(DemMapInfo);
  int nrow = static_cast<int>(elevation_data.shape()[0]);
  int ncol = static_cast<int>(elevation_data.shape()[1]);
  std::vector<double> v(elevation_data.data(),
                        elevation_data.data() + elevation_data.num_elements());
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
  elevation_data.resize(boost::extents[nrow][ncol]);
  std::ranges::copy(v, elevation_data.data());
}

GEOCAL_SPLIT_IMPLEMENT(MemoryDem);
#endif
