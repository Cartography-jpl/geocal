#include "magnify_replicate.h"
#include <memory>
#include "geocal_serialize_support.h"
using namespace GeoCal;
using namespace blitz;

#ifdef GEOCAL_HAVE_BOOST_SERIALIZATION
template<class Archive>
void MagnifyReplicate::serialize(Archive& ar,
                                 [[maybe_unused]] const unsigned int version)
{
  ar& GEOCAL_BASE_OBJECT_NVP(CalcRaster) & GEOCAL_NVP(raw_data) &
      GEOCAL_NVP_(magfactor);
}

GEOCAL_IMPLEMENT(MagnifyReplicate);
#endif

//-----------------------------------------------------------------------
/// Constructor.
//-----------------------------------------------------------------------

MagnifyReplicate::MagnifyReplicate(const std::shared_ptr<RasterImage>& Data,
                                   int Magfactor, int Number_tile)
  : CalcRaster(Data->number_line() * Magfactor,
               Data->number_sample() * Magfactor,
               Data->number_tile_line() * Magfactor,
               Data->number_tile_sample() * Magfactor, Number_tile),
    raw_data(Data), magfactor_(Magfactor)
{
  range_min_check(Magfactor, 1);
  if(Data->has_map_info()) {
    // Same upper left corner, pixel size divided by Magfactor: pixel k
    // copies raw pixel k / Magfactor, and covers the part of it centred
    // at raw (k + 0.5) / Magfactor - 0.5. A copy, so the input's map
    // isn't changed (transform() shares its storage).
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

void MagnifyReplicate::calc(int Lstart, int Sstart,
                            blitz::Array<double, 2>& Res) const
{
  int data_lstart =
      static_cast<int>(floor(Lstart / static_cast<double>(magfactor_)));
  int data_sstart =
      static_cast<int>(floor(Sstart / static_cast<double>(magfactor_)));
  int res_lstart = Lstart - data_lstart * magfactor_;
  int res_sstart = Sstart - data_sstart * magfactor_;
  int nl = static_cast<int>(
      ceil((Res.rows() + res_lstart) / static_cast<double>(magfactor_)));
  int ns = static_cast<int>(
      ceil((Res.cols() + res_sstart) / static_cast<double>(magfactor_)));
  Array<double, 2> d = raw_data->read_double(data_lstart, data_sstart, nl, ns);
  Array<double, 2> res(d.rows() * magfactor_, d.cols() * magfactor_);
  for(int i = 0; i < magfactor_; ++i) {
    Range r1(i, i + (d.rows() - 1) * magfactor_, magfactor_);
    for(int j = 0; j < magfactor_; ++j) {
      Range r2(j, j + (d.cols() - 1) * magfactor_, magfactor_);
      res(r1, r2) = d;
    }
  }
  Range r1(res_lstart, res_lstart + Res.rows() - 1);
  Range r2(res_sstart, res_sstart + Res.cols() - 1);
  Res = res(r1, r2);
}
