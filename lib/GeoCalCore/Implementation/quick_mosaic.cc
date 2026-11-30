#include "quick_mosaic.h"
#include <cmath>
#include "ostream_pad.h"
#include "geocal_serialize_support.h"

using namespace GeoCal;
using namespace blitz;

#ifdef GEOCAL_HAVE_BOOST_SERIALIZATION
template<class Archive>
void QuickMosaic::serialize(Archive& ar,
                            [[maybe_unused]] const unsigned int version)
{
  ar& GEOCAL_BASE_OBJECT_NVP(CalcRaster) & GEOCAL_NVP_(fill_value) &
      GEOCAL_NVP_(img_list);
}

GEOCAL_IMPLEMENT(QuickMosaic);
#endif

//-----------------------------------------------------------------------
/// Constructor.
//-----------------------------------------------------------------------

QuickMosaic::QuickMosaic(
    const MapInfo& Mi,
    const std::vector<std::shared_ptr<RasterImage>>& Img_list,
    int Number_tile_line, int Number_tile_sample, double Fill_value)
  : CalcRaster(Mi), fill_value_(Fill_value), img_list_(Img_list)
{
  if(Number_tile_line < 0)
    number_tile_line_ = number_line();
  else
    number_tile_line_ = Number_tile_line;
  if(Number_tile_sample < 0)
    number_tile_sample_ = number_sample();
  else
    number_tile_sample_ = Number_tile_sample;
}

// See base class for description
void QuickMosaic::print(std::ostream& Os) const
{
  OstreamPad opad(Os, "    ");
  Os << "QuickMosaic:\n"
     << "  Map info:\n";
  opad << map_info() << "\n";
  opad.strict_sync();
  Os << "  Image list:\n";
  for(const std::shared_ptr<RasterImage>& img : img_list_) {
    opad << *img << "\n";
    opad.strict_sync();
  }
}

// See base class for description
void QuickMosaic::calc(int Lstart, int Sstart,
                       blitz::Array<double, 2>& Res) const
{
  MapInfo calc_mi = map_info().subset(Sstart, Lstart, Res.cols(), Res.rows());
  Res = fill_value_;
  std::vector<blitz::Array<double, 2>> img_data;
  for(const std::shared_ptr<RasterImage>& img : img_list_) {
    MapInfo mintersect = img->map_info().intersection(calc_mi);
    if(mintersect.number_x_pixel() > 0 && mintersect.number_y_pixel() > 0) {
      ImageCoordinate ic = img->coordinate(*ground_coordinate(Lstart, Sstart));
      int img_lstart = static_cast<int>(floor(ic.line + 0.5));
      int img_sstart = static_cast<int>(floor(ic.sample + 0.5));
      img_data.push_back(img->read_double_with_pad(
          img_lstart, img_sstart, Res.rows(), Res.cols(), fill_value_));
    }
  }
  // A NaN fill value never compares equal (Phase 10 finding 184).
  const bool nan_fill = std::isnan(fill_value_);
  auto is_fill = [&](double V) {
    return nan_fill ? std::isnan(V) : V == fill_value_;
  };
  for(int i = 0; i < Res.rows(); ++i)
    for(int j = 0; j < Res.cols(); ++j)
      for(int k = 0;
          k < static_cast<int>(img_data.size()) && is_fill(Res(i, j)); ++k)
        Res(i, j) = img_data[static_cast<std::size_t>(k)](i, j);
}
