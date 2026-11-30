#pragma once
#include "printable.h"
#include "ecr.h"
#include <blitz/array.h>
#include <memory>

namespace GeoCal {
class RasterImage; // Forward declaration.

/****************************************************************/ /**
  This class is used to do ray casting, determining what in instrument
  is looking at on the ground (e.g., a camera at a particular
  pose). This includes the calculation of obscuration. 

  This class chooses what order it is going to go through the various
  camera positions. You can step to the next position, getting the
  ground locations for that position, by calling "next_position". All
  positions have been stepped through from start_position() to
  start_position() + number_position() - 1 (in whatever order the
  class wants) when last_position() returns true.The current position
  can be queried by "current_position". The mapping of position to
  something like image line depends on the particular derived class
  used, so for example a push broom camera might have the position
  corresponding to line number.
*******************************************************************/
class RayCaster : public Printable<RayCaster> {
public:
  //-----------------------------------------------------------------------
  /// Default constructor.
  //-----------------------------------------------------------------------
  explicit RayCaster(
      const std::shared_ptr<CartesianFixed>& Cf = std::make_shared<Ecr>())
    : cf(Cf)
  {
  }

  //-----------------------------------------------------------------------
  /// The CartesianFixed object that we are using for the
  /// RayCaster, for example Ecr for the earth.
  //-----------------------------------------------------------------------

  const std::shared_ptr<CartesianFixed>& cartesian_fixed() const { return cf; }

  //-----------------------------------------------------------------------
  /// The smallest position covered by this class.
  //-----------------------------------------------------------------------

  virtual int start_position() const = 0;

  //-----------------------------------------------------------------------
  /// The image sample of index 0 in the second dimension of
  /// next_position's result (0 unless the caster covers only part of
  /// the samples, e.g., IgcRayCaster with a Start_sample).
  //-----------------------------------------------------------------------

  virtual int start_sample() const { return 0; }

  //-----------------------------------------------------------------------
  /// The number of position covered by this class.
  //-----------------------------------------------------------------------

  virtual int number_position() const = 0;

  //-----------------------------------------------------------------------
  /// Returns true when we have stepped through all positions from
  /// start_position() to start_position() + number_position() - 1
  //-----------------------------------------------------------------------

  virtual bool last_position() const = 0;

  //-----------------------------------------------------------------------
  /// The position that was last returned by next_position
  //-----------------------------------------------------------------------

  virtual int current_position() const = 0;

  //-----------------------------------------------------------------------

  /// Return the ground locations seen at the next position. This is
  /// This is nline x nsamp x nsub_line x nsub_sample x
  /// nintegration_step x 3 in size, where we give the ground location
  /// as a CartesianFixed coordinate (e.g., Ecr for the Earth).
  ///
  /// Note that this array should be considered "owned" by this class,
  /// code calling this class should copy this data if it wants to make
  /// any modifications to the underlying data.
  //-----------------------------------------------------------------------

  virtual blitz::Array<double, 6> next_position() = 0;

  blitz::Array<double, 2> next_radiance(const RasterImage& Surface_rad,
                                        double Fill_value = 0.0);

  //-----------------------------------------------------------------------
  /// Print to a stream.
  //-----------------------------------------------------------------------

  virtual void print(std::ostream& Os) const = 0;

  //-----------------------------------------------------------------------
  /// Shape that will be returned by next_position.
  //-----------------------------------------------------------------------

  virtual int shape(int I) const = 0;

  //-----------------------------------------------------------------------
  /// A new RayCaster like this one (same settings, at its first
  /// position), for the Number_position positions from Start_position,
  /// a part of this one's range starting at a multiple of
  /// position_step(). Lets the positions be cast in parts, in parallel
  /// (RayCasterResampler::ray_cast_step). Null (the default) if the
  /// class can't do this.
  ///
  /// A caster may use what it found at one position as the starting
  /// guess for the next, so casting in parts can give slightly
  /// different results, within the intersection resolution.
  //-----------------------------------------------------------------------

  virtual std::shared_ptr<RayCaster> subset(int Start_position,
                                            int Number_position) const
  {
    (void)Start_position;
    (void)Number_position;
    return {};
  }

  //-----------------------------------------------------------------------
  /// The step subset's Start_position and Number_position must be
  /// multiples of.
  //-----------------------------------------------------------------------

  virtual int position_step() const { return 1; }

  //-----------------------------------------------------------------------
  /// THREAD_SAFE if several threads can call subset at once and use
  /// the casters it returns (one each). A RayCaster itself changes as
  /// it steps, so it isn't thread safe; this is about what it uses.
  /// The default: NOT_THREAD_SAFE.
  //-----------------------------------------------------------------------

  virtual ThreadSafety subset_thread_safety() const
  {
    return ThreadSafety::NOT_THREAD_SAFE;
  }
protected:
  std::shared_ptr<CartesianFixed> cf;
private:
  blitz::Array<double, 2> rad;
  GEOCAL_SERIALIZABLE();
};
}
GEOCAL_EXPORT_KEY(RayCaster);
