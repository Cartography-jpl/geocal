#include "raster_subsample.h"
#include <memory>
using namespace GeoCal;

//-----------------------------------------------------------------------
/// Constructor.
//-----------------------------------------------------------------------

RasterSubSample::RasterSubSample(const std::shared_ptr<RasterImage>& Data,
                                 int Number_line_per_pixel,
                                 int Number_sample_per_pixel)
  // The std::max is so that we get the range_min_check exception below,
  // rather than an integer divide by zero here, for a bad factor.
  : RasterImageVariable(
        Data->number_line() / std::max(Number_line_per_pixel, 1),
        Data->number_sample() / std::max(Number_sample_per_pixel, 1),
        std::max(Data->number_tile_line() / std::max(Number_line_per_pixel, 1),
                 1),
        std::max(Data->number_tile_sample() /
                     std::max(Number_sample_per_pixel, 1),
                 1)),
    data_(Data), number_line_per_pixel_(Number_line_per_pixel),
    number_sample_per_pixel_(Number_sample_per_pixel)
{
  range_min_check(Number_line_per_pixel, 1);
  range_min_check(Number_sample_per_pixel, 1);
  // Pixel k is the high resolution pixel k * Number_x_per_pixel (not
  // the center of the block, as for RasterAveraged).
  if(Data->has_map_info()) {
    const MapInfo& mi = Data->map_info();
    map_info_ = std::make_shared<MapInfo>(
        mi.subset(-(Number_sample_per_pixel - 1) / 2.0,
                  -(Number_line_per_pixel - 1) / 2.0, mi.number_x_pixel(),
                  mi.number_y_pixel())
            .scale(Number_sample_per_pixel, Number_line_per_pixel));
  }
  if(Data->has_rpc()) {
    rpc_ = std::make_shared<Rpc>(Data->rpc());
    rpc_->line_offset /= Number_line_per_pixel;
    rpc_->line_scale /= Number_line_per_pixel;
    rpc_->sample_offset /= Number_sample_per_pixel;
    rpc_->sample_scale /= Number_sample_per_pixel;
  }
  // Just leave RSM off, we don't have a way to reduce size
  //if(Data->has_rsm())
  //  throw Exception("Don't support RSM yet");
}

//-----------------------------------------------------------------------
/// Return a subset of the image.
//-----------------------------------------------------------------------

void RasterSubSample::read_into(int Lstart, int Sstart,
                                const RasterView& Res) const
{
  auto Number_line = static_cast<int>(Res.extent(0));
  auto Number_sample = static_cast<int>(Res.extent(1));
  range_min_check(Lstart, 0);
  range_min_check(Sstart, 0);
  range_max_check(Lstart + Number_line - 1, number_line());
  range_max_check(Sstart + Number_sample - 1, number_sample());
  blitz::Array<int, 2> res_high = data_->read(
      Lstart * number_line_per_pixel(), Sstart * number_sample_per_pixel(),
      Number_line * number_line_per_pixel(),
      Number_sample * number_sample_per_pixel());
  for(int i = 0; i < Number_line; ++i)
    for(int j = 0; j < Number_sample; ++j)
      Res[i, j] =
          res_high(i * number_line_per_pixel(), j * number_sample_per_pixel());
}

//-----------------------------------------------------------------------
/// Write a value. This isn't actually implemented for this type of
/// RasterImage.
//-----------------------------------------------------------------------

void RasterSubSample::unchecked_write([[maybe_unused]] int Line,
                                      [[maybe_unused]] int Sample,
                                      [[maybe_unused]] int Val)
{
  throw Exception("Write not implemented for RasterSubSample");
}

void RasterSubSample::unchecked_write([[maybe_unused]] int Line,
                                      [[maybe_unused]] int Sample,
                                      [[maybe_unused]] double Val)
{
  throw Exception("Write not implemented for RasterSubSample");
}

//-----------------------------------------------------------------------
/// Print to stream.
//-----------------------------------------------------------------------

void RasterSubSample::print(std::ostream& Os) const
{
  Os << "RasterSubSample:\n"
     << "  Number line per pixel: " << number_line_per_pixel() << "\n"
     << "  Number sample per pixel: " << number_sample_per_pixel() << "\n"
     << "  RasterImage: " << high_resolution_image() << "\n";
}
