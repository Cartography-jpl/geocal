#pragma once
#include "dem_map_info.h"
#include "datum_geoid96.h"
#include "cart_lab_multifile.h"
#include "ostream_pad.h"
namespace GeoCal {
/****************************************************************/ /**
  This is used the read the TREx data. This gets used by TrexDem. 
  Although you can use this class directly, generally uou'll use this
  through TrexDem class.

  Thread safety: marked thread safe (GEOCAL_MULTIFILE_THREAD_SAFE):
  the const functions can be called from several threads at once, if
  the objects it holds can (thread_safety() checks the whole object).
*******************************************************************/

class TrexDemData : public VicarCartLabMultifile {
public:
  GEOCAL_MULTIFILE_THREAD_SAFE(TrexDemData)
  explicit TrexDemData(const std::string& Dir, bool No_coverage_is_error = true,
                       int Number_line_per_tile = -1,
                       int Number_sample_per_tile = -1,
                       int Number_tile_each_file = 4, int Number_file = 4,
                       bool Favor_memory_mapped = true);
protected:
  TrexDemData() = default;
private:
  GEOCAL_SERIALIZABLE();
};

/****************************************************************/ /**
  This is used the read the TREx data. This gets used by TrexDem. 
  Although you can use this class directly, generally uou'll use this
  through TrexDem class.

  Thread safety: marked thread safe (GEOCAL_MULTIFILE_THREAD_SAFE):
  the const functions can be called from several threads at once, if
  the objects it holds can (thread_safety() checks the whole object).
*******************************************************************/

class GdalTrexDemData : public GdalCartLabMultifile {
public:
  GEOCAL_MULTIFILE_THREAD_SAFE(GdalTrexDemData)
  explicit GdalTrexDemData(const std::string& Dir,
                           bool No_coverage_is_error = true,
                           int Number_line_per_tile = -1,
                           int Number_sample_per_tile = -1,
                           int Number_tile_each_file = 4, int Number_file = 4);
protected:
  GdalTrexDemData() = default;
private:
  GEOCAL_SERIALIZABLE();
};

/****************************************************************/ /**
  This is used the read the TREx LWM data.

  The values are:

  0=Ocean
  1=Coastline Land/Ocean transition
  2=Land
  3=Permanent In-Land Water
  4=Transitional In-land Water (mostly Permanent except in drought years)
  5=Seasonal In-land Water
  6=Ephemeral In-land Water

  Thread safety: marked thread safe (GEOCAL_MULTIFILE_THREAD_SAFE):
  the const functions can be called from several threads at once, if
  the objects it holds can (thread_safety() checks the whole object).
*******************************************************************/

class TrexLwmData : public VicarCartLabMultifile {
public:
  GEOCAL_MULTIFILE_THREAD_SAFE(TrexLwmData)
  enum {
    OCEAN = 0,
    COSTLINE = 1,
    LAND = 2,
    PERMANENT_INLAND_WATER = 3,
    TRANSITIONAL_INLAND_WATER = 4,
    SEASONAL_INLAND_WATER = 5,
    EPHEMERAL_INLAND_WATER = 6
  };
  explicit TrexLwmData(const std::string& Dir = "",
                       bool No_coverage_is_error = true,
                       int Number_line_per_tile = -1,
                       int Number_sample_per_tile = -1,
                       int Number_tile_each_file = 4, int Number_file = 4,
                       bool Favor_memory_mapped = true);
private:
  GEOCAL_SERIALIZABLE();
};

/****************************************************************/ /**
  This class provides access to the TREx.

  Thread safety: marked thread safe (GEOCAL_THREAD_SAFE): the const functions
  can be called from several threads at once, if the objects it
  holds can (thread_safety() checks the whole object).
*******************************************************************/

class TrexDem : public DemMapInfo {
public:
  // Thread safe when its data is (see GEOCAL_MULTIFILE_THREAD_SAFE).
  GEOCAL_THREAD_SAFE(TrexDem)
  void
  thread_safety_members(std::vector<const GenericObject*>& Res) const override
  {
    DemMapInfo::thread_safety_members(Res);
    thread_safety_add(Res, f);
  }
  explicit TrexDem(const std::string& Dirbase = "",
                   bool Outside_dem_is_error = true,
                   const std::shared_ptr<Datum>& D =
                       std::shared_ptr<Datum>(new DatumGeoid96()));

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
  /// Directory base that we read TREX data from.
  //-----------------------------------------------------------------------

  const std::string& directory_base() const { return f->directory_base(); }

  //-----------------------------------------------------------------------
  /// Return height in meters relative to datum().
  //-----------------------------------------------------------------------

  double elevation(int Y_index, int X_index) const override
  {
    // Real values: a Float32 tile's fractions (Phase 10 finding 136).
    range_check(Y_index, 0, f->number_line());
    range_check(X_index, 0, f->number_sample());
    return f->unchecked_read_double(Y_index, X_index);
  }

  //-----------------------------------------------------------------------
  /// Write to a stream.
  //-----------------------------------------------------------------------

  void print(std::ostream& Os) const override
  {
    OstreamPad opad(Os, "    ");
    Os << "TREx DEM:\n"
       << "  Datum:\n";
    opad << datum();
    opad.strict_sync();
    Os << "  Data:\n";
    opad << *f;
    opad.strict_sync();
    Os << "  Outside Dem is error: " << outside_dem_is_error() << "\n";
  }
private:
  std::shared_ptr<TrexDemData> f;
  std::string dbname, dirbase;
  GEOCAL_SERIALIZABLE();
};

/****************************************************************/ /**
  This class provides access to the TREx.

  Thread safety: marked thread safe (GEOCAL_THREAD_SAFE): the const functions
  can be called from several threads at once, if the objects it
  holds can (thread_safety() checks the whole object).
*******************************************************************/

class GdalTrexDem : public DemMapInfo {
public:
  // Thread safe when its data is (see GEOCAL_MULTIFILE_THREAD_SAFE).
  GEOCAL_THREAD_SAFE(GdalTrexDem)
  void
  thread_safety_members(std::vector<const GenericObject*>& Res) const override
  {
    DemMapInfo::thread_safety_members(Res);
    thread_safety_add(Res, f);
  }
  explicit GdalTrexDem(const std::string& Dirbase = "",
                       bool Outside_dem_is_error = true,
                       const std::shared_ptr<Datum>& D =
                           std::shared_ptr<Datum>(new DatumGeoid96()));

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
  /// Directory base that we read TREX data from.
  //-----------------------------------------------------------------------

  const std::string& directory_base() const { return f->directory_base(); }

  //-----------------------------------------------------------------------
  /// Return height in meters relative to datum().
  //-----------------------------------------------------------------------

  double elevation(int Y_index, int X_index) const override
  {
    // Real values: a Float32 tile's fractions (Phase 10 finding 136).
    range_check(Y_index, 0, f->number_line());
    range_check(X_index, 0, f->number_sample());
    return f->unchecked_read_double(Y_index, X_index);
  }

  //-----------------------------------------------------------------------
  /// Write to a stream.
  //-----------------------------------------------------------------------

  void print(std::ostream& Os) const override
  {
    OstreamPad opad(Os, "    ");
    Os << "GDAL TREx DEM:\n"
       << "  Datum:\n";
    opad << datum();
    opad.strict_sync();
    Os << "  Data:\n";
    opad << *f;
    opad.strict_sync();
    Os << "  Outside Dem is error: " << outside_dem_is_error() << "\n";
  }
private:
  std::shared_ptr<GdalTrexDemData> f;
  std::string dbname, dirbase;
  GEOCAL_SERIALIZABLE();
};
}
GEOCAL_EXPORT_KEY(TrexDemData);
GEOCAL_EXPORT_KEY(TrexLwmData);
GEOCAL_EXPORT_KEY(TrexDem);
GEOCAL_EXPORT_KEY(GdalTrexDemData);
GEOCAL_EXPORT_KEY(GdalTrexDem);
