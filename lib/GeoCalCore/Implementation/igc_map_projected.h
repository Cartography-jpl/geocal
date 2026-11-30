#pragma once
#include "image_ground_connection.h"
#include "calc_raster.h"
#include "calc_raster_multi_band.h"

namespace GeoCal {

/****************************************************************/ /**
  The functionality that is common between IgcMapProjected and
  IgcMapProjectedMultiBand

  Thread safety: IgcMapProjected is marked thread safe
  (GEOCAL_THREAD_SAFE): its const functions can be called from several
  threads at once when the ImageGroundConnection and MapInfo can (it is
  a CalcRaster, which then shares its tiles between threads, 8.8).
  read_double_parallel uses threads itself, under the same condition.
  IgcMapProjectedMultiBand isn't marked.

  It observes the ImageGroundConnection it was given: when that changes
  (see ImageGroundConnection), the calculated tiles are dropped, and if
  its DEM, image or masks were replaced, the averaged or in memory copy
  of it we use is made again (with the same averaging factor). So the
  results follow the connection, as a new object's would. Changes the
  connection can't see (an image written to, a file changed on disk)
  need clear_cache() (and, for a new image with Read_into_memory, a new
  object).
*******************************************************************/

class IgcMapProjectedBase : public Printable<IgcMapProjectedBase>,
                            public Observer<ImageGroundConnection> {
public:
  const std::shared_ptr<ImageGroundConnection>& igc_original() const
  {
    return igc_original_;
  }
  int avg_factor() const { return avg_factor_; }
  int grid_spacing() const { return grid_spacing_; }
  bool read_into_memory() const { return read_into_memory_; }
  double fill_value() const { return fill_value_; }

  //-----------------------------------------------------------------------
  /// Print to given stream.
  //-----------------------------------------------------------------------

  virtual void print(std::ostream& Os) const { Os << "IgcMapProjectedBase"; }

  void notify_update(const ImageGroundConnection& Observed_object) override;
protected:
  IgcMapProjectedBase(const MapInfo& Mi,
                      const std::shared_ptr<ImageGroundConnection>& Igc,
                      int Grid_spacing, int Avg_fact, bool Read_into_memory,
                      double Fill_value);
  std::shared_ptr<ImageGroundConnection> igc_original_;
  std::shared_ptr<ImageGroundConnection> igc_;
  int avg_factor_{};
  int grid_spacing_{};
  double fill_value_{};
  MapInfo mi;
  bool read_into_memory_{};
  bool interpolate_ic(int Start_line, int Start_sample,
                      blitz::Array<double, 2>& Ic_line,
                      blitz::Array<double, 2>& Ic_sample) const;

  //-----------------------------------------------------------------------
  /// Drop the calculated data (the derived class's tiles), after the
  /// connection changed.
  //-----------------------------------------------------------------------

  virtual void clear_calc_cache() const {}
  IgcMapProjectedBase() = default;
private:
  void make_igc();
  void note_source();
  // What of igc_original_ igc_ was made from, when igc_ is an averaged
  // or in memory copy: made again when one of these is replaced.
  std::shared_ptr<Dem> src_dem_;
  std::shared_ptr<RasterImage> src_image_;
  std::shared_ptr<RasterImageMultiBand> src_image_mb_;
  std::shared_ptr<ImageMask> src_image_mask_;
  std::shared_ptr<GroundMask> src_ground_mask_;
protected:
  GEOCAL_SERIALIZABLE_WITH_SPLIT();
};

/****************************************************************/ /**
  This is a RasterImage that has been map projected using an
  ImageGroundConnection.

  To do this we do two steps:

  1. We calculate roughly what the difference in resolution is between
     the original data and final MapInfo. We do this by looking at the
     center pixel of the original data and the pixel +1 in line and
     sample. We then use RasterAveraged to average the original data
     to roughly the resolution of the final MapInfo. If the final
     MapInfo is near the same resolution as the original, or if it has
     a higher resolution, then we don't do any averaging.
     Alternatively, you can pass in the averaging factor (include a
     value of 1 which turns this behavior off).
     
  2. We then interpolate the possibly averaged data to the final
     projection.

  It is ok if the final MapInfo contains areas outside of the original
  data. For any pixel outside of the original data, we just return a
  value of 0.

  This class calculates the data on the fly. Sometimes
  this is what you want, but if you are going to be using the
  resulting data a few times, you may want to use a
  MemoryRasterImage to generate a copy once and keep it in
  memory.

  Thread safety: marked thread safe (GEOCAL_THREAD_SAFE): the const functions
  can be called from several threads at once, if the objects it
  holds can (thread_safety() checks the whole object).
*******************************************************************/

class IgcMapProjected : public CalcRaster, public IgcMapProjectedBase {
public:
  // Thread safe when its image ground connections are (calc only reads
  // them); then its tiles are shared by the threads, and
  // read_double_parallel runs in threads.
  GEOCAL_THREAD_SAFE(IgcMapProjected)
  void
  thread_safety_members(std::vector<const GenericObject*>& Res) const override
  {
    CalcRaster::thread_safety_members(Res);
    thread_safety_add(Res, igc_original_);
    thread_safety_add(Res, igc_);
    Res.push_back(&mi);
  }
  IgcMapProjected(const MapInfo& Mi,
                  const std::shared_ptr<ImageGroundConnection>& Igc,
                  int Grid_spacing = 1, int Avg_fact = -1,
                  bool Read_into_memory = true, int Number_tile_line = -1,
                  int Number_tile_sample = -1, double Fill_value = 0.0);
  blitz::Array<double, 2> read_double_parallel(int Lstart, int Sstart,
                                               int Number_line,
                                               int Number_sample,
                                               int Number_task = -1) const;
  void print(std::ostream& Os) const override;

  // IgcMapProjected has two Printable bases (IgcMapProjectedBase's and CalcRaster's), which
  // made <<, print_to_string and std::format ambiguous. Use IgcMapProjectedBase's;
  // both call the same virtual print.
  using IgcMapProjectedBase::desc;
  using IgcMapProjectedBase::print_to_string;
  using IgcMapProjectedBase::print_wrapper;
  friend std::ostream& operator<<(std::ostream& Os, const IgcMapProjected& V)
  {
    V.print_wrapper(Os);
    return Os;
  }
protected:
  void calc(int Lstart, int Sstart,
            blitz::Array<double, 2>& Res) const override;
  void clear_calc_cache() const override { clear_cache(); }
  IgcMapProjected() = default;
private:
  void calc_region(blitz::Array<double, 2>& Res, int Lstart, int Sstart) const;
  void calc_no_grid(blitz::Array<double, 2>& Res, int Lstart, int Sstart) const;
  void calc_grid(blitz::Array<double, 2>& Res, int Lstart, int Sstart) const;
  GEOCAL_SERIALIZABLE();
};

/****************************************************************/ /**
  This is a RasterImageMultiBand that has been map projected using an
  ImageGroundConnection.

  To do this we do two steps:

  1. We calculate roughly what the difference in resolution is between
     the original data and final MapInfo. We do this by looking at the
     center pixel of the original data and the pixel +1 in line and
     sample. We then use RasterAveraged to average the original data
     to roughly the resolution of the final MapInfo. If the final
     MapInfo is near the same resolution as the original, or if it has
     a higher resolution, then we don't do any averaging.
     Alternatively, you can pass in the averaging factor (include a
     value of 1 which turns this behavior off).
     
  2. We then interpolate the possibly averaged data to the final
     projection.

  It is ok if the final MapInfo contains areas outside of the original
  data. For any pixel outside of the original data, we just return a
  value of 0.

  This class calculates the data on the fly. Sometimes
  this is what you want, but if you are going to be using the
  resulting data a few times, you may want to use a
  MemoryRasterImage to generate a copy once and keep it in
  memory.
*******************************************************************/

class IgcMapProjectedMultiBand : public CalcRasterMultiBand,
                                 public IgcMapProjectedBase {
public:
  IgcMapProjectedMultiBand(const MapInfo& Mi,
                           const std::shared_ptr<ImageGroundConnection>& Igc,
                           int Grid_spacing = 1, int Avg_fact = -1,
                           bool Read_into_memory = true,
                           int Number_tile_line = -1,
                           int Number_tile_sample = -1,
                           double Fill_value = 0.0);
  void print(std::ostream& Os) const override;

  // IgcMapProjectedMultiBand has two Printable bases (IgcMapProjectedBase's and CalcRasterMultiBand's), which
  // made <<, print_to_string and std::format ambiguous. Use IgcMapProjectedBase's;
  // both call the same virtual print.
  using IgcMapProjectedBase::desc;
  using IgcMapProjectedBase::print_to_string;
  using IgcMapProjectedBase::print_wrapper;
  friend std::ostream& operator<<(std::ostream& Os,
                                  const IgcMapProjectedMultiBand& V)
  {
    V.print_wrapper(Os);
    return Os;
  }
protected:
  void calc(int Lstart, int Sstart,
            blitz::Array<double, 3>& Res) const override;
  void clear_calc_cache() const override { clear_cache(); }
  IgcMapProjectedMultiBand() = default;
private:
  void calc_no_grid(blitz::Array<double, 3>& Res, int Lstart, int Sstart) const;
  void calc_grid(blitz::Array<double, 3>& Res, int Lstart, int Sstart) const;
  GEOCAL_SERIALIZABLE();
};

}

GEOCAL_EXPORT_KEY(IgcMapProjectedBase);
GEOCAL_EXPORT_KEY(IgcMapProjected);
GEOCAL_EXPORT_KEY(IgcMapProjectedMultiBand);
