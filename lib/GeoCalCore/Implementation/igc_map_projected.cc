#include "igc_map_projected.h"
#include "memory_raster_image_float.h"
#include <memory>
#include "raster_averaged.h"
#include "memory_raster_image.h"
#include "memory_multi_band.h"
#include "ostream_pad.h"
#include "geocal_serialize_support.h"
#include "geocal_thread_pool.h"
#include <array>
#include <vector>

using namespace GeoCal;
using namespace blitz;

#ifdef GEOCAL_HAVE_BOOST_SERIALIZATION
template<class Archive>
void IgcMapProjectedBase::save(
    [[maybe_unused]] Archive& ar,
    [[maybe_unused]] const unsigned int version) const
{
  // Nothing more to do
}

template<class Archive>
void IgcMapProjectedBase::load([[maybe_unused]] Archive& ar,
                               [[maybe_unused]] const unsigned int version)
{
  // Observers aren't saved: observe the connection again. igc_ was
  // saved made from it as it is now.
  note_source();
  igc_original_->add_observer(*this);
}

template<class Archive>
void IgcMapProjectedBase::serialize(Archive& ar, const unsigned int version)
{
  GEOCAL_GENERIC_BASE(IgcMapProjectedBase);
  ar& GEOCAL_NVP_(igc_original) & GEOCAL_NVP_(igc) & GEOCAL_NVP_(avg_factor) &
      GEOCAL_NVP_(grid_spacing) & GEOCAL_NVP_(fill_value) & GEOCAL_NVP(mi) &
      GEOCAL_NVP_(read_into_memory);
  GEOCAL_SPLIT_SAVE_LOAD(ar, version);
}

template<class Archive>
void IgcMapProjected::serialize(Archive& ar,
                                [[maybe_unused]] const unsigned int version)
{
  ar& GEOCAL_BASE_OBJECT_NVP(CalcRaster) &
      GEOCAL_BASE_OBJECT_NVP(IgcMapProjectedBase);
}

template<class Archive>
void IgcMapProjectedMultiBand::serialize(
    Archive& ar, [[maybe_unused]] const unsigned int version)
{
  ar& GEOCAL_BASE_OBJECT_NVP(CalcRasterMultiBand) &
      GEOCAL_BASE_OBJECT_NVP(IgcMapProjectedBase);
}

GEOCAL_IMPLEMENT(IgcMapProjectedBase);
GEOCAL_IMPLEMENT(IgcMapProjected);
GEOCAL_IMPLEMENT(IgcMapProjectedMultiBand);
#endif

//-----------------------------------------------------------------------
/// Constructor.
//-----------------------------------------------------------------------

IgcMapProjectedBase::IgcMapProjectedBase(
    const MapInfo& Mi, const std::shared_ptr<ImageGroundConnection>& Igc,
    int Grid_spacing, int Avg_fact, bool Read_into_memory, double Fill_value)
  : igc_original_(Igc), avg_factor_(Avg_fact), grid_spacing_(Grid_spacing),
    fill_value_(Fill_value), mi(Mi), read_into_memory_(Read_into_memory)
{
  range_min_check(grid_spacing_, 1);
  if(avg_factor_ < 0)
    avg_factor_ = static_cast<int>(
        floor(Mi.resolution_meter() /
              Igc->resolution_meter(ImageCoordinate(
                  Igc->number_line() / 2.0, Igc->number_sample() / 2.0))));
  make_igc();
  igc_original_->add_observer(*this);
}

//-----------------------------------------------------------------------
/// Make igc_ from igc_original_: averaged, an in memory copy, or
/// igc_original_ itself.
//-----------------------------------------------------------------------

void IgcMapProjectedBase::make_igc()
{
  const std::shared_ptr<ImageGroundConnection>& Igc = igc_original_;
  if(avg_factor_ > 1)
    igc_ = std::make_shared<AveragedImageGroundConnection>(
        Igc, avg_factor_, avg_factor_, read_into_memory_);
  else {
    if(read_into_memory_) {
      igc_ = std::make_shared<ImageGroundConnectionCopy>(Igc);
      if(Igc->image())
        igc_->image(memory_raster_image_copy(*Igc->image()));
      if(Igc->image_multi_band())
        igc_->image_multi_band(std::shared_ptr<RasterImageMultiBand>(
            new MemoryMultiBand(*Igc->image_multi_band())));
    } else
      igc_ = Igc;
  }
  note_source();
}

//-----------------------------------------------------------------------
/// Note what of igc_original_ igc_ is made from.
//-----------------------------------------------------------------------

void IgcMapProjectedBase::note_source()
{
  // Using igc_original_ itself, there is nothing to make again (and
  // holding these would keep a replaced DEM or image alive)
  if(igc_ == igc_original_) {
    src_dem_.reset();
    src_image_.reset();
    src_image_mb_.reset();
    src_image_mask_.reset();
    src_ground_mask_.reset();
    return;
  }
  src_dem_ = igc_original_->dem_ptr();
  src_image_ = igc_original_->image();
  src_image_mb_ = igc_original_->image_multi_band();
  src_image_mask_ = igc_original_->image_mask();
  src_ground_mask_ = igc_original_->ground_mask();
}

//-----------------------------------------------------------------------
/// The connection changed: make our copy of it again if its DEM, image
/// or masks were replaced, and drop the calculated data. Needs
/// exclusive use (as the change of the connection does).
//-----------------------------------------------------------------------

void IgcMapProjectedBase::notify_update(
    [[maybe_unused]] const ImageGroundConnection& Observed_object)
{
  if(igc_ != igc_original_ &&
     (src_dem_ != igc_original_->dem_ptr() ||
      src_image_ != igc_original_->image() ||
      src_image_mb_ != igc_original_->image_multi_band() ||
      src_image_mask_ != igc_original_->image_mask() ||
      src_ground_mask_ != igc_original_->ground_mask()))
    make_igc();
  clear_calc_cache();
}

//-----------------------------------------------------------------------
/// This sets up Ic_line and Ic_sample (grid_spacing x grid_spacing,
/// reindexed here) to interpolate. This will cover the given start line
/// and start sample.
///
/// This might fail, if the underlying ImageGroundConnection can't
/// convert the needed points to image_coordinate. If so, we return
/// false. Otherwise we return true.
//-----------------------------------------------------------------------

bool IgcMapProjectedBase::interpolate_ic(
    int Start_line, int Start_sample, blitz::Array<double, 2>& Ic_line,
    blitz::Array<double, 2>& Ic_sample) const
{
  int sl = Start_line - (Start_line % grid_spacing_);
  int ss = Start_sample - (Start_sample % grid_spacing_);
  int el = std::min(sl + grid_spacing_ - 1, mi.number_y_pixel() - 1);
  int es = std::min(ss + grid_spacing_ - 1, mi.number_x_pixel() - 1);
  Ic_line.reindexSelf(TinyVector<int, 2>(sl, ss));
  Ic_sample.reindexSelf(TinyVector<int, 2>(sl, ss));
  std::array<std::array<double, 2>, 2> line{};
  std::array<std::array<double, 2>, 2> sample{};
  std::shared_ptr<GroundCoordinate> gc;
  gc = mi.ground_coordinate(ss, sl, igc_->dem());
  ImageCoordinate ic;
  bool status;
  igc_->image_coordinate_with_status(*gc, ic, status);
  if(!status)
    return false;
  line[0][0] = ic.line;
  sample[0][0] = ic.sample;
  gc = mi.ground_coordinate(es, sl, igc_->dem());
  igc_->image_coordinate_with_status(*gc, ic, status);
  if(!status)
    return false;
  line[0][1] = ic.line;
  sample[0][1] = ic.sample;
  gc = mi.ground_coordinate(ss, el, igc_->dem());
  igc_->image_coordinate_with_status(*gc, ic, status);
  if(!status)
    return false;
  line[1][0] = ic.line;
  sample[1][0] = ic.sample;
  gc = mi.ground_coordinate(es, el, igc_->dem());
  igc_->image_coordinate_with_status(*gc, ic, status);
  if(!status)
    return false;
  line[1][1] = ic.line;
  sample[1][1] = ic.sample;
  int nline = el - sl + 1;
  int nsamp = es - ss + 1;
  for(int i = 0; i < nline; ++i)
    for(int j = 0; j < nsamp; ++j) {
      double lfrac = (nline > 1 ? i / (nline - 1.0) : 0.0);
      double sfrac = (nsamp > 1 ? j / (nsamp - 1.0) : 0.0);
      Ic_line(sl + i, ss + j) =
          (1.0 - lfrac - sfrac + lfrac * sfrac) * line[0][0] +
          (sfrac - lfrac * sfrac) * line[0][1] +
          (lfrac - lfrac * sfrac) * line[1][0] + (lfrac * sfrac) * line[1][1];
      Ic_sample(sl + i, ss + j) =
          (1.0 - lfrac - sfrac + lfrac * sfrac) * sample[0][0] +
          (sfrac - lfrac * sfrac) * sample[0][1] +
          (lfrac - lfrac * sfrac) * sample[1][0] +
          (lfrac * sfrac) * sample[1][1];
    }
  return true;
}

//-----------------------------------------------------------------------
/// Constructor. We average the data either by the factor given as
/// Avg_fact, or by ratio of the Mapinfo resolution and the Igc
/// resolution.
///
/// You can optionally pass a grid spacing to use. We calculate
/// image coordinates in the input exactly at the grid spacing, and
/// interpolate in betweeen. This is much faster than calculating
/// every point, and if the grid spacing is small compared to the Dem
/// and any nonlinearities then it gives results very close to the
/// full calculation.
//-----------------------------------------------------------------------

IgcMapProjected::IgcMapProjected(
    const MapInfo& Mi, const std::shared_ptr<ImageGroundConnection>& Igc,
    int Grid_spacing, int Avg_fact, bool Read_into_memory, int Number_tile_line,
    int Number_tile_sample, double Fill_value)
  : CalcRaster(Mi), IgcMapProjectedBase(Mi, Igc, Grid_spacing, Avg_fact,
                                        Read_into_memory, Fill_value)
{
  if(!Igc->image())
    throw Exception("No Image found in IgcMapProjected. Did you mean to use "
                    "IgcMapProjectedMultiBand?");
  if(Number_tile_line < 0)
    number_tile_line_ = number_line();
  else
    number_tile_line_ = Number_tile_line;
  if(Number_tile_sample < 0)
    number_tile_sample_ = number_sample();
  else
    number_tile_sample_ = Number_tile_sample;
}

//-----------------------------------------------------------------------
/// Constructor. We average the data either by the factor given as
/// Avg_fact, or by ratio of the Mapinfo resolution and the Igc
/// resolution.
///
/// You can optionally pass a grid spacing to use. We calculate
/// image coordinates in the input exactly at the grid spacing, and
/// interpolate in betweeen. This is much faster than calculating
/// every point, and if the grid spacing is small compared to the Dem
/// and any nonlinearities then it gives results very close to the
/// full calculation.
//-----------------------------------------------------------------------

IgcMapProjectedMultiBand::IgcMapProjectedMultiBand(
    const MapInfo& Mi, const std::shared_ptr<ImageGroundConnection>& Igc,
    int Grid_spacing, int Avg_fact, bool Read_into_memory, int Number_tile_line,
    int Number_tile_sample, double Fill_value)
  : IgcMapProjectedBase(Mi, Igc, Grid_spacing, Avg_fact, Read_into_memory,
                        Fill_value)
{
  if(!Igc->image_multi_band())
    throw Exception("No mult-band image found in IgcMapProjectedMultiBand. Did "
                    "you mean to use IgcMapProjected?");
  int ntl = Number_tile_line;
  int nts = Number_tile_sample;
  if(Number_tile_line < 0)
    ntl = Mi.number_y_pixel();
  if(Number_tile_sample < 0)
    nts = Mi.number_x_pixel();
  initialize(Mi, Igc->number_band(), ntl, nts);
}

// See base class for description
void IgcMapProjected::print(std::ostream& Os) const
{
  OstreamPad opad(Os, "    ");
  Os << "IgcMapProjected:\n"
     << "  Avg_factor:   " << avg_factor() << "\n"
     << "  Grid spacing: " << grid_spacing() << "\n"
     << "  Fill value:   " << fill_value() << "\n"
     << "  Map info:\n";
  opad << map_info() << "\n";
  opad.strict_sync();
  Os << "  Image ground connection:\n";
  opad << *igc_ << "\n";
  opad.strict_sync();
}

// See base class for description
void IgcMapProjectedMultiBand::print(std::ostream& Os) const
{
  OstreamPad opad(Os, "    ");
  Os << "IgcMapProjectedMultiBand:\n"
     << "  Avg_factor:   " << avg_factor() << "\n"
     << "  Grid spacing: " << grid_spacing() << "\n"
     << "  Fill value:   " << fill_value() << "\n"
     << "  Map info:\n";
  opad << raster_image(0).map_info() << "\n";
  opad.strict_sync();
  Os << "  Image ground connection:\n";
  opad << *igc_ << "\n";
  opad.strict_sync();
}

// See base class for description
void IgcMapProjected::calc(int Lstart, int Sstart,
                           blitz::Array<double, 2>& Res) const
{
  calc_region(Res, Lstart, Sstart);
}

//-----------------------------------------------------------------------
/// Calculate the map projected data for the area starting at Lstart,
/// Sstart, the size of Res, into Res. This changes nothing in this
/// object, so threads can call it at once for different areas.
//-----------------------------------------------------------------------

void IgcMapProjected::calc_region(blitz::Array<double, 2>& Res, int Lstart,
                                  int Sstart) const
{
  if(grid_spacing_ == 1)
    calc_no_grid(Res, Lstart, Sstart);
  else
    calc_grid(Res, Lstart, Sstart);
}

//-----------------------------------------------------------------------
/// Calculate the given area, like read_double, but split into blocks of
/// rows that are calculated in parallel with the ThreadPool. The result
/// is written to the returned array rather than the cached tiles, so
/// reading this object the normal way (read_double, read) still uses
/// one thread.
///
/// This runs serially, in this thread, unless the
/// ImageGroundConnection (with everything it holds: Dem, image, masks,
/// orbit, camera, ...) and the MapInfo are all thread safe (see
/// GenericObject::thread_safety; ThreadPool::serial_run_count counts
/// the calls that ran serially). A python subclass is never thread
/// safe. With Avg_fact > 1, the ImageGroundConnection is an
/// AveragedImageGroundConnection, which isn't marked yet, so that runs
/// serially too. The result is the same either way.
///
/// Number_task is the number of blocks; the default (-1) is 4 per
/// ThreadPool thread. Don't change the ImageGroundConnection or the
/// objects it holds while this runs.
//-----------------------------------------------------------------------

blitz::Array<double, 2>
IgcMapProjected::read_double_parallel(int Lstart, int Sstart, int Number_line,
                                      int Number_sample, int Number_task) const
{
  RasterImage::check_read_size(Number_line, Number_sample);
  range_check(Lstart, 0, number_line() - Number_line + 1);
  range_check(Sstart, 0, number_sample() - Number_sample + 1);
  Array<double, 2> res(Number_line, Number_sample);
  if(Number_line == 0 || Number_sample == 0)
    return res;
  int ntask =
      (Number_task >= 0 ? std::max(Number_task, 1)
                        : 4 * ThreadPool::thread_pool().number_thread());
  // The tasks use igc_ (and through it the Dem, the image, the masks and
  // the rest of what it holds) and mi, through const functions only.
  // The other members they read (grid_spacing_, fill_value_) are plain
  // values. Each task writes its own rows of res.
  //
  // The work is split in whole rows of grid cells, so a cell's corners
  // (the image_coordinate calls, the expensive part) are computed by one
  // task only, as in the serial read. With grid_spacing_ 1 a unit is a line.
  int lend = Lstart + Number_line;
  int gfirst = Lstart / grid_spacing_;
  int nunit = (lend - 1) / grid_spacing_ - gfirst + 1;
  parallel_row_blocks_if_safe(
      {igc_.get(), &mi}, nunit, ntask, [&](int, int ustart, int uend) {
        int l0 = std::max(Lstart, (gfirst + ustart) * grid_spacing_);
        int l1 = std::min(lend, (gfirst + uend) * grid_spacing_);
        Array<double, 2> sub =
            res(Range(l0 - Lstart, l1 - Lstart - 1), Range::all());
        calc_region(sub, l0, Sstart);
      });
  return res;
}

// See base class for description
void IgcMapProjectedMultiBand::calc(int Lstart, int Sstart,
                                    blitz::Array<double, 3>& Res) const
{
  if(grid_spacing_ == 1)
    calc_no_grid(Res, Lstart, Sstart);
  else
    calc_grid(Res, Lstart, Sstart);
}

//-----------------------------------------------------------------------
/// Calculation of map projected data when we don't do any grid
/// interpolation.
//-----------------------------------------------------------------------

void IgcMapProjected::calc_no_grid(blitz::Array<double, 2>& Res, int Lstart,
                                   int Sstart) const
{
  // Each once per call, not per pixel: the accessors return shared_ptr
  // by value, and an atomic count per pixel on objects every thread
  // shares took most of the threads' speed up.
  const std::shared_ptr<GroundMask> gmask_p = igc_->ground_mask();
  const std::shared_ptr<ImageMask> imask_p = igc_->image_mask();
  const std::shared_ptr<RasterImage> image_p = igc_->image();
  if(!gmask_p || !imask_p || !image_p)
    throw Exception("IgcMapProjected: the image ground connection has no "
                    "image (or no mask)");
  const GroundMask& gmask = *gmask_p;
  const ImageMask& imask = *imask_p;
  const RasterImage& image = *image_p;
  // The image's reads for this call, in this thread (RasterImage::Reader:
  // a tiled image finds the thread's tiles once, not per read).
  const std::unique_ptr<RasterImage::Reader> rd = image.reader();
  // The image size, once (number_line copies the image's shared_ptr).
  const int img_nline = igc_->number_line();
  const int img_nsamp = igc_->number_sample();

  ImageCoordinate ic;
  bool status;
  for(int i = 0; i < Res.rows(); ++i)
    for(int j = 0; j < Res.cols(); ++j) {
      std::shared_ptr<GroundCoordinate> gc =
          mi.ground_coordinate(Sstart + j, Lstart + i, igc_->dem());
      if(gmask.mask(*gc))
        Res(i, j) = fill_value_;
      else {
        igc_->image_coordinate_with_status(*gc, ic, status);
        if(!status ||
           !pixel_area_contains(ic.line, ic.sample, img_nline, img_nsamp) ||
           imask.mask_ic(ic))
          Res(i, j) = fill_value_; // Data outside of image, so fill_value.
        else
          Res(i, j) =
              rd->unchecked_interpolate(clamp_to_centres(ic.line, img_nline),
                                        clamp_to_centres(ic.sample, img_nsamp));
      }
    }
}

//-----------------------------------------------------------------------
/// Calculation of map projected Res when we don't do any grid
/// interpolation.
//-----------------------------------------------------------------------

void IgcMapProjectedMultiBand::calc_no_grid(blitz::Array<double, 3>& Res,
                                            int Lstart, int Sstart) const
{
  // Each once per call, not per pixel: the accessors return shared_ptr
  // by value, and an atomic count per pixel on objects every thread
  // shares took most of the threads' speed up.
  const std::shared_ptr<GroundMask> gmask_p = igc_->ground_mask();
  const std::shared_ptr<ImageMask> imask_p = igc_->image_mask();
  const std::shared_ptr<RasterImageMultiBand> image_mb_p =
      igc_->image_multi_band();
  if(!gmask_p || !imask_p || !image_mb_p)
    throw Exception("IgcMapProjectedMultiBand: the image ground connection "
                    "has no image (or no mask)");
  const GroundMask& gmask = *gmask_p;
  const ImageMask& imask = *imask_p;
  const RasterImageMultiBand& image_mb = *image_mb_p;
  // Each band's reads for this call, in this thread (RasterImage::Reader).
  std::vector<std::unique_ptr<RasterImage::Reader>> rd;
  rd.reserve(static_cast<std::size_t>(image_mb.number_band()));
  for(int k = 0; k < image_mb.number_band(); ++k)
    rd.push_back(image_mb.raster_image(k).reader());
  // The image size, once (number_line copies the image's shared_ptr).
  const int img_nline = igc_->number_line();
  const int img_nsamp = igc_->number_sample();

  ImageCoordinate ic;
  bool status;
  for(int i = 0; i < Res.cols(); ++i)
    for(int j = 0; j < Res.depth(); ++j) {
      std::shared_ptr<GroundCoordinate> gc =
          mi.ground_coordinate(Sstart + j, Lstart + i, igc_->dem());
      igc_->image_coordinate_with_status(*gc, ic, status);
      if(gmask.mask(*gc))
        Res(Range::all(), i, j) = fill_value_;
      else {
        if(!status ||
           !pixel_area_contains(ic.line, ic.sample, img_nline, img_nsamp) ||
           imask.mask_ic(ic))
          Res(Range::all(), i, j) = fill_value_;
        else
          for(int k = 0; k < Res.rows(); ++k)
            Res(k, i, j) =
                rd[static_cast<std::size_t>(k)]->unchecked_interpolate(
                    clamp_to_centres(ic.line, img_nline),
                    clamp_to_centres(ic.sample, img_nsamp));
      }
    }
}

//-----------------------------------------------------------------------
/// Calculation when we do have grid interpolation.
//-----------------------------------------------------------------------

void IgcMapProjected::calc_grid(blitz::Array<double, 2>& Res, int Lstart,
                                int Sstart) const
{
  // Each once per call, not per pixel: the accessors return shared_ptr
  // by value, and an atomic count per pixel on objects every thread
  // shares took most of the threads' speed up.
  const std::shared_ptr<GroundMask> gmask_p = igc_->ground_mask();
  const std::shared_ptr<ImageMask> imask_p = igc_->image_mask();
  const std::shared_ptr<RasterImage> image_p = igc_->image();
  if(!gmask_p || !imask_p || !image_p)
    throw Exception("IgcMapProjected: the image ground connection has no "
                    "image (or no mask)");
  const GroundMask& gmask = *gmask_p;
  const ImageMask& imask = *imask_p;
  const RasterImage& image = *image_p;
  // The image's reads for this call, in this thread (RasterImage::Reader:
  // a tiled image finds the thread's tiles once, not per read).
  const std::unique_ptr<RasterImage::Reader> rd = image.reader();
  // The image size, once (number_line copies the image's shared_ptr).
  const int img_nline = igc_->number_line();
  const int img_nsamp = igc_->number_sample();

  Array<double, 2> ic_line(grid_spacing_, grid_spacing_);
  Array<double, 2> ic_sample(grid_spacing_, grid_spacing_);
  for(int i = -(Lstart % grid_spacing_); i < Res.rows(); i += grid_spacing_)
    for(int j = -(Sstart % grid_spacing_); j < Res.cols(); j += grid_spacing_) {
      if(interpolate_ic(Lstart + i, Sstart + j, ic_line, ic_sample)) {
        for(int ii = std::max(i, 0);
            ii < std::min(i + grid_spacing_, Res.rows()); ++ii)
          for(int jj = std::max(j, 0);
              jj < std::min(j + grid_spacing_, Res.cols()); ++jj) {
            std::shared_ptr<GroundCoordinate> gc =
                mi.ground_coordinate(Sstart + jj, Lstart + ii, igc_->dem());
            if(gmask.mask(*gc)) {
              Res(ii, jj) = fill_value_;
            } else {
              double ln = ic_line(ii + Lstart, jj + Sstart);
              double smp = ic_sample(ii + Lstart, jj + Sstart);
              if(!pixel_area_contains(ln, smp, img_nline, img_nsamp) ||
                 imask.mask_ic(ImageCoordinate(ln, smp)))
                Res(ii, jj) = fill_value_;
              else
                Res(ii, jj) =
                    rd->unchecked_interpolate(clamp_to_centres(ln, img_nline),
                                              clamp_to_centres(smp, img_nsamp));
            }
          }
      } else {
        // Might not be able to interpolate, because one of the
        // corners fails (e.g., we are near the edge of the IPI). Fall
        // back to trying to do every pixel.
        ImageCoordinate ic;
        bool status;
        for(int ii = std::max(i, 0);
            ii < std::min(i + grid_spacing_, Res.rows()); ++ii)
          for(int jj = std::max(j, 0);
              jj < std::min(j + grid_spacing_, Res.cols()); ++jj) {
            std::shared_ptr<GroundCoordinate> gc =
                mi.ground_coordinate(Sstart + jj, Lstart + ii, igc_->dem());
            igc_->image_coordinate_with_status(*gc, ic, status);
            if(gmask.mask(*gc)) {
              Res(ii, jj) = fill_value_;
            } else {
              if(!status ||
                 !pixel_area_contains(ic.line, ic.sample, img_nline,
                                      img_nsamp) ||
                 imask.mask_ic(ic))
                Res(ii, jj) = fill_value_;
              else
                Res(ii, jj) = rd->unchecked_interpolate(
                    clamp_to_centres(ic.line, img_nline),
                    clamp_to_centres(ic.sample, img_nsamp));
            }
          }
      }
    }
}
//-----------------------------------------------------------------------
/// Calculation when we do have grid interpolation.
//-----------------------------------------------------------------------

void IgcMapProjectedMultiBand::calc_grid(blitz::Array<double, 3>& Res,
                                         int Lstart, int Sstart) const
{
  // Each once per call, not per pixel: the accessors return shared_ptr
  // by value, and an atomic count per pixel on objects every thread
  // shares took most of the threads' speed up.
  const std::shared_ptr<GroundMask> gmask_p = igc_->ground_mask();
  const std::shared_ptr<ImageMask> imask_p = igc_->image_mask();
  const std::shared_ptr<RasterImageMultiBand> image_mb_p =
      igc_->image_multi_band();
  if(!gmask_p || !imask_p || !image_mb_p)
    throw Exception("IgcMapProjectedMultiBand: the image ground connection "
                    "has no image (or no mask)");
  const GroundMask& gmask = *gmask_p;
  const ImageMask& imask = *imask_p;
  const RasterImageMultiBand& image_mb = *image_mb_p;
  // Each band's reads for this call, in this thread (RasterImage::Reader).
  std::vector<std::unique_ptr<RasterImage::Reader>> rd;
  rd.reserve(static_cast<std::size_t>(image_mb.number_band()));
  for(int k = 0; k < image_mb.number_band(); ++k)
    rd.push_back(image_mb.raster_image(k).reader());
  // The image size, once (number_line copies the image's shared_ptr).
  const int img_nline = igc_->number_line();
  const int img_nsamp = igc_->number_sample();

  Array<double, 2> ic_line(grid_spacing_, grid_spacing_);
  Array<double, 2> ic_sample(grid_spacing_, grid_spacing_);
  for(int i = -(Lstart % grid_spacing_); i < Res.cols(); i += grid_spacing_)
    for(int j = -(Sstart % grid_spacing_); j < Res.depth();
        j += grid_spacing_) {
      if(interpolate_ic(Lstart + i, Sstart + j, ic_line, ic_sample)) {
        for(int ii = std::max(i, 0);
            ii < std::min(i + grid_spacing_, Res.cols()); ++ii)
          for(int jj = std::max(j, 0);
              jj < std::min(j + grid_spacing_, Res.depth()); ++jj) {
            std::shared_ptr<GroundCoordinate> gc =
                mi.ground_coordinate(Sstart + jj, Lstart + ii, igc_->dem());
            if(gmask.mask(*gc)) {
              Res(Range::all(), ii, jj) = fill_value_;
            } else {
              double ln = ic_line(ii + Lstart, jj + Sstart);
              double smp = ic_sample(ii + Lstart, jj + Sstart);
              if(!pixel_area_contains(ln, smp, img_nline, img_nsamp) ||
                 imask.mask_ic(ImageCoordinate(ln, smp)))
                Res(Range::all(), ii, jj) = fill_value_;
              else
                for(int k = 0; k < Res.rows(); ++k)
                  Res(k, ii, jj) =
                      rd[static_cast<std::size_t>(k)]->unchecked_interpolate(
                          clamp_to_centres(ln, img_nline),
                          clamp_to_centres(smp, img_nsamp));
            }
          }
      } else {
        // Might not be able to interpolate, because one of the
        // corners fails (e.g., we are
        // near the edge of the IPI). Fall back to trying to do every
        // pixel.
        ImageCoordinate ic;
        bool status;
        for(int ii = std::max(i, 0);
            ii < std::min(i + grid_spacing_, Res.cols()); ++ii)
          for(int jj = std::max(j, 0);
              jj < std::min(j + grid_spacing_, Res.depth()); ++jj) {
            std::shared_ptr<GroundCoordinate> gc =
                mi.ground_coordinate(Sstart + jj, Lstart + ii, igc_->dem());
            igc_->image_coordinate_with_status(*gc, ic, status);
            if(gmask.mask(*gc)) {
              Res(Range::all(), ii, jj) = fill_value_;
            } else {
              if(!status ||
                 !pixel_area_contains(ic.line, ic.sample, img_nline,
                                      img_nsamp) ||
                 imask.mask_ic(ic))
                Res(Range::all(), ii, jj) = fill_value_;
              else
                for(int k = 0; k < Res.rows(); ++k)
                  Res(k, ii, jj) =
                      rd[static_cast<std::size_t>(k)]->unchecked_interpolate(
                          clamp_to_centres(ic.line, img_nline),
                          clamp_to_centres(ic.sample, img_nsamp));
            }
          }
      }
    }
}
