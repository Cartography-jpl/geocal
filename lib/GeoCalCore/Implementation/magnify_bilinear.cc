#include "magnify_bilinear.h"
#include <memory>
#include <vector>
#include "geocal_serialize_support.h"
using namespace GeoCal;
using namespace blitz;

#ifdef GEOCAL_HAVE_BOOST_SERIALIZATION
template<class Archive>
void MagnifyBilinearImageGroundConnection::serialize(
    Archive& ar, [[maybe_unused]] const unsigned int version)
{
  // Saves the base's DEM too: one set on this object can differ from the
  // one of ig_. (Before, this class was pickled as its constructor
  // arguments, which lost a DEM set later.)
  ar& GEOCAL_BASE_OBJECT_NVP(ImageGroundConnection);
  ar& GEOCAL_NVP_(ig) & GEOCAL_NVP_(magfactor);
  // Observers aren't saved: observe the original again after a load.
  if constexpr(Archive::is_loading::value)
    ig_->add_observer(*this);
}

GEOCAL_IMPLEMENT(MagnifyBilinearImageGroundConnection);
#endif

//-----------------------------------------------------------------------
/// Constructor.
//-----------------------------------------------------------------------

MagnifyBilinear::MagnifyBilinear(const std::shared_ptr<RasterImage>& Data,
                                 int Magfactor, int Number_tile)
  : CalcRaster(Data->number_line() * Magfactor,
               Data->number_sample() * Magfactor,
               Data->number_tile_line() * Magfactor,
               Data->number_tile_sample() * Magfactor, Number_tile),
    raw_data(Data), magfactor(Magfactor)
{
  range_min_check(Magfactor, 1);
  if(Data->has_map_info()) {
    // Same upper left corner, pixel size divided by Magfactor. This
    // centers magnified pixel k at raw (k + 0.5) / Magfactor - 0.5. A
    // copy, so the input's map isn't changed (transform() shares its
    // storage).
    Array<double, 1> parm = Data->map_info().transform().copy();
    parm(1) /= Magfactor;
    parm(2) /= Magfactor;
    parm(4) /= Magfactor;
    parm(5) /= Magfactor;
    map_info_ =
        std::make_shared<MapInfo>(Data->map_info().coordinate_converter_ptr(),
                                  parm, number_sample(), number_line());
  }
  if(Data->has_rpc()) {
    rpc_ = std::make_shared<Rpc>(Data->rpc());
    rpc_->line_scale *= Magfactor;
    rpc_->sample_scale *= Magfactor;
    rpc_->line_offset = (rpc_->line_offset + 0.5) * Magfactor - 0.5;
    rpc_->sample_offset = (rpc_->sample_offset + 0.5) * Magfactor - 0.5;
  }
  // Just leave RSM off, we don't have a way to magnify
  //if(Data->has_rsm())
  //  throw Exception("Don't support RSM yet");
}

void MagnifyBilinear::calc(int Lstart, int Sstart,
                           blitz::Array<double, 2>& Res) const
{
  int nl_raw = raw_data->number_line();
  int ns_raw = raw_data->number_sample();
  std::vector<int> lcell(static_cast<std::size_t>(Res.rows()));
  std::vector<int> scell(static_cast<std::size_t>(Res.cols()));
  std::vector<double> lfrac(lcell.size());
  std::vector<double> sfrac(scell.size());
  for(int i = 0; i < Res.rows(); ++i)
    centered_cell(Lstart + i, nl_raw, magfactor,
                  lcell[static_cast<std::size_t>(i)],
                  lfrac[static_cast<std::size_t>(i)]);
  for(int j = 0; j < Res.cols(); ++j)
    centered_cell(Sstart + j, ns_raw, magfactor,
                  scell[static_cast<std::size_t>(j)],
                  sfrac[static_cast<std::size_t>(j)]);
  // Raw Res covering all the cells (the cell and the one after it).
  int lstart_raw = lcell.front();
  int sstart_raw = scell.front();
  int nl = std::min(lcell.back() + 2, nl_raw) - lstart_raw;
  int ns = std::min(scell.back() + 2, ns_raw) - sstart_raw;
  Array<double, 2> d = raw_data->read_double(lstart_raw, sstart_raw, nl, ns);
  for(int i = 0; i < Res.rows(); ++i)
    for(int j = 0; j < Res.cols(); ++j)
      Res(i, j) =
          interpolate_cell(d, lcell[static_cast<std::size_t>(i)] - lstart_raw,
                           scell[static_cast<std::size_t>(j)] - sstart_raw,
                           lfrac[static_cast<std::size_t>(i)],
                           sfrac[static_cast<std::size_t>(j)]);
}
