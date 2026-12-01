#include "sub_raster_image.h"
#include <memory>
#include "ostream_pad.h"
#include "geocal_serialize_support.h"
using namespace GeoCal;
using namespace blitz;

#ifdef GEOCAL_HAVE_BOOST_SERIALIZATION
template<class Archive>
void SubRasterImage::serialize(Archive& ar, const unsigned int UNUSED(version))
{
  ar& GEOCAL_BASE_OBJECT_NVP(RasterImageVariable) & GEOCAL_NVP_(data) &
      GEOCAL_NVP_(start_line) & GEOCAL_NVP_(start_sample);
}

GEOCAL_IMPLEMENT(SubRasterImage);
#endif

//-----------------------------------------------------------------------
/// Constructor.
//-----------------------------------------------------------------------

SubRasterImage::SubRasterImage(const std::shared_ptr<RasterImage>& Raster_image,
                               int Start_line, int Start_sample,
                               int Number_line, int Number_sample)
  : RasterImageVariable(Number_line, Number_sample,
                        Raster_image->number_tile_line(),
                        Raster_image->number_tile_sample()),
    data_(Raster_image), start_line_(Start_line), start_sample_(Start_sample)
{
  if(Number_line < 0 || Number_sample < 0) {
    Exception e;
    e << "SubRasterImage: Number_line and Number_sample must be >= 0, not "
      << Number_line << " and " << Number_sample;
    throw e;
  }
  range_check(Start_line, 0, data_->number_line() - Number_line + 1);
  range_check(Start_sample, 0, data_->number_sample() - Number_sample + 1);
  if(Raster_image->has_map_info())
    map_info_ = std::make_shared<MapInfo>(Raster_image->map_info().subset(
        Start_sample, Start_line, Number_sample, Number_line));
  if(Raster_image->has_rpc()) {
    rpc_ = std::make_shared<Rpc>(Raster_image->rpc());
    rpc_->line_offset -= Start_line;
    rpc_->sample_offset -= Start_sample;
  }
  // Just leave RSM off, we don't have a way to subset
  // if(Raster_image->has_rsm())
  //   throw Exception("Don't support RSM yet");
}

//-----------------------------------------------------------------------
/// Create a subset of Raster_image that covers the given set of points,
/// plus a optional boundary. Note that the area given by Pt may be
/// large than the area covered by Raster_image. In that
/// case, we only give the portion that falls within this image.
//-----------------------------------------------------------------------

SubRasterImage::SubRasterImage(
    const std::shared_ptr<RasterImage>& Raster_image,
    const std::vector<std::shared_ptr<GroundCoordinate>>& Pt, int boundary)
  : data_(Raster_image)
{
  number_tile_line_ = Raster_image->number_tile_line();
  number_tile_sample_ = Raster_image->number_tile_sample();

  MapInfo m = Raster_image->map_info().cover(Pt, boundary);
  ImageCoordinate ulc = Raster_image->coordinate(*m.ground_coordinate(0, 0));
  ImageCoordinate lrc = Raster_image->coordinate(
      *m.ground_coordinate(m.number_x_pixel() - 1, m.number_y_pixel() - 1));
  start_line_ = static_cast<int>(round(std::max(ulc.line, 0.0)));
  int eline = static_cast<int>(
      round(std::min(lrc.line, Raster_image->number_line() - 1.0)));
  start_sample_ = static_cast<int>(round(std::max(ulc.sample, 0.0)));
  int esamp = static_cast<int>(
      round(std::min(lrc.sample, Raster_image->number_sample() - 1.0)));
  number_line_ = eline - start_line_ + 1;
  number_sample_ = esamp - start_sample_ + 1;
  if(number_line_ <= 0 || number_sample_ <= 0)
    throw NoCoverage("RasterImage doesn't cover any of the area given by the "
                     "list of ground points");

  map_info_ = std::make_shared<MapInfo>(Raster_image->map_info().subset(
      start_sample_, start_line_, number_sample_, number_line_));
  if(Raster_image->has_rpc()) {
    rpc_ = std::make_shared<Rpc>(Raster_image->rpc());
    rpc_->line_offset -= start_line_;
    rpc_->sample_offset -= start_sample_;
  }
  // Just leave RSM off, we don't have a way to subset
  // if(Raster_image->has_rsm())
  //   throw Exception("Don't support RSM yet");
}

//-----------------------------------------------------------------------
/// Create a subset of Raster_image that covers the corner points of
/// the given MapInfo plus a optional boundary. Note that the area
/// given by Mi may be larger than the area covered by Raster_image. In that
/// case, we only give the portion that falls within this image.
//-----------------------------------------------------------------------

SubRasterImage::SubRasterImage(const std::shared_ptr<RasterImage>& Raster_image,
                               const MapInfo& Mi, int boundary)
  : data_(Raster_image)
{
  number_tile_line_ = Raster_image->number_tile_line();
  number_tile_sample_ = Raster_image->number_tile_sample();

  std::vector<std::shared_ptr<GroundCoordinate>> pt;
  pt.push_back(Mi.ground_coordinate(0, 0));
  pt.push_back(Mi.ground_coordinate(Mi.number_x_pixel() - 1, 0));
  pt.push_back(Mi.ground_coordinate(0, Mi.number_y_pixel() - 1));
  pt.push_back(
      Mi.ground_coordinate(Mi.number_x_pixel() - 1, Mi.number_y_pixel() - 1));
  MapInfo m = Raster_image->map_info().cover(pt, boundary);
  ImageCoordinate ulc = Raster_image->coordinate(*m.ground_coordinate(0, 0));
  ImageCoordinate lrc = Raster_image->coordinate(
      *m.ground_coordinate(m.number_x_pixel() - 1, m.number_y_pixel() - 1));
  start_line_ = static_cast<int>(round(std::max(ulc.line, 0.0)));
  int eline = static_cast<int>(
      round(std::min(lrc.line, Raster_image->number_line() - 1.0)));
  start_sample_ = static_cast<int>(round(std::max(ulc.sample, 0.0)));
  int esamp = static_cast<int>(
      round(std::min(lrc.sample, Raster_image->number_sample() - 1.0)));
  number_line_ = eline - start_line_ + 1;
  number_sample_ = esamp - start_sample_ + 1;
  if(number_line_ <= 0 || number_sample_ <= 0)
    throw NoCoverage("RasterImage doesn't cover any of the area given by the "
                     "list of ground points");

  map_info_ = std::make_shared<MapInfo>(Raster_image->map_info().subset(
      start_sample_, start_line_, number_sample_, number_line_));
  if(Raster_image->has_rpc()) {
    rpc_ = std::make_shared<Rpc>(Raster_image->rpc());
    rpc_->line_offset -= start_line_;
    rpc_->sample_offset -= start_sample_;
  }
  // Just leave RSM off, we don't have a way to subset
  // if(Raster_image->has_rsm())
  //   throw Exception("Don't support RSM yet");
}

//-----------------------------------------------------------------------
/// Return a subset of the image.
//-----------------------------------------------------------------------

void SubRasterImage::read_into(int Lstart, int Sstart,
                               const RasterView& Res) const
{
  auto Number_line = static_cast<int>(Res.extent(0));
  auto Number_sample = static_cast<int>(Res.extent(1));
  range_check(Lstart, 0, number_line() - Number_line + 1);
  range_check(Sstart, 0, number_sample() - Number_sample + 1);
  data_->read_into(Lstart + start_line_, Sstart + start_sample_, Res);
}

//-----------------------------------------------------------------------
/// Write the pixel value to the given location.
//-----------------------------------------------------------------------

void SubRasterImage::unchecked_write(int Line, int Sample, int Val)
{
  return data_->write(Line + start_line_, Sample + start_sample_, Val);
}

void SubRasterImage::unchecked_write(int Line, int Sample, double Val)
{
  return data_->write(Line + start_line_, Sample + start_sample_, Val);
}

//-----------------------------------------------------------------------
/// Print to stream.
//-----------------------------------------------------------------------

void SubRasterImage::print(std::ostream& Os) const
{
  OstreamPad opad(Os, "    ");
  Os << "SubRasterImage from (" << start_line_ << ", " << start_sample_
     << ") to (" << start_line_ + number_line() - 1 << ", "
     << start_sample_ + number_sample() - 1 << ")\n"
     << "  Underlying RasterImage: \n";
  opad << full_raster_image();
  opad.strict_sync();
}
