#include "orbit_time_shift.h"
#include "geocal_serialize_support.h"
#include "ostream_pad.h"
#include <memory>

using namespace GeoCal;

#ifdef GEOCAL_HAVE_BOOST_SERIALIZATION
template<class Archive>
void OrbitTimeShift::serialize(Archive& ar,
                               [[maybe_unused]] const unsigned int version)
{
  ar& GEOCAL_BASE_OBJECT_NVP(Orbit) & GEOCAL_NVP_(orbit_original) &
      GEOCAL_NVP_(time_shift);
  // Only on load: saving must not add an observer again (finding 98).
  if constexpr(Archive::is_loading::value)
    orbit_original_->add_observer(*this);
}

GEOCAL_IMPLEMENT(OrbitTimeShift);
#endif

//-----------------------------------------------------------------------
/// Create an orbit that uses the data for the Orbit_original, shifted
/// by the given Time_shift.
//-----------------------------------------------------------------------

OrbitTimeShift::OrbitTimeShift(const std::shared_ptr<Orbit>& Orbit_original,
                               double Time_shift)
  : Orbit(
        std::max(Orbit_original->min_time() + Time_shift, Time::min_valid_time),
        std::min(Orbit_original->max_time() + Time_shift,
                 Time::max_valid_time)),
    orbit_original_(Orbit_original), time_shift_(Time_shift)
{
  orbit_original_->add_observer(*this);
}

// See base class for description
std::shared_ptr<OrbitData> OrbitTimeShift::orbit_data(Time T) const
{
  std::shared_ptr<QuaternionOrbitData> od =
      std::dynamic_pointer_cast<QuaternionOrbitData>(
          orbit_original_->orbit_data(T - time_shift_));
  if(!od)
    throw Exception("OrbitTimeShift only works with orbits that return a "
                    "QuaternionOrbitData");
  return std::make_shared<QuaternionOrbitData>(
      T, od->position_cf(), od->velocity_cf(), od->sc_to_cf());
}

//-----------------------------------------------------------------------
/// The derivative form passes the derivatives of the orbit we wrap
/// through: with time, and with that orbit's parameters.
//-----------------------------------------------------------------------

std::shared_ptr<OrbitData>
OrbitTimeShift::orbit_data(const TimeWithDerivative& T) const
{
  TimeWithDerivative t2 = T;
  t2 -= AutoDerivative<double>(time_shift_);
  std::shared_ptr<QuaternionOrbitData> od =
      std::dynamic_pointer_cast<QuaternionOrbitData>(
          orbit_original_->orbit_data(t2));
  if(!od)
    throw Exception("OrbitTimeShift only works with orbits that return a "
                    "QuaternionOrbitData");
  return std::make_shared<QuaternionOrbitData>(
      T, od->position_cf(), od->position_cf_with_derivative(),
      od->velocity_cf_with_derivative(), od->sc_to_cf_with_derivative());
}

// Print to stream
void OrbitTimeShift::print(std::ostream& Os) const
{
  OstreamPad opad(Os, "    ");
  Os << "OrbitTimeShift:\n"
     << "  Time shift: " << time_shift() << " seconds\n"
     << "  Underlying orbit:\n";
  opad << *orbit_original() << "\n";
  opad.strict_sync();
}
