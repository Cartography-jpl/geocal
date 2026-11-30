#pragma once
#include "orbit_quaternion_list.h"

namespace GeoCal {
/****************************************************************/ /**
  This is an adapter to a OrbitQuaternionList where we add a fixed
  offset in spacecraft coordinates to the position. The original use
  of this is to model Ecostress, where we are far enough away from the
  center of the ISS that we need to account for the difference (we are
  about 25 meters or so away, which is a significant fraction of a
  pixel away). Note that this is similar to but distinct from a
  position offset in OrbitOffsetCorrection. There the correction is
  time dependent, and represented in whatever the native position is
  (e.g., ECI coordinates). Here, the correction is a know constant and
  is expressed in spacecraft coordinate - we have a fixed known
  orientation. Note that for most spacecraft we can ignore the
  position difference, the ISS is a special case because it is so
  large.

  We could have a general "Orbit" adapter, however again our use case
  is a OrbitQuaternionList (or more specifically, a HdfOrbit). We just
  use this particular case for performance reasons, overriding the
  cached orbit_data_create rather than doing the correction every time
  we create a orbit data.

  Thread safety: the const functions can be called from several
  threads at once if they can be for the underlying orbit: the orbit
  data is filled in lazily, once, under a lock (see
  OrbitQuaternionList).
*******************************************************************/

class OrbitQuaternionListOffset : public OrbitQuaternionList,
                                  public Observer<Orbit> {
public:
  GEOCAL_THREAD_SAFE(OrbitQuaternionListOffset)
  void
  thread_safety_members(std::vector<const GenericObject*>& Res) const override
  {
    OrbitQuaternionList::thread_safety_members(Res);
    thread_safety_add(Res, orbit_underlying_);
  }
  //-----------------------------------------------------------------------
  /// Constructor. Add a fixed offset to the position in meters, in
  /// space craft coordinate system.
  //-----------------------------------------------------------------------

  OrbitQuaternionListOffset(
      const std::shared_ptr<OrbitQuaternionList>& Orbit_underlying,
      const blitz::Array<double, 1>& Position_offset_sc_coordinate)
    : orbit_underlying_(Orbit_underlying),
      pos_off_(Position_offset_sc_coordinate)
  {
    init();
  }

  //-----------------------------------------------------------------------
  /// Return the base orbit we are applying the offset to.
  //-----------------------------------------------------------------------

  std::shared_ptr<OrbitQuaternionList> orbit_underlying() const
  {
    return std::dynamic_pointer_cast<OrbitQuaternionList>(orbit_underlying_);
  }

  //-----------------------------------------------------------------------
  /// Return the position offset, in the spacecraft coordinate system,
  /// in meters.
  //-----------------------------------------------------------------------

  const blitz::Array<double, 1>& position_offset_sc_coordinate() const
  {
    return pos_off_;
  }

  void print(std::ostream& Os) const override;

  //-----------------------------------------------------------------------
  /// The underlying orbit changed: throw away our cached orbit data and
  /// tell our observers.
  //-----------------------------------------------------------------------

  void notify_update(const Orbit& UNUSED(Orb)) override { notify_update(); }
  void notify_update() override;
protected:
  std::shared_ptr<QuaternionOrbitData> orbit_data_create(Time T) const override;
  OrbitQuaternionListOffset() = default;
private:
  // These needs to be a Orbit for boost serialization, however it is
  // is actually of the type OrbitQuaternionList.
  std::shared_ptr<Orbit> orbit_underlying_;
  blitz::Array<double, 1> pos_off_;
  void init();
  GEOCAL_SERIALIZABLE_WITH_SPLIT();
};

/****************************************************************/ /**
  Like OrbitQuaternionListOffset, but for a more general orbit
*******************************************************************/

class OrbitScCoorOffset : public Orbit, public Observer<Orbit> {
public:
  //-----------------------------------------------------------------------
  /// Constructor. Add a fixed offset to the position in meters, in
  /// space craft coordinate system.
  //-----------------------------------------------------------------------

  OrbitScCoorOffset(
      const std::shared_ptr<Orbit>& Orbit_underlying,
      const blitz::Array<double, 1>& Position_offset_sc_coordinate)
    : Orbit(Orbit_underlying->min_time(), Orbit_underlying->max_time()),
      orbit_underlying_(Orbit_underlying),
      pos_off_(Position_offset_sc_coordinate)
  {
    orbit_underlying_->add_observer(*this);
  }

  //-----------------------------------------------------------------------
  /// Return the base orbit we are applying the offset to.
  //-----------------------------------------------------------------------

  std::shared_ptr<Orbit> orbit_underlying() const { return orbit_underlying_; }

  //-----------------------------------------------------------------------
  /// Return the position offset, in the spacecraft coordinate system,
  /// in meters.
  //-----------------------------------------------------------------------

  const blitz::Array<double, 1>& position_offset_sc_coordinate() const
  {
    return pos_off_;
  }

  void print(std::ostream& Os) const override;

  std::shared_ptr<OrbitData> orbit_data(Time T) const override;
  std::shared_ptr<OrbitData>
  orbit_data(const TimeWithDerivative& T) const override;

  //-----------------------------------------------------------------------
  /// The underlying orbit changed: tell our observers.
  //-----------------------------------------------------------------------

  void notify_update(const Orbit& UNUSED(Orb)) override { notify_update(); }
protected:
  using Orbit::notify_update;
  OrbitScCoorOffset() = default;
private:
  // These needs to be a Orbit for boost serialization, however it is
  // is actually of the type OrbitQuaternionList.
  std::shared_ptr<Orbit> orbit_underlying_;
  blitz::Array<double, 1> pos_off_;
  GEOCAL_SERIALIZABLE();
};
}

GEOCAL_EXPORT_KEY(OrbitQuaternionListOffset);
GEOCAL_EXPORT_KEY(OrbitScCoorOffset);
