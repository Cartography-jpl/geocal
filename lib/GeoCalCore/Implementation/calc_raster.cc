#include "calc_raster.h"
#include "geocal_serialize_support.h"
#include <algorithm>
#include <array>
using namespace GeoCal;
using namespace blitz;

#ifdef GEOCAL_HAVE_BOOST_SERIALIZATION
template<class Archive>
void CalcRaster::save(Archive& ar,
                      [[maybe_unused]] const unsigned int version) const
{
  int number_tile = number_tile_;
  ar& GEOCAL_BASE_OBJECT_NVP(RasterImageVariable) & GEOCAL_NVP(number_tile);
}

template<class Archive>
void CalcRaster::load(Archive& ar, [[maybe_unused]] const unsigned int version)
{
  int number_tile;
  ar& GEOCAL_BASE_OBJECT_NVP(RasterImageVariable) & GEOCAL_NVP(number_tile);
  number_tile_ = number_tile;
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
/// Calculate the area into Res (Number_line x Number_sample, C order).
//-----------------------------------------------------------------------

void CalcRaster::calc_area(int Lstart, int Sstart, double* Res, int Number_line,
                           int Number_sample) const
{
  Array<double, 2> a(Res, shape(Number_line, Number_sample), neverDeleteData);
  calc(Lstart, Sstart, a);
  // A calc that rebinds its argument (reference, resize) would leave
  // the tile unfilled.
  if(a.data() != Res || a.rows() != Number_line || a.cols() != Number_sample)
    throw Exception("CalcRaster: calc must fill the array it is given, not "
                    "rebind it (reference or resize)");
}

//-----------------------------------------------------------------------
/// At the first read: shared tiles for a class marked thread safe, else
/// this object's own (the size and tile size are known by then).
//-----------------------------------------------------------------------

void CalcRaster::decide() const
{
  std::call_once(decide_, [this] {
    const int ntile = std::max(number_tile_, 1);
    if(thread_safety() == ThreadSafety::THREAD_SAFE) {
      shared_ = std::make_unique<SharedTileCache<double, 2>>(
          std::array<std::ptrdiff_t, 2>{number_line(), number_sample()},
          std::array<std::ptrdiff_t, 2>{std::max(number_tile_line(), 1),
                                        std::max(number_tile_sample(), 1)},
          ntile);
      mode_.store(SHARED, std::memory_order_release);
    } else {
      tile.resize(static_cast<std::size_t>(ntile));
      next_swap = 0;
      mode_.store(OWN, std::memory_order_release);
    }
  });
}

//-----------------------------------------------------------------------
/// unchecked_read_double when the mode isn't OWN (undecided, or shared).
//-----------------------------------------------------------------------

double CalcRaster::read_shared_or_decide(int Line, int Sample) const
{
  int m = mode_.load(std::memory_order_acquire);
  if(m == UNDECIDED) {
    decide();
    m = mode_.load(std::memory_order_acquire);
  }
  if(m == SHARED)
    return shared_->get(
        {Line, Sample},
        [this](const std::array<std::ptrdiff_t, 2>& Min,
               const std::array<std::ptrdiff_t, 2>& Max, double* Res) {
          calc_area(static_cast<int>(Min[0]), static_cast<int>(Min[1]), Res,
                    static_cast<int>(Max[0] - Min[0]),
                    static_cast<int>(Max[1] - Min[1]));
        });
  return swap(Line, Sample)(Line, Sample);
}

//-----------------------------------------------------------------------
/// A shared tiles CalcRaster's reader: the thread's tiles found once.
//-----------------------------------------------------------------------

class CalcRaster::SharedReader final : public RasterImage::Reader {
public:
  explicit SharedReader(const CalcRaster& C)
    : RasterImage::Reader(C), c_(C), r_(*C.shared_)
  {
  }
  double unchecked_read_double(int Line, int Sample) const override
  {
    return r_.get(
        {Line, Sample},
        [this](const std::array<std::ptrdiff_t, 2>& Min,
               const std::array<std::ptrdiff_t, 2>& Max, double* Res) {
          c_.calc_area(static_cast<int>(Min[0]), static_cast<int>(Min[1]), Res,
                       static_cast<int>(Max[0] - Min[0]),
                       static_cast<int>(Max[1] - Min[1]));
        });
  }
  double unchecked_interpolate(double Line, double Sample) const override
  {
    return bilinear_interpolate(
        [this](int I, int J) { return unchecked_read_double(I, J); }, Line,
        Sample);
  }
private:
  const CalcRaster& c_;
  SharedTileCache<double, 2>::Reader r_;
};

//-----------------------------------------------------------------------
/// A Reader for the calling thread (RasterImage::Reader). With shared
/// tiles it finds the thread's tiles once; with this object's own
/// tiles (read inline already) it is the default reader.
//-----------------------------------------------------------------------

std::unique_ptr<RasterImage::Reader> CalcRaster::reader() const
{
  if(mode_.load(std::memory_order_acquire) == UNDECIDED)
    decide();
  if(mode_.load(std::memory_order_acquire) == SHARED)
    return std::make_unique<SharedReader>(*this);
  return RasterImage::reader();
}

//-----------------------------------------------------------------------
/// Drop the calculated tiles, so the next reads calculate again. Call
/// this after an input changed that we don't observe (see the class
/// comment). Needs exclusive use: no read in another thread, and no
/// reader() kept from before.
//-----------------------------------------------------------------------

void CalcRaster::clear_cache() const
{
  switch(mode_.load(std::memory_order_acquire)) {
  case SHARED:
    shared_->clear();
    break;
  case OWN:
    for(Array<double, 2>& t : tile)
      t.free();
    next_swap = 0;
    break;
  default:
    break; // Nothing read yet.
  }
}

//-----------------------------------------------------------------------
/// This object's own tile containing Line and Sample (a class not
/// marked thread safe), calculating it if needed.
//-----------------------------------------------------------------------

const blitz::Array<double, 2>& CalcRaster::swap(int Line, int Sample) const
{
  range_check(Line, 0, number_line());
  range_check(Sample, 0, number_sample());
  using arr = Array<double, 2>;
  for(arr& a : tile)
    if(a.size() > 0 && a.lbound(0) <= Line && Line <= a.ubound(0) &&
       a.lbound(1) <= Sample && Sample <= a.ubound(1))
      return a;
  TinyVector<int, 2> start;
  start(0) = (Line / number_tile_line()) * number_tile_line();
  start(1) = (Sample / number_tile_sample()) * number_tile_sample();
  int nl = std::min(number_tile_line(), number_line() - start(0));
  int ns = std::min(number_tile_sample(), number_sample() - start(1));
  arr& t = tile[next_swap];
  t.reference(read_double(start(0), start(1), nl, ns));
  t.reindexSelf(start);
  next_swap = (next_swap + 1) % tile.size();
  return t;
}

blitz::Array<double, 2> CalcRaster::read_double(int Lstart, int Sstart,
                                                int Number_line,
                                                int Number_sample) const
{
  RasterImage::check_read_size(Number_line, Number_sample);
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
  // Calculated straight into the array we return. An empty area has
  // nothing to calculate (and calc may assume there is at least one
  // pixel).
  Array<double, 2> res(Number_line, Number_sample);
  if(Number_line > 0 && Number_sample > 0)
    calc(Lstart, Sstart, res);
  return res;
}
