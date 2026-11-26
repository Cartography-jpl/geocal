#pragma once
#include "geocal_datum.h"
#include "vicar_raster_image.h"
namespace GeoCal {
/****************************************************************/ /**
  This class read the EGM 96 geoid data to provide a Datum.
*******************************************************************/

class DatumGeoid96 : public Datum {
public:
  explicit DatumGeoid96(const std::string& Fname = "");
  //-----------------------------------------------------------------------
  /// The file name as given (to the constructor, or in the archive this
  /// was read from), so it may be relative.
  //-----------------------------------------------------------------------

  const std::string& file_name() const
  {
    return data->vicar_file().file_name();
  }

  //-----------------------------------------------------------------------
  /// The absolute path of the file we opened (see ArchivePath).
  //-----------------------------------------------------------------------

  const std::string& resolved_file_name() const
  {
    return data->vicar_file().resolved_file_name();
  }
  double undulation(const GroundCoordinate& Gc) const override;
  double undulation(const Geodetic& Gc) const override;
  void print(std::ostream& Os) const override;
private:
  std::shared_ptr<VicarRasterImage> data;
  GEOCAL_SERIALIZABLE_SPLIT();
};

}
GEOCAL_EXPORT_KEY(DatumGeoid96);
