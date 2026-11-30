#pragma once
#include "image_ground_connection.h"
#include "calc_raster.h"
namespace GeoCal {
/****************************************************************/ /**
  This is a RasterImage that is a simulated based on an underlying 
  map projected image. For each point in the image of an
  ImageGroundConnection, we calculate where that point appears on the
  ground and then assign a value to it from the map projected image. 
  This is done using a IgcRayCaster.

  This is essentially the inverse of IgcMapProjected, if you replace
  the image of an ImageGroundConnection with this simulated image and
  then run IgcMapProjected you'll get the original map projected image
  back (with changes from being resampled twice). This is similar to
  the old MisrSim program.

  This class calculates the data on the fly. Sometimes
  this is what you want, but if you are going to be using the
  resulting data a few times, you may want to use a
  MemoryRasterImage to generate a copy once and keep it in
  memory.

  It observes the ImageGroundConnection, and drops its calculated tiles
  when that changes (see CalcRaster and ImageGroundConnection). A change
  of the map projected image isn't seen until clear_cache().
*******************************************************************/

class IgcSimulatedRayCaster : public CalcRaster,
                              public Observer<ImageGroundConnection> {
public:
  IgcSimulatedRayCaster(const std::shared_ptr<ImageGroundConnection>& Igc,
                        const std::shared_ptr<RasterImage>& Map_projected_image,
                        int Number_integration_step = 1,
                        double Raycast_resolution = -1,
                        double Max_height = 10e3, int Number_tile_line = -1,
                        int Number_tile_sample = -1, double Fill_value = 0.0);
  void print(std::ostream& Os) const override;

  //-----------------------------------------------------------------------
  /// The connection changed: drop the calculated tiles.
  //-----------------------------------------------------------------------

  void notify_update(
      [[maybe_unused]] const ImageGroundConnection& Observed_object) override
  {
    clear_cache();
  }
  const std::shared_ptr<ImageGroundConnection>& igc() const { return igc_; }
  int number_integration_step() const { return number_integration_step_; }
  double fill_value() const { return fill_value_; }
  double max_height() const { return max_height_; }
  double raycast_resolution() const { return raycast_resolution_; }
  const std::shared_ptr<RasterImage>& map_projected_image() const
  {
    return img_;
  }
protected:
  void calc(int Lstart, int Sstart,
            blitz::Array<double, 2>& Res) const override;
  IgcSimulatedRayCaster() = default;
private:
  std::shared_ptr<ImageGroundConnection> igc_;
  int number_integration_step_{};
  double fill_value_{}, raycast_resolution_{}, max_height_{};
  std::shared_ptr<RasterImage> img_;
  GEOCAL_SERIALIZABLE();
};
}

GEOCAL_EXPORT_KEY(IgcSimulatedRayCaster);
