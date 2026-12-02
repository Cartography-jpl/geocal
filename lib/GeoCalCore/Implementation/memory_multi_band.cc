#include "memory_multi_band.h"
#include "memory_raster_image.h"
#include "geocal_serialize_support.h"

using namespace GeoCal;
using namespace blitz;

#ifdef GEOCAL_HAVE_BOOST_SERIALIZATION
// The bands are references into data_, so we save data_ and recreate
// the bands (rather than serializing RasterImageMultiBandVariable).
template<class Archive>
void MemoryMultiBand::save(Archive& ar,
                           [[maybe_unused]] const unsigned int version) const
{
  GEOCAL_GENERIC_BASE(RasterImageMultiBand);
  GEOCAL_BASE(RasterImageMultiBandVariable, RasterImageMultiBand);
  GEOCAL_BASE(MemoryMultiBand, RasterImageMultiBandVariable);
  ar& GEOCAL_NVP_(data) & GEOCAL_NVP_(is_real) & GEOCAL_NVP_(data_double);
}

template<class Archive>
void MemoryMultiBand::load(Archive& ar, const unsigned int version)
{
  GEOCAL_GENERIC_BASE(RasterImageMultiBand);
  GEOCAL_BASE(RasterImageMultiBandVariable, RasterImageMultiBand);
  GEOCAL_BASE(MemoryMultiBand, RasterImageMultiBandVariable);
  ar& GEOCAL_NVP_(data);
  // Version 0 was always int
  if(version > 0)
    ar& GEOCAL_NVP_(is_real) & GEOCAL_NVP_(data_double);
  init_band();
}

GEOCAL_SPLIT_IMPLEMENT(MemoryMultiBand);
#endif

//-----------------------------------------------------------------------
/// Create the bands, which share data_ (blitz counts the references),
/// so a band keeps its data when the MemoryMultiBand is gone (finding
/// 32; this was a plain pointer into data_).
//-----------------------------------------------------------------------

void MemoryMultiBand::init_band()
{
  raster_image_.clear();
  if(is_real_)
    for(int i = 0; i < data_double_.extent(0); ++i)
      raster_image_.push_back(std::make_shared<MemoryRasterImageRef<double>>(
          data_double_(i, blitz::Range::all(), blitz::Range::all())));
  else
    for(int i = 0; i < data_.extent(0); ++i)
      raster_image_.push_back(std::make_shared<MemoryRasterImageRef<int>>(
          data_(i, blitz::Range::all(), blitz::Range::all())));
}

//-----------------------------------------------------------------------
/// Read all of the data from the given RasterImageBand into memory,
/// and provide access to it.
///
/// Note that we require that all the bands have the same number of
/// lines and samples.
//-----------------------------------------------------------------------

MemoryMultiBand::MemoryMultiBand(const RasterImageMultiBand& R)
{
  if(R.number_band() == 0) // Handle degenerate case.
    return;
  int nl = R.raster_image(0).number_line();
  int ns = R.raster_image(0).number_sample();
  for(int i = 1; i < R.number_band(); ++i)
    if(R.raster_image(i).number_line() != nl ||
       R.raster_image(i).number_sample() != ns)
      throw Exception("MemoryMultiBand requires all raster images passed to it "
                      "to have the same number of lines and samples");
  is_real_ = R.copy_needs_double();
  for(int i = 0; i < R.number_band(); ++i)
    if(R.raster_image(i).copy_needs_double())
      is_real_ = true;
  if(is_real_) {
    data_double_.resize(R.number_band(), nl, ns);
    for(int i = 0; i < R.number_band(); ++i)
      data_double_(i, blitz::Range::all(), blitz::Range::all()) =
          R.raster_image(i).read_double(0, 0, nl, ns);
  } else {
    data_.resize(R.number_band(), nl, ns);
    for(int i = 0; i < R.number_band(); ++i)
      R.raster_image(i).read_ptr(0, 0, nl, ns, &data_(i, 0, 0));
  }
  init_band();
}
