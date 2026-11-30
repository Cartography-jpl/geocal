#pragma once
#include "dem_map_info.h"
#include "cart_lab_multifile.h"

namespace GeoCal {
/****************************************************************/ /**
  This is used to read the DEM data. This then get used by
  Srtm90mDem. Although you can use this class directly, generally you'll 
  use this through Srtm90mDem class.

  If we don't have data for a particular location, we return
  FILL_VALUE. 

  Thread safety: marked thread safe (GEOCAL_MULTIFILE_THREAD_SAFE):
  the const functions can be called from several threads at once, if
  the objects it holds can (thread_safety() checks the whole object).
*******************************************************************/
class Srtm90mData : public GdalCartLabMultifile {
public:
  GEOCAL_MULTIFILE_THREAD_SAFE(Srtm90mData)
  enum { FILL_VALUE = 0 };

  explicit Srtm90mData(const std::string& Dir, bool No_coverage_is_error = true,
                       int Number_line_per_tile = -1,
                       int Number_sample_per_tile = -1,
                       int Number_tile_each_file = 4, int Number_file = 4);
private:
  Srtm90mData() = default;
  GEOCAL_SERIALIZABLE();
};

/****************************************************************/ /**
  This class provides access to the SRTM 90m Dem.

  Thread safety: marked thread safe (GEOCAL_THREAD_SAFE): the const functions
  can be called from several threads at once, if the objects it
  holds can (thread_safety() checks the whole object).
*******************************************************************/
class Srtm90mDem : public DemMapInfo {
public:
  // Thread safe when its data is (see GEOCAL_MULTIFILE_THREAD_SAFE).
  GEOCAL_THREAD_SAFE(Srtm90mDem)
  void
  thread_safety_members(std::vector<const GenericObject*>& Res) const override
  {
    DemMapInfo::thread_safety_members(Res);
    thread_safety_add(Res, f);
  }
  explicit Srtm90mDem(
      const std::string& Dir, bool Outside_dem_is_error = true,
      const std::shared_ptr<Datum>& D = std::shared_ptr<Datum>());

  void change_to_geodetic360() override
  {
    f->change_to_geodetic360();
    map_info_ = f->map_info();
  }

  void change_to_geodetic() override
  {
    f->change_to_geodetic();
    map_info_ = f->map_info();
  }

  //-----------------------------------------------------------------------
  /// Database base directory
  //-----------------------------------------------------------------------

  const std::string& directory_base() const { return f->directory_base(); }

  double distance_to_surface(const GroundCoordinate& Gp) const override
  {
    // Faster to covert Gp to Geodetic and use in both undulation and
    // file lookup.
    Geodetic g(Gp);
    return g.height_reference_surface() -
           DemMapInfo::height_reference_surface(g);
  }
  double height_reference_surface(const GroundCoordinate& Gp) const override
  {
    // Faster to covert Gp to Geodetic and use in both undulation and
    // file lookup.
    Geodetic g(Gp);
    return DemMapInfo::height_reference_surface(g);
  }

  //-----------------------------------------------------------------------
  /// Number of files we have read.
  //-----------------------------------------------------------------------

  int number_file_read() const { return f->number_file_read(); }

  //-----------------------------------------------------------------------
  /// Set number of files we have read back to zero.
  //-----------------------------------------------------------------------

  void reset_number_file_read() { f->reset_number_file_read(); }

  void print(std::ostream& Os) const override;
protected:
  //-----------------------------------------------------------------------
  /// Return height in meters relative to datum().
  //-----------------------------------------------------------------------

  double elevation(int Y_index, int X_index) const override
  {
    return f->unchecked_read_double(Y_index, X_index);
  }
private:
  std::shared_ptr<Srtm90mData> f;
  Srtm90mDem() = default;
  GEOCAL_SERIALIZABLE_SPLIT();
};
}

GEOCAL_EXPORT_KEY(Srtm90mData);
GEOCAL_EXPORT_KEY(Srtm90mDem);
