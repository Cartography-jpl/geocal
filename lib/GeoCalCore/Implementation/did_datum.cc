#include "did_datum.h"
#include "geocal_serialize_support.h"
#include <algorithm>
#include <cmath>
#include <memory>
using namespace GeoCal;

#ifdef GEOCAL_HAVE_BOOST_SERIALIZATION
template<class Archive>
void DidDatum::save(Archive& ar,
                    [[maybe_unused]] const unsigned int version) const
{
  GEOCAL_GENERIC_BASE(Datum);
  GEOCAL_BASE(DidDatum, Datum);
  // The name to write for this archive (ArchivePath::save_name).
  std::string fname = fname_.save_name();
  ar& GEOCAL_NVP(fname);
}

template<class Archive>
void DidDatum::load(Archive& ar, [[maybe_unused]] const unsigned int version)
{
  GEOCAL_GENERIC_BASE(Datum);
  GEOCAL_BASE(DidDatum, Datum);
  std::string fname;
  ar& GEOCAL_NVP(fname);
  initialize(fname);
}

GEOCAL_SPLIT_IMPLEMENT(DidDatum);
#endif

const int msl_number_row = 2160;
const int msl_number_col = 4320;

//-----------------------------------------------------------------------
/// This creates a DidDatum.  This takes the name of the mean sea
/// level data, i.e.,
/// /data/bank/anc/DID/MeanSeaLevel/current/geoid_2160h_4320w.half
//-----------------------------------------------------------------------

DidDatum::DidDatum(const std::string& Fname)
{
  initialize(Fname);
}

void DidDatum::initialize(const std::string& Fname)
{
  // Relative to the directory of the archive being read, if any
  // (ArchivePath). The data is a raw file, so every name is a path.
  fname_ = ArchivePath(Fname, true);
  mi_ = MapInfo(std::shared_ptr<CoordinateConverter>(new GeodeticConverter),
                -180, 90, 180, -90, msl_number_col, msl_number_row);
  msl_ = std::make_shared<MemoryMapArray<char, 3>>(
      fname_.resolved(), blitz::shape(msl_number_row, msl_number_col, 2));
}

//-----------------------------------------------------------------------
/// The grid point nearest map pixel coordinates y and x. The grid covers
/// the globe: the rows are clamped at the poles (latitude -90 is half a
/// pixel past the last row's centre) and the columns wrap at the date
/// line (longitude 180 is longitude -180).
//-----------------------------------------------------------------------

int DidDatum::nearest_row(double Y) const
{
  if(!std::isfinite(Y))
    throw Exception("DidDatum: undulation at a coordinate that isn't finite");
  return std::clamp(static_cast<int>(floor(Y + 0.5)), 0,
                    mi_.number_y_pixel() - 1);
}

int DidDatum::nearest_col(double X) const
{
  if(!std::isfinite(X))
    throw Exception("DidDatum: undulation at a coordinate that isn't finite");
  int n = mi_.number_x_pixel();
  int col = static_cast<int>(floor(X + 0.5)) % n;
  if(col < 0)
    col += n;
  return col;
}

//-----------------------------------------------------------------------
/// Undulation, which is the distance form mean sea level to the
/// reference ellipsoid, for the given ground location. This is in
/// meters.
//-----------------------------------------------------------------------

double DidDatum::undulation(const GroundCoordinate& Gc) const
{

  //-----------------------------------------------------------------------
  // We find the data point closest to the given coordinate. We don't do
  // any interpolation.
  //-----------------------------------------------------------------------

  double x, y;
  mi_.coordinate(Gc, x, y);
  int row = nearest_row(y);
  int col = nearest_col(x);

  //-----------------------------------------------------------------------
  // We assemble the results from the byte level, so there isn't any
  // endian problems.
  //-----------------------------------------------------------------------

  int res = (static_cast<int>(msl_->data()(row, col, 0))) << 8 |
            msl_->data()(row, col, 1);
  return res;
}

double DidDatum::undulation(const Geodetic& Gc) const
{

  //-----------------------------------------------------------------------
  // We find the data point closest to the given coordinate. We don't do
  // any interpolation.
  //-----------------------------------------------------------------------

  double x, y;
  mi_.coordinate(Gc, x, y);
  int row = nearest_row(y);
  int col = nearest_col(x);

  //-----------------------------------------------------------------------
  // We assemble the results from the byte level, so there isn't any
  // endian problems.
  //-----------------------------------------------------------------------

  int res = (static_cast<int>(msl_->data()(row, col, 0))) << 8 |
            msl_->data()(row, col, 1);
  return res;
}
