#include "map_reprojected_image.h"
#include <memory>
#include "raster_averaged.h"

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
  std::shared_ptr<GroundCoordinate> gc1 = Img_in->ground_coordinate(
      ImageCoordinate(Img_in->number_line() / 2, Img_in->number_sample() / 2));
  std::shared_ptr<GroundCoordinate> gc2 =
      Img_in->ground_coordinate(ImageCoordinate(
          Img_in->number_line() / 2 + 1, Img_in->number_sample() / 2 + 1));
  ImageCoordinate ic1 = coordinate(*gc1);
  ImageCoordinate ic2 = coordinate(*gc2);
  int line_avg = static_cast<int>(round(1.0 / fabs(ic1.line - ic2.line)));
  int samp_avg = static_cast<int>(round(1.0 / fabs(ic1.sample - ic2.sample)));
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
