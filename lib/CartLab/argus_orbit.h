#pragma once
#include "aircraft_orbit_data.h"
#include "archive_path.h"
#include "orbit_quaternion_list.h"
#include "geodetic.h"
#include "gdal_raster_image.h"
#include <map>
#include <mutex>
#include <memory>
#include <utility>

namespace GeoCal {
/****************************************************************/ /**
  This is a single ARGUS navigation file record. In addition to the
  normal things in an OrbitData class, this contains some other
  metadata. This matches what is stored in the ARGUS CSV navigation
  file. The additional information is the file name of the JPEG image
  file collected by the camera and the camera number.

  Note that we don't have access to a direct measurement of the 
  velocity. Rather than trying to do some clever estimate of the
  velocity, we just set it to 0. 

  Thread safety: the OrbitData functions are like AircraftOrbitData's.
  image() opens the file the first time it's needed and keeps it,
  under a lock, but the images it returns share one GDAL dataset, so
  use them from one thread at a time.
*******************************************************************/

class ArgusOrbitData : public AircraftOrbitData {
public:
  //-----------------------------------------------------------------------
  /// Constructor
  //-----------------------------------------------------------------------

  ArgusOrbitData(const Time& Tm, const std::string& File_name,
                 int Camera_number, const Geodetic& Position,
                 const std::array<double, 3>& Vel_fixed, double Roll,
                 double Pitch, double Heading)
    : AircraftOrbitData(Tm, Position, Vel_fixed, Roll, Pitch, Heading),
      camera_number_(Camera_number), file_name_(File_name)
  {
  }
  void print(std::ostream& Os) const override;

  //-----------------------------------------------------------------------
  /// File with JPEG data, as given (to the constructor, or in the
  /// archive this was read from), so it may be relative. A name given
  /// while an ArgusOrbit is loaded is relative to the archive's
  /// directory, as is its CSV file.
  //-----------------------------------------------------------------------

  const std::string& file_name() const { return file_name_.written(); }

  //-----------------------------------------------------------------------
  /// The path of the JPEG file image() opens (see ArchivePath).
  //-----------------------------------------------------------------------

  const std::string& resolved_file_name() const
  {
    return file_name_.resolved();
  }

  std::shared_ptr<GdalRasterImage> image(int band = 1) const;

  void save_ortho(const MapInfo& Mi, const Camera& Cam, const Dem& D,
                  const std::string& Fname, const std::string& Type,
                  int Border = 10, int Grid_spacing = 1) const;
  void add_ortho_to_image(const std::shared_ptr<RasterImage>& M1,
                          const std::shared_ptr<RasterImage>& M2,
                          const std::shared_ptr<RasterImage>& M3,
                          const Camera& Cam, const Dem& D,
                          int Border = 10) const;
  static void mosaic(const std::vector<std::shared_ptr<ArgusOrbitData>>& Od,
                     const std::vector<std::shared_ptr<Camera>>& Cam,
                     const Dem& D, const MapInfo& Mi, const std::string& Fname,
                     const std::string& Type, int Border = 10);

  //-----------------------------------------------------------------------
  /// Camera number. This is 1 - 13.
  //-----------------------------------------------------------------------

  int camera_number() const { return camera_number_; }

protected:
  ArgusOrbitData() = default;
private:
  static void save_to_file(const std::string& Fname, const RasterImage& M1,
                           const RasterImage& M2, const RasterImage& M3,
                           const std::string& Type);
  int camera_number_{};
  ArchivePath file_name_;
  mutable std::shared_ptr<GDALDataset> gdal_data_;
  mutable std::mutex gdal_data_mutex_;
  GEOCAL_SERIALIZABLE_SPLIT();
};

/****************************************************************/ /**
  This read a CSV navigation file and uses it to generate a Orbit. 
  We access the data in two ways. The first is the standard time 
  index, giving a OrbitData for that time (interpolating if needed).
  The second is by "row" and camera number. All the orbit data for a
  given row were acquired at nearly the same time. A row contains data
  for 1 or more cameras - once the instrument is fully working a row
  has data for cameras 1 through 13. We return a ArgusOrbitData, which
  in addition to having the normal OrbitData stuff has additional
  metadata information.
*******************************************************************/

class ArgusOrbit : public OrbitQuaternionList {
public:
  explicit ArgusOrbit(const std::string& Fname);
  void print(std::ostream& Os) const override;

  std::shared_ptr<ArgusOrbitData> nav(int row, int camera_num) const;

  double focal_length(int camera_num) const;

  //-----------------------------------------------------------------------
  /// Number of rows of data we have.
  //-----------------------------------------------------------------------

  int number_row() const { return number_row_; }
  const std::string& file_name() const { return fname.written(); }

  //-----------------------------------------------------------------------
  /// The absolute path of the file we read (see ArchivePath).
  //-----------------------------------------------------------------------

  const std::string& resolved_file_name() const { return fname.resolved(); }
protected:
  ArgusOrbit() = default;
private:
  void init(const std::string& Fname);
  ArchivePath fname;
  /// Tolerance in seconds for two orbit data records to be in the same
  /// "row"
  static constexpr double row_time_tolerance = 0.2;

  /// Same data as in orbit_data_map, but arranged by "row, camera". Data
  /// for different cameras that are within row_time_tolerance are
  /// considered to be in the same row.

  using row_map =
      std::map<std::pair<int, int>, std::shared_ptr<ArgusOrbitData>>;
  row_map row_data;
  /// Number of rows we have.
  int number_row_{};
  GEOCAL_SERIALIZABLE_SPLIT();
};
}

GEOCAL_EXPORT_KEY(ArgusOrbitData);
GEOCAL_EXPORT_KEY(ArgusOrbit);
