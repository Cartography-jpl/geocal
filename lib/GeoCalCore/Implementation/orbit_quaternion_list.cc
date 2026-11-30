#include "orbit_quaternion_list.h"
#include "geocal_serialize_support.h"
#include "ostream_pad.h"
#include <memory>

using namespace GeoCal;
#ifdef GEOCAL_HAVE_BOOST_SERIALIZATION
template<class Archive>
void OrbitListCache::save([[maybe_unused]] Archive& Ar,
                          [[maybe_unused]] const unsigned int version) const
{
  // Nothing more to do
}

template<class Archive>
void OrbitListCache::load([[maybe_unused]] Archive& Ar,
                          [[maybe_unused]] const unsigned int version)
{
  init();
}

template<class Archive>
void OrbitListCache::serialize(Archive& ar, const unsigned int version)
{
  ar& GEOCAL_BASE_OBJECT_NVP(Orbit) & GEOCAL_NVP_(orbit_underlying) &
      GEOCAL_NVP(tt) & GEOCAL_NVP_(sample);
  GEOCAL_SPLIT_SAVE_LOAD(ar, version);
}

// Note, derived classes likely do *not* want to call this
// serialization method. However, it is useful to have this defined
// since quick and dirty python code may want to use a
// OrbitQuaternionList to generate an orbit from some other data
// source (e.g., CSV file), and then be able to save it.

template<class Archive>
void OrbitQuaternionList::serialize(Archive& ar,
                                    [[maybe_unused]] const unsigned int version)
{
  std::scoped_lock lck(lazy_mutex);
  ar& GEOCAL_BASE_OBJECT_NVP(Orbit) & GEOCAL_NVP(orbit_data_map);
}

GEOCAL_IMPLEMENT(OrbitListCache);
GEOCAL_IMPLEMENT(OrbitQuaternionList);
#endif

//-----------------------------------------------------------------------
/// Return the two QuaternionOrbitData that we should
/// interpolate/extrapolate from. Derived classes can override this if
/// there is extra logic to this (e.g., see EcostressOrbit in the
/// ecostress-level1 repository).
//-----------------------------------------------------------------------

void OrbitQuaternionList::interpolate_or_extrapolate_data(
    Time T, std::shared_ptr<GeoCal::QuaternionOrbitData>& Q1,
    std::shared_ptr<GeoCal::QuaternionOrbitData>& Q2) const
{
  range_check_inclusive(T, min_time(), max_time());
  // One point: Q1 and Q2 are both it (see one_point_orbit_data)
  if(orbit_data_map.size() == 1) {
    time_map::iterator i = orbit_data_map.begin();
    check_lazy_evaluation(i);
    Q1 = i->second;
    Q2 = i->second;
    return;
  }
  time_map::iterator i = orbit_data_map.lower_bound(T);
  // Special handling if we are looking past the last point. We
  // use the final two points to extrapolate.
  if(i == orbit_data_map.end())
    --i;
  // Special handling if we are looking at the very first point. We
  // use the first two points to extrapolate
  if(i == orbit_data_map.begin())
    ++i;
  check_lazy_evaluation(i);
  Q2 = i->second;
  --i;
  check_lazy_evaluation(i);
  Q1 = i->second;
}

//-----------------------------------------------------------------------
/// The orbit data of a list of one point (Q1 and Q2 the same), which
/// is only defined at that point's time (bug hunt finding 102, K8:
/// this used to call orbit_data_create). The time T carries its
/// gradient into the position through the velocity, as interpolating
/// between two points would.
//-----------------------------------------------------------------------

namespace {
std::shared_ptr<QuaternionOrbitData>
one_point_orbit_data(const QuaternionOrbitData& Q, const TimeWithDerivative& T)
{
  if(T.value() - Q.time() != 0) {
    Exception e;
    e << "An OrbitQuaternionList of one point only has orbit data at the "
      << "time of that point, " << Q.time() << ", not at " << T.value();
    throw e;
  }
  AutoDerivative<double> dt = T - Q.time();
  if(Q.from_cf()) {
    std::array<AutoDerivative<double>, 3> p = Q.position_cf_with_derivative();
    std::array<AutoDerivative<double>, 3> v = Q.velocity_cf_with_derivative();
    for(std::size_t j = 0; j < 3; ++j)
      p[j] = p[j] + v[j] * dt;
    return std::make_shared<QuaternionOrbitData>(T, Q.position_cf(), p, v,
                                                 Q.sc_to_cf_with_derivative());
  }
  std::array<AutoDerivative<double>, 3> p = Q.position_ci_with_derivative();
  std::array<AutoDerivative<double>, 3> v = Q.velocity_ci_with_derivative();
  for(std::size_t j = 0; j < 3; ++j)
    p[j] = p[j] + v[j] * dt;
  return std::make_shared<QuaternionOrbitData>(T, Q.position_ci(), p, v,
                                               Q.sc_to_ci_with_derivative());
}
} // namespace

// See base class for description.
std::shared_ptr<OrbitData> OrbitQuaternionList::orbit_data(Time T) const
{
  std::shared_ptr<GeoCal::QuaternionOrbitData> q1, q2;
  interpolate_or_extrapolate_data(T, q1, q2);
  if(q1 == q2) {
    if(T - q1->time() != 0)
      one_point_orbit_data(*q1, TimeWithDerivative(T)); // Throws
    return std::make_shared<QuaternionOrbitData>(*q1);
  }
  return QuaternionOrbitData::interpolate(*q1, *q2, T, true);
}

// See base class for description.
std::shared_ptr<OrbitData>
OrbitQuaternionList::orbit_data(const TimeWithDerivative& T) const
{
  std::shared_ptr<GeoCal::QuaternionOrbitData> q1, q2;
  interpolate_or_extrapolate_data(T.value(), q1, q2);
  if(q1 == q2)
    return one_point_orbit_data(*q1, T);
  return QuaternionOrbitData::interpolate(*q1, *q2, T, true);
}

std::shared_ptr<CartesianFixed> OrbitQuaternionList::position_cf(Time T) const
{
  std::shared_ptr<GeoCal::QuaternionOrbitData> q1, q2;
  interpolate_or_extrapolate_data(T, q1, q2);
  if(q1 == q2)
    return orbit_data(T)->position_cf();
  double tspace = q2->time() - q1->time();
  double toffset = T - q1->time();
  std::array<double, 3> pos1{}, pos2{}, vel_cf{}, pos_cf{};
  pos1[0] = q1->position_cf()->position[0];
  pos1[1] = q1->position_cf()->position[1];
  pos1[2] = q1->position_cf()->position[2];
  pos2[0] = q2->position_cf()->position[0];
  pos2[1] = q2->position_cf()->position[1];
  pos2[2] = q2->position_cf()->position[2];
  Orbit::interpolate(pos1, q1->velocity_cf(), pos2, q2->velocity_cf(), toffset,
                     tspace, pos_cf, vel_cf);
  return q1->position_cf()->create(pos_cf);
}

// See base class for description.
ScLookVector OrbitQuaternionList::sc_look_vector(Time T,
                                                 const CartesianFixed& Pt) const
{
  std::shared_ptr<GeoCal::QuaternionOrbitData> q1, q2, q;
  interpolate_or_extrapolate_data(T, q1, q2);
  if(q1 == q2) {
    std::shared_ptr<OrbitData> od = orbit_data(T);
    return od->sc_look_vector(CartesianFixedLookVector(*od->position_cf(), Pt));
  }
  q = QuaternionOrbitData::interpolate(*q1, *q2, T, true);
  CartesianFixedLookVector lv(*q->position_cf(), Pt);
  return q->sc_look_vector(lv);
}

// See base class for description.
void OrbitQuaternionList::print(std::ostream& Os) const
{
  Os << "OrbitQuaternionList:\n"
     << "  Min time:      " << min_time() << "\n"
     << "  Max time:      " << max_time() << "\n"
     << "  Number points: " << orbit_data_map.size() << "\n";
}

//-----------------------------------------------------------------------
/// Return the list of QuaternionOrbitData. An entry a derived class
/// fills in lazily is null if it hasn't been used yet.
//-----------------------------------------------------------------------

std::vector<std::shared_ptr<QuaternionOrbitData>>
OrbitQuaternionList::quaternion_orbit_data() const
{
  std::vector<std::shared_ptr<QuaternionOrbitData>> res;
  res.reserve(orbit_data_map.size());
  std::scoped_lock lck(lazy_mutex);
  for(const time_map::value_type& i : orbit_data_map)
    res.push_back(i.second);
  return res;
}

//-----------------------------------------------------------------------
/// Return the Times of QuaternionOrbitData.
//-----------------------------------------------------------------------

std::vector<std::shared_ptr<Time>>
OrbitQuaternionList::quaternion_orbit_data_time() const
{
  std::vector<std::shared_ptr<Time>> res;
  res.reserve(orbit_data_map.size());
  for(const time_map::value_type& i : orbit_data_map)
    res.push_back(std::make_shared<Time>(i.first));
  return res;
}

// See base class for description.
void OrbitListCache::print(std::ostream& Os) const
{
  OstreamPad opad(Os, "    ");
  Os << "OrbitListCache:\n"
     << "  Underlying orbit:\n";
  opad << *orbit_underlying_ << "\n";
  opad.strict_sync();
  Os << "  Time table:\n";
  opad << *tt << "\n";
  opad.strict_sync();
  Os << "  Sample: " << sample_ << "\n";
}

void OrbitListCache::notify_update()
{
  std::shared_ptr<QuaternionOrbitData> null;
  // Throw away all cached values if underlying orbit changes, and pass
  // the change on to our observers.
  {
    std::scoped_lock lck(lazy_mutex);
    for(time_map::value_type& i : orbit_data_map)
      i.second = null;
  }
  notify_update_do(*this);
}

std::shared_ptr<QuaternionOrbitData>
OrbitListCache::orbit_data_create(Time T) const
{
  std::shared_ptr<QuaternionOrbitData> od =
      std::dynamic_pointer_cast<QuaternionOrbitData>(
          orbit_underlying_->orbit_data(T));
  if(!od)
    throw Exception("Class only works with QuaternionOrbitData");
  return od;
}

void OrbitListCache::init()
{
  orbit_underlying_->add_observer(*this);
  std::shared_ptr<QuaternionOrbitData> null;
  for(int i = tt->min_line() - 1; i <= tt->max_line() + 1; ++i) {
    Time t;
    FrameCoordinate fc;
    tt->time(ImageCoordinate(i, sample_), t, fc);
    orbit_data_map[t] = null;
  }
  initialize();
}
