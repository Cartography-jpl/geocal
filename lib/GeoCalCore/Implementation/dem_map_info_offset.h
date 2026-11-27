#pragma once
#include "dem_map_info.h"

namespace GeoCal {
/****************************************************************/ /**
  This applies a fixed height offset to a DemMapInfo.

  Thread safety: marked thread safe (GEOCAL_THREAD_SAFE): the const functions
  can be called from several threads at once, if the objects it
  holds can (thread_safety() checks the whole object).
*******************************************************************/

class DemMapInfoOffset : public DemMapInfo {
public:
  GEOCAL_THREAD_SAFE(DemMapInfoOffset)
  void
  thread_safety_members(std::vector<const GenericObject*>& Res) const override
  {
    DemMapInfo::thread_safety_members(Res);
    thread_safety_add(Res, dem_);
  }

  //-----------------------------------------------------------------------
  /// Constructor. Height_offset should be in meters, and is added to
  /// the underlying DEM.
  //-----------------------------------------------------------------------

  DemMapInfoOffset(const std::shared_ptr<DemMapInfo>& Dem_underlying,
                   double Height_offset)
  {
    initialize(Dem_underlying, Height_offset);
  }

  void change_to_geodetic360() override
  {
    dem_->change_to_geodetic360();
    map_info_ = dem_->map_info();
  }

  void change_to_geodetic() override
  {
    dem_->change_to_geodetic();
    map_info_ = dem_->map_info();
  }

  //-----------------------------------------------------------------------
  /// Underlying DEM.
  //-----------------------------------------------------------------------

  const std::shared_ptr<DemMapInfo>& dem_underlying() const { return dem_; }

  //-----------------------------------------------------------------------
  /// Height offset in meters added to underlying DEM.
  //-----------------------------------------------------------------------

  double height_offset() const { return height_offset_; }

  void print(std::ostream& Os) const override
  {
    Os << "DemMapInfoOffset\n"
       << "  Height offset: " << height_offset_ << "\n"
       << "  Underlying DEM: \n"
       << *dem_ << "\n";
  }
protected:
  double elevation(int Y_index, int X_index) const override
  {
    return dem_->elevation(Y_index, X_index) + height_offset_;
  }
  DemMapInfoOffset() = default;
private:
  void initialize(const std::shared_ptr<DemMapInfo>& Dem_underlying,
                  double Height_offset)
  {
    DemMapInfo::initialize(Dem_underlying->datum_ptr(),
                           Dem_underlying->map_info(),
                           Dem_underlying->outside_dem_is_error());
    dem_ = Dem_underlying;
    height_offset_ = Height_offset;
  }
  std::shared_ptr<DemMapInfo> dem_;
  double height_offset_{};
  GEOCAL_SERIALIZABLE();
};
}
GEOCAL_EXPORT_KEY(DemMapInfoOffset)
