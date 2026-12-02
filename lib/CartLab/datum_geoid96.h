#pragma once
#include "geocal_datum.h"
#include "vicar_raster_image.h"
#include "vicar_lite_file.h"
namespace GeoCal {
/****************************************************************/ /**
  This class read the EGM 96 geoid data to provide a Datum.

  Thread safety: marked thread safe (GEOCAL_THREAD_SAFE). The file is
  read through a VicarLiteRasterImage (memory mapped, thread safe) when
  it can be (it isn't compressed), and otherwise through a
  VicarRasterImage (the VICAR RTL, not thread safe), which
  thread_safety_members lists, so the object then reports not thread
  safe.
*******************************************************************/

class DatumGeoid96 : public Datum {
public:
  GEOCAL_THREAD_SAFE(DatumGeoid96)
  void
  thread_safety_members(std::vector<const GenericObject*>& Res) const override
  {
    Datum::thread_safety_members(Res);
    thread_safety_add(Res, lite_);
    thread_safety_add(Res, rtl_);
  }
  explicit DatumGeoid96(const std::string& Fname = "");
  //-----------------------------------------------------------------------
  /// The file name as given (to the constructor, or in the archive this
  /// was read from), so it may be relative.
  //-----------------------------------------------------------------------

  const std::string& file_name() const
  {
    return lite_ ? lite_->file().file_name() : rtl_->vicar_file().file_name();
  }

  //-----------------------------------------------------------------------
  /// The absolute path of the file we opened (see ArchivePath).
  //-----------------------------------------------------------------------

  const std::string& resolved_file_name() const
  {
    return lite_ ? lite_->file().resolved_file_name()
                 : rtl_->vicar_file().resolved_file_name();
  }
  double undulation(const GroundCoordinate& Gc) const override;
  double undulation(const Geodetic& Gc) const override;
  void print(std::ostream& Os) const override;
private:
  // One of these is set: lite_ unless the file is compressed.
  std::shared_ptr<VicarLiteRasterImage> lite_;
  std::shared_ptr<VicarRasterImage> rtl_;
  const RasterImage& data() const
  {
    return lite_ ? static_cast<const RasterImage&>(*lite_) : *rtl_;
  }
  // The undulation at each pole (the mean of the grid line nearest it) and
  // the pole's line in the grid; set by open. A pole that isn't past the
  // grid's edge line has pole_line_ NaN.
  double north_pole_{0}, south_pole_{0};
  double north_pole_line_{0}, south_pole_line_{0};
  void open(const std::string& Fname);
  double undulation_at(const ImageCoordinate& Ic) const;
  double edge_undulation(const ImageCoordinate& Ic) const;
  GEOCAL_SERIALIZABLE_SPLIT();
};

}
GEOCAL_EXPORT_KEY(DatumGeoid96);
