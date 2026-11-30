#include "igc_array.h"
#include "geocal_serialize_support.h"
using namespace GeoCal;
using namespace blitz;

#ifdef GEOCAL_HAVE_BOOST_SERIALIZATION
template<class Archive>
void IgcArray::serialize(Archive& ar, const unsigned int version)
{
  GEOCAL_GENERIC_BASE(IgcCollection);
  GEOCAL_GENERIC_BASE(WithParameter);
  GEOCAL_BASE(IgcCollection, WithParameter);
  GEOCAL_BASE(IgcArray, IgcCollection);
  ar& GEOCAL_BASE_OBJECT_NVP(WithParameterNested);
  ar& GEOCAL_NVP(igc_list);
  // Older version didn't have assume_igc_independent_, it used the default
  // value of true for this.
  if(version > 0)
    ar& GEOCAL_NVP_(assume_igc_independent);
  GEOCAL_SPLIT_SAVE_LOAD(ar, version);
}

template<class Archive>
void IgcArray::save([[maybe_unused]] Archive& ar,
                    [[maybe_unused]] const unsigned int version) const
{
  // Nothing more to do
}

template<class Archive>
void IgcArray::load([[maybe_unused]] Archive& ar, const unsigned int version)
{
  // Older version didn't have assume_igc_independent_, it used the default
  // value of true for this.
  if(version == 0)
    assume_igc_independent_ = true;
}

GEOCAL_IMPLEMENT(IgcArray);
#endif

//-----------------------------------------------------------------------
/// Constructor.
///
/// Note that we can make assumption about ImageGroundConnection being
/// independent. If they are, then we can get a optimization in the
/// jacobian calculation to speed it up. If they aren't (e.g., they
/// share a common Orbit that has been added to the
/// WithParameterNested), that is fine. We just take longer to do the
/// calculation. But we need to know this to avoid making an incorrect
/// optimization. Make sure Assume_igc_independent is set to the right value.
//-----------------------------------------------------------------------

IgcArray::IgcArray(
    const std::vector<std::shared_ptr<ImageGroundConnection>>& Igc_list,
    bool Assume_igc_independent)
  : igc_list(Igc_list), assume_igc_independent_(Assume_igc_independent)
{
  for(const std::shared_ptr<ImageGroundConnection>& igc : igc_list)
    add_object(igc);
}

// See base class for description.
void IgcArray::print(std::ostream& Os) const
{
  Os << "IgcArray:\n"
     << "  Number of images: " << number_image() << "\n"
     << "  Images:\n";
  for(int i = 0; i < number_image(); ++i)
    Os << "    " << title(i) << "\n";
  Os << "  Parameter:\n";
  blitz::Array<double, 1> p = parameter_subset();
  std::vector<std::string> pname = parameter_name_subset();
  for(int i = 0; i < p.rows(); ++i)
    Os << "    " << pname[static_cast<std::size_t>(i)] << ": " << p(i) << "\n";
}

// See base class for description.
std::shared_ptr<IgcCollection>
IgcArray::subset(const std::vector<int>& Index_set) const
{
  std::vector<std::shared_ptr<ImageGroundConnection>> igclist;
  igclist.reserve(Index_set.size());
  for(int i : Index_set)
    igclist.push_back(image_ground_connection(i));
  return std::shared_ptr<IgcCollection>(new IgcArray(igclist));
}

blitz::Array<double, 2>
IgcArray::collinearity_residual_jacobian(int Image_index,
                                         const GroundCoordinate& Gc,
                                         const ImageCoordinate& Ic_actual) const
{
  // If we are doing the optimization by assuming we have independent
  // ImageGroundConnection, then just use the normal
  // collinearity_residual_jacobian
  if(!assume_igc_independent_)
    return IgcCollection::collinearity_residual_jacobian(Image_index, Gc,
                                                         Ic_actual);
  // Otherwise, do an optimized calculation
  range_check(Image_index, 0, number_image());
  // The jacobian calculated by the ImageGroundConnection is relative
  // to those parameters only, we need to translate to the full jacobian.
  int nvar = parameter_subset().rows();
  int cstart = 0;
  for(int i = 0; i < Image_index; ++i)
    cstart += igc_list[static_cast<std::size_t>(i)]->parameter_subset().rows();
  int cend = cstart + igc_list[static_cast<std::size_t>(Image_index)]
                          ->parameter_subset()
                          .rows();
  Array<double, 2> jac = igc_list[static_cast<std::size_t>(Image_index)]
                             ->collinearity_residual_jacobian(Gc, Ic_actual);
  Array<double, 2> jac_res(2, nvar + 3);
  jac_res = 0;
  jac_res(Range::all(), Range(jac_res.cols() - 3, toEnd)) =
      jac(Range::all(), Range(jac.cols() - 3, toEnd));
  if(cend > cstart)
    jac_res(Range::all(), Range(cstart, cend - 1)) =
        jac(Range::all(), Range(0, jac.cols() - 4));
  return jac_res;
}

//-----------------------------------------------------------------------
/// The jacobian of the image coordinates with respect to the parameters
/// of the whole collection: a column per parameter of the collection.
/// With assume_igc_independent each image has a gradient of its own
/// parameters only (add_identity_gradient), so its columns are placed
/// at that image's parameters and the others are 0, as
/// collinearity_residual_jacobian does (finding 50: this returned the
/// image's own columns, which read as the collection's put image 1's
/// derivatives on image 0's parameters).
//-----------------------------------------------------------------------

blitz::Array<double, 2>
IgcArray::image_coordinate_jac_parm(int Image_index,
                                    const CartesianFixed& Gc) const
{
  if(!assume_igc_independent_)
    return IgcCollection::image_coordinate_jac_parm(Image_index, Gc);
  range_check(Image_index, 0, number_image());
  int nvar = parameter_subset().rows();
  int cstart = 0;
  for(int i = 0; i < Image_index; ++i)
    cstart += igc_list[static_cast<std::size_t>(i)]->parameter_subset().rows();
  int nimg = igc_list[static_cast<std::size_t>(Image_index)]
                 ->parameter_subset()
                 .rows();
  Array<double, 2> jac = igc_list[static_cast<std::size_t>(Image_index)]
                             ->image_coordinate_jac_parm(Gc);
  Array<double, 2> res(2, nvar);
  res = 0;
  // No gradient set (0 columns): the jacobian is 0, as before
  if(jac.cols() == 0 || nimg == 0)
    return res;
  if(jac.cols() != nimg) {
    Exception e;
    e << "IgcArray::image_coordinate_jac_parm: image " << Image_index
      << " has a jacobian with " << jac.cols() << " columns, but " << nimg
      << " parameters. Call add_identity_gradient on the IgcArray "
      << "first.";
    throw e;
  }
  res(Range::all(), Range(cstart, cstart + nimg - 1)) = jac;
  return res;
}

void IgcArray::add_identity_gradient()
{
  if(assume_igc_independent_)
    // For IgcArray, add the identity gradient to all contained classes.
    for(const std::shared_ptr<ImageGroundConnection>& igc : igc_list)
      igc->add_identity_gradient();
  else
    // Otherwise, to the full calculation we do in WithParameter
    WithParameterNested::add_identity_gradient();
}
