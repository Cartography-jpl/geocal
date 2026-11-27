#pragma once
#include "printable.h"
#include "geocal_time.h"
#include "frame_coordinate.h"
#include "image_coordinate.h"
#include "with_parameter.h"
#include <vector>

namespace GeoCal {
/****************************************************************/ /**
  This class is used to relate time to image line number and vice
  versa.

  Often the relationship is pretty simply, there is just a fixed time
  interval between one line and the next. However this class can be
  used to model any instrument complications that need to be modelled
  (e.g., missing lines, drift in spacing).

  Thread safety: depends on the derived class.
*******************************************************************/

class TimeTable : public Printable<TimeTable>, public WithParameter {
public:
  //-----------------------------------------------------------------------
  /// Default constructor.
  //-----------------------------------------------------------------------

  TimeTable() = default;

  //-----------------------------------------------------------------------
  /// Convert from Time and FrameCoordinate to ImageCoordinate.
  //-----------------------------------------------------------------------

  virtual ImageCoordinate image_coordinate(Time T,
                                           const FrameCoordinate& F) const = 0;

  //-----------------------------------------------------------------------
  /// Convert from Time and FrameCoordinate to ImageCoordinate.
  //-----------------------------------------------------------------------

  virtual ImageCoordinateWithDerivative image_coordinate_with_derivative(
      const TimeWithDerivative& T,
      const FrameCoordinateWithDerivative& F) const = 0;

  //-----------------------------------------------------------------------
  /// Convert from ImageCoordinate to Time and FrameCoordinate.
  //-----------------------------------------------------------------------

  virtual void time(const ImageCoordinate& Ic, Time& T,
                    FrameCoordinate& F) const = 0;

  //-----------------------------------------------------------------------
  /// Convert from ImageCoordinate to Time and FrameCoordinate.
  //-----------------------------------------------------------------------

  virtual void time_with_derivative(const ImageCoordinateWithDerivative& Ic,
                                    TimeWithDerivative& T,
                                    FrameCoordinateWithDerivative& F) const = 0;

  virtual void time_acquisition(const Time& T, const FrameCoordinate& Fc,
                                Time& T1, Time& T2) const;

  //-----------------------------------------------------------------------
  /// Minimum line table is valid for.
  //-----------------------------------------------------------------------

  virtual int min_line() const = 0;

  //-----------------------------------------------------------------------
  /// Maximum line table is valid for.
  //-----------------------------------------------------------------------

  virtual int max_line() const = 0;

  //-----------------------------------------------------------------------
  /// Minimum time table is valid for.
  ///
  /// *Note* often padding is added, so this is not necessarily the time
  /// of the minimum line.
  ///
  /// Also, there is no requirement that the time table is in increasing
  /// time, or is even monotonic. So the min_time is the minimum time
  /// that image_coordinate is valid for, not necessarily the time for
  /// the minimum line.
  //-----------------------------------------------------------------------

  virtual Time min_time() const = 0;

  //-----------------------------------------------------------------------
  /// Maximum time table is valid for.
  ///
  /// *Note* often padding is added, so this is not necessarily the time
  /// of the maximum line.
  ///
  /// Also, there is no requirement that the time table is in increasing
  /// time, or is even monotonic. So the max_time is the maximum time
  /// that image_coordinate is valid for, not necessarily the time for
  /// the maximum line.
  //-----------------------------------------------------------------------

  virtual Time max_time() const = 0;

  virtual void print(std::ostream& Os) const = 0;
private:
  GEOCAL_SERIALIZABLE();
};

/****************************************************************/ /**
  This is a time table that has a constant spacing between lines.

  Thread safety: marked thread safe (GEOCAL_THREAD_SAFE): the const functions
  can be called from several threads at once, if the objects it
  holds can (thread_safety() checks the whole object).
*******************************************************************/

class ConstantSpacingTimeTable : public TimeTable {
public:
  GEOCAL_THREAD_SAFE(ConstantSpacingTimeTable)
  ConstantSpacingTimeTable(const Time& Time_min_line, const Time& Time_max_line,
                           double Time_space = 40.8e-3);
  ImageCoordinate image_coordinate(Time T,
                                   const FrameCoordinate& F) const override;
  ImageCoordinateWithDerivative image_coordinate_with_derivative(
      const TimeWithDerivative& T,
      const FrameCoordinateWithDerivative& F) const override;
  void print(std::ostream& Os) const override;
  void time(const ImageCoordinate& Ic, Time& T,
            FrameCoordinate& F) const override;
  void time_with_derivative(const ImageCoordinateWithDerivative& Ic,
                            TimeWithDerivative& T,
                            FrameCoordinateWithDerivative& F) const override;

  //-----------------------------------------------------------------------
  /// Minimum line table is valid for.
  //-----------------------------------------------------------------------

  int min_line() const override { return 0; }

  //-----------------------------------------------------------------------
  /// Maximum line table is valid for.
  //-----------------------------------------------------------------------

  int max_line() const override { return max_l; }

  //-----------------------------------------------------------------------
  /// Minimum time table is valid for.
  ///
  /// Note we often have trouble with boundary cases, so something like
  /// like a time 1ms before the end edge of this time table. We add
  /// a border of tspace to the min_time.
  //-----------------------------------------------------------------------

  Time min_time() const override
  {
    return (tspace > 0 ? t_min_line - tspace
                       : t_min_line + tspace * max_l + tspace);
  }

  //-----------------------------------------------------------------------
  /// Maximum time table is valid for.
  ///
  /// Note we often have trouble with boundary cases, so something like
  /// like a time 1ms before the end edge of this time table. We add
  /// a border of tspace to the max_time.
  //-----------------------------------------------------------------------

  Time max_time() const override
  {
    return (tspace > 0 ? t_min_line + tspace * max_l + tspace
                       : t_min_line - tspace);
  }
  double time_space() const { return tspace; }
private:
  Time t_min_line;
  int max_l{};
  double tspace{};
  ConstantSpacingTimeTable() = default;
  GEOCAL_SERIALIZABLE();
};

/****************************************************************/ /**
  Very similar to a ConstantSpacingTimeTable, but we have one than
  one frame line per time. This is like the time table for a 
  push frame camera.
*******************************************************************/

class ConstantSpacingFrameletTimeTable : public TimeTable {
public:
  ConstantSpacingFrameletTimeTable(const Time& Time_min_line,
                                   const Time& Time_max_line, int Framelet_size,
                                   double Time_space);
  ImageCoordinate image_coordinate(Time T,
                                   const FrameCoordinate& F) const override;
  ImageCoordinateWithDerivative image_coordinate_with_derivative(
      const TimeWithDerivative& T,
      const FrameCoordinateWithDerivative& F) const override;
  void print(std::ostream& Os) const override;
  void time(const ImageCoordinate& Ic, Time& T,
            FrameCoordinate& F) const override;
  void time_with_derivative(const ImageCoordinateWithDerivative& Ic,
                            TimeWithDerivative& T,
                            FrameCoordinateWithDerivative& F) const override;
  void time_acquisition(const Time& T, const FrameCoordinate& Fc, Time& T1,
                        Time& T2) const override;

  //-----------------------------------------------------------------------
  /// Minimum line table is valid for.
  //-----------------------------------------------------------------------

  int min_line() const override { return 0; }

  //-----------------------------------------------------------------------
  /// Maximum line table is valid for.
  //-----------------------------------------------------------------------

  int max_line() const override { return max_l; }

  //-----------------------------------------------------------------------
  /// Minimum time table is valid for.
  ///
  /// Note we often have trouble with boundary cases, so something like
  /// like a time 1ms before the end edge of this time table. We add
  /// a border of tspace to the min_time.
  //-----------------------------------------------------------------------

  Time min_time() const override
  {
    return (tspace > 0 ? t_min_line - tspace
                       : t_min_line + tspace * number_framelet());
  }

  //-----------------------------------------------------------------------
  /// Maximum time table is valid for.
  ///
  /// Note we often have trouble with boundary cases, so something like
  /// like a time 1ms before the end edge of this time table. We add
  /// a border of tspace to the max_time.
  //-----------------------------------------------------------------------

  Time max_time() const override
  {
    return (tspace > 0 ? t_min_line + tspace * number_framelet()
                       : t_min_line - tspace);
  }
  int number_framelet() const { return (max_l + 1) / framelet_size_; }
  double time_space() const { return tspace; }
  int framelet_size() const { return framelet_size_; }
private:
  Time t_min_line;
  int max_l{};
  int framelet_size_{};
  double tspace{};
  ConstantSpacingFrameletTimeTable() = default;
  GEOCAL_SERIALIZABLE();
};

/****************************************************************/ /**
  This is a time table that has a time associated with each line.
*******************************************************************/

class MeasuredTimeTable : public TimeTable {
public:
  explicit MeasuredTimeTable(const std::vector<Time>& Time_list,
                             int Min_line = 0);
  ImageCoordinate image_coordinate(Time T,
                                   const FrameCoordinate& F) const override;
  ImageCoordinateWithDerivative image_coordinate_with_derivative(
      const TimeWithDerivative& T,
      const FrameCoordinateWithDerivative& F) const override;
  void print(std::ostream& Os) const override;
  void time(const ImageCoordinate& Ic, Time& T,
            FrameCoordinate& F) const override;
  void time_with_derivative(const ImageCoordinateWithDerivative& Ic,
                            TimeWithDerivative& T,
                            FrameCoordinateWithDerivative& F) const override;

  //-----------------------------------------------------------------------
  /// Minimum line table is valid for.
  //-----------------------------------------------------------------------

  int min_line() const override { return min_line_; }

  //-----------------------------------------------------------------------
  /// Maximum line table is valid for.
  //-----------------------------------------------------------------------

  int max_line() const override
  {
    return min_line_ + static_cast<int>(tlist.size()) - 3;
  }

  //-----------------------------------------------------------------------
  /// Minimum time table is valid for.
  ///
  /// Note padding has been added, this is *not* the time of min_line.
  //-----------------------------------------------------------------------

  Time min_time() const override { return tlist.front(); }

  //-----------------------------------------------------------------------
  /// Maximum time table is valid for.
  ///
  /// Note padding has been added, this is *not* the time of max_line.
  //-----------------------------------------------------------------------

  Time max_time() const override { return tlist.back(); }

  //-----------------------------------------------------------------------
  /// List of times. Note that std::vector<Time> doesn't play well with
  /// python for reasons I've not bothered to track down. So instead we
  /// just provide access to the underlying list and have python set
  /// this up.
  //-----------------------------------------------------------------------
  int size_time_list() const { return static_cast<int>(tlist.size()); }
  Time time_list(int i) const
  {
    range_check(i, 0, size_time_list());
    return tlist[static_cast<std::size_t>(i)];
  }
protected:
  int min_line_{};
  std::vector<Time> tlist;
  MeasuredTimeTable() = default;
  GEOCAL_SERIALIZABLE();
};

}

GEOCAL_EXPORT_KEY(TimeTable);
GEOCAL_EXPORT_KEY(ConstantSpacingTimeTable);
GEOCAL_EXPORT_KEY(ConstantSpacingFrameletTimeTable);
GEOCAL_EXPORT_KEY(MeasuredTimeTable);
