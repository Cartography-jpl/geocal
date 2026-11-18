#include "rsm_direct_covariance.h"
#include <string_view>
#include "geocal_serialize_support.h"
#include "tre_support.h"
#include <boost/algorithm/string.hpp>
#include <memory>
#include <sstream>

using namespace GeoCal;
using namespace blitz;

#ifdef GEOCAL_HAVE_BOOST_SERIALIZATION
template<class Archive>
void RsmDirectCovariance::serialize(Archive& ar,
                                    [[maybe_unused]] const unsigned int version)
{
  GEOCAL_GENERIC_BASE(RsmDirectCovariance);
  ar& GEOCAL_NVP_(image_identifier) & GEOCAL_NVP_(rsm_support_data_edition) &
      GEOCAL_NVP_(triangulation_id);
}

GEOCAL_IMPLEMENT(RsmDirectCovariance);
#endif

namespace {
constexpr std::string_view f_format = "{:<80}{:<40}{:<40}";
} // namespace

//-----------------------------------------------------------------------
/// Write the part of the TRE string for the image identification,
/// RSM support data edition, and triangulation_id.
//-----------------------------------------------------------------------

std::string RsmDirectCovariance::base_tre_string() const
{
  return str_check_size(std::format(f_format, image_identifier_,
                                    rsm_support_data_edition_,
                                    triangulation_id_),
                        80 + 40 + 40);
}

void RsmDirectCovariance::base_read_tre_string(std::istream& In)
{
  image_identifier_ = read_size<std::string>(In, 80);
  rsm_support_data_edition_ = read_size<std::string>(In, 40);
  triangulation_id_ = read_size<std::string>(In, 40);
  boost::trim(image_identifier_);
  boost::trim(rsm_support_data_edition_);
  boost::trim(triangulation_id_);
}
