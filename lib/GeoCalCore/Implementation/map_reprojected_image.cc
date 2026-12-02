#include "map_reprojected_image.h"
#include <memory>
#include "raster_averaged.h"
#include <algorithm>
#include <cmath>

using namespace GeoCal;

//-----------------------------------------------------------------------
/// Constructor. We resample Img_in to the projection and resolution
/// given by MapInfo. You can optionally supply the averaging to use,
/// useful if our simple algorithm doesn't work well.
//-----------------------------------------------------------------------

MapReprojectedImage::MapReprojectedImage(
    const std::shared_ptr<RasterImage>& Img_in, const MapInfo& Mi, int Line_avg,
    int Sample_avg)
  : RasterImageVariable(Mi)
{
  // The averaging is the scale of the map transform at the input's centre:
  // one output pixel step in line and in sample, taken back into the input.
  // The input lines (samples) one output pixel spans is the length of the
  // input line (sample) row of that jacobian, which doesn't change when the
  // output map is rotated against the input (one diagonal step did, finding
  // 179).
  std::shared_ptr<GroundCoordinate> gc0 = Img_in->ground_coordinate(
      ImageCoordinate(Img_in->number_line() / 2, Img_in->number_sample() / 2));
  ImageCoordinate oc = coordinate(*gc0);
  ImageCoordinate ic0 = Img_in->coordinate(*ground_coordinate(oc));
  ImageCoordinate icl = Img_in->coordinate(
      *ground_coordinate(ImageCoordinate(oc.line + 1, oc.sample)));
  ImageCoordinate ics = Img_in->coordinate(
      *ground_coordinate(ImageCoordinate(oc.line, oc.sample + 1)));
  double lscale = std::hypot(icl.line - ic0.line, ics.line - ic0.line);
  double sscale = std::hypot(icl.sample - ic0.sample, ics.sample - ic0.sample);
  // Not more than the input (and so no cast of a huge or NaN value)
  int line_avg = std::isfinite(lscale)
                     ? static_cast<int>(round(std::min(
                           lscale, static_cast<double>(Img_in->number_line()))))
                     : 1;
  int samp_avg =
      std::isfinite(sscale)
          ? static_cast<int>(round(
                std::min(sscale, static_cast<double>(Img_in->number_sample()))))
          : 1;
  if(line_avg < 1)
    line_avg = 1;
  if(samp_avg < 1)
    samp_avg = 1;
  if(Line_avg > 0)
    line_avg = Line_avg;
  if(Sample_avg > 0)
    samp_avg = Sample_avg;
  if(line_avg > 1 || samp_avg > 1)
    img = std::make_shared<RasterAveraged>(Img_in, line_avg, samp_avg);
  else
    img = Img_in;
}

//-----------------------------------------------------------------------
/// Read pixel value at given line and sample.
//-----------------------------------------------------------------------

double MapReprojectedImage::unchecked_read_double(int Line, int Sample) const
{
  std::shared_ptr<GroundCoordinate> gc =
      ground_coordinate(ImageCoordinate(Line, Sample));
  ImageCoordinate ic = img->coordinate(*gc);
  // The pixel convention of RasterImage: the outer half of an edge pixel
  // is in the image, and takes the edge centre's value.
  if(!pixel_area_contains(ic.line, ic.sample, img->number_line(),
                          img->number_sample()))
    return 0; // Data outside of image, so return 0.
  return img->interpolate(clamp_to_centres(ic.line, img->number_line()),
                          clamp_to_centres(ic.sample, img->number_sample()));
}

//-----------------------------------------------------------------------
/// Return a subset of the image.
//-----------------------------------------------------------------------

void MapReprojectedImage::read_into(int Lstart, int Sstart,
                                    const RasterView& Res) const
{
  auto Number_line = static_cast<int>(Res.extent(0));
  auto Number_sample = static_cast<int>(Res.extent(1));
  range_min_check(Lstart, 0);
  range_min_check(Sstart, 0);
  range_max_check(Lstart + Number_line - 1, number_line());
  range_max_check(Sstart + Number_sample - 1, number_sample());
  for(int i = 0; i < Number_line; ++i)
    for(int j = 0; j < Number_sample; ++j)
      Res[i, j] = (*this)(Lstart + i, Sstart + j);
}

//-----------------------------------------------------------------------
/// Write a value. This isn't actually implemented for this type of
/// RasterImage.
//-----------------------------------------------------------------------

void MapReprojectedImage::unchecked_write([[maybe_unused]] int Line,
                                          [[maybe_unused]] int Sample,
                                          [[maybe_unused]] int Val)
{
  throw Exception("Write not implemented for MapReprojectedImage");
}

void MapReprojectedImage::unchecked_write([[maybe_unused]] int Line,
                                          [[maybe_unused]] int Sample,
                                          [[maybe_unused]] double Val)
{
  throw Exception("Write not implemented for MapReprojectedImage");
}

//-----------------------------------------------------------------------
/// Print out a description of the object.
//-----------------------------------------------------------------------

void MapReprojectedImage::print(std::ostream& Os) const
{
  Os << "MapReprojectedImage:\n"
     << "  Map info: " << map_info() << "\n"
     << "  Underlying data: " << *img << "\n";
}
