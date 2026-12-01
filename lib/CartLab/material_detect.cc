#include "material_detect.h"
#include "ibis_file.h"
#include "raster_image_multi_band_variable.h"
#include <algorithm>
#include <memory>
using namespace GeoCal;
using namespace blitz;

namespace {
//-----------------------------------------------------------------------
/// The shared_ptr that owns M, if one does (empty for an object on the
/// stack). The images below hold it, so an image keeps its
/// MaterialDetect alive (Phase 10 finding 1: python could drop the
/// MaterialDetect and keep the image, which then read freed memory).
//-----------------------------------------------------------------------

std::shared_ptr<const MaterialDetect> owner_of(const MaterialDetect& M)
{
  return std::dynamic_pointer_cast<const MaterialDetect>(
      M.weak_from_this().lock());
}
} // namespace

class RasterImageWrapClosest : public CalcRaster {
public:
  // Note we need to cast M to RasterImage so we get the CalcRaster
  // constructor that starts with an empty tile. Without the cast this
  // picks the CalcRaster copy constructor, which copies the cached tile
  // of M and so can return the material class data rather than the
  // distances.
  explicit RasterImageWrapClosest(const MaterialDetect& M)
    : CalcRaster(static_cast<const RasterImage&>(M)), owner(owner_of(M)), m(M)
  {
  }
protected:
  void calc(int Lstart, int Sstart, blitz::Array<double, 2>& Res) const override
  {
    Res = m.closest_material_dif(Lstart, Sstart, Res.rows(), Res.cols());
  }
private:
  std::shared_ptr<const MaterialDetect> owner;
  const MaterialDetect& m;
};

class RasterImageWrapMaterial : public CalcRaster {
public:
  RasterImageWrapMaterial(const MaterialDetect& M, int Class_id)
    : CalcRaster(static_cast<const RasterImage&>(M)), owner(owner_of(M)), m(M),
      class_id(Class_id)
  {
  }
protected:
  void calc(int Lstart, int Sstart, blitz::Array<double, 2>& Res) const override
  {
    Res = m.material_dif(Lstart, Sstart, Res.rows(), Res.cols(), class_id);
  }
private:
  std::shared_ptr<const MaterialDetect> owner;
  const MaterialDetect& m;
  int class_id;
};

bool material_class_sort(const MaterialDetect::MaterialClass& M1,
                         const MaterialDetect::MaterialClass& M2)
{
  return (
      M1.class_priority < M2.class_priority ||
      (M1.class_priority == M2.class_priority && M1.class_id < M2.class_id));
}

//-----------------------------------------------------------------------
/// Constructor. This takes the pan difference band (normally
/// pandif_raster_image from DoughnutAverage), the multispectral
/// bands, the threshold for each material for the pan difference and
/// spectral difference, the class priority for eahc class, and the
/// name of the IBIS file to get the material information.
///
/// The IBIS file should have at least 5 columns (which is all that we
/// read). The first two columns should be full word values, and are
/// the band indices (1 based, rather than the 0 based we use
/// elsewhere). The third should be double (for no good reason, it
/// just is), which is the class id. The fourth and fifth are also
/// double, and are the mean and sigma for that band ratio.
///
/// In generate, the class ID doesn't start from 0. We find the
/// minimum value in the table, and use that as the index into
/// Pan_diff_threshold etc. (so if first id is 8881 then the threshold
/// for 8881 is Pan_diff_threshold[0] and 8885 is
/// Pan_diff_threshold[4]). Obviously we could have just used a map
/// instead, but this convention fits better with the current way we
/// supply this values in the Shiva scripts.
//-----------------------------------------------------------------------

MaterialDetect::MaterialDetect(
    const std::shared_ptr<RasterImage>& Pan_data,
    const std::shared_ptr<RasterImage>& Pan_diff,
    const std::shared_ptr<RasterImageMultiBand>& Mulspect,
    const blitz::Array<double, 1>& Pan_diff_threshold,
    const blitz::Array<double, 1>& Spectral_diff_threshold,
    const blitz::Array<int, 1>& Class_priority, const std::string& Ibis_fname,
    double Pan_shadow_threshold)
  : CalcRaster(*Pan_data), pan_data(Pan_data), pan_diff(Pan_diff),
    mulspect(Mulspect), pshadow_thresh(Pan_shadow_threshold)
{
  std::map<int, MaterialClass> mclass;
  // The three are indexed by the same class id.
  if(Pan_diff_threshold.size() != Spectral_diff_threshold.size() ||
     Pan_diff_threshold.size() != Class_priority.size()) {
    Exception e;
    e << "MaterialDetect: Pan_diff_threshold, Spectral_diff_threshold and "
      << "Class_priority must have the same size (one value per class), not "
      << Pan_diff_threshold.size() << ", " << Spectral_diff_threshold.size()
      << " and " << Class_priority.size();
    throw e;
  }
  IbisFile mfile(Ibis_fname);
  if(mfile.number_row() < 1 || mfile.number_col() < 5) {
    Exception e;
    e << "MaterialDetect: the IBIS file " << Ibis_fname << " must have at "
      << "least one row and 5 columns, not " << mfile.number_row()
      << " rows and " << mfile.number_col() << " columns";
    throw e;
  }
  const int band_index1_col = 0;
  const int band_index2_col = 1;
  const int class_id_col = 2;
  const int mean_col = 3;
  const int sigma_col = 4;
  // Find minimum class id
  int min_class_id = static_cast<int>(mfile.data<double>(0, class_id_col));
  for(int i = 1; i < mfile.number_row(); ++i)
    min_class_id = std::min(
        min_class_id, static_cast<int>(mfile.data<double>(i, class_id_col)));
  // Allowed index range.
  int max_class_id = min_class_id + static_cast<int>(Class_priority.size()) - 1;
  for(int i = 0; i < mfile.number_row(); ++i) {
    int bind1 = mfile.data<int>(i, band_index1_col);
    int bind2 = mfile.data<int>(i, band_index2_col);
    if(bind1 > bind2)
      std::swap(bind1, bind2);
    // Bands are 1 based in the file; an index past the multispectral
    // image read outside it (Phase 10 finding 15).
    range_check(bind1, 1, mulspect->number_band() + 1);
    range_check(bind2, 1, mulspect->number_band() + 1);
    int class_id = static_cast<int>(mfile.data<double>(i, class_id_col));
    double mean = mfile.data<double>(i, mean_col);
    double sigma = mfile.data<double>(i, sigma_col);
    // If first time we've see this class id, fill in basic
    // information for material
    if(!mclass.contains(class_id)) {
      mclass[class_id].class_id = class_id;
      if(class_id < min_class_id || class_id > max_class_id) {
        Exception e;
        e << "Class ID is out of allowed range (determined by size of class "
             "priority,\n"
          << "pan diff threshold, and spectral distance threshold).\n"
          << "Class ID:      " << class_id << "\n"
          << "Allowed range: " << min_class_id << " to " << max_class_id
          << "\n";
        throw e;
      }
      mclass[class_id].class_priority = Class_priority(class_id - min_class_id);
      mclass[class_id].pdiff_thresh =
          Pan_diff_threshold(class_id - min_class_id);
      // The 0.01 here is odd, but is the convention used in the old
      // code. We should probably just pass in the right value, but
      // for now this is what is done.
      mclass[class_id].sdiff_thresh =
          0.01 * Spectral_diff_threshold(class_id - min_class_id);
    }
    mclass[class_id].first_ratio_band.push_back(bind1 - 1);
    mclass[class_id].second_ratio_band.push_back(bind2 - 1);
    mclass[class_id].mean.push_back(mean);

    // I'm not sure this makes much sense here, but this is what the
    // old code does;
    const double minsigma = 1.0;
    if(sigma < minsigma)
      sigma = minsigma;
    mclass[class_id].sigma.push_back(sigma);
  }

  // Sort materials so high priority comes first. This lets us short
  // circuit testing against lower priority materials if we already
  // have a match with a higher priority material.
  using mvaltype = std::map<int, MaterialClass>::value_type;
  for(const mvaltype& m : mclass)
    material.push_back(m.second);
  std::ranges::sort(material, material_class_sort);
}

//-----------------------------------------------------------------------
/// This returns an image that gives the distance to the closest
/// material (whose class id will vary from pixel to pixel). By
/// convention we multiple this difference by 100 so it can be viewed
/// more easily in xvd (which prefers integers).
//-----------------------------------------------------------------------

std::shared_ptr<RasterImage>
MaterialDetect::closest_material_raster_image() const
{
  return std::shared_ptr<RasterImage>(new RasterImageWrapClosest(*this));
}

//-----------------------------------------------------------------------
/// This returns a set of images that gives the distance to each of
/// the materials. This is ordered by class id. By
/// convention we multiple this difference by 100 so it can be viewed
/// more easily in xvd (which prefers integers).
//-----------------------------------------------------------------------

std::shared_ptr<RasterImageMultiBand>
MaterialDetect::material_raster_image() const
{
  std::shared_ptr<RasterImageMultiBandVariable> res =
      std::make_shared<RasterImageMultiBandVariable>();
  std::set<int> class_id;
  for(const MaterialClass& mc : material)
    class_id.insert(mc.class_id);
  for(int cid : class_id)
    res->add_raster_image(material_raster_image(cid));
  return res;
}

//-----------------------------------------------------------------------
// An unknown class id is an error (it gave an image of zeros, Phase 10
// finding 28).
//-----------------------------------------------------------------------

void MaterialDetect::check_class_id(int Class_id) const
{
  for(const MaterialClass& mc : material)
    if(mc.class_id == Class_id)
      return;
  Exception e;
  e << "Unknown class id " << Class_id << ". The classes are";
  for(const MaterialClass& mc : material)
    e << " " << mc.class_id;
  throw e;
}

//-----------------------------------------------------------------------
/// This returns a set image that gives the distance to the given
/// material. By convention we multiple this difference by 100 so it can be viewed
/// more easily in xvd (which prefers integers).
//-----------------------------------------------------------------------

std::shared_ptr<RasterImage>
MaterialDetect::material_raster_image(int Class_id) const
{
  check_class_id(Class_id);
  return std::shared_ptr<RasterImage>(
      new RasterImageWrapMaterial(*this, Class_id));
}

//-----------------------------------------------------------------------
/// Calculate distance for every point from the nearest material. By
/// convention we multiple this by 100.
//-----------------------------------------------------------------------

blitz::Array<double, 2>
MaterialDetect::closest_material_dif(int Lstart, int Sstart, int Number_line,
                                     int Number_sample) const
{
  Array<double, 3> msd =
      mulspect->read_double(Lstart, Sstart, Number_line, Number_sample);
  Array<double, 2> res(Number_line, Number_sample);
  for(int ln = 0; ln < Number_line; ++ln)
    for(int smp = 0; smp < Number_sample; ++smp) {
      int best_match __attribute__((unused)) = 0;
      int best_priority __attribute__((unused)) = -999;
      double best_sdist = 1e20;
      for(const MaterialClass& mc : material) {
        double sdist = 0;
        for(std::size_t i = 0; i < mc.first_ratio_band.size(); ++i) {
          double v1 = msd(mc.first_ratio_band[i], ln, smp);
          double v2 = msd(mc.second_ratio_band[i], ln, smp);
          // Somewhat odd expression, but this matches what
          // comes from IBIS file.
          double gratio = 100.0 * ((v1 - v2) / (v1 + v2 + 0.0000037) + 1.0);
          sdist += fabs(gratio - mc.mean[i]) / mc.sigma[i];
        }
        sdist /= static_cast<int>(mc.first_ratio_band.size());
        if(sdist < best_sdist) {
          best_match = mc.class_id;
          best_priority = mc.class_priority;
          best_sdist = sdist;
        }
      }
      res(ln, smp) = best_sdist * 100.0;
    }
  return res;
}

//-----------------------------------------------------------------------
/// Calculate the distance for every point from the given material. By
/// convention we multiple this by 100.
//-----------------------------------------------------------------------

blitz::Array<double, 2> MaterialDetect::material_dif(int Lstart, int Sstart,
                                                     int Number_line,
                                                     int Number_sample,
                                                     int Class_id) const
{
  check_class_id(Class_id);
  Array<double, 3> msd =
      mulspect->read_double(Lstart, Sstart, Number_line, Number_sample);
  Array<double, 2> res(Number_line, Number_sample);
  for(int ln = 0; ln < Number_line; ++ln)
    for(int smp = 0; smp < Number_sample; ++smp) {
      double sdist = 0;
      for(const MaterialClass& mc : material) {
        if(mc.class_id == Class_id) {
          for(std::size_t i = 0; i < mc.first_ratio_band.size(); ++i) {
            double v1 = msd(mc.first_ratio_band[i], ln, smp);
            double v2 = msd(mc.second_ratio_band[i], ln, smp);
            // Somewhat odd expression, but this matches what
            // comes from IBIS file.
            double gratio = 100.0 * ((v1 - v2) / (v1 + v2 + 0.0000037) + 1.0);
            sdist += fabs(gratio - mc.mean[i]) / mc.sigma[i];
          }
          sdist /= static_cast<int>(mc.first_ratio_band.size());
        }
      }
      res(ln, smp) = sdist * 100.0;
    }
  return res;
}

void MaterialDetect::calc(int Lstart, int Sstart,
                          blitz::Array<double, 2>& Res) const
{
  // We may be able to do something more intelligent in the future, but
  // for now just read in all the Res at the beginning.
  Array<double, 2> pand =
      pan_data->read_double(Lstart, Sstart, Res.rows(), Res.cols());
  Array<double, 2> pandiffd =
      pan_diff->read_double(Lstart, Sstart, Res.rows(), Res.cols());
  Array<double, 3> msd =
      mulspect->read_double(Lstart, Sstart, Res.rows(), Res.cols());
  for(int ln = 0; ln < Res.rows(); ++ln)
    for(int smp = 0; smp < Res.cols(); ++smp) {
      int best_match = 0;
      int best_priority = -999;
      double best_sdist = 1e20;
      for(const MaterialClass& mc : material) {
        // Don't even bother looking at class if we already have a
        // higher priority match, or if we don't pass our pan_diff
        // threshold.
        if((best_priority < 0 || best_priority == mc.class_priority) &&
           pand(ln, smp) > pshadow_thresh &&
           pandiffd(ln, smp) > mc.pdiff_thresh) {
          // Calculate spectral distance.
          double sdist = 0;
          for(std::size_t i = 0; i < mc.first_ratio_band.size(); ++i) {
            double v1 = msd(mc.first_ratio_band[i], ln, smp);
            double v2 = msd(mc.second_ratio_band[i], ln, smp);
            // Somewhat odd expression, but this matches what
            // comes from IBIS file.
            double gratio = 100.0 * ((v1 - v2) / (v1 + v2 + 0.0000037) + 1.0);
            sdist += fabs(gratio - mc.mean[i]) / mc.sigma[i];
          }
          sdist /= static_cast<int>(mc.first_ratio_band.size());
          if(sdist < mc.sdiff_thresh && sdist < best_sdist) {
            best_match = mc.class_id;
            best_priority = mc.class_priority;
            best_sdist = sdist;
          }
        }
      }
      Res(ln, smp) = best_match;
    }
}
