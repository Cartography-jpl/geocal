#include "orbit_quaternion_list_offset.h"
#include "geocal_serialize_support.h"
#include "ostream_pad.h"
#include <memory>
using namespace GeoCal;
#ifdef GEOCAL_HAVE_BOOST_SERIALIZATION
template<class Archive>
void OrbitQuaternionListOffset::save(
    [[maybe_unused]] Archive& Ar,
    [[maybe_unused]] const unsigned int version) const
{
  // Nothing more to do
}

template<class Archive>
void OrbitQuaternionListOffset::load(
    [[maybe_unused]] Archive& Ar, [[maybe_unused]] const unsigned int version)
{
  init();
}
template<class Archive>
void OrbitQuaternionListOffset::serialize(Archive& ar,
                                          const unsigned int version)
{
  ar& GEOCAL_BASE_OBJECT_NVP(Orbit) & GEOCAL_NVP_(orbit_underlying) &
      GEOCAL_NVP_(pos_off);
  GEOCAL_SPLIT_SAVE_LOAD(ar, version);
}

template<class Archive>
void OrbitScCoorOffset::serialize(Archive& ar,
                                  [[maybe_unused]] const unsigned int version)
{
  ar& GEOCAL_BASE_OBJECT_NVP(Orbit) & GEOCAL_NVP_(orbit_underlying) &
      GEOCAL_NVP_(pos_off);
  // Only on load: saving must not add an observer again (finding 98).
  if constexpr(Archive::is_loading::value)
    orbit_underlying_->add_observer(*this);
}

GEOCAL_IMPLEMENT(OrbitQuaternionListOffset);
GEOCAL_IMPLEMENT(OrbitScCoorOffset);
#endif

//-----------------------------------------------------------------------
/// Finish initialization.
//-----------------------------------------------------------------------

void OrbitQuaternionListOffset::init()
{
  if(pos_off_.rows() != 3)
    throw Exception("Position offset needs to be size 3.");
  orbit_underlying_->add_observer(*this);
  bool have_min_time = false;
  bool have_max_time = false;
  min_tm = orbit_underlying()->min_time();
  max_tm = orbit_underlying()->max_time();
  for(const time_map::value_type& i : orbit_underlying()->orbit_data_map) {
    if(i.first <= min_tm && !have_min_time) {
      orbit_data_map[min_tm] = std::shared_ptr<QuaternionOrbitData>();
      have_min_time = true;
    } else if(i.first >= max_tm && !have_max_time) {
      orbit_data_map[max_tm] = std::shared_ptr<QuaternionOrbitData>();
      have_max_time = true;
    } else {
      orbit_data_map[i.first] = std::shared_ptr<QuaternionOrbitData>();
    }
  }
}

// See base class for description
void OrbitQuaternionListOffset::notify_update()
{
  {
    std::scoped_lock lck(lazy_mutex);
    for(time_map::value_type& i : orbit_data_map)
      i.second.reset();
  }
  notify_update_do(*this);
}

// See base class for description
void OrbitQuaternionListOffset::print(std::ostream& Os) const
{
  OstreamPad opad(Os, "    ");
  Os << "OrbitQuaternionListOffset\n"
     << "  Position offset: (" << pos_off_(0) << ", " << pos_off_(1) << ", "
     << pos_off_(2) << ")\n"
     << "  Underlying orbit:\n";
  opad << *orbit_underlying() << "\n";
  opad.strict_sync();
}

// See base class for description
void OrbitScCoorOffset::print(std::ostream& Os) const
{
  OstreamPad opad(Os, "    ");
  Os << "OrbitScCoorOffset\n"
     << "  Position offset: (" << pos_off_(0) << ", " << pos_off_(1) << ", "
     << pos_off_(2) << ")\n"
     << "  Underlying orbit:\n";
  opad << *orbit_underlying() << "\n";
  opad.strict_sync();
}

std::shared_ptr<QuaternionOrbitData>
OrbitQuaternionListOffset::orbit_data_create(Time T) const
{
  std::shared_ptr<QuaternionOrbitData> od =
      orbit_underlying()->orbit_data_create(T);
  ScLookVector slv(pos_off_(0), pos_off_(1), pos_off_(2));
  std::array<double, 3> pos_off{};
  if(od->from_cf()) {
    CartesianFixedLookVector lv = od->cf_look_vector(slv);
    pos_off = lv.look_vector;
  } else {
    CartesianInertialLookVector lv = od->ci_look_vector(slv);
    pos_off = lv.look_vector;
  }
  return std::make_shared<QuaternionOrbitData>(
      *od, pos_off, boost::math::quaternion<double>(1, 0, 0, 0));
}

std::shared_ptr<OrbitData> OrbitScCoorOffset::orbit_data(Time T) const
{
  std::shared_ptr<QuaternionOrbitData> od =
      std::dynamic_pointer_cast<QuaternionOrbitData>(
          orbit_underlying()->orbit_data(T));
  if(!od)
    throw Exception("OrbitScCoorOffset only works with orbits that return a "
                    "QuaternionOrbitData");
  ScLookVector slv(pos_off_(0), pos_off_(1), pos_off_(2));
  std::array<double, 3> pos_off{};
  if(od->from_cf()) {
    CartesianFixedLookVector lv = od->cf_look_vector(slv);
    pos_off = lv.look_vector;
  } else {
    CartesianInertialLookVector lv = od->ci_look_vector(slv);
    pos_off = lv.look_vector;
  }
  return std::make_shared<QuaternionOrbitData>(
      *od, pos_off, boost::math::quaternion<double>(1, 0, 0, 0));
}

//-----------------------------------------------------------------------
/// The derivative form passes the derivatives of the orbit we wrap
/// through: with time, and with that orbit's parameters.
//-----------------------------------------------------------------------

std::shared_ptr<OrbitData>
OrbitScCoorOffset::orbit_data(const TimeWithDerivative& T) const
{
  std::shared_ptr<QuaternionOrbitData> od =
      std::dynamic_pointer_cast<QuaternionOrbitData>(
          orbit_underlying()->orbit_data(T));
  if(!od)
    throw Exception("OrbitScCoorOffset only works with orbits that return a "
                    "QuaternionOrbitData");
  ScLookVectorWithDerivative slv(AutoDerivative<double>(pos_off_(0)),
                                 AutoDerivative<double>(pos_off_(1)),
                                 AutoDerivative<double>(pos_off_(2)));
  std::array<AutoDerivative<double>, 3> pos_off;
  if(od->from_cf()) {
    CartesianFixedLookVectorWithDerivative lv = od->cf_look_vector(slv);
    pos_off = lv.look_vector;
  } else {
    CartesianInertialLookVectorWithDerivative lv = od->ci_look_vector(slv);
    pos_off = lv.look_vector;
  }
  return std::make_shared<QuaternionOrbitData>(
      *od, pos_off,
      boost::math::quaternion<AutoDerivative<double>>(1, 0, 0, 0));
}
