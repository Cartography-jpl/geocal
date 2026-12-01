#pragma once
#include "orbit.h"             // Definition of Orbit
#include "mspi_gimbal.h"       // Definition of MspiGimbal.
#include "gdal_raster_image.h" // Definition of GdalRasterImage
#include "geocal_datum.h"      // Definition of Datum
#include "aircraft_orbit_data.h"
#include "archive_path.h"
// Definition of VerticalDefinition.
#include "air_mspi_file.h"
#include <mutex>
#include <utility>

namespace GeoCal {
/****************************************************************/ /**
  Simple structure that describes navigation data at a point in time.
*******************************************************************/
class AirMspiNavData : public Printable<AirMspiNavData> {
public:
  AirMspiNavData() = default;
  AirMspiNavData(const blitz::Array<double, 1>& Raw_data, const Datum& datum,
                 bool Old_format);
  Geodetic position;
  /// Velocity in m/s
  std::array<double, 3> velocity{};
  /// YPR in radians
  std::array<double, 3> ypr{};
  /// YPR rate in radians/second
  std::array<double, 3> ypr_rate{};
  // Gimbal position in radians;
  double gimbal_pos{};
  // Gimbal velocity in radians/second
  double gimbal_vel{};
  void print(std::ostream& Os) const;

  static AirMspiNavData interpolate(const AirMspiNavData& N1,
                                    const AirMspiNavData& N2, double f);
private:
  static double interpolate_angle(double v1, double v2, double f);
};

/****************************************************************/ /**
  This reads the AirMSPI orbit file.

  As an implementation detail, we use GDAL to read the data. This
  isn't really an image, but by doing this we don't need to bother
  developing all the mechanism for reading/writing HDF files. May
  want to revisit this if we actually do develop that, since there 
  is no reason other than convenience to use GDAL here.

  Thread safety: the const functions can be called from several threads
  at once. The orbit file (read through GDAL), the tiles read from it
  and the orbit data made for each index are used under one lock; the
  orbit data is made without it, and the first one stored for an index
  is kept. A gimbal change (notify_update) and archive load need
  exclusive use.
*******************************************************************/

class AirMspiOrbit : public Orbit, public Observer<MspiGimbal> {
public:
  AirMspiOrbit(
      const std::string& Fname, const std::shared_ptr<MspiGimbal>& Gim,
      const std::shared_ptr<Datum>& D = std::shared_ptr<Datum>(new NoDatum()),
      AircraftOrbitData::VerticalDefinition Def =
          AircraftOrbitData::GEODETIC_VERTICAL);

  //-----------------------------------------------------------------------
  /// The data version.
  //-----------------------------------------------------------------------

  std::string data_version() const
  {
    std::scoped_lock lck(data_mutex);
    return data->metadata<std::string>("AIRMISR_NAVIGATION_DATA_VERSION");
  }

  //-----------------------------------------------------------------------
  /// File name for data.
  //-----------------------------------------------------------------------

  std::string file_name() const { return file_name_.written(); }

  //-----------------------------------------------------------------------
  /// The absolute path of the data file (see ArchivePath).
  //-----------------------------------------------------------------------

  std::string resolved_file_name() const { return file_name_.resolved(); }

  //-----------------------------------------------------------------------
  /// Datum the raw height is relative to.
  //-----------------------------------------------------------------------

  const std::shared_ptr<Datum>& datum() const { return datum_; }

  //-----------------------------------------------------------------------
  /// Flight description.
  //-----------------------------------------------------------------------

  std::string flight_description() const
  {
    std::scoped_lock lck(data_mutex);
    return data->metadata<std::string>("flight_description");
  }

  AirMspiNavData nav_data(int Index) const;
  AirMspiNavData nav_data(const Time& T) const;

  //-----------------------------------------------------------------------
  /// Return the gimbal position at time T in degrees.
  //-----------------------------------------------------------------------

  double gimbal_position(const Time& T) const
  {
    return nav_data(T).gimbal_pos * GeoCal::Constant::rad_to_deg;
  }

  std::shared_ptr<QuaternionOrbitData> orbit_data_index(int Index) const;
  std::shared_ptr<QuaternionOrbitData>
  orbit_data_index_with_derivative(int Index) const;
  std::shared_ptr<CartesianFixed> position_cf(Time T) const override;

  //-----------------------------------------------------------------------
  /// Spacing in time between measurements. This is in seconds.
  //-----------------------------------------------------------------------

  double time_spacing() const { return tspace_; }

  //-----------------------------------------------------------------------
  /// Definition of vertical. This should almost always be
  /// GEODETIC_VERTICAL, but we have this in place to be able to match
  /// old test data.
  //-----------------------------------------------------------------------

  AircraftOrbitData::VerticalDefinition vertical_def() const { return vdef_; }

  std::shared_ptr<OrbitData> orbit_data(Time T) const override;
  std::shared_ptr<OrbitData>
  orbit_data(const TimeWithDerivative& T) const override;

  void print(std::ostream& Os) const override;

  //-----------------------------------------------------------------------
  /// The gimbal we use. Setting it observes the new one (finding 139:
  /// an AirMspiIgc or AirMspiIgcCollection given another gimbal left the
  /// orbit with the one it was made with). Like a gimbal change, this
  /// needs exclusive use.
  //-----------------------------------------------------------------------

  const std::shared_ptr<MspiGimbal>& gimbal() const { return gimbal_; }
  void gimbal(const std::shared_ptr<MspiGimbal>& Gim)
  {
    if(!Gim)
      throw Exception("AirMspiOrbit needs a gimbal");
    if(Gim == gimbal_)
      return;
    gimbal_->remove_observer(*this);
    gimbal_ = Gim;
    gimbal_->add_observer(*this);
    notify_update();
  }

  void notify_update([[maybe_unused]] const MspiGimbal& G) override
  {
    notify_update();
  };
  //-----------------------------------------------------------------------
  /// Empty the cache and tell our own observers (they weren't told of
  /// a gimbal change before).
  //-----------------------------------------------------------------------
  void notify_update() override
  {
    empty_cache();
    Orbit::notify_update();
  };
private:
  blitz::Array<double, 1> raw_data(int Index) const;
  std::shared_ptr<GdalRasterImage> data;
  ArchivePath file_name_;
  // data (the GDAL dataset), cache_, data_cache_ and next_swap_ are used
  // under data_mutex in the const functions.
  mutable std::mutex data_mutex;
  mutable std::vector<std::shared_ptr<QuaternionOrbitData>> cache_;
  mutable std::vector<blitz::Array<double, 2>> data_cache_;
  mutable std::vector<blitz::Array<double, 2>>::iterator next_swap_;
  int tile_number_line{};
  std::shared_ptr<Datum> datum_;
  AircraftOrbitData::VerticalDefinition vdef_ =
      AircraftOrbitData::GEODETIC_VERTICAL;
  double tspace_{};
  bool old_format{};
  std::shared_ptr<MspiGimbal> gimbal_;
  void empty_cache();
  // The row whose position gives row Index's velocity: the next one,
  // or the one before for the last row.
  int neighbour_index(int Index) const
  {
    return Index + 1 < data->number_line() ? Index + 1 : Index - 1;
  }
  AirMspiOrbit();
  GEOCAL_SERIALIZABLE_SPLIT();
};
}
GEOCAL_EXPORT_KEY(AirMspiOrbit);
