#include "ray_caster_resampler.h"
#include "geocal_serialize_support.h"
#include "geocal_thread_pool.h"
#include <algorithm>
using namespace GeoCal;

#ifdef GEOCAL_HAVE_BOOST_SERIALIZATION
template<class Archive>
void RayCasterResampler::serialize(Archive& ar,
                                   const unsigned int UNUSED(version))
{
  GEOCAL_GENERIC_BASE(RayCasterResampler);
  ar& GEOCAL_NVP_(ray_caster) & GEOCAL_NVP_(mi);
}

GEOCAL_IMPLEMENT(RayCasterResampler);
#endif

//-----------------------------------------------------------------------
/// Constructor.
//-----------------------------------------------------------------------

RayCasterResampler::RayCasterResampler(
    const std::shared_ptr<RayCaster>& Ray_caster,
    const std::shared_ptr<MapInfo>& Map_info)
  : ray_caster_(Ray_caster), mi_(Map_info)
{
}

//-----------------------------------------------------------------------
/// Do ray cast step.
///
/// We fill in Res, which should be number_line x number_sample x
/// nsub_line x nsub_sample x nintegration_step. This gets filled with
/// the image line/sample in the map_info that each pixel goes. We
/// only fill in the portion covered by our ray_caster().
///
/// The Res will often be a mmap array created in python (to handle
/// large images).
///
/// Number_task > 1 (or -1, 4 x ThreadPool::number_thread()) casts the
/// positions in that many parts in the ThreadPool, if the ray caster
/// can be split (RayCaster::subset) and what it uses is thread safe
/// (RayCaster::subset_thread_safety, and the MapInfo); otherwise it
/// steps through ray_caster() in this thread. The parts start their
/// own intersection guesses, so the result can differ from a serial
/// cast by a map pixel where a ray lands near a pixel edge. With parts,
/// ray_caster() itself isn't stepped. The default, 1, is serial.
///
/// This is a clumsy function, but this should be looked at as a low
/// level step used by the python wrapper.
///
/// Note the argument Res being passed as an Array rather than a
/// reference is actually correct. Normally we pass things in that
/// shouldn't change from python. In this case, we really do want to
/// change. But we don't want a nonconst version of Array& in SWIG
/// because this is almost always an error (just in this case it isn't).
//-----------------------------------------------------------------------

void RayCasterResampler::ray_cast_step(blitz::Array<int, 6> Res,
                                       int Number_task)
{
  if(ray_caster_->start_position() + ray_caster_->number_position() >
     Res.extent(0))
    throw Exception("Res isn't large enough to hold results");
  if(ray_caster_->shape(1) != Res.extent(1) ||
     ray_caster_->shape(2) != Res.extent(2) ||
     ray_caster_->shape(3) != Res.extent(3) ||
     ray_caster_->shape(4) != Res.extent(4) || Res.extent(5) != 2)
    throw Exception("Res isn't the size needed by ray_cast_step");
  const int step = std::max(ray_caster_->position_step(), 1);
  const int nunit = ray_caster_->number_position() / step;
  int ntask =
      (Number_task >= 0 ? std::max(Number_task, 1)
                        : 4 * ThreadPool::thread_pool().number_thread());
  // In parts only if the caster can make them, and what the parts use
  // (the caster's own objects, mi_) is thread safe. Otherwise step
  // through ray_caster_ itself, as before.
  if(ntask > 1 && nunit > 1 && ThreadPool::thread_pool().number_thread() > 1 &&
     !ThreadPool::run_serially() &&
     ray_caster_->subset(ray_caster_->start_position(), step)) {
    if(ray_caster_->subset_thread_safety() != ThreadSafety::THREAD_SAFE ||
       mi_->thread_safety() != ThreadSafety::THREAD_SAFE) {
      ThreadPool::count_serial_run();
      ntask = 1;
    }
  } else
    ntask = 1;
  if(ntask == 1) {
    cast(*ray_caster_, Res);
    return;
  }
  // Each task casts its own positions into its own rows of Res.
  parallel_row_blocks(nunit, ntask, [&](int, int ustart, int uend) {
    std::shared_ptr<RayCaster> rc = ray_caster_->subset(
        ray_caster_->start_position() + ustart * step, (uend - ustart) * step);
    cast(*rc, Res);
  });
}

//-----------------------------------------------------------------------
/// Step Rc through its positions, filling in its rows of Res.
//-----------------------------------------------------------------------

void RayCasterResampler::cast(RayCaster& Rc, blitz::Array<int, 6>& Res) const
{
  std::array<double, 3> pv{};
  while(!Rc.last_position()) {
    blitz::Array<double, 6> t = Rc.next_position();
    for(int i = 0; i < t.shape()[0]; ++i)
      for(int j = 0; j < t.shape()[1]; ++j)
        for(int k1 = 0; k1 < t.shape()[2]; ++k1)
          for(int k2 = 0; k2 < t.shape()[3]; ++k2)
            for(int k3 = 0; k3 < t.shape()[4]; ++k3) {
              pv[0] = t(i, j, k1, k2, k3, 0);
              pv[1] = t(i, j, k1, k2, k3, 1);
              pv[2] = t(i, j, k1, k2, k3, 2);
              std::shared_ptr<CartesianFixed> p =
                  Rc.cartesian_fixed()->create(pv);
              ImageCoordinate ic;
              mi_->coordinate(*p, ic.sample, ic.line);
              Res(i + Rc.current_position(), j, k1, k2, k3, 0) =
                  static_cast<int>(round(ic.line));
              Res(i + Rc.current_position(), j, k1, k2, k3, 1) =
                  static_cast<int>(round(ic.sample));
            }
  }
}

//-----------------------------------------------------------------------
/// Final step, taking all the ray caster results and resampling data.
/// We have the final output in Rad_res, which should be the size from
/// the map_info(). We also need a scratch variable for holding the
/// count. We don't actually generate a RasterImage, since there might
/// be a type change (e.g., int32 for Rad_res and output int16).
///
/// Rad_res and Scratch_count should be initialized to zero, we don't
/// do that in this function.
///
/// This is a clumsy function, but this should be looked at as a low
/// level step used by the python wrapper.
//-----------------------------------------------------------------------

void RayCasterResampler::final_rad_step(const RasterImage& Input_img,
                                        blitz::Array<int, 6> Ray_cast_res,
                                        blitz::Array<int, 2> Rad_res,
                                        blitz::Array<int, 2> Scratch_count)
{
  if(Rad_res.rows() != mi_->number_y_pixel() ||
     Rad_res.cols() != mi_->number_x_pixel() ||
     Scratch_count.rows() != mi_->number_y_pixel() ||
     Scratch_count.cols() != mi_->number_x_pixel())
    throw Exception("Rad_res or Scratch_count is the wrong size");
  // Index j of Ray_cast_res is sample start_sample() + j of the image.
  const int sstart = ray_caster_->start_sample();
  for(int i = 0; i < Ray_cast_res.extent(0); ++i)
    for(int j = 0; j < Ray_cast_res.extent(1); ++j)
      for(int k1 = 0; k1 < Ray_cast_res.extent(2); ++k1)
        for(int k2 = 0; k2 < Ray_cast_res.extent(3); ++k2)
          for(int k3 = 0; k3 < Ray_cast_res.extent(4); ++k3) {
            int ln = Ray_cast_res(i, j, k1, k2, k3, 0);
            int smp = Ray_cast_res(i, j, k1, k2, k3, 1);
            if(ln >= 0 && ln < Rad_res.rows() && smp >= 0 &&
               smp < Rad_res.cols()) {
              range_check(i, 0, Input_img.number_line());
              range_check(sstart + j, 0, Input_img.number_sample());
              Rad_res(ln, smp) += Input_img.unchecked_read(i, sstart + j);
              Scratch_count(ln, smp) += 1;
            }
          }
  for(int i = 0; i < Rad_res.rows(); ++i)
    for(int j = 0; j < Rad_res.cols(); ++j)
      if(Scratch_count(i, j) > 0)
        Rad_res(i, j) /= Scratch_count(i, j);
}

//-----------------------------------------------------------------------
/// Double version of final_rad_step.
//-----------------------------------------------------------------------

void RayCasterResampler::final_rad_step_double(
    const RasterImage& Input_img, blitz::Array<int, 6> Ray_cast_res,
    blitz::Array<double, 2> Rad_res, blitz::Array<int, 2> Scratch_count)
{
  if(Rad_res.rows() != mi_->number_y_pixel() ||
     Rad_res.cols() != mi_->number_x_pixel() ||
     Scratch_count.rows() != mi_->number_y_pixel() ||
     Scratch_count.cols() != mi_->number_x_pixel())
    throw Exception("Rad_res or Scratch_count is the wrong size");
  // Index j of Ray_cast_res is sample start_sample() + j of the image.
  const int sstart = ray_caster_->start_sample();
  for(int i = 0; i < Ray_cast_res.extent(0); ++i)
    for(int j = 0; j < Ray_cast_res.extent(1); ++j)
      for(int k1 = 0; k1 < Ray_cast_res.extent(2); ++k1)
        for(int k2 = 0; k2 < Ray_cast_res.extent(3); ++k2)
          for(int k3 = 0; k3 < Ray_cast_res.extent(4); ++k3) {
            int ln = Ray_cast_res(i, j, k1, k2, k3, 0);
            int smp = Ray_cast_res(i, j, k1, k2, k3, 1);
            if(ln >= 0 && ln < Rad_res.rows() && smp >= 0 &&
               smp < Rad_res.cols()) {
              range_check(i, 0, Input_img.number_line());
              range_check(sstart + j, 0, Input_img.number_sample());
              Rad_res(ln, smp) +=
                  Input_img.unchecked_read_double(i, sstart + j);
              Scratch_count(ln, smp) += 1;
            }
          }
  for(int i = 0; i < Rad_res.rows(); ++i)
    for(int j = 0; j < Rad_res.cols(); ++j)
      if(Scratch_count(i, j) > 0)
        Rad_res(i, j) /= Scratch_count(i, j);
}
