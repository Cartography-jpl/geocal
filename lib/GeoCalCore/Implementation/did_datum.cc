#include "did_datum.h"
#include "geocal_serialize_support.h"
#include <cmath>

using namespace GeoCal;

#ifdef GEOCAL_HAVE_BOOST_SERIALIZATION
template<class Archive>
void DidDatum::save(Archive & ar, const unsigned int version) const
{
  GEOCAL_GENERIC_BASE(Datum);
  GEOCAL_BASE(DidDatum, Datum);
  std::string fname = file_name();
  ar & GEOCAL_NVP(fname);
}

template<class Archive>
void DidDatum::load(Archive & ar, const unsigned int version)
{
  GEOCAL_GENERIC_BASE(Datum);
  GEOCAL_BASE(DidDatum, Datum);
  std::string fname;
  ar & GEOCAL_NVP(fname);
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
  mi_ = MapInfo(boost::shared_ptr<CoordinateConverter>(new GeodeticConverter),
		-180, 90, 180, -90, msl_number_col, msl_number_row);
  msl_.reset(new MemoryMapArray<char, 3>(Fname, boost::extents[msl_number_row][msl_number_col][2]));
}

// The grid point nearest map pixel coordinates y and x. The grid covers
// the globe: a row past the first or last (the half pixel at a pole) is
// that row, and a column past the date line wraps (longitude 180 is
// longitude -180). These read outside the data before (bug hunt
// finding 56, DidDatum part); points inside the grid are unchanged.
static int did_datum_row(double Y)
{
  if(!std::isfinite(Y))
    throw Exception("DidDatum: undulation at a coordinate that isn't finite");
  int row = (int) floor(Y + 0.5);
  if(row < 0)
    row = 0;
  if(row > msl_number_row - 1)
    row = msl_number_row - 1;
  return row;
}

static int did_datum_col(double X)
{
  if(!std::isfinite(X))
    throw Exception("DidDatum: undulation at a coordinate that isn't finite");
  int col = (int) floor(X + 0.5);
  if(col < 0 || col >= msl_number_col) {
    col = col % msl_number_col;
    if(col < 0)
      col += msl_number_col;
  }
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
  int row = did_datum_row(y);
  int col = did_datum_col(x);

//-----------------------------------------------------------------------
// We assemble the results from the byte level, so there isn't any
// endian problems.
//-----------------------------------------------------------------------

  int res = ((int) msl_->data()[row][col][0]) << 8 | msl_->data()[row][col][1];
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
  int row = did_datum_row(y);
  int col = did_datum_col(x);

//-----------------------------------------------------------------------
// We assemble the results from the byte level, so there isn't any
// endian problems.
//-----------------------------------------------------------------------

  int res = ((int) msl_->data()[row][col][0]) << 8 | msl_->data()[row][col][1];
  return res;
}
