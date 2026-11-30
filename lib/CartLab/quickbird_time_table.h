#pragma once
#include "time_table.h"
#include "archive_path.h"
#include <map>
#include <utility>
#include <istream>
#include <string>

namespace GeoCal {
/****************************************************************/ /**
  This reads a quickbird .IMD file to get time table information.

  Note that Quickbird uses the same convention that we use in our
  code, an integer location is the center of a pixel. So (0, 0) is the
  center of the upper left pixel.
*******************************************************************/

class QuickBirdTimeTable : public TimeTable {
public:
  explicit QuickBirdTimeTable(const std::string& Fname);
  ImageCoordinate image_coordinate(Time T,
                                   const FrameCoordinate& F) const override;
  ImageCoordinateWithDerivative image_coordinate_with_derivative(
      const TimeWithDerivative& T,
      const FrameCoordinateWithDerivative& F) const override;
  void time(const ImageCoordinate& Ic, Time& T,
            FrameCoordinate& F) const override;
  void time_with_derivative(const ImageCoordinateWithDerivative& Ic,
                            TimeWithDerivative& T,
                            FrameCoordinateWithDerivative& F) const override;

  //-----------------------------------------------------------------------
  /// Underlying file name.
  //-----------------------------------------------------------------------

  const std::string& file_name() const { return fname.written(); }

  //-----------------------------------------------------------------------
  /// The absolute path of the file we read (see ArchivePath).
  //-----------------------------------------------------------------------

  const std::string& resolved_file_name() const { return fname.resolved(); }

  //-----------------------------------------------------------------------
  /// Minimum line table is valid for.
  //-----------------------------------------------------------------------

  int min_line() const override { return minl; }

  //-----------------------------------------------------------------------
  /// Maximum line table is valid for.
  //-----------------------------------------------------------------------

  int max_line() const override { return maxl; }

  //-----------------------------------------------------------------------
  /// Minimum time table is valid for.
  //-----------------------------------------------------------------------

  Time min_time() const override { return mint; }

  //-----------------------------------------------------------------------
  /// Maximum time table is valid for.
  //-----------------------------------------------------------------------

  Time max_time() const override { return maxt; }

  void print(std::ostream& Os) const override;
private:
  ArchivePath fname;
  int minl{};
  int maxl{};
  Time mint;
  Time maxt;
  struct Interval {
    Interval() = default;
    Interval(Time Tstart, int Lstart, double Tspace)
      : tstart(std::move(Tstart)), lstart(Lstart), tspace(Tspace)
    {
    }
    Time tstart;
    int lstart{};
    double tspace{};
  };
  // This maps between line and time, and vice versa. Because of the
  // way map works, we index this by the *end* of the range that
  // Interval is valid for. This is because lower_bound(k) finds the
  // smallest key value kv >= k, so we can find the interval to use
  // easily.
  std::map<int, Interval> line_to_time;
  std::map<Time, Interval> time_to_line;
  void init(const std::string& Fname);
  void read_file(std::istream& in, std::string& reading);
  const Interval& interval_for_time(const Time& T) const;
  Time time_min_area() const;
  Time time_max_area() const;
protected:
  QuickBirdTimeTable() = default;
private:
  GEOCAL_SERIALIZABLE_SPLIT();
};

}

GEOCAL_EXPORT_KEY(QuickBirdTimeTable);
