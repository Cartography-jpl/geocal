#include "ccorr_matcher.h"
#include "geocal_serialize_support.h"
#include <blitz/array.h>

using namespace GeoCal;
using namespace blitz;

#ifdef GEOCAL_HAVE_BOOST_SERIALIZATION
template<class Archive>
void CcorrMatcher::serialize(Archive& ar, const unsigned int UNUSED(version))
{
  GEOCAL_GENERIC_BASE(ImageMatcher);
  GEOCAL_BASE(CcorrMatcher, ImageMatcher);
  ar& GEOCAL_NVP_(min_correlation) & GEOCAL_NVP_(min_variance) &
      GEOCAL_NVP_(target_number_line) & GEOCAL_NVP_(target_number_sample) &
      GEOCAL_NVP_(template_number_line) & GEOCAL_NVP_(template_number_sample);
}

GEOCAL_IMPLEMENT(CcorrMatcher);
#endif

//-----------------------------------------------------------------------
// Constructor. Default values were tuned for MISR imagery, but work
// well for other imagery.
//-----------------------------------------------------------------------

CcorrMatcher::CcorrMatcher(int Target_nline, int Target_nsamp,
                           int Template_nline, int Template_nsamp,
                           double Min_ccorr, double Min_variance)
  : min_correlation_(Min_ccorr), min_variance_(Min_variance),
    target_number_line_(Target_nline), target_number_sample_(Target_nsamp),
    template_number_line_(Template_nline),
    template_number_sample_(Template_nsamp)
{
  range_min_check(Min_ccorr, 0.0);
  range_min_check(Min_variance, 0.0);
  range_min_check(Target_nline, 0);
  range_min_check(Target_nsamp, 0);
  range_min_check(Template_nline, 0);
  range_min_check(Template_nsamp, 0);
  if(Target_nline % 2 != 1 || Target_nsamp % 2 != 1 ||
     Template_nline % 2 != 1 || Template_nsamp % 2 != 1)
    throw Exception(
        "Target and template window size needs to be and odd number of pixels");
}

//-----------------------------------------------------------------------
/// Match a point found in the reference image with a point in the new
/// image. A initial guess in the new image is supplied. We return an
/// improved image in the new image along with the uncertainty if
/// Success is true, otherwise the match failed.
///
/// The Diagnostic argument is used to indicate why a match failed.
/// For many purposes you can ignore this, because you need to know
/// detailed information about the specific ImageMatcher that a user passed
/// to a function and what the diagnostic codes mean. However, for
/// some purposes the failure reason can be useful (e.g., tuning
/// parameters of a LsmMatcher).
//-----------------------------------------------------------------------

void CcorrMatcher::match_mask(const RasterImage& Ref, const ImageMask& Ref_mask,
                              const RasterImage& New, const ImageMask& New_mask,
                              const ImageCoordinate& Ref_loc,
                              const ImageCoordinate& New_guess,
                              ImageCoordinate& New_res, double& Line_sigma,
                              double& Sample_sigma, bool& Success,
                              int* Diagnostic_code) const
{
  FailedMatchGuard guard(New_res, Line_sigma, Sample_sigma, Success);
  Success = false; // We'll change this once we succeed.
  // The template is centred on the pixel nearest Ref_loc; the match is
  // moved by Ref_loc's offset from that pixel's centre at the end, so a
  // fractional Ref_loc gives the matching fractional location.
  int ref_line_center = static_cast<int>(floor(Ref_loc.line + 0.5));
  int ref_sample_center = static_cast<int>(floor(Ref_loc.sample + 0.5));
  int ref_line = ref_line_center - (template_number_line() - 1) / 2;
  int ref_sample = ref_sample_center - (template_number_sample() - 1) / 2;
  int new_line =
      static_cast<int>(New_guess.line) - (target_number_line() - 1) / 2;
  int new_sample =
      static_cast<int>(New_guess.sample) - (target_number_sample() - 1) / 2;

  //-----------------------------------------------------------------------
  // If we don't have enough data to fill the template or target window,
  // then we can't do image matching. This is not an error on the part
  // of the caller of this function, since they should not need to know
  // the template or target window size in order to know if Ref_loc or
  // New_guess is too close to the edge. Set Success flag to false,
  // and return.
  //-----------------------------------------------------------------------

  if(ref_line < 0 || ref_line + template_number_line() > Ref.number_line() ||
     ref_sample < 0 ||
     ref_sample + template_number_sample() > Ref.number_sample() ||
     new_line < 0 || new_line + target_number_line() > New.number_line() ||
     new_sample < 0 ||
     new_sample + target_number_sample() > New.number_sample()) {
    if(Diagnostic_code)
      *Diagnostic_code = TOO_CLOSE_TO_IMAGE_EDGE;
    return;
  }

  //-----------------------------------------------------------------------
  // Check if any of the date we want to use is masked.
  //-----------------------------------------------------------------------

  if(Ref_mask.area_any_masked(ref_line, ref_sample, template_number_line(),
                              template_number_sample()) ||
     New_mask.area_any_masked(new_line, new_sample, target_number_line(),
                              target_number_sample())) {
    if(Diagnostic_code)
      *Diagnostic_code = IMAGE_MASKED;
    return;
  }

  //-----------------------------------------------------------------------
  // Otherwise, extract the template and target from the input imagery
  //-----------------------------------------------------------------------

  blitz::Array<int, 2> templ(template_number_line(), template_number_sample());
  blitz::Array<int, 2> target(target_number_line(), target_number_sample());
  Ref.read_ptr(ref_line, ref_sample, template_number_line(),
               template_number_sample(), templ.data());
  New.read_ptr(new_line, new_sample, target_number_line(),
               target_number_sample(), target.data());

  //-----------------------------------------------------------------------
  // Get mean and variance, and check threshold.
  //-----------------------------------------------------------------------

  // In double before any arithmetic: the squares and products of
  // 16 bit pixel values overflow int (Phase 10 finding 8).
  Array<double, 2> templ_d(cast<double>(templ));
  Array<double, 2> target_d(cast<double>(target));
  double template_mean = mean(templ_d);
  double template_var =
      (sum(sqr(templ_d)) -
       static_cast<double>(templ.size()) * template_mean * template_mean) /
      static_cast<double>(templ.size() - 1);
  if(template_var < min_variance_) {
    if(Diagnostic_code)
      *Diagnostic_code = VARIANCE_TOO_LOW;
    return;
  }
  int imax = -1, jmax = -1;
  double correlation_max = 0.0;
  // Every place the template fits in the target, the last included.
  for(int i = 0; i <= target.extent(0) - templ.extent(0); ++i)
    for(int j = 0; j <= target.extent(1) - templ.extent(1); ++j) {
      Range r1(i, i + templ.extent(0) - 1);
      Range r2(j, j + templ.extent(1) - 1);
      Array<double, 2> tsub(target_d(r1, r2));
      double tmean = mean(tsub);
      double tvar =
          (sum(sqr(tsub)) - static_cast<double>(tsub.size()) * tmean * tmean) /
          static_cast<double>(tsub.size() - 1);
      if(tvar < min_variance_)
        continue;
      double ccorr_covariance =
          (sum(tsub * templ_d) -
           static_cast<double>(tsub.size()) * tmean * template_mean) /
          static_cast<double>(tsub.size() - 1);
      double correlation =
          fabs(ccorr_covariance) * ccorr_covariance / (tvar * template_var);
      if(correlation > correlation_max) {
        correlation_max = correlation;
        imax = i;
        jmax = j;
      }
    }
  if(correlation_max < min_correlation_) {
    if(Diagnostic_code)
      *Diagnostic_code = CORRELATION_TO_LOW;
    return;
  }
  New_res.line = new_line + imax + (template_number_line() - 1) / 2 +
                 (Ref_loc.line - ref_line_center);
  New_res.sample = new_sample + jmax + (template_number_sample() - 1) / 2 +
                   (Ref_loc.sample - ref_sample_center);
  Line_sigma = 0.5;
  Sample_sigma = 0.5;
  if(Diagnostic_code)
    *Diagnostic_code = NO_FAIL;
  Success = true;
}

//-----------------------------------------------------------------------
/// Print to stream.
//-----------------------------------------------------------------------

void CcorrMatcher::print(std::ostream& Os) const
{
  Os << "Cross correlation matcher:\n"
     << "  Minimum correlation: " << min_correlation_ << "\n"
     << "  Minimum variance:    " << min_variance_ << "\n"
     << "  Target:              " << target_number_line_ << " X "
     << target_number_sample_ << "\n"
     << "  Template:            " << template_number_line_ << " X "
     << template_number_sample_ << "\n";
}
