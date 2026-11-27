#pragma once
#include "gdal_raster_image.h"
#include "geocal_datum.h"

namespace GeoCal {
/****************************************************************/ /**
  This uses a GdalRasterImage to provide a datum. This file 
  should have the offset from the datum to reference ellipsoid
  (e.g., WGS-84).

  Thread safety: marked thread safe (GEOCAL_THREAD_SAFE): the const functions
  can be called from several threads at once, if the objects it
  holds can (thread_safety() checks the whole object).
*******************************************************************/

class GdalDatum : public Datum {
public:
  GEOCAL_THREAD_SAFE(GdalDatum)
  void
  thread_safety_members(std::vector<const GenericObject*>& Res) const override
  {
    Datum::thread_safety_members(Res);
    thread_safety_add(Res, map_file_);
  }

  //-----------------------------------------------------------------------
  /// Constructor.
  //-----------------------------------------------------------------------

  explicit GdalDatum(const std::string& Fname, int Band_id = 1,
                     int Number_tile = 4, int Tile_number_line = -1,
                     int Tile_number_sample = -1)
    : map_file_(new GdalRasterImage(Fname, Band_id, Number_tile, false,
                                    Tile_number_line, Tile_number_sample))
  {
  }

  explicit GdalDatum(const std::shared_ptr<GdalRasterImage>& Map_file)
    : map_file_(Map_file)
  {
  }

  //-----------------------------------------------------------------------
  /// Undulation, which is the distance form mean sea level to the
  /// reference ellipsoid, for the given ground location. This is in
  /// meters.
  //-----------------------------------------------------------------------

  double undulation(const GroundCoordinate& Gc) const override
  {
    return map_file_->interpolate(map_file_->coordinate(Gc));
  }
  double undulation(const Geodetic& Gc) const override
  {
    return map_file_->interpolate(map_file_->coordinate(Gc));
  }

  //-----------------------------------------------------------------------
  /// Print to stream.
  //-----------------------------------------------------------------------

  void print(std::ostream& Os) const override
  {
    Os << "GDAL Datum:\n"
       << "  Map file: " << *map_file_ << "\n";
  }

  std::shared_ptr<GdalRasterImage> map_file() const { return map_file_; }
protected:
  GdalDatum() = default;
private:
  std::shared_ptr<GdalRasterImage> map_file_;
  GEOCAL_SERIALIZABLE();
};
}

GEOCAL_EXPORT_KEY(GdalDatum);
