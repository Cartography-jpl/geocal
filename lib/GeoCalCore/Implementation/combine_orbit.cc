#include "combine_orbit.h"
#include "geocal_serialize_support.h"
#include "ostream_pad.h"
#include <algorithm> // For std::sort, std::upper_bound
using namespace GeoCal;

#ifdef GEOCAL_HAVE_BOOST_SERIALIZATION
template<class Archive>
void CombineOrbit::serialize(Archive& ar,
                             [[maybe_unused]] const unsigned int version)
{
  ar& GEOCAL_BASE_OBJECT_NVP(Orbit) & GEOCAL_NVP_(orb_list);

  // On deserialization, sort the list (older archives may not have it
  // sorted)
  if(Archive::is_loading::value) {
    sort_orbit_list();
    for(const auto& o : orb_list_)
      o->add_observer(*this);
  }
}

GEOCAL_IMPLEMENT(CombineOrbit);
#endif

/// Add an orbit to the list - see header for full documentation
void CombineOrbit::add_orbit(const std::shared_ptr<GeoCal::Orbit>& orb)
{
  // Step 1: Find and classify overlaps with the new orbit
  std::vector<int>
      min_time_overlaps; // Orbits that overlap new orbit's min_time
  std::vector<int>
      max_time_overlaps; // Orbits that overlap new orbit's max_time

  for(size_t i = 0; i < orb_list_.size(); ++i) {
    bool overlaps = !(orb->max_time() <= orb_list_[i]->min_time() ||
                      orb_list_[i]->max_time() <= orb->min_time());
    if(!overlaps)
      continue;

    // Classify the type of overlap
    if(orb_list_[i]->min_time() < orb->min_time() &&
       orb_list_[i]->max_time() > orb->min_time()) {
      // Existing orbit overlaps new orbit's min_time
      min_time_overlaps.push_back(static_cast<int>(i));
    }

    if(orb_list_[i]->min_time() >= orb->min_time() &&
       orb_list_[i]->min_time() < orb->max_time()) {
      // Existing orbit overlaps new orbit's max_time
      max_time_overlaps.push_back(static_cast<int>(i));
    }
  }

  // Step 2: Validate constraint for new orbit - at most 1 overlap each end
  if(min_time_overlaps.size() > 1) {
    GeoCal::Exception e;
    e << "Cannot add orbit with time range [" << orb->min_time() << ", "
      << orb->max_time() << ") - has " << min_time_overlaps.size()
      << " overlaps at its min_time, maximum 1 allowed";
    throw e;
  }
  if(max_time_overlaps.size() > 1) {
    GeoCal::Exception e;
    e << "Cannot add orbit with time range [" << orb->min_time() << ", "
      << orb->max_time() << ") - has " << max_time_overlaps.size()
      << " overlaps at its max_time, maximum 1 allowed";
    throw e;
  }

  // Step 3: For each overlapping orbit, verify it doesn't exceed its limits
  // Check the orbit that overlaps new orbit's min_time
  if(min_time_overlaps.size() == 1) {
    int idx = min_time_overlaps[0];
    // This overlap is at existing orbit's max_time
    // Count how many orbits already overlap this existing orbit's max_time
    int max_time_overlap_count = 0;
    for(size_t i = 0; i < orb_list_.size(); ++i) {
      if(static_cast<int>(i) == idx)
        continue;
      // Does orbit i overlap orbit[idx]'s max_time?
      if(orb_list_[i]->min_time() >=
             orb_list_[static_cast<std::size_t>(idx)]->min_time() &&
         orb_list_[i]->min_time() <
             orb_list_[static_cast<std::size_t>(idx)]->max_time()) {
        max_time_overlap_count++;
      }
    }
    if(max_time_overlap_count >= 1) {
      GeoCal::Exception e;
      e << "Cannot add orbit with time range [" << orb->min_time() << ", "
        << orb->max_time() << ") - existing orbit at index " << idx
        << " already has a max_time overlap";
      throw e;
    }
  }

  // Check the orbit that overlaps new orbit's max_time
  if(max_time_overlaps.size() == 1) {
    int idx = max_time_overlaps[0];
    // This overlap is at existing orbit's min_time
    // Count how many orbits already overlap this existing orbit's min_time
    int min_time_overlap_count = 0;
    for(size_t i = 0; i < orb_list_.size(); ++i) {
      if(static_cast<int>(i) == idx)
        continue;
      // Does orbit i overlap orbit[idx]'s min_time?
      if(orb_list_[i]->min_time() <
             orb_list_[static_cast<std::size_t>(idx)]->min_time() &&
         orb_list_[i]->max_time() >
             orb_list_[static_cast<std::size_t>(idx)]->min_time()) {
        min_time_overlap_count++;
      }
    }
    if(min_time_overlap_count >= 1) {
      GeoCal::Exception e;
      e << "Cannot add orbit with time range [" << orb->min_time() << ", "
        << orb->max_time() << ") - existing orbit at index " << idx
        << " already has a min_time overlap";
      throw e;
    }
  }

  // All checks passed - add the orbit
  orb_list_.push_back(orb);
  orb->add_observer(*this);

  // Update combined orbit's time range
  if(orb_list_.size() == 1) {
    min_tm = orb->min_time();
    max_tm = orb->max_time();
  } else {
    if(orb->min_time() < min_tm)
      min_tm = orb->min_time();
    if(orb->max_time() > max_tm)
      max_tm = orb->max_time();
  }

  // Keep the list sorted, for the binary search in orbit_data
  sort_orbit_list();
  notify_update();
}

/// Sort orbit list by min_time, then max_time (so of two orbits starting
/// at the same time, the one that ends first is used where both apply).
/// A stable sort, so equal orbits keep their order, also through
/// serialization.
void CombineOrbit::sort_orbit_list()
{
  std::ranges::stable_sort(orb_list_, [](const std::shared_ptr<Orbit>& a,
                                         const std::shared_ptr<Orbit>& b) {
    if(a->min_time() < b->min_time())
      return true;
    if(b->min_time() < a->min_time())
      return false;
    return a->max_time() < b->max_time();
  });
}

/// See base class for description
void CombineOrbit::print(std::ostream& Os) const
{
  OstreamPad opad(Os, "    ");
  Os << "CombineOrbit\n";
  for(const auto& i : orb_list_)
    opad << *i << "\n";
}

namespace {
//-------------------------------------------------------------------------
/// The orbit in the sorted list Orb_list that contains T, the one with
/// the earliest min_time if several do. Throws if none does.
///
/// add_orbit allows at most one orbit to start inside another. Every
/// orbit sorted after an orbit A and starting at or before T starts
/// inside A if A contains T, so A is one of the last two orbits starting
/// at or before T. (Not the last orbit alone: with A = [0, 1000) and
/// B = [100, 150), A contains 200 and B is last.)
//-------------------------------------------------------------------------

template<class TimeT>
const std::shared_ptr<Orbit>&
find_orbit(const std::vector<std::shared_ptr<Orbit>>& Orb_list, const TimeT& T)
{
  if(Orb_list.empty()) {
    Exception e;
    e << "Time " << T << " not found - orbit list is empty";
    throw e;
  }
  // The first orbit with min_time > T.
  // NOLINTBEGIN(modernize-use-ranges): comparator mixes types
  auto upper =
      std::upper_bound(Orb_list.begin(), Orb_list.end(), T,
                       [](const TimeT& t, const std::shared_ptr<Orbit>& orb) {
                         return t < orb->min_time();
                       });
  // NOLINTEND(modernize-use-ranges)

  // The orbits before upper start at or before T, so one contains T if
  // it ends after T. Take the earlier of the last two that does.
  const std::shared_ptr<Orbit>* res = nullptr;
  auto it = upper;
  for(int i = 0; i < 2 && it != Orb_list.begin(); ++i) {
    --it;
    if(T < (*it)->max_time())
      res = &*it;
  }
  if(res)
    return *res;
  Exception e;
  e << "Time " << T << " not found in orbit list";
  throw e;
}
} // namespace

/// See base class for description
std::shared_ptr<OrbitData> CombineOrbit::orbit_data(Time T) const
{
  return find_orbit(orb_list_, T)->orbit_data(T);
}

/// See base class for description
std::shared_ptr<OrbitData>
CombineOrbit::orbit_data(const TimeWithDerivative& T) const
{
  return find_orbit(orb_list_, T)->orbit_data(T);
}
