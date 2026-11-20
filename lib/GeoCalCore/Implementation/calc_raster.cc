#include "calc_raster.h"
#include "geocal_serialize_support.h"
using namespace GeoCal;
using namespace blitz;

#ifdef GEOCAL_HAVE_BOOST_SERIALIZATION
template<class Archive>
void CalcRaster::save(Archive& ar,
                      [[maybe_unused]] const unsigned int version) const
{
  int number_tile = static_cast<int>(tile.size());
  ar& GEOCAL_BASE_OBJECT_NVP(RasterImageVariable) & GEOCAL_NVP(number_tile);
}

template<class Archive>
void CalcRaster::load(Archive& ar, [[maybe_unused]] const unsigned int version)
{
  int number_tile;
  ar& GEOCAL_BASE_OBJECT_NVP(RasterImageVariable) & GEOCAL_NVP(number_tile);
  tile.resize(static_cast<std::size_t>(number_tile));
  next_swap = tile.begin();
}

GEOCAL_SPLIT_IMPLEMENT(CalcRaster);
#endif

// See base class for description of this.
void CalcRaster::read_into(int Lstart, int Sstart, const RasterView& Res) const
{
  auto Number_line = static_cast<int>(Res.extent(0));
  auto Number_sample = static_cast<int>(Res.extent(1));
  Array<double, 2> d = read_double(Lstart, Sstart, Number_line, Number_sample);
  for(int i = 0; i < Number_line; ++i)
    for(int j = 0; j < Number_sample; ++j)
      Res[i, j] = static_cast<int>(d(i, j));
}

// See base class for description of this.
void CalcRaster::unchecked_write([[maybe_unused]] int Line,
                                 [[maybe_unused]] int Sample,
                                 [[maybe_unused]] int Val)
{
  throw Exception("CalcRaster doesn't support writing to.");
}

void CalcRaster::unchecked_write([[maybe_unused]] int Line,
                                 [[maybe_unused]] int Sample,
                                 [[maybe_unused]] double Val)
{
  throw Exception("CalcRaster doesn't support writing to.");
}

//-----------------------------------------------------------------------
/// Swap tiles so that Line, Sample are in range. This calls read_double
/// if needed.
//-----------------------------------------------------------------------

const blitz::Array<double, 2>& CalcRaster::swap(int Line, int Sample) const
{
  range_check(Line, 0, number_line());
  range_check(Sample, 0, number_sample());
  using arr = Array<double, 2>;
  for(arr& a : tile)
    if(a.lbound(0) <= Line && Line <= a.ubound(0) && a.lbound(1) <= Sample &&
       Sample <= a.ubound(1))
      return a;
  TinyVector<int, 2> start;
  start(0) = (Line / number_tile_line()) * number_tile_line();
  start(1) = (Sample / number_tile_sample()) * number_tile_sample();
  int nl = std::min(number_tile_line(), number_line() - start(0));
  int ns = std::min(number_tile_sample(), number_sample() - start(1));
  next_swap->reference(read_double(start(0), start(1), nl, ns));
  next_swap->reindexSelf(start);
  const Array<double, 2>& res = *next_swap;
  ++next_swap;
  if(next_swap == tile.end())
    next_swap = tile.begin();
  return res;
}

blitz::Array<double, 2> CalcRaster::read_double(int Lstart, int Sstart,
                                                int Number_line,
                                                int Number_sample) const
{
  RasterImage::check_read_size(Number_line, Number_sample);
  if(Lstart == lstart && Sstart == sstart && data.rows() == Number_line &&
     data.cols() == Number_sample)
    return data;
  lstart = Lstart;
  sstart = Sstart;
  if(Lstart < 0 || Lstart + Number_line > number_line() || Sstart < 0 ||
     Sstart + Number_sample > number_sample()) {
    Exception e;
    e << "Data out of range in CalcRaster::read_double\n"
      << "  Lstart: " << Lstart << "\n"
      << "  Sstart: " << Sstart << "\n"
      << "  Number_line:  " << Number_line << "\n"
      << "  Number_sample:  " << Number_sample << "\n"
      << "  Raster number line: " << number_line() << "\n"
      << "  Raster number sample: " << number_sample() << "\n"
      << "  Underlying raster image: \n"
      << *this << "\n";
    throw e;
  }
  data.resize(Number_line, Number_sample);
  // An empty area has nothing to calculate (and calc may assume there is
  // at least one pixel)
  if(Number_line > 0 && Number_sample > 0)
    calc(Lstart, Sstart);
  return data.copy();
}
