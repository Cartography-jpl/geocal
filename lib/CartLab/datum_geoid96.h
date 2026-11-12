#ifndef DATUM_GEOID96_H
#define DATUM_GEOID96_H
#include "geocal_datum.h"
#include "vicar_raster_image.h"
namespace GeoCal {
/****************************************************************/ /**
  This class read the EGM 96 geoid data to provide a Datum.
*******************************************************************/

class DatumGeoid96 : public Datum {
public:
  explicit DatumGeoid96(const std::string& Fname = "");
  ~DatumGeoid96() override = default;
  const std::string& file_name() const
  {
    return data->vicar_file().file_name();
  }
  double undulation(const GroundCoordinate& Gc) const override;
  double undulation(const Geodetic& Gc) const override;
  void print(std::ostream& Os) const override;
private:
  boost::shared_ptr<VicarRasterImage> data;
  GEOCAL_SERIALIZABLE_SPLIT();
};

}
GEOCAL_EXPORT_KEY(DatumGeoid96);
#endif
