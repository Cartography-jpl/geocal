#pragma once
#include "calc_raster.h"
namespace GeoCal {
/****************************************************************/ /**
  This creates a magnified image of a RasterImage. We do replicatione
  to get the values.
*******************************************************************/
class MagnifyReplicate : public CalcRaster {
public:
  MagnifyReplicate(const std::shared_ptr<RasterImage>& Data, int Magfactor,
                   int Number_tile = 4);
  void print(std::ostream& Os) const override
  {
    Os << "MagnifyReplicate\n"
       << "  magfactor: " << magfactor_ << "\n"
       << "  underlying raster: \n"
       << *raw_data << "\n";
  }
  const std::shared_ptr<RasterImage>& raw_data_ptr() const { return raw_data; }
  int magfactor() const { return magfactor_; }
protected:
  void calc(int Lstart, int Sstart,
            blitz::Array<double, 2>& Res) const override;
  MagnifyReplicate() = default;
private:
  std::shared_ptr<RasterImage> raw_data;
  int magfactor_{};
  GEOCAL_SERIALIZABLE();
};
}
GEOCAL_EXPORT_KEY(MagnifyReplicate);
