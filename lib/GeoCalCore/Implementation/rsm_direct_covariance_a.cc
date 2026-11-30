#include "rsm_direct_covariance_a.h"
#include <string_view>
#include "rsm_id.h"
#include "geocal_serialize_support.h"
#include "tre_support.h"
#include "ostream_pad.h"
#include "ecr.h"
#include "planet_coordinate.h"
#include <boost/algorithm/string.hpp>
#include <memory>
#include <sstream>

using namespace GeoCal;
using namespace blitz;

#ifdef GEOCAL_HAVE_BOOST_SERIALIZATION
template<class Archive>
void RsmDirectCovarianceA::serialize(
    Archive& ar, [[maybe_unused]] const unsigned int version)
{
  ar& GEOCAL_BASE_OBJECT_NVP(RsmDirectCovariance) & GEOCAL_NVP(cconv) &
      GEOCAL_NVP(parm_index) & GEOCAL_NVP(iidi) & GEOCAL_NVP(npari) &
      GEOCAL_NVP(cov);
}

GEOCAL_IMPLEMENT(RsmDirectCovarianceA);
#endif

namespace {
constexpr std::string_view numint = "{:02d}";
constexpr std::string_view numint3 = "{:03d}";
constexpr std::string_view numint5 = "{:05d}";
constexpr std::string_view numint_missing = "{:>2}";
constexpr std::string_view num_format = "{:+21.14E}";
constexpr std::string_view str_format = "{:<80}";
} // namespace

//-----------------------------------------------------------------------
/// Write to TRE string.
///
/// Note that this is all the fields *except* the CETAG and CEL (the
/// front two). It is convenient to treat those special. (We can
/// revisit this in the future if we need to).
//-----------------------------------------------------------------------

std::string RsmDirectCovarianceA::tre_string() const
{
  // NPART (the total number of parameters of the images) is the size of
  // the covariance the TRE holds (finding 111: this wrote whatever the
  // covariance was, and it read back as another size).
  int npart = total_num_parameter();
  if(cov.rows() != npart || cov.cols() != npart) {
    Exception e;
    e << "RsmDirectCovarianceA::tre_string: the covariance is " << cov.rows()
      << " x " << cov.cols() << ", but the images (add_image) have " << npart
      << " parameters in total (NPART). The covariance needs to be " << npart
      << " x " << npart;
    throw e;
  }
  std::string res = base_tre_string();
  res += str_check_size(std::format(numint, num_parameter()), 2);
  res += str_check_size(std::format(numint3, number_image()), 3);
  res += str_check_size(std::format(numint5, total_num_parameter()), 5);
  for(int i = 0; i < number_image(); ++i) {
    res += str_check_size(std::format(str_format, image_identifier_i(i)), 80);
    res += str_check_size(std::format(numint, number_parameter_i(i)), 2);
  }
  const LocalRcConverter* gconv =
      dynamic_cast<const LocalRcConverter*>(coordinate_converter().get());
  if(!gconv)
    throw Exception(
        "Writing a RSMDCA TRE only supports LocalRcConverter. This is by "
        "definition of how the RSM adjustable parameters work");
  for(std::size_t i = 0; i < 3; ++i)
    res += str_check_size(
        std::format(num_format, gconv->parameter()->cf_offset[i]), 21);
  // This is column major order
  for(std::size_t j = 0; j < 3; ++j)
    for(auto& i : gconv->parameter()->cf_to_rc)
      res += str_check_size(std::format(num_format, i[j]), 21);
  for(int i = 0; i < parm_index.rows(); ++i) {
    if(parm_index(i) > 0)
      res += str_check_size(std::format(numint, parm_index(i)), 2);
    else
      res += str_check_size(std::format(numint_missing, ""), 2);
  }
  for(int i = 0; i < cov.rows(); ++i)
    for(int j = i; j < cov.cols(); ++j)
      res += str_check_size(std::format(num_format, cov(i, j)), 21);
  return res;
}

//-----------------------------------------------------------------------
/// Create a RsmDirectCovarianceA. We create a LocalRcConverter
/// that matches the given Igc, set the Image_identifier and
/// Rsm_support_data_edition to match that of the given Rsm_id, and
/// can optionally activate a set of the parameters for the correction.
//-----------------------------------------------------------------------

RsmDirectCovarianceA::RsmDirectCovarianceA(const ImageGroundConnection& Igc,
                                           const RsmId& Rsm_id,
                                           const std::string& Triangulation_id,
                                           bool Activate_image_correction,
                                           bool Activate_ground_rotation,
                                           bool Activate_ground_correction)
  : RsmDirectCovariance(Rsm_id.image_identifier(),
                        Rsm_id.rsm_support_data_edition(), Triangulation_id),
    parm_index(36)
{
  for(int i = 0; i < parm_index.rows(); ++i) {
    parm_index(i) = -1;
  }
  cconv = std::make_shared<LocalRcConverter>(
      std::make_shared<LocalRcParameter>(Igc));
  if(Activate_image_correction)
    activate_image_correction();
  if(Activate_ground_rotation)
    activate_ground_rotation();
  if(Activate_ground_correction)
    activate_ground_correction();
}

//-----------------------------------------------------------------------
/// Read a TRE string. Note that the TRE does not contain all the
/// fields we have in a RsmRationalPolynomial. However the fields that
/// aren't contained are ones used for fitting the RSM, so in practice
/// this doesn't matter. We just set the various fields to the default
/// values found in the constructor.
///
/// This should have all the TRE *except* for the front CETAG and CEL.
/// It is convenient to treat these fields as special. (We can
/// revisit this in the future if we need to).
//-----------------------------------------------------------------------

std::shared_ptr<RsmDirectCovarianceA>
RsmDirectCovarianceA::read_tre_string(const std::string& Tre_in)
{
  std::stringstream in(Tre_in);
  std::shared_ptr<RsmDirectCovarianceA> res(new RsmDirectCovarianceA);
  res->base_read_tre_string(in);
  int nparm = read_count(in, 2, "number of parameters");
  int nimge = read_count(in, 3, "number of images");
  int npart = read_count(in, 5, "total number of parameters");
  for(int i = 0; i < nimge; ++i) {
    std::string iidi = read_size<std::string>(in, 80);
    int nparmi = read_count(in, 2, "number of parameters of an image");
    boost::trim(iidi);
    res->add_image(iidi, nparmi);
  }
  blitz::Array<double, 1> parm(nparm);
  std::shared_ptr<LocalRcParameter> lp = std::make_shared<LocalRcParameter>();
  lp->cf_prototype = std::make_shared<Ecr>(0, 0, 0);
  for(std::size_t i = 0; i < 3; ++i)
    lp->cf_offset[i] = read_size<double>(in, 21);
  // Column major order
  for(std::size_t j = 0; j < 3; ++j)
    for(auto& i : lp->cf_to_rc)
      i[j] = read_size<double>(in, 21);
  res->cconv = std::make_shared<LocalRcConverter>(lp);
  for(int i = 0; i < res->parm_index.rows(); ++i)
    res->parm_index(i) = read_parameter_index(in, 2, nparm);
  check_parameter_index(res->parm_index, nparm);
  // The upper triangle of the covariance, 21 characters a number
  check_characters_left(in,
                        static_cast<std::uintmax_t>(npart) *
                            (static_cast<std::uintmax_t>(npart) + 1) / 2 * 21,
                        "covariance");
  res->cov.resize(npart, npart);
  // Data is row order, upper triangular. We fill in the lower
  // triangle at the same time.
  for(int i = 0; i < res->cov.rows(); ++i)
    for(int j = i; j < res->cov.cols(); ++j) {
      res->cov(i, j) = read_size<double>(in, 21);
      res->cov(j, i) = res->cov(i, j);
    }
  return res;
}

//-----------------------------------------------------------------------
/// Print to stream.
//-----------------------------------------------------------------------

void RsmDirectCovarianceA::print(std::ostream& Os) const
{
  OstreamPad opad(Os, "    ");
  Os << "RsmDirectCovarianceA:\n"
     << "  Image Identifier: " << image_identifier() << "\n"
     << "  RSM Edition:      " << rsm_support_data_edition() << "\n"
     << "  Triangulation ID: " << triangulation_id() << "\n"
     << "  Local Coordinate System:\n";
  // A default constructed object (from serialization) has no converter
  // (printing it used to dereference null)
  if(cconv)
    opad << *cconv << "\n";
  else
    opad << "(none)\n";
  opad.strict_sync();
  Os << "  Number Image: " << number_image() << "\n";
  Os << "  Image:\n";
  for(int i = 0; i < number_image(); ++i)
    Os << "    Image Identifier " << i << ": " << image_identifier_i(i) << "\n"
       << "    Number parameter " << i << ": " << number_parameter_i(i) << "\n";
  Os << "  Parameter this image:\n";
  for(const auto& p : parameter_name())
    Os << "    " << p << "\n";
  Os << "  Covariance:\n";
  opad << cov << "\n";
  opad.strict_sync();
}

//-----------------------------------------------------------------------
/// Name of the full parameters
//-----------------------------------------------------------------------

const std::vector<std::string>& RsmDirectCovarianceA::full_parameter_name()
{
  // Filled in once; a function local static is initialized once, even
  // with several threads.
  static const std::vector<std::string> res_once = [] {
    std::vector<std::string> res;
    res.emplace_back("Image row constant");
    res.emplace_back("Image row X");
    res.emplace_back("Image row Y");
    res.emplace_back("Image row Z");
    res.emplace_back("Image row X*X");
    res.emplace_back("Image row X*Y");
    res.emplace_back("Image row X*Z");
    res.emplace_back("Image row Y*Y");
    res.emplace_back("Image row Y*Z");
    res.emplace_back("Image row Z*Z");
    res.emplace_back("Image col constant");
    res.emplace_back("Image col X");
    res.emplace_back("Image col Y");
    res.emplace_back("Image col Z");
    res.emplace_back("Image col X*X");
    res.emplace_back("Image col X*Y");
    res.emplace_back("Image col X*Z");
    res.emplace_back("Image col Y*Y");
    res.emplace_back("Image col Y*Z");
    res.emplace_back("Image col Z*Z");
    res.emplace_back("Ground X constant");
    res.emplace_back("Ground Y constant");
    res.emplace_back("Ground Z constant");
    res.emplace_back("Ground rotation X");
    res.emplace_back("Ground rotation Y");
    res.emplace_back("Ground rotation Z");
    res.emplace_back("Ground scale");
    res.emplace_back("Ground X proportional to X index");
    res.emplace_back("Ground X proportional to Y index");
    res.emplace_back("Ground X proportional to Z index");
    res.emplace_back("Ground Y proportional to X index");
    res.emplace_back("Ground Y proportional to Y index");
    res.emplace_back("Ground Y proportional to Z index");
    res.emplace_back("Ground Z proportional to X index");
    res.emplace_back("Ground Z proportional to Y index");
    res.emplace_back("Ground Z proportional to Z index");
    return res;
  }();
  return res_once;
}

//-----------------------------------------------------------------------
/// Any set of parameters can be activated, in any desired order. But
/// we tend to activate them in groups. This function turns on all of
/// image correction parameters.
//-----------------------------------------------------------------------

void RsmDirectCovarianceA::activate_image_correction()
{
  int ind = num_parameter();
  for(int i = 0; i < 20; ++i)
    if(parm_index(i) < 1)
      parm_index(i) = ++ind;
}

//-----------------------------------------------------------------------
/// Any set of parameters can be activated, in any desired order. But
/// we tend to activate them in groups. This function turns on all of
/// ground rotation parameters.
//-----------------------------------------------------------------------

void RsmDirectCovarianceA::activate_ground_rotation()
{
  int ind = num_parameter();
  for(int i = 20; i < 27; ++i)
    if(parm_index(i) < 1)
      parm_index(i) = ++ind;
}

//-----------------------------------------------------------------------
/// Any set of parameters can be activated, in any desired order. But
/// we tend to activate them in groups. This function turns on all of
/// ground correction parameters.
//-----------------------------------------------------------------------

void RsmDirectCovarianceA::activate_ground_correction()
{
  int ind = num_parameter();
  for(int i = 20; i < 23; ++i)
    if(parm_index(i) < 1)
      parm_index(i) = ++ind;
  // The 9 proportional terms are full parameters 27 to 35 (this used to
  // start at 28, skipping "Ground X proportional to X")
  for(int i = 27; i < 36; ++i)
    if(parm_index(i) < 1)
      parm_index(i) = ++ind;
}

int RsmDirectCovarianceA::num_parameter() const
{
  int nparm = 0;
  for(int i = 0; i < parm_index.rows(); ++i)
    if(parm_index(i) > 0)
      ++nparm;
  return nparm;
}

int RsmDirectCovarianceA::total_num_parameter() const
{
  int nparm = 0;
  for(auto np : npari)
    nparm += np;
  return nparm;
}

std::vector<std::string> RsmDirectCovarianceA::parameter_name() const
{
  const std::vector<std::string>& fp = full_parameter_name();
  std::vector<std::string> res;
  int nparm = num_parameter();
  res.reserve(static_cast<std::size_t>(nparm));
  for(int i = 0; i < nparm; ++i)
    res.emplace_back("");
  for(int i = 0; i < parm_index.rows(); ++i)
    if(parm_index(i) > 0)
      res[static_cast<std::size_t>(parm_index(i) - 1)] =
          fp[static_cast<std::size_t>(i)];
  return res;
}

// See base class for description.
void RsmDirectCovarianceA::naif_code(int Naif_code)
{
  if(!cconv)
    throw Exception("No coordinate converter (default constructed)");
  std::shared_ptr<LocalRcParameter> p = cconv->parameter();
  if(Naif_code == Ecr::EARTH_NAIF_CODE)
    p->cf_prototype = std::make_shared<Ecr>();
  else
    p->cf_prototype = std::make_shared<PlanetFixed>(Naif_code);
}
