#pragma once
#include "dem_tiled_file.h"
#include "did_datum.h"
#include "geocal_gdal.h"
#include "ostream_pad.h"

namespace GeoCal {
/****************************************************************/ /**
  This uses a Gdal<T> as a DEM.

  The type of T should be one we can convert to a double, and should
  give the height in meters above sea level. We do a bilinear
  interpolation to get values between points, and we optionally return
  a height of 0 outside of the range of where we have data (or
  alternatively, throw an exception).

  Right now, the datum needs to be passed in. I don't believe there is
  any information available in the files to let us know which datum to
  use.

  Thread safety: marked thread safe (GEOCAL_THREAD_SAFE): the const functions
  can be called from several threads at once, if the objects it
  holds can (thread_safety() checks the whole object).
*******************************************************************/

class GdalDem : public DemTiledFile {
public:
  // Thread safe when its Gdal is (see Gdal::thread_safety_self).
  GEOCAL_THREAD_SAFE(GdalDem)

  explicit GdalDem(
      const std::string& Fname,
      const std::shared_ptr<Datum>& D = std::shared_ptr<Datum>(new NoDatum()),
      int Band_id = 1, bool Outside_dem_is_error = false, int Number_tile = 4,
      int Tile_number_line = -1, int Tile_number_sample = -1);

  //-----------------------------------------------------------------------
  /// Print to stream.
  //-----------------------------------------------------------------------

  void print(std::ostream& Os) const override
  {
    OstreamPad opad(Os, "    ");
    Os << "GDAL Dem:\n"
       << "  File:    " << *gdal << "  Band id: " << band_id() << "\n"
       << "  Map info:\n";
    opad << map_info();
    opad.strict_sync();
    Os << "  Datum:\n";
    opad << datum();
    opad.strict_sync();
    Os << "  Outside Dem is error: " << outside_dem_is_error() << "\n";
  }
  int band_id() const { return band_id_; }
  //-----------------------------------------------------------------------
  /// The file name as given (to the constructor, or in the archive this
  /// was read from), so it may be relative.
  //-----------------------------------------------------------------------
  const std::string& file_name() const { return fname.written(); }
  //-----------------------------------------------------------------------
  /// The absolute path of the file we opened (see ArchivePath).
  //-----------------------------------------------------------------------
  const std::string& resolved_file_name() const { return fname.resolved(); }
protected:
  // Needs to be protected to derived classes can use serialization
  // with this.
  GdalDem() = default;
private:
  ArchivePath fname;
  int band_id_{};
  std::shared_ptr<GdalBase> gdal;

  void initialize(const ArchivePath& Fname, const std::shared_ptr<Datum>& D,
                  int Band_id, bool Outside_dem_is_error, int Number_tile,
                  int Tile_number_line, int Tile_number_sample);

  //-----------------------------------------------------------------------
  /// Type dispatched initialization
  //-----------------------------------------------------------------------

  template<class T>
  void initialize_type(const ArchivePath& Fname,
                       const std::shared_ptr<Datum>& D, int Band_id,
                       int Number_tile, bool Outside_dem_is_error,
                       int Tile_number_line, int Tile_number_sample)
  {
    std::shared_ptr<Gdal<T>> t(new Gdal<T>(Fname, Band_id, Number_tile, false,
                                           Tile_number_line,
                                           Tile_number_sample));
    gdal = t;
    DemTiledFile::initialize(t, D, t->map_info(), Outside_dem_is_error,
                             t->linear_unit_scale(), t->no_data_value());
  }
  GEOCAL_SERIALIZABLE_SPLIT();
};
}
GEOCAL_EXPORT_KEY(GdalDem);
