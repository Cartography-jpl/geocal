#include "igc_simulated.h"
#include "memory_raster_image_float.h"
#include <memory>
#include "raster_averaged.h"
#include "memory_raster_image.h"
#include "memory_multi_band.h"
#include "ostream_pad.h"
using namespace GeoCal;
using namespace blitz;

//-----------------------------------------------------------------------
/// Constructor.
//-----------------------------------------------------------------------

IgcSimulated::IgcSimulated(
    const std::shared_ptr<ImageGroundConnection>& Igc,
    const std::shared_ptr<RasterImage>& Map_projected_image, int Avg_fact,
    bool Read_into_memory, int Number_tile_line, int Number_tile_sample,
    double Fill_value)
  : CalcRaster(Igc->number_line(), Igc->number_sample()), igc_(Igc),
    avg_factor_(Avg_fact), fill_value_(Fill_value),
    read_into_memory_(Read_into_memory), img_(Map_projected_image)
{
  if(avg_factor_ < 0)
    avg_factor_ = static_cast<int>(
        floor(Igc->resolution_meter() /
              Map_projected_image->map_info().resolution_meter()));
  if(avg_factor_ > 1)
    img_avg_ = std::make_shared<RasterAveraged>(img_, avg_factor_, avg_factor_);
  else
    img_avg_ = img_;
  if(Read_into_memory)
    img_avg_ = memory_raster_image_copy(*img_avg_);
  if(Number_tile_line < 0)
    number_tile_line_ = number_line();
  else
    number_tile_line_ = Number_tile_line;
  if(Number_tile_sample < 0)
    number_tile_sample_ = number_sample();
  else
    number_tile_sample_ = Number_tile_sample;
  igc_->add_observer(*this);
}

// See base class for description
void IgcSimulated::calc(int Lstart, int Sstart,
                        blitz::Array<double, 2>& Res) const
{
  for(int i = 0; i < Res.rows(); ++i)
    for(int j = 0; j < Res.cols(); ++j) {
      std::shared_ptr<GroundCoordinate> gc =
          igc_->ground_coordinate(ImageCoordinate(Lstart + i, Sstart + j));
      ImageCoordinate ic = img_avg_->coordinate(*gc);
      if(!pixel_area_contains(ic.line, ic.sample, img_avg_->number_line(),
                              img_avg_->number_sample()))
        Res(i, j) = fill_value_;
      else
        Res(i, j) = img_avg_->unchecked_interpolate(
            clamp_to_centres(ic.line, img_avg_->number_line()),
            clamp_to_centres(ic.sample, img_avg_->number_sample()));
    }
}

// See base class for description
void IgcSimulated::print(std::ostream& Os) const
{
  OstreamPad opad(Os, "    ");
  Os << "IgcSimulated:\n"
     << "  Avg_factor:       " << avg_factor() << "\n"
     << "  Read into memory: " << (read_into_memory() ? "true" : "false")
     << "\n"
     << "  Fill value:   " << fill_value() << "\n";
  Os << "  Image ground connection:\n";
  opad << *igc_ << "\n";
  opad.strict_sync();
  Os << "  Map projected image:\n";
  opad << *img_ << "\n";
  opad.strict_sync();
}
