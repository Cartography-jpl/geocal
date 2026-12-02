#pragma once
#include "time_table.h"

namespace GeoCal {
/****************************************************************/ /**
  Time table for a rolling shutter with constant time spacing.
*******************************************************************/

class RollingShutterConstantTimeTable : public TimeTable {
public:
  RollingShutterConstantTimeTable(const Time& Min_time, const Time& Max_time,
                                  double Time_space = 40.8e-3)
    : min_t(Min_time), tspace(Time_space)
  {
    max_l = static_cast<int>(round((Max_time - Min_time) / tspace));
  }
  ImageCoordinate image_coordinate(Time T,
                                   const FrameCoordinate& F) const override
  {
    range_check_inclusive(T, min_time(), max_time());
    double line = (T - min_time()) / tspace;
    return ImageCoordinate(line, F.sample);
  }
  ImageCoordinateWithDerivative image_coordinate_with_derivative(
      const TimeWithDerivative& T,
      const FrameCoordinateWithDerivative& F) const override
  {
    range_check_inclusive(T.value(), min_time(), max_time());
    AutoDerivative<double> line = (T - min_time()) / tspace;
    return ImageCoordinateWithDerivative(line, F.sample);
  }
  void print(std::ostream& Os) const override
  {
    Os << "Rolling Shutter Constant spacing Time Table:\n"
       << "  Min line:     " << min_line() << "\n"
       << "  Max line:     " << max_line() << "\n"
       << "  Min time:     " << min_time() << "\n"
       << "  Max time:     " << max_time() << "\n"
       << "  Time spacing: " << tspace << "s\n";
  }
  void time(const ImageCoordinate& Ic, Time& T,
            FrameCoordinate& F) const override
  {
    // As the other time tables, one line beyond each end, so the outer
    // half of the edge pixels (RasterImage's pixel convention) is inside.
    range_check_inclusive(Ic.line, static_cast<double>(min_line()) - 1.0,
                          static_cast<double>(max_line()) + 1.0);
    T = min_time() + Ic.line * tspace;
    F = FrameCoordinate(Ic.line, Ic.sample);
  }
  void time_with_derivative(const ImageCoordinateWithDerivative& Ic,
                            TimeWithDerivative& T,
                            FrameCoordinateWithDerivative& F) const override
  {
    range_check_inclusive(Ic.line.value(),
                          static_cast<double>(min_line()) - 1.0,
                          static_cast<double>(max_line()) + 1.0);
    T = TimeWithDerivative(min_time()) + Ic.line * tspace;
    F = FrameCoordinateWithDerivative(Ic.line, Ic.sample);
  }
  int min_line() const override { return 0; }
  int max_line() const override { return max_l; }
  Time min_time() const override { return min_t; }
  Time max_time() const override { return min_t + tspace * max_l; }
  double time_space() const { return tspace; }
protected:
  RollingShutterConstantTimeTable() = default;
private:
  Time min_t;
  int max_l{};
  double tspace{};
  GEOCAL_SERIALIZABLE();
};

}

GEOCAL_EXPORT_KEY(RollingShutterConstantTimeTable);
