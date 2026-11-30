#include "tie_point.h"
#include "geocal_quaternion.h"
#include "geocal_serialize_support.h"
#include "ibis_file.h"
#include "geocal_thread_pool.h"
#include <algorithm>
#include <memory>
#include <stdexcept>
#include <cmath>

using namespace GeoCal;

#ifdef GEOCAL_HAVE_BOOST_SERIALIZATION
template<class Archive>
void TiePoint::serialize(Archive& ar, const unsigned int UNUSED(version))
{
  GEOCAL_GENERIC_BASE(TiePoint);
  ar& GEOCAL_NVP_(id) & GEOCAL_NVP_(is_gcp) & GEOCAL_NVP_(ground_location) &
      GEOCAL_NVP_(ic) & GEOCAL_NVP_(line_sigma) & GEOCAL_NVP_(sample_sigma);
}

template<class Archive>
void TiePointCollection::serialize(Archive& ar,
                                   const unsigned int UNUSED(version))
{
  GEOCAL_GENERIC_BASE(TiePointCollection);
  GEOCAL_BASE(TiePointCollection, TiePointVector);
  ar& GEOCAL_BASE_OBJECT_NVP(TiePointVector);
}

GEOCAL_IMPLEMENT(TiePoint);
GEOCAL_IMPLEMENT(TiePointCollection);
#endif

//-----------------------------------------------------------------------
/// Copy constructor. We make a deep copy of everything.
//-----------------------------------------------------------------------

TiePoint::TiePoint(const TiePoint& Tp)
  : GenericObject(Tp), Printable<TiePoint>(Tp), id_(Tp.id_),
    is_gcp_(Tp.is_gcp_), ic_(Tp.ic_.size()), line_sigma_(Tp.line_sigma_.copy()),
    sample_sigma_(Tp.sample_sigma_.copy())
{
  // A tie point doesn't have a ground location until one is set.
  if(Tp.ground_location_)
    ground_location_ = Tp.ground_location_->convert_to_cf();
  for(std::size_t i = 0; i < ic_.size(); ++i)
    if(Tp.ic_[i])
      ic_[i] = std::make_shared<ImageCoordinate>(*Tp.ic_[i]);
}

//-----------------------------------------------------------------------
/// Assignment. We make a deep copy of everything.
//-----------------------------------------------------------------------

TiePoint& TiePoint::operator=(const TiePoint& Tp)
{
  // Copy first, then take over the copy's data. This handles self
  // assignment, and nothing of the old value is left (an image the
  // source has no coordinate for used to keep its old one).
  TiePoint t(Tp);
  id_ = t.id_;
  is_gcp_ = t.is_gcp_;
  ground_location_ = t.ground_location_;
  ic_.swap(t.ic_);
  line_sigma_.reference(t.line_sigma_);
  sample_sigma_.reference(t.sample_sigma_);
  return *this;
}

//-----------------------------------------------------------------------
/// Print to a stream.
//-----------------------------------------------------------------------

void TiePoint::print(std::ostream& Os) const
{
  Os << "TiePoint\n"
     << "  Id:              " << id() << "\n"
     << "  Is GCP:          " << (is_gcp() ? "True" : "False") << "\n"
     << "  Ground location: ";
  if(ground_location())
    Os << *ground_location() << "\n";
  else
    Os << "None\n";
  Os << "  Image coordinate:\n";
  for(int i = 0; i < number_image(); ++i) {
    Os << "     ";
    if(image_coordinate(i))
      Os << *image_coordinate(i) << ", " << line_sigma(i) << ", "
         << sample_sigma(i) << "\n";
    else
      Os << "None\n";
  }
}

//-----------------------------------------------------------------------
/// This repackages the image_coordinate, in a better way for doing
/// such things as plotting. We return a 2D array with the first row
/// being the image line and the second the image sample. The columns
/// are the image indexes. For image locations that are missing, we
/// return a NaN.
///
/// This is really intended for use by python, I'm not sure this would
/// be of much use in C++.
//-----------------------------------------------------------------------

blitz::Array<double, 2> TiePoint::ic() const
{
  blitz::Array<double, 2> res(2, number_image());
  double nanv = nan("");
  for(int i = 0; i < number_image(); ++i)
    if(ic_[static_cast<std::size_t>(i)]) {
      res(0, i) = ic_[static_cast<std::size_t>(i)]->line;
      res(1, i) = ic_[static_cast<std::size_t>(i)]->sample;
    } else {
      res(0, i) = nanv;
      res(1, i) = nanv;
    }
  return res;
}

//-----------------------------------------------------------------------
/// Like ic, but return line and sample sigma.
//-----------------------------------------------------------------------

blitz::Array<double, 2> TiePoint::ic_sigma() const
{
  blitz::Array<double, 2> res(2, number_image());
  double nanv = nan("");
  for(int i = 0; i < number_image(); ++i)
    if(ic_[static_cast<std::size_t>(i)]) {
      res(0, i) = line_sigma_(i);
      res(1, i) = sample_sigma_(i);
    } else {
      res(0, i) = nanv;
      res(1, i) = nanv;
    }
  return res;
}

//-----------------------------------------------------------------------
/// Like ic, but uses the supplied igccol to predict the image
/// location given our current ground position.
//-----------------------------------------------------------------------

blitz::Array<double, 2> TiePoint::ic_pred(const IgcCollection& Igccol) const
{
  // Finding 155: this used to dereference a null ground location
  if(!ground_location()) {
    Exception e;
    e << "TiePoint " << id() << " has no ground location, which ic_pred "
      << "and ic_diff need";
    throw e;
  }
  blitz::Array<double, 2> res(2, number_image());
  double nanv = nan("");
  for(int i = 0; i < number_image(); ++i)
    if(ic_[static_cast<std::size_t>(i)]) {
      ImageCoordinate icp = Igccol.image_coordinate(i, *ground_location());
      res(0, i) = icp.line;
      res(1, i) = icp.sample;
    } else {
      res(0, i) = nanv;
      res(1, i) = nanv;
    }
  return res;
}

//-----------------------------------------------------------------------
/// Difference between observed and predicted image coordinates
//-----------------------------------------------------------------------

blitz::Array<double, 2> TiePoint::ic_diff(const IgcCollection& Igccol) const
{
  blitz::Array<double, 2> res(2, number_image());
  res = ic() - ic_pred(Igccol);
  return res;
}

//-----------------------------------------------------------------------
/// Number of image locations over all the tie points (each tie point's
/// number_image_location()). This is the number of residual pairs
/// collinearity_residual returns.
//-----------------------------------------------------------------------

int TiePointCollection::number_image_location() const
{
  int res = 0;
  for(const std::shared_ptr<TiePoint>& tp : *this) {
    if(!tp)
      throw Exception("TiePointCollection has a null tie point");
    res += tp->number_image_location();
  }
  return res;
}

//-----------------------------------------------------------------------
/// Call F(Tie_point_index, Image_index, Location_index) for every image
/// location, where Location_index counts the image locations in order
/// (tie point by tie point, image by image). The tie points are split
/// over Number_task tasks in the ThreadPool (-1 means 4 x the number
/// of threads), if Igccol and every ground location are thread safe;
/// otherwise this runs serially (and is counted in
/// ThreadPool::serial_run_count).
//-----------------------------------------------------------------------

template<class F>
void TiePointCollection::for_each_location(
    const IgcCollection& Igccol,
    const std::vector<std::shared_ptr<GroundCoordinate>>& Ground_location,
    int Number_task, F f) const
{
  if(Ground_location.size() != size())
    throw Exception("Ground_location needs one entry per tie point");
  int ntp = static_cast<int>(size());
  // Where each tie point's image locations start.
  std::vector<int> start(size() + 1, 0);
  for(std::size_t i = 0; i < size(); ++i) {
    if(!(*this)[i])
      throw Exception("TiePointCollection has a null tie point");
    const TiePoint& tp = *(*this)[i];
    if(tp.number_image() > Igccol.number_image())
      throw Exception("Tie point has more images than the IgcCollection");
    if(!Ground_location[i])
      throw Exception("Ground_location can't be null");
    // The residuals are divided by the sigmas (a sigma <= 0, e.g. read
    // from an old file, is an error, not a location to skip)
    for(int j = 0; j < tp.number_image(); ++j)
      if(tp.image_coordinate(j))
        TiePoint::check_sigma(tp.line_sigma(j), tp.sample_sigma(j));
    start[i + 1] = start[i] + tp.number_image_location();
  }
  ThreadPool& tpool = ThreadPool::thread_pool();
  int ntask =
      (Number_task >= 0 ? std::max(Number_task, 1) : 4 * tpool.number_thread());
  if(ntask > 1 && ntp > 1 && tpool.number_thread() > 1 &&
     !ThreadPool::run_serially()) {
    // The tasks call const functions of Igccol and read the ground
    // locations and tie points. The tie points aren't GenericObjects;
    // the caller doesn't change them while this runs.
    bool safe = Igccol.thread_safety() == ThreadSafety::THREAD_SAFE;
    for(const auto& g : Ground_location)
      safe = safe && g->thread_safety() == ThreadSafety::THREAD_SAFE;
    if(!safe) {
      ThreadPool::count_serial_run();
      ntask = 1;
    }
  }
  parallel_row_blocks(ntp, ntask, [&](int, int istart, int iend) {
    for(int i = istart; i < iend; ++i) {
      auto ui = static_cast<std::size_t>(i);
      const TiePoint& tp = *(*this)[ui];
      int k = start[ui];
      for(int j = 0; j < tp.number_image(); ++j)
        if(tp.image_coordinate(j))
          f(i, j, k++);
    }
  });
}

//-----------------------------------------------------------------------
/// The collinearity residuals of every image location, as the
/// simultaneous bundle adjustment uses them: for each tie point i (with
/// ground location Ground_location[i]) and each image j it has an
/// image coordinate in, Igccol.collinearity_residual(j, ...) divided by
/// the line and sample sigma, in that order. So the result has
/// 2 x number_image_location() entries. A location whose residual
/// can't be calculated gets 0: a geocal Exception or a
/// std::runtime_error, what python saw as a RuntimeError. Other
/// exceptions (and a python error raised in a python IgcCollection) are
/// passed on.
///
/// The tie points are split over Number_task tasks in the ThreadPool
/// (-1 means 4 x the number of threads) if Igccol and the ground
/// locations are marked thread safe, and otherwise done serially. The
/// result doesn't depend on the number of tasks.
//-----------------------------------------------------------------------

blitz::Array<double, 1> TiePointCollection::collinearity_residual(
    const IgcCollection& Igccol,
    const std::vector<std::shared_ptr<GroundCoordinate>>& Ground_location,
    int Number_task) const
{
  blitz::Array<double, 1> res(2 * number_image_location());
  res = 0;
  for_each_location(
      Igccol, Ground_location, Number_task, [&](int I, int J, int K) {
        const TiePoint& tp = *(*this)[static_cast<std::size_t>(I)];
        try {
          blitz::Array<double, 1> r = Igccol.collinearity_residual(
              J, *Ground_location[static_cast<std::size_t>(I)],
              *tp.image_coordinate(J));
          // Times 1 / sigma, as the python SBA did, for the same bits.
          res(2 * K) = r(0) * (1.0 / tp.line_sigma(J));
          res(2 * K + 1) = r(1) * (1.0 / tp.sample_sigma(J));
        } catch(const Exception&) {
          res(2 * K) = 0;
          res(2 * K + 1) = 0;
        } catch(const std::runtime_error&) {
          res(2 * K) = 0;
          res(2 * K + 1) = 0;
        }
      });
  return res;
}

//-----------------------------------------------------------------------
/// The jacobians of collinearity_residual: entry (K, 0 or 1, ...) is
/// row 2K or 2K + 1 of Igccol.collinearity_residual_jacobian for image
/// location K, divided by the line or sample sigma. Its columns are
/// those of the jacobian: Igccol's parameter subset, then the 3 ground
/// location coordinates. Call Igccol.add_identity_gradient() first. A
/// location whose connection fails (ImageGroundConnectionFailed) gets
/// zeros; any other exception is passed on.
///
/// Number_task is as for collinearity_residual; the result doesn't
/// depend on it.
//-----------------------------------------------------------------------

blitz::Array<double, 3> TiePointCollection::collinearity_residual_jacobian(
    const IgcCollection& Igccol,
    const std::vector<std::shared_ptr<GroundCoordinate>>& Ground_location,
    int Number_task) const
{
  int ncol = Igccol.parameter_subset().rows() + 3;
  blitz::Array<double, 3> res(number_image_location(), 2, ncol);
  res = 0;
  for_each_location(
      Igccol, Ground_location, Number_task, [&](int I, int J, int K) {
        const TiePoint& tp = *(*this)[static_cast<std::size_t>(I)];
        blitz::Array<double, 2> jac;
        try {
          jac.reference(Igccol.collinearity_residual_jacobian(
              J, *Ground_location[static_cast<std::size_t>(I)],
              *tp.image_coordinate(J)));
        } catch(const ImageGroundConnectionFailed&) {
          return;
        }
        if(jac.rows() != 2 || jac.cols() != ncol)
          throw Exception("collinearity_residual_jacobian has the wrong "
                          "size (call add_identity_gradient first)");
        res(K, 0, blitz::Range::all()) =
            jac(0, blitz::Range::all()) * (1.0 / tp.line_sigma(J));
        res(K, 1, blitz::Range::all()) =
            jac(1, blitz::Range::all()) * (1.0 / tp.sample_sigma(J));
      });
  return res;
}

//-----------------------------------------------------------------------
/// Number of gcps.
//-----------------------------------------------------------------------
int TiePointCollection::number_gcp() const
{
  int res = 0;
  for(const std::shared_ptr<TiePoint>& tp : *this)
    if(tp->is_gcp())
      ++res;
  return res;
}

//-----------------------------------------------------------------------
/// Print to a stream.
//-----------------------------------------------------------------------

void TiePointCollection::print(std::ostream& Os) const
{
  Os << "TiePointCollection\n"
     << "  Total number tp: " << size() << "\n"
     << "  Number GCPs:     " << number_gcp() << "\n";
}

//-----------------------------------------------------------------------
/// Add tiepoints from a IBIS file like one passed to geomv. This is a
/// bit of a specific function, but it can be useful to treat the grid
/// geomv uses (usually created with tieconv) as a set of tiepoints.
///
/// We assume that the 4 columns in (newline,newsamp,oldline,oldsamp)
/// order. We take in the New_image to translate newline,newsamp to
/// a ground location, and oldline,oldsamp are the image
/// coordinates. So this gives a tiepoint in the old image that can we
/// used to map it to the new image.
//-----------------------------------------------------------------------

void TiePointCollection::add_ibis_file(
    const std::string& Ibis_fname,
    const std::shared_ptr<RasterImage>& New_image,
    const std::shared_ptr<Dem>& D)
{
  IbisFile f(Ibis_fname);
  for(int i = 0; i < f.number_row(); ++i) {
    std::shared_ptr<GroundCoordinate> gc;
    if(D)
      gc = New_image->ground_coordinate(
          ImageCoordinate(
              VicarImageCoordinate(f.data<double>(i, 0), f.data<double>(i, 1))),
          *D);
    else
      gc = New_image->ground_coordinate(ImageCoordinate(
          VicarImageCoordinate(f.data<double>(i, 0), f.data<double>(i, 1))));
    std::shared_ptr<TiePoint> tp = std::make_shared<TiePoint>(1);
    tp->id(i + 1);
    tp->is_gcp(true);
    tp->ground_location(gc->convert_to_cf());
    VicarImageCoordinate ic(f.data<double>(i, 2), f.data<double>(i, 3));
    tp->image_coordinate(0, std::make_shared<ImageCoordinate>(ic));
    push_back(tp);
  }
}

//-----------------------------------------------------------------------
/// Write out data as a blitz::Array that can be ingested by pandas
/// dataframe. Can do this all in python, but the C++ is much faster.
///
/// This returns "ID", "Is_GCP", "Longitude (deg)", "Latitude (deg)",
/// "Height (m)". If Ref_image is not null, then returns
/// "Reference Line", "Reference Sample". Then we return "Line Image %d"
/// "Sample Image %d" "Line Sigma Image %d" "Sample Sigma Image %d"
/// for each image in the tiepoints (as many as the tie point with the
/// most images has; NaN past a tie point's own). An empty collection gives an array
/// with no rows (and no image columns), and a tie point without a
/// ground location has NaN for it (and the reference image location).
//-----------------------------------------------------------------------

blitz::Array<double, 2> TiePointCollection::data_array(
    const std::shared_ptr<RasterImage>& Ref_image) const
{
  double nanv = nan("");
  // The largest image count of the tie points, so none is dropped (bug
  // hunt finding 185: it came from the first tie point); a tie point
  // with fewer images has NaN for the rest.
  int numimg = 0;
  for(const std::shared_ptr<TiePoint>& tp : *this)
    numimg = std::max(numimg, tp->number_image());
  int numcol = 5 + numimg * 4;
  if(Ref_image)
    numcol += 2;
  blitz::Array<double, 2> res(static_cast<int>(size()), numcol);
  for(int i = 0; i < res.rows(); ++i) {
    std::shared_ptr<TiePoint> tp = (*this)[static_cast<std::size_t>(i)];
    res(i, 0) = tp->id();
    res(i, 1) = (tp->is_gcp() ? 1 : 0);
    std::shared_ptr<GroundCoordinate> gc = tp->ground_location();
    // Geodetic latitude and height above the ellipsoid (planetocentric
    // for a planet) whatever class gc is: lat_lon_height converts a
    // Geocentric (finding 59's check of the latitude() callers)
    double lat = nanv, lon = nanv, h = nanv;
    if(gc)
      gc->lat_lon_height(lat, lon, h);
    res(i, 2) = lon;
    res(i, 3) = lat;
    res(i, 4) = h;
    int j = 5;
    if(Ref_image) {
      if(gc) {
        ImageCoordinate ic = Ref_image->coordinate(*gc);
        res(i, 5) = ic.line;
        res(i, 6) = ic.sample;
      } else {
        res(i, 5) = nanv;
        res(i, 6) = nanv;
      }
      j += 2;
    }
    for(int ii = 0; ii < numimg; ++ii) {
      std::shared_ptr<ImageCoordinate> ic;
      if(ii < tp->number_image())
        ic = tp->image_coordinate(ii);
      if(ic) {
        res(i, j) = ic->line;
        res(i, j + 1) = ic->sample;
        res(i, j + 2) = tp->line_sigma(ii);
        res(i, j + 3) = tp->sample_sigma(ii);
      } else {
        res(i, j) = nanv;
        res(i, j + 1) = nanv;
        res(i, j + 2) = nanv;
        res(i, j + 3) = nanv;
      }
      j += 4;
    }
  }
  return res;
}
