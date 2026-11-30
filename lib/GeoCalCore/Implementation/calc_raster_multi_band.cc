#include "calc_raster_multi_band.h"
#include "calc_raster.h"
#include "geocal_serialize_support.h"

using namespace GeoCal;
using namespace blitz;

#ifdef GEOCAL_HAVE_BOOST_SERIALIZATION
template<class Archive>
void CalcRasterMultiBand::save(
    Archive& ar, [[maybe_unused]] const unsigned int version) const
{
  ar& GEOCAL_BASE_OBJECT_NVP(RasterImageMultiBandVariable);
}

template<class Archive>
void CalcRasterMultiBand::load(Archive& ar,
                               [[maybe_unused]] const unsigned int version)
{
  ar& GEOCAL_BASE_OBJECT_NVP(RasterImageMultiBandVariable);
  lstart = -1;
  sstart = -1;
}

GEOCAL_SPLIT_IMPLEMENT(CalcRasterMultiBand);
#endif

// Suppress Doxgyen documentation
/// @cond
namespace GeoCal {
class RasterImageWrap : public CalcRaster {
public:
  RasterImageWrap(const CalcRasterMultiBand& Mband, const RasterImage& Ri,
                  int Number_tile_line, int Number_tile_sample, int Number_tile,
                  int Band)
    : CalcRaster(Ri, Number_tile), mband(&Mband), band(Band)
  {
    number_tile_line_ = Number_tile_line;
    number_tile_sample_ = Number_tile_sample;
  }
  RasterImageWrap(const CalcRasterMultiBand& Mband, int Nline, int Nsamp,
                  int Number_tile_line, int Number_tile_sample, int Number_tile,
                  int Band)
    : CalcRaster(Nline, Nsamp, Number_tile), mband(&Mband), band(Band)
  {
    number_tile_line_ = Number_tile_line;
    number_tile_sample_ = Number_tile_sample;
  }
  RasterImageWrap(const CalcRasterMultiBand& Mband, const MapInfo& Mi,
                  int Number_tile_line, int Number_tile_sample, int Number_tile,
                  int Band)
    : CalcRaster(Mi, Number_tile), mband(&Mband), band(Band)
  {
    number_tile_line_ = Number_tile_line;
    number_tile_sample_ = Number_tile_sample;
  }
protected:
  void calc(int Lstart, int Sstart, blitz::Array<double, 2>& Res) const override
  {
    Res = mband->read_double(Lstart, Sstart, Res.rows(),
                             Res.cols())(band, Range::all(), Range::all());
  }
private:
  RasterImageWrap() = default;
  const CalcRasterMultiBand* mband{};
  int band{};
  GEOCAL_SERIALIZABLE();
};
}
GEOCAL_EXPORT_KEY(RasterImageWrap);

#ifdef GEOCAL_HAVE_BOOST_SERIALIZATION
template<class Archive>
void RasterImageWrap::serialize(Archive& ar,
                                [[maybe_unused]] const unsigned int version)
{
  ar& GEOCAL_BASE_OBJECT_NVP(CalcRaster) & GEOCAL_NVP(mband) & GEOCAL_NVP(band);
}

GEOCAL_IMPLEMENT(RasterImageWrap);
#endif
/// @endcond

// See base class for description
Array<double, 3> CalcRasterMultiBand::read_double(int Lstart, int Sstart,
                                                  int Nline, int Nsamp) const
{
  RasterImage::check_read_size(Nline, Nsamp);
  // Checked before the cache, whose initial start is -1, -1 (bug hunt
  // finding 102, K10: a new object returned an empty array for
  // read_double(-1, -1, 0, 0)).
  if(Lstart < 0 || Lstart + Nline > raster_image(0).number_line() ||
     Sstart < 0 || Sstart + Nsamp > raster_image(0).number_sample())
    throw Exception("Data out of range in CalcRasterMultiBand::read_double");
  // The bands read the same area in turn, so keep the last one. It is
  // a new array each time (never written after it is returned), so the
  // arrays we returned before don't change.
  if(Lstart == lstart && Sstart == sstart && last_.cols() == Nline &&
     last_.depth() == Nsamp)
    return last_;
  Array<double, 3> res(number_band(), Nline, Nsamp);
  calc(Lstart, Sstart, res);
  last_.reference(res);
  lstart = Lstart;
  sstart = Sstart;
  return res;
}

//-----------------------------------------------------------------------
/// Drop the last area calculated and the bands' tiles, so the next
/// reads calculate again. Call this after an input changed that we
/// don't observe (see the class comment and CalcRaster).
//-----------------------------------------------------------------------

void CalcRasterMultiBand::clear_cache() const
{
  last_.free();
  lstart = -1;
  sstart = -1;
  for(int i = 0; i < number_band(); ++i)
    if(auto* c = dynamic_cast<const CalcRaster*>(&raster_image(i)))
      c->clear_cache();
}

//-----------------------------------------------------------------------
/// Initialize data. This uses the given tile size if supplied, or it
/// gets the tile size from the Img it not.
//-----------------------------------------------------------------------

void CalcRasterMultiBand::initialize(const RasterImage& Img, int Nband,
                                     int Number_tile_line,
                                     int Number_tile_sample, int Number_tile)
{
  lstart = -1;
  sstart = -1;
  if(Number_tile_line == -1)
    Number_tile_line = Img.number_tile_line();
  if(Number_tile_sample == -1)
    Number_tile_sample = Img.number_tile_sample();
  for(int i = 0; i < Nband; ++i)
    add_raster_image(std::shared_ptr<RasterImage>(new RasterImageWrap(
        *this, Img, Number_tile_line, Number_tile_sample, Number_tile, i)));
}

void CalcRasterMultiBand::initialize(int Nline, int Nsamp, int Nband,
                                     int Number_tile_line,
                                     int Number_tile_sample, int Number_tile)
{
  lstart = -1;
  sstart = -1;
  if(Number_tile_line == -1)
    Number_tile_line = Nline;
  if(Number_tile_sample == -1)
    Number_tile_sample = Nsamp;
  for(int i = 0; i < Nband; ++i)
    add_raster_image(std::shared_ptr<RasterImage>(
        new RasterImageWrap(*this, Nline, Nsamp, Number_tile_line,
                            Number_tile_sample, Number_tile, i)));
}

void CalcRasterMultiBand::initialize(const MapInfo& Mi, int Nband,
                                     int Number_tile_line,
                                     int Number_tile_sample, int Number_tile)
{
  lstart = -1;
  sstart = -1;
  if(Number_tile_line == -1)
    Number_tile_line = Mi.number_y_pixel();
  if(Number_tile_sample == -1)
    Number_tile_sample = Mi.number_x_pixel();
  for(int i = 0; i < Nband; ++i)
    add_raster_image(std::shared_ptr<RasterImage>(new RasterImageWrap(
        *this, Mi, Number_tile_line, Number_tile_sample, Number_tile, i)));
}
