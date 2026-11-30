#include "igc_ray_caster.h"
#include "simple_dem.h"
#include "planet_coordinate.h"
#include "geocal_serialize_support.h"
using namespace GeoCal;
using namespace blitz;

#ifdef GEOCAL_HAVE_BOOST_SERIALIZATION
template<class Archive>
void IgcRayCaster::save([[maybe_unused]] Archive& ar,
                        [[maybe_unused]] const unsigned int version) const
{
  // Nothing more to do
}

template<class Archive>
void IgcRayCaster::load([[maybe_unused]] Archive& ar,
                        [[maybe_unused]] const unsigned int version)
{
  resize_cache();
}

template<class Archive>
void IgcRayCaster::serialize(Archive& ar, const unsigned int version)
{
  ar& GEOCAL_BASE_OBJECT_NVP(RayCaster) & GEOCAL_NVP(igc) &
      GEOCAL_NVP_(number_line_framelet) & GEOCAL_NVP_(start_position) &
      GEOCAL_NVP_(npos) & GEOCAL_NVP(ind) & GEOCAL_NVP(nintegration_step) &
      GEOCAL_NVP(nsub_line) & GEOCAL_NVP(nsub_sample) &
      GEOCAL_NVP_(start_sample) & GEOCAL_NVP_(number_sample) &
      GEOCAL_NVP(is_forward) & GEOCAL_NVP_(include_path_distance) &
      GEOCAL_NVP(resolution) & GEOCAL_NVP(max_height);
  GEOCAL_SPLIT_SAVE_LOAD(ar, version);
}

GEOCAL_IMPLEMENT(IgcRayCaster);
#endif

inline double sqr(double x)
{
  return x * x;
}
//-----------------------------------------------------------------------
/// Constructor. You can pass the starting line to use and the number
/// of lines to process, the default is to do the full range covered
/// by the Igc. The resolution is the desired accuracy, we use this
/// both to figure out the number of subpixels to use and the accuracy
/// that we do the intersection with the DEM. The Max_height should be
/// larger than the greatest height we will encounter in the Dem
/// belonging to the Igc.
///
/// We calculate the number of subpixels to use in the line and sample
/// direction from the Resolution argument. This sometimes leaves
/// holes, in particular if we are working with data where the pixel
/// size varies on the ground. You can reset these values after the
/// fact if desired - just set nsub_line and nsub_sample
///
/// Note that in some cases you may want to control the exactly number
/// of subpixels. The easiest way to do this is to just first call
/// this constructor and let it figure out what it thinks the number
/// of subpixels should be, and then manually changing this (e.g.,
/// call number_sub_line and number_sub_sample to set this).
///
/// For larger images, it might be more convenient to pass in start
/// sample and number of samples to process, the default is to do the
/// full camera.
///
/// If you have Include_path_distance set to true, then we return an
/// extra entry in the result array that is the path distance.
///
/// Intersection_resolution, if positive, is the accuracy of the DEM
/// intersection, separately from the Resolution used for the number of
/// subpixels (e.g., a large Resolution to get one subpixel, with an
/// accurate intersection). The default uses Resolution for both.
//-----------------------------------------------------------------------

IgcRayCaster::IgcRayCaster(const std::shared_ptr<ImageGroundConnection>& Igc,
                           int Number_line_framelet, int Start_line,
                           int Number_line, int Number_integration_step,
                           double Resolution, double Max_height,
                           int Start_sample, int Number_sample,
                           bool Include_path_distance,
                           double Intersection_resolution)
  : RayCaster(Igc->cartesian_fixed()), igc(Igc), start_position_(Start_line),
    npos_(Number_line > 0 ? Number_line : Igc->number_line() - Start_line),
    ind(-Number_line_framelet), nintegration_step(Number_integration_step),
    start_sample_(Start_sample),
    number_sample_(Number_sample > 0 ? Number_sample
                                     : Igc->number_sample() - Start_sample),
    number_line_framelet_(Number_line_framelet),
    include_path_distance_(Include_path_distance),
    resolution(Intersection_resolution > 0 ? Intersection_resolution
                                           : Resolution),
    max_height(Max_height)
{
  range_min_check(number_line_framelet_, 1);
  if(!(resolution > 0))
    throw Exception("IgcRayCaster: the resolution needs to be > 0");
  // We only work with integral numbers of framelets. Can perhaps
  // relax this at some point, but for now use this as a constraint
  if(start_position_ % number_line_framelet_ != 0)
    throw Exception(
        "start_position needs to be an even multiple of number_line_framelet");
  if(npos_ % number_line_framelet_ != 0)
    throw Exception(
        "npos needs to be an even multiple of number_line_framelet");
  // Determine if we are using a forward or aftward direction
  std::shared_ptr<Dem> d;
  if(igc->naif_code() == Ecr::EARTH_NAIF_CODE)
    d = std::make_shared<SimpleDem>();
  else
    d = std::make_shared<PlanetSimpleDem>(0, igc->naif_code());
  std::shared_ptr<GroundCoordinate> gc1 =
      igc->ground_coordinate_dem(ImageCoordinate(0, 0), *d);
  std::shared_ptr<GroundCoordinate> gc2 =
      igc->ground_coordinate_dem(ImageCoordinate(1, 0), *d);
  std::shared_ptr<CartesianFixed> p1 =
      igc->cf_look_vector_pos(ImageCoordinate(0, 0));
  is_forward = (distance(*p1, *gc2) > distance(*p1, *gc1));

  // Determine number of subpixel in line and sample direction. Note
  // that we are interested in the *camera* footprint here, not the
  // spacing in the acquired image. In general, these aren't the same
  // thing. For example, MISR has a pixel spacing of 275 meter, but
  // the footprint can be as much as 750 meter on the
  // ground. So we use the footprint_resolution here, not
  // resolution_meter (which gives the spacing between locations in
  // the igc raster image).
  double line_res, samp_res;
  igc->footprint_resolution(0, 0, line_res, samp_res);
  // We shrink the resolution a small amount. Empirically we end up
  // with holes in the data in some cases if we use the resolution
  double nsl = ceil(line_res / (0.7 * Resolution));
  double nss = ceil(samp_res / (0.7 * Resolution));
  // Also refuses a Resolution <= 0 or NaN (nsl, nss then aren't in range)
  if(!(nsl >= 1 && nsl <= 100000 && nss >= 1 && nss <= 100000)) {
    Exception e;
    e << "IgcRayCaster: Resolution " << Resolution << " gives " << nsl << " x "
      << nss << " subpixels (the footprint is " << line_res << " x " << samp_res
      << " m)";
    throw e;
  }
  nsub_line = static_cast<int>(nsl);
  nsub_sample = static_cast<int>(nss);
  resize_cache();
}

//-----------------------------------------------------------------------
/// A caster for part of this one's lines, with the same settings
/// (including number_sub_line, number_sub_sample,
/// number_integration_step and include_path_distance as they are now).
/// Start_position and Number_position must be multiples of
/// number_line_framelet, inside this caster's lines.
//-----------------------------------------------------------------------

std::shared_ptr<RayCaster> IgcRayCaster::subset(int Start_position,
                                                int Number_position) const
{
  range_check(Start_position, start_position_, start_position_ + npos_);
  range_check(Number_position, 1, start_position_ + npos_ - Start_position + 1);
  return std::shared_ptr<RayCaster>(
      new IgcRayCaster(*this, Start_position, Number_position));
}

//-----------------------------------------------------------------------
/// For subset: Parent's settings as they are now (not derived again
/// from the resolutions, which the constructor does from the map
/// resolution, not stored; nor is the direction found again), for
/// part of its lines, at the first position.
//-----------------------------------------------------------------------

IgcRayCaster::IgcRayCaster(const IgcRayCaster& Parent, int Start_position,
                           int Number_position)
  : RayCaster(Parent.cf), igc(Parent.igc), start_position_(Start_position),
    npos_(Number_position), ind(-Parent.number_line_framelet_),
    nintegration_step(Parent.nintegration_step), nsub_line(Parent.nsub_line),
    nsub_sample(Parent.nsub_sample), start_sample_(Parent.start_sample_),
    number_sample_(Parent.number_sample_),
    number_line_framelet_(Parent.number_line_framelet_),
    is_forward(Parent.is_forward),
    include_path_distance_(Parent.include_path_distance_),
    resolution(Parent.resolution), max_height(Parent.max_height)
{
  if(start_position_ % number_line_framelet_ != 0)
    throw Exception(
        "start_position needs to be an even multiple of number_line_framelet");
  if(npos_ % number_line_framelet_ != 0)
    throw Exception(
        "npos needs to be an even multiple of number_line_framelet");
  result_cache.resize(Parent.result_cache.shape());
}

//-----------------------------------------------------------------------
/// Do ray casting for the next position.
//-----------------------------------------------------------------------

blitz::Array<double, 6> IgcRayCaster::next_position()
{
  if(last_position())
    throw Exception(
        "next_position called when we have already reached the last position");
  ind += number_line_framelet();
  Array<double, 7> cf_lv = igc->cf_look_vector_arr(
      current_position(), start_sample(), number_line_framelet(),
      number_sample(), nsub_line, nsub_sample, nintegration_step);
  Array<double, 5> dist(result_cache.shape()[0], result_cache.shape()[1],
                        result_cache.shape()[2], result_cache.shape()[3],
                        result_cache.shape()[4]);
  // Start from the last position's intersections, if result_cache has
  // them: not at the first position, and not after the cache was
  // resized by a setter or made again by loading (finding 66: it started
  // from whatever the resized array held)
  const bool from_last = (ind != 0 && cache_valid_);
  cache_valid_ = false;
  if(from_last)
    for(int i0 = 0; i0 < result_cache.shape()[0]; ++i0)
      for(int i1 = 0; i1 < result_cache.shape()[1]; ++i1)
        for(int i2 = 0; i2 < result_cache.shape()[2]; ++i2)
          for(int i3 = 0; i3 < result_cache.shape()[3]; ++i3)
            for(int i4 = 0; i4 < result_cache.shape()[4]; ++i4)
              dist(i0, i1, i2, i3, i4) =
                  sqrt(sqr(result_cache(i0, i1, i2, i3, i4, 0) -
                           cf_lv(i0, i1, i2, i3, i4, 0, 0)) +
                       sqr(result_cache(i0, i1, i2, i3, i4, 1) -
                           cf_lv(i0, i1, i2, i3, i4, 0, 1)) +
                       sqr(result_cache(i0, i1, i2, i3, i4, 2) -
                           cf_lv(i0, i1, i2, i3, i4, 0, 2)));
  // Do this with subline as outer loop. This allows us to speed up
  // the first position, where we can get away with doing a single
  // subline rather than a full line before starting to use our
  // initial distance optimization.
  int i2_last = -1;
  for(int i2_ind = 0; i2_ind < result_cache.shape()[2]; ++i2_ind) {
    // We do sub-line sample in the order that we are doing the ray casting.
    int i2 = (is_forward ? i2_ind : result_cache.shape()[2] - 1 - i2_ind);
    for(int i0 = 0; i0 < result_cache.shape()[0]; ++i0)
      for(int i1 = 0; i1 < result_cache.shape()[1]; ++i1)
        for(int i3 = 0; i3 < result_cache.shape()[3]; ++i3)
          for(int i4 = 0; i4 < result_cache.shape()[4]; ++i4) {
            std::array<double, 3> pv{};
            pv[0] = cf_lv(i0, i1, i2, i3, i4, 0, 0);
            pv[1] = cf_lv(i0, i1, i2, i3, i4, 0, 1);
            pv[2] = cf_lv(i0, i1, i2, i3, i4, 0, 2);
            std::shared_ptr<CartesianFixed> cf_p = cf->create(pv);
            CartesianFixedLookVector lv(cf_lv(i0, i1, i2, i3, i4, 1, 0),
                                        cf_lv(i0, i1, i2, i3, i4, 1, 1),
                                        cf_lv(i0, i1, i2, i3, i4, 1, 2));
            std::shared_ptr<CartesianFixed> pt;
            if(from_last) {
              double start_dist = dist(i0, i1, i2, i3, i4);
              if(i1 - 1 >= 0)
                start_dist = std::min(start_dist, dist(i0, i1 - 1, i2, i3, i4));
              if(i1 + 1 < result_cache.shape()[1])
                start_dist = std::min(start_dist, dist(i0, i1 + 1, i2, i3, i4));
              pt = igc->dem().intersect_start_length(*cf_p, lv, resolution,
                                                     start_dist);
            } else {
              if(i2_ind == 0)
                // First subline, we need to start at max height
                pt = igc->dem().intersect(*cf_p, lv, resolution, max_height);
              else {
                double start_dist = dist(i0, i1, i2_last, i3, i4);
                if(i1 - 1 >= 0)
                  start_dist =
                      std::min(start_dist, dist(i0, i1 - 1, i2_last, i3, i4));
                if(i1 + 1 < result_cache.shape()[1])
                  start_dist =
                      std::min(start_dist, dist(i0, i1 + 1, i2_last, i3, i4));
                pt = igc->dem().intersect_start_length(*cf_p, lv, resolution,
                                                       start_dist);
              }
              // Store distance for use in next subline.
              dist(i0, i1, i2, i3, i4) =
                  sqrt(sqr(pt->position[0] - cf_p->position[0]) +
                       sqr(pt->position[1] - cf_p->position[1]) +
                       sqr(pt->position[2] - cf_p->position[2]));
            }
            result_cache(i0, i1, i2, i3, i4, 0) = pt->position[0];
            result_cache(i0, i1, i2, i3, i4, 1) = pt->position[1];
            result_cache(i0, i1, i2, i3, i4, 2) = pt->position[2];
            // Note dist is not the path distance for ind != 0 (it is used as
            // the starting guess, so is the distance from the new position
            // to the previous intersection), so calculate it directly.
            if(include_path_distance_)
              result_cache(i0, i1, i2, i3, i4, 3) =
                  sqrt(sqr(pt->position[0] - cf_p->position[0]) +
                       sqr(pt->position[1] - cf_p->position[1]) +
                       sqr(pt->position[2] - cf_p->position[2]));
          }
    i2_last = i2;
  }
  cache_valid_ = true;
  return result_cache;
}
