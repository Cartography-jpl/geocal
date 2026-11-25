#pragma once
#include "orbit.h"
#include "time_table.h"
#include <map>
#include <mutex>

namespace GeoCal {
class OrbitQuaternionListOffset; // Forward Declaration.

/****************************************************************/ /**
  This is an implementation of an Orbit that is a list of
  QuaternionOrbitData values. For times that fall between these
  values, we interpolate to get the OrbitData.

  Note that for some classes the calculation of the full list of
  QuaternionOrbitData might not be needed, for example an Orbit file
  covering a full day of which we are only using a subset of the
  data. To support this, we allow a lazy evaluation of the
  QuaternionOrbitData. It can initially be supplied as a null
  std::shared_ptr, and when we encounter a null we call the function 
  orbit_data_create. This function should be overriden by a derived
  class to supply the calculation of a QuaternionOrbitData for a
  particular time on demand.

  A note about AutoDerivative in the underlying Orbit. For the orbit
  creation (orbit_data_create) we use a constant time only. This is
  really just what we mean by doing a time interpolation. We select
  points at a specific, exact time - t0, t1, t2, etc.  No derivatives,
  the times are exact constants. However, when we interpolate to time
  t using orbit data at t0 and t1, that is where the derivative enters
  in. So we propagate time gradients through the linear interpolation
  in orbit_data.  Note that this *is* the time behavior of
  OrbitQuaterntionList, even if it isn’t the derivative of the
  underlying orbit.  This is one differences in using a
  OrbitQuaternionList vs. some other Orbit - the time behavior is by
  design linear.

  So you should calculate your quaternions in orbit_data_create using
  AutoDerivative (if the orbit supports it and has parameters), but
  hold time constant (either don’t include as one of the gradient
  variables, or give it a gradient of zero).  The OrbitQuaternionList
  will then given the correct gradients of how *it* behaves, even if
  this isn’t the same gradient you would have gotten from the
  underlying Orbit.

  Thread safety: the const functions can be called from several
  threads at once (if orbit_data_create can be, as it can in the classes
  here). A null entry is filled in once, by check_lazy_evaluation,
  under a lock. A derived class must call check_lazy_evaluation on an
  entry that may be null before reading it (an entry set in the
  constructor can be read directly), and must not change
  orbit_data_map after its constructor except through
  check_lazy_evaluation. set_min_time, set_max_time,
  OrbitListCache::notify_update and loading from an archive can't be
  called while another thread uses the object.

  For a list made from CartesianFixed data, orbit_data's results can
  depend on which entries have their CartesianInertial values, and so
  on what other threads did first, if some entries got them and others
  didn't (see QuaternionOrbitData). Lists made from CartesianInertial
  data (e.g., OrbitArray, or an OrbitListCache of a KeplerOrbit) don't
  have this.
*******************************************************************/

class OrbitQuaternionList : public Orbit {
public:
  GEOCAL_THREAD_SAFE(OrbitQuaternionList)
  // orbit_data_map isn't listed: const functions fill it lazily.
  //-----------------------------------------------------------------------
  /// Constructor that takes a list of QuaternionOrbitData values. Note
  /// that the data doesn't need to be sorted, we handle sorting as we
  /// ingest the data.
  ///
  /// The pointers can't be null (the time of each is needed here); a
  /// derived class doing lazy evaluation fills in orbit_data_map with
  /// null entries itself (see description of class for details).
  //-----------------------------------------------------------------------

  explicit OrbitQuaternionList(
      const std::vector<std::shared_ptr<QuaternionOrbitData>>& Data)
  {
    initialize(Data.begin(), Data.end());
  }

  //-----------------------------------------------------------------------
  /// Constructor that takes a list of QuaternionOrbitData values. Note
  /// that the data doesn't need to be sorted, we handle sorting as we
  /// ingest the data.
  ///
  /// The pointers can't be null (the time of each is needed here); a
  /// derived class doing lazy evaluation fills in orbit_data_map with
  /// null entries itself (see description of class for details).
  //-----------------------------------------------------------------------

  template<class iterator> OrbitQuaternionList(iterator ibeg, iterator iend)
  {
    initialize(ibeg, iend);
  }

  //-----------------------------------------------------------------------
  /// It can be useful in some cases to modify the min_time and
  /// max_time. For example, we don't usually allow extrapolation
  /// outside of the range of orbit data, but in some case this might be
  /// desirable (e.g., orbit data doesn't fully cover our image data,
  /// but will if we extrapolate a short ways).
  //-----------------------------------------------------------------------

  void set_min_time(const Time& T) { min_tm = T; }

  //-----------------------------------------------------------------------
  /// It can be useful in some cases to modify the min_time and
  /// max_time. For example, we don't usually allow extrapolation
  /// outside of the range of orbit data, but in some case this might be
  /// desirable (e.g., orbit data doesn't fully cover our image data,
  /// but will if we extrapolate a short ways).
  //-----------------------------------------------------------------------

  void set_max_time(const Time& T) { max_tm = T; }

  std::shared_ptr<OrbitData> orbit_data(Time T) const override;
  std::shared_ptr<OrbitData>
  orbit_data(const TimeWithDerivative& T) const override;
  void print(std::ostream& Os) const override;

  std::vector<std::shared_ptr<QuaternionOrbitData>>
  quaternion_orbit_data() const;
  std::vector<std::shared_ptr<Time>> quaternion_orbit_data_time() const;

  //-----------------------------------------------------------------------
  /// Python will sometime crash with quaternion_orbit_data if it is
  /// larger, probably just a SWIG sort of bug. But for use with python,
  /// supply a function that returns the data directly for an
  /// index. This is redundant for C++, just call quaternion_orbit_data
  /// and index the results. But this is useful for python.
  //-----------------------------------------------------------------------

  std::shared_ptr<QuaternionOrbitData> quaternion_orbit_data_i(int I) const
  {
    range_check(I, 0, static_cast<int>(orbit_data_map.size()));
    auto i = std::next(orbit_data_map.begin(), I);
    check_lazy_evaluation(i);
    return i->second;
  }
  int quaternion_orbit_data_size() const
  {
    return static_cast<int>(orbit_data_map.size());
  }

  // Specialization of sc_look_vector, which turns out to be a bottle
  // neck in the Ipi code
  using Orbit::sc_look_vector; // Only override one of these functions
  virtual ScLookVector sc_look_vector(Time T, const CartesianFixed& Pt) const;
  std::shared_ptr<CartesianFixed> position_cf(Time T) const override;
protected:
  friend class OrbitQuaternionListOffset;
  virtual void interpolate_or_extrapolate_data(
      Time T, std::shared_ptr<GeoCal::QuaternionOrbitData>& Q1,
      std::shared_ptr<GeoCal::QuaternionOrbitData>& Q2) const;

  //-----------------------------------------------------------------------
  /// Derived classes can override this to create orbit data on demand
  /// to support lazy evaluation.
  //-----------------------------------------------------------------------

  virtual std::shared_ptr<QuaternionOrbitData>
  orbit_data_create([[maybe_unused]] Time T) const
  {
    // Derived classes should fill this in
    throw Exception("orbit_data_create not implemented");
  }

  //-----------------------------------------------------------------------
  /// Default Constructor. Derived classes should call initialize.
  //-----------------------------------------------------------------------

  OrbitQuaternionList() = default;

  //-----------------------------------------------------------------------
  /// If derived classes have filled in the orbit_data_map map, then can
  /// call this function to finish the class initialization.
  //-----------------------------------------------------------------------

  void initialize()
  {
    if(orbit_data_map.empty())
      throw Exception(
          "OrbitQuaternionList needs at least one orbit data point");
    min_tm = orbit_data_map.begin()->first;
    max_tm = orbit_data_map.rbegin()->first;
  }

  using time_map = std::map<Time, std::shared_ptr<QuaternionOrbitData>>;
  mutable time_map orbit_data_map;

  //-----------------------------------------------------------------------
  /// Fill in the entry i points to if it is null (lazy evaluation).
  /// Call this before reading i->second: after it returns, the entry is
  /// set and no other thread changes it.
  //-----------------------------------------------------------------------

  void check_lazy_evaluation(time_map::iterator i) const
  {
    {
      std::scoped_lock lck(lazy_mutex);
      if(i->second)
        return;
    }
    // Made without the lock, since orbit_data_create can be slow. Two
    // threads may both make an entry; the first one stored is kept.
    std::shared_ptr<QuaternionOrbitData> od = orbit_data_create(i->first);
    std::scoped_lock lck(lazy_mutex);
    if(!i->second)
      i->second = std::move(od);
  }

  //-----------------------------------------------------------------------
  /// Guards the entries of orbit_data_map (not the map's structure,
  /// which is fixed after the constructor).
  //-----------------------------------------------------------------------

  mutable std::mutex lazy_mutex;

  //-----------------------------------------------------------------------
  /// This version of initialize fills in orbit_data_map and then does
  /// the parent class initialization.
  //-----------------------------------------------------------------------

  template<class iterator> void initialize(iterator ibeg, iterator iend)
  {
    for(iterator i = ibeg; i != iend; ++i) {
      if(!*i)
        throw Exception("OrbitQuaternionList was given a null "
                        "QuaternionOrbitData");
      orbit_data_map[(*i)->time()] = *i;
    }
    initialize();
  }
  GEOCAL_SERIALIZABLE();
};

/****************************************************************/ /**
  Some orbits are expensive to calculate (e.g., SpicePlanetOrbit).
  Often it is perfectly fine to only calculate this at some fixed set
  of times and then interpolate, which can be significantly faster.
  This class supports this.

  Thread safety: as OrbitQuaternionList, if the underlying orbit can be
  used from several threads at once.
*******************************************************************/

class OrbitListCache : public OrbitQuaternionList, public Observer<Orbit> {
public:
  //-----------------------------------------------------------------------
  /// Create a OrbitListCache that calculates the orbit at each time
  /// found for image coordinate line from Tt.min_line() to
  /// tt.max_line() for the given sample. We cache the orbit data. If
  /// the underlying orbit changes, we throw away the cached values.
  //-----------------------------------------------------------------------

  OrbitListCache(const std::shared_ptr<Orbit>& Orbit_underlying,
                 const std::shared_ptr<TimeTable>& Tt, double Sample = 0.0)
    : orbit_underlying_(Orbit_underlying), tt(Tt), sample_(Sample)
  {
    init();
  }

  void notify_update([[maybe_unused]] const Orbit& Orb) override
  {
    notify_update();
  }
  void notify_update() override;
  void print(std::ostream& Os) const override;

  //-----------------------------------------------------------------------
  /// Underlying orbit.
  //-----------------------------------------------------------------------

  const std::shared_ptr<Orbit>& orbit_underlying() const
  {
    return orbit_underlying_;
  }

  //-----------------------------------------------------------------------
  /// Time table we sample orbit at.
  //-----------------------------------------------------------------------

  const std::shared_ptr<TimeTable>& time_table() const { return tt; }

  //-----------------------------------------------------------------------
  /// Sample we use with time table.
  //-----------------------------------------------------------------------
  double sample() const { return sample_; }
protected:
  std::shared_ptr<QuaternionOrbitData> orbit_data_create(Time T) const override;
  OrbitListCache() = default;
private:
  void init();
  std::shared_ptr<Orbit> orbit_underlying_;
  std::shared_ptr<TimeTable> tt;
  double sample_{};
  GEOCAL_SERIALIZABLE_WITH_SPLIT();
};
}

GEOCAL_EXPORT_KEY(OrbitQuaternionList);
GEOCAL_EXPORT_KEY(OrbitListCache);
