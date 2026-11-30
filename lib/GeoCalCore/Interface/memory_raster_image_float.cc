#include "memory_raster_image_float.h"
#include "geocal_serialize_support.h"
#include "memory_raster_image.h"
#include <algorithm>
using namespace GeoCal;

#ifdef GEOCAL_HAVE_BOOST_SERIALIZATION
template<class Archive>
void MemoryRasterImageFloat::serialize(Archive& ar,
                                       const unsigned int UNUSED(version))
{
  ar& GEOCAL_BASE_OBJECT_NVP(RasterImageVariable) & GEOCAL_NVP_(data);
}

GEOCAL_IMPLEMENT(MemoryRasterImageFloat);
#endif

//-----------------------------------------------------------------------
/// Copy another RasterImage into memory, keeping its real values
/// (read_double). We read data in blocks of the given number of lines
/// and samples; the default of -1 reads in the tile size of the image.
//-----------------------------------------------------------------------

MemoryRasterImageFloat::MemoryRasterImageFloat(const RasterImage& Img,
                                               int Number_line_to_read,
                                               int Number_sample_to_read)
  : RasterImageVariable(Img), data_(Img.number_line(), Img.number_sample())
{
  if(Number_line_to_read == -1)
    Number_line_to_read = Img.number_tile_line();
  if(Number_sample_to_read == -1)
    Number_sample_to_read = Img.number_tile_sample();
  range_min_check(Number_line_to_read, 1);
  range_min_check(Number_sample_to_read, 1);
  for(int i = 0; i < Img.number_line(); i += Number_line_to_read)
    for(int j = 0; j < Img.number_sample(); j += Number_sample_to_read) {
      int nline = std::min(Number_line_to_read, Img.number_line() - i);
      int nsamp = std::min(Number_sample_to_read, Img.number_sample() - j);
      data_(blitz::Range(i, i + nline - 1), blitz::Range(j, j + nsamp - 1)) =
          Img.read_double(i, j, nline, nsamp);
    }
}

//-----------------------------------------------------------------------
/// \ingroup Miscellaneous
/// Copy Img into memory: a MemoryRasterImageFloat if it holds real
/// values (copy_needs_double), so the fractions are kept (twice the
/// memory), otherwise a MemoryRasterImage (int).
//-----------------------------------------------------------------------

std::shared_ptr<RasterImage> GeoCal::memory_raster_image_copy(
    const RasterImage& Img, int Number_line_to_read, int Number_sample_to_read)
{
  if(Img.copy_needs_double())
    return std::make_shared<MemoryRasterImageFloat>(Img, Number_line_to_read,
                                                    Number_sample_to_read);
  return std::make_shared<MemoryRasterImage>(Img, Number_line_to_read,
                                             Number_sample_to_read);
}

void MemoryRasterImageFloat::print(std::ostream& Os) const
{
  Os << "RasterImage of " << number_line() << " x " << number_sample()
     << " all in memory, double type\n";
}

blitz::Array<double, 2> MemoryRasterImageFloat::read_double(int Lstart,
                                                            int Sstart,
                                                            int Nline,
                                                            int Nsamp) const
{
  RasterImage::check_read_size(Nline, Nsamp);
  if(Lstart < 0 || Nline > number_line() - Lstart || Sstart < 0 ||
     Nsamp > number_sample() - Sstart) {
    Exception e;
    e << "Data out of range in MemoryRasterImageFloat::read_double\n"
      << "  Lstart: " << Lstart << "\n"
      << "  Sstart: " << Sstart << "\n"
      << "  Nline:  " << Nline << "\n"
      << "  Nsamp:  " << Nsamp << "\n"
      << "  Raster number line: " << number_line() << "\n"
      << "  Raster number sample: " << number_sample() << "\n"
      << "  Underlying raster image: \n"
      << *this << "\n";
    throw e;
  }
  blitz::Array<double, 2> res(Nline, Nsamp);
  for(int i = 0; i < Nline; ++i)
    for(int j = 0; j < Nsamp; ++j)
      res(i, j) = data_(i + Lstart, j + Sstart);
  return res;
}

void MemoryRasterImageFloat::write(int Lstart, int Sstart,
                                   const blitz::Array<int, 2>& A)
{
  if(Lstart < 0 || A.rows() > number_line() - Lstart || Sstart < 0 ||
     A.cols() > number_sample() - Sstart) {
    Exception e;
    e << "Data out of range in MemoryRasterImageFloat::read_double\n"
      << "  Lstart: " << Lstart << "\n"
      << "  Sstart: " << Sstart << "\n"
      << "  Nline:  " << A.rows() << "\n"
      << "  Nsamp:  " << A.cols() << "\n"
      << "  Raster number line: " << number_line() << "\n"
      << "  Raster number sample: " << number_sample() << "\n"
      << "  Underlying raster image: \n"
      << *this << "\n";
    throw e;
  }
  for(int i = 0; i < A.rows(); ++i)
    for(int j = 0; j < A.cols(); ++j)
      data_(i + Lstart, j + Sstart) = A(i, j);
}

void MemoryRasterImageFloat::write(int Lstart, int Sstart,
                                   const blitz::Array<double, 2>& A)
{
  if(Lstart < 0 || A.rows() > number_line() - Lstart || Sstart < 0 ||
     A.cols() > number_sample() - Sstart) {
    Exception e;
    e << "Data out of range in MemoryRasterImageFloat::read_double\n"
      << "  Lstart: " << Lstart << "\n"
      << "  Sstart: " << Sstart << "\n"
      << "  Nline:  " << A.rows() << "\n"
      << "  Nsamp:  " << A.cols() << "\n"
      << "  Raster number line: " << number_line() << "\n"
      << "  Raster number sample: " << number_sample() << "\n"
      << "  Underlying raster image: \n"
      << *this << "\n";
    throw e;
  }
  for(int i = 0; i < A.rows(); ++i)
    for(int j = 0; j < A.cols(); ++j)
      data_(i + Lstart, j + Sstart) = A(i, j);
}
