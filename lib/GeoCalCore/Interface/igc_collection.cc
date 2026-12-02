#include "igc_collection.h"
#include "geocal_serialize_support.h"
using namespace GeoCal;

#ifdef GEOCAL_HAVE_BOOST_SERIALIZATION
template<class Archive>
void IgcCollection::serialize(Archive& UNUSED(ar),
                              const unsigned int UNUSED(version))
{
  GEOCAL_GENERIC_BASE(IgcCollection);
  GEOCAL_GENERIC_BASE(WithParameter);
  GEOCAL_BASE(IgcCollection, WithParameter);
}

GEOCAL_IMPLEMENT(IgcCollection);
#endif

//-----------------------------------------------------------------------
/// Return the Jacobian of the image coordinates with respect to the
/// parameters, calculated by taking a finite difference.
///
/// This changes the parameters while it runs, and puts them back before
/// returning (or throwing), so nothing else may use this object then.
//-----------------------------------------------------------------------

blitz::Array<double, 2> IgcCollection::image_coordinate_jac_parm_fd(
    int Image_index, const CartesianFixed& Gc,
    const blitz::Array<double, 1>& Pstep)
{
  blitz::Array<double, 1> p0 = parameter_subset();
  // The parameters with their gradients, put back at the end (a set of
  // plain values drops the gradients, P16 S7)
  ArrayAd<double, 1> p0_ad = parameter_with_derivative();
  if(p0.rows() != Pstep.rows())
    throw Exception("Pstep needs to be the size of parameter_subset");
  ImageCoordinate ic0 = image_coordinate(Image_index, Gc);
  blitz::Array<double, 2> res(2, Pstep.rows());
  try {
    for(int i = 0; i < Pstep.rows(); ++i) {
      blitz::Array<double, 1> p(p0.copy());
      p(i) += Pstep(i);
      parameter_subset(p);
      ImageCoordinate ic = image_coordinate(Image_index, Gc);
      res(0, i) = (ic.line - ic0.line) / Pstep(i);
      res(1, i) = (ic.sample - ic0.sample) / Pstep(i);
    }
  } catch(...) {
    restore_parameter(*this, p0, p0_ad);
    throw;
  }
  restore_parameter(*this, p0, p0_ad);
  return res;
}
