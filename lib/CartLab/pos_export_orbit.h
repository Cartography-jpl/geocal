#pragma once
#include "orbit_quaternion_list.h"
#include "archive_path.h"
#include "aircraft_orbit_data.h"

namespace GeoCal {
/****************************************************************/ /**
  This read a POS export file to supply an Orbit. This is a text file
  that is written by the Applanix POS Export Utility.

  Note that the time in the POS export file is in GPS second of the
  week. This starts at midnight UTC time between Saturday and
  Sunday. Presumably if we happen to be flying at this time, the time
  will reset. We don't have any handling in place for this, we'll need
  to add handling if this ever becomes an issue.
*******************************************************************/
class PosExportOrbit : public OrbitQuaternionList {
public:
  PosExportOrbit(const std::string& Fname, const Time& Epoch);
  const AircraftOrbitData& aircraft_orbit_data(const Time& T) const;
  const std::string& file_name() const { return fname.written(); }

  //-----------------------------------------------------------------------
  /// The absolute path of the file we read (see ArchivePath).
  //-----------------------------------------------------------------------

  const std::string& resolved_file_name() const { return fname.resolved(); }
  const Time& file_epoch() const { return file_epoch_; }
protected:
  PosExportOrbit() = default;
private:
  void init(const std::string& Fname, const Time& Epoch);
  struct Point {
    Time t;
    Geodetic pos;
    double roll = 0, pitch = 0, heading = 0;
  };
  static Point parse_line(const Time& Epoch, const std::string& ln);
  ArchivePath fname;
  Time file_epoch_;
  GEOCAL_SERIALIZABLE_SPLIT();
};
}
GEOCAL_EXPORT_KEY(PosExportOrbit);
