#pragma once
#include "calc_raster.h"
#include "dem.h"

namespace GeoCal {
/****************************************************************/ /**
  This provides DEM height data as a raster image. This is useful
  for doing things like writing out a raster image covering a DEM.
*******************************************************************/
class DemToRaster : public CalcRaster {
public:
  DemToRaster(const std::shared_ptr<Dem>& D, const MapInfo& Mi)
    : CalcRaster(Mi), dem(D)
  {
  }
  void print(std::ostream& Os) const override { Os << "DemToRaster\n"; }
protected:
  void calc(int Lstart, int Sstart, blitz::Array<double, 2>& Res) const override
  {
    for(int i = 0; i < Res.rows(); ++i)
      for(int j = 0; j < Res.cols(); ++j)
        Res(i, j) = dem->height_reference_surface(
            *ground_coordinate(Lstart + i, Sstart + j));
  }
  DemToRaster() = default;
private:
  std::shared_ptr<Dem> dem;
  GEOCAL_SERIALIZABLE();
};
}
GEOCAL_EXPORT_KEY(DemToRaster);
