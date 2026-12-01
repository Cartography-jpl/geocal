#include "rsm_rp_plus_grid.h"
#include "image_ground_connection.h"
#include "coordinate_converter.h"
#include "ostream_pad.h"
#include "geocal_serialize_support.h"

using namespace GeoCal;
using namespace blitz;

#ifdef GEOCAL_HAVE_BOOST_SERIALIZATION
template<class Archive>
void RsmRpPlusGrid::save(Archive& ar,
                         [[maybe_unused]] const unsigned int version) const
{
  ar& GEOCAL_BASE_OBJECT_NVP(RsmBase) & GEOCAL_NVP(rp) & GEOCAL_NVP(rgrid);
}

template<class Archive>
void RsmRpPlusGrid::load(Archive& ar, const unsigned int version)
{
  ar& GEOCAL_BASE_OBJECT_NVP(RsmBase) & GEOCAL_NVP(rp);
  // Version 0 held a RsmGrid only
  if(version == 0) {
    std::shared_ptr<RsmGrid> g;
    ar& GEOCAL_NVP2("rgrid", g);
    rgrid = g;
  } else
    ar& GEOCAL_NVP(rgrid);
}

GEOCAL_SPLIT_IMPLEMENT(RsmRpPlusGrid);
#endif

//-----------------------------------------------------------------------
/// Apply the grid to the given X, Y, and Z value.
//-----------------------------------------------------------------------

ImageCoordinate RsmRpPlusGrid::image_coordinate(double X, double Y,
                                                double Z) const
{
  ImageCoordinate ic = rp->image_coordinate(X, Y, Z);
  ImageCoordinate ic_corr = grid_at(X, Y, Z).image_coordinate(X, Y, Z, true);
  //  std::cerr << "Ic: " << ic << " Ic_corr: " << ic_corr << "\n";
  ic.line += ic_corr.line;
  ic.sample += ic_corr.sample;
  return ic;
}

//-----------------------------------------------------------------------
/// Apply the grid to the given X, Y, and Z value. This
/// converts a whole array of points at once. The results have the
/// first dimension of size 2, the first value is the line and the
/// second the sample.
//-----------------------------------------------------------------------

blitz::Array<double, 2>
RsmRpPlusGrid::image_coordinate(const blitz::Array<double, 1>& X,
                                const blitz::Array<double, 1>& Y,
                                const blitz::Array<double, 1>& Z) const
{
  if(X.rows() != Y.rows() || X.rows() != Z.rows())
    throw Exception("X, Y, and Z need to be the same size");
  Array<double, 2> res(2, X.rows());
  for(int i = 0; i < X.rows(); ++i) {
    ImageCoordinate ic = image_coordinate(X(i), Y(i), Z(i));
    res(0, i) = ic.line;
    res(1, i) = ic.sample;
  }
  return res;
}

//-----------------------------------------------------------------------
/// Apply the grid to the given X, Y, and Z value. This
/// converts a whole array of points at once. The results have the
/// first dimension of size 2, the first value is the line and the
/// second the sample.
//-----------------------------------------------------------------------

blitz::Array<double, 3>
RsmRpPlusGrid::image_coordinate(const blitz::Array<double, 2>& X,
                                const blitz::Array<double, 2>& Y,
                                const blitz::Array<double, 2>& Z) const
{
  if(X.rows() != Y.rows() || X.rows() != Z.rows() || X.cols() != Y.cols() ||
     X.cols() != Z.cols())
    throw Exception("X, Y, and Z need to be the same size");
  Array<double, 3> res(2, X.rows(), X.cols());
  for(int i = 0; i < X.rows(); ++i)
    for(int j = 0; j < X.cols(); ++j) {
      ImageCoordinate ic = image_coordinate(X(i, j), Y(i, j), Z(i, j));
      res(0, i, j) = ic.line;
      res(1, i, j) = ic.sample;
    }
  return res;
}

//-----------------------------------------------------------------------
/// Apply the grid to the given X, Y, and Z value. This
/// converts a whole array of points at once. The results have the
/// first dimension of size 2, the first value is the line and the
/// second the sample.
//-----------------------------------------------------------------------

blitz::Array<double, 4>
RsmRpPlusGrid::image_coordinate(const blitz::Array<double, 3>& X,
                                const blitz::Array<double, 3>& Y,
                                const blitz::Array<double, 3>& Z) const
{
  if(X.rows() != Y.rows() || X.rows() != Z.rows() || X.cols() != Y.cols() ||
     X.cols() != Z.cols() || X.depth() != Y.depth() || X.depth() != Z.depth())
    throw Exception("X, Y, and Z need to be the same size");
  Array<double, 4> res(2, X.rows(), X.cols(), X.depth());
  for(int i = 0; i < X.rows(); ++i)
    for(int j = 0; j < X.cols(); ++j)
      for(int k = 0; k < X.depth(); ++k) {
        ImageCoordinate ic =
            image_coordinate(X(i, j, k), Y(i, j, k), Z(i, j, k));
        res(0, i, j, k) = ic.line;
        res(1, i, j, k) = ic.sample;
      }
  return res;
}

//-----------------------------------------------------------------------
/// Generate a RsmRpPlusGrid that approximates the calculation
/// done by a ImageGroundConnection.  We determine that X, Y, and Z
/// range to use automatically to cover the range given by the
/// ImageGroundConnection.
///
/// To support sections, you can pass in a restricted number of
/// line/samples to fit over.
//-----------------------------------------------------------------------

void RsmRpPlusGrid::fit(const ImageGroundConnection& Igc,
                        const CoordinateConverter& Cconv, double Min_height,
                        double Max_height, int Min_line, int Max_line,
                        int Min_sample, int Max_sample,
                        [[maybe_unused]] std::optional<double> Max_error)
{
  auto g = std::dynamic_pointer_cast<RsmGrid>(rgrid);
  if(!g)
    throw Exception("RsmRpPlusGrid::fit is only implemented for a single "
                    "RsmGrid correction grid, not a RsmMultiSection");
  // The rational polynomial is a first approximation the grid corrects,
  // so it is fitted with no maximum error (Max_error is for a rational
  // polynomial that is the whole model, see RsmBase::fit).
  rp->fit(Igc, Cconv, Min_height, Max_height, Min_line, Max_line, Min_sample,
          Max_sample, std::nullopt);
  g->fit_corr(Igc, Cconv, *rp);
}

//-----------------------------------------------------------------------
/// The RsmGrid of the correction grid to use at the given point: the
/// grid, or the section of a multi-section grid.
//-----------------------------------------------------------------------

const RsmGrid& RsmRpPlusGrid::grid_at(double X, double Y, double Z) const
{
  const auto* g = dynamic_cast<const RsmGrid*>(rgrid.get());
  if(!g) {
    const auto* ms = dynamic_cast<const RsmMultiSection*>(rgrid.get());
    if(ms)
      g = dynamic_cast<const RsmGrid*>(ms->section_xyz(X, Y, Z).get());
  }
  if(!g)
    throw TypeError("RsmRpPlusGrid correction grid needs to be a RsmGrid "
                    "or a RsmMultiSection of RsmGrid");
  return *g;
}

//-----------------------------------------------------------------------
/// This the jacobian of the line, sample with respect to X, Y, Z.
/// This is a 2x3 matrix.
//-----------------------------------------------------------------------

blitz::Array<double, 2>
RsmRpPlusGrid::image_coordinate_jacobian(double X, double Y, double Z) const
{
  Array<double, 2> res = rp->image_coordinate_jacobian(X, Y, Z);
  res += grid_at(X, Y, Z).image_coordinate_jacobian(X, Y, Z, true);
  return res;
}

//-----------------------------------------------------------------------
/// Print to stream.
//-----------------------------------------------------------------------

void RsmRpPlusGrid::print(std::ostream& Os) const
{
  OstreamPad opad(Os, "    ");
  Os << "RsmRpPlusGrid:\n"
     << "  Rational Polynomial:\n";
  opad << *rp << "\n";
  opad.strict_sync();
  Os << "  Grid:\n";
  opad << *rgrid << "\n";
  opad.strict_sync();
}
