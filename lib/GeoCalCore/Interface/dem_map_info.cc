#include "dem_map_info.h"
#include "geocal_serialize_support.h"
#include "planet_coordinate.h"
#include "bilinear_interpolate.h"
#include <cmath>
#include <array>

using namespace GeoCal;

namespace {
// The DemMapInfo whose intersect is running in this thread, if any.
// Its height functions then don't treat a point outside the DEM (or a
// no data value) as an error. Other threads using the object aren't
// affected; so if intersect ever handed its search to the thread pool,
// this wouldn't reach the workers.
thread_local const DemMapInfo* intersect_running = nullptr;
} // namespace

//-----------------------------------------------------------------------
/// outside_dem_is_error, except while intersect runs in this thread.
//-----------------------------------------------------------------------

bool DemMapInfo::outside_is_error() const
{
  return outside_dem_is_error_ && intersect_running != this;
}

#ifdef GEOCAL_HAVE_BOOST_SERIALIZATION
template<class Archive>
void DemMapInfo::serialize(Archive& ar, const unsigned int version)
{
  GEOCAL_GENERIC_BASE(Dem);
  GEOCAL_BASE(DemMapInfo, Dem);
  ar& GEOCAL_NVP_(datum) & GEOCAL_NVP_(map_info) &
      GEOCAL_NVP_(outside_dem_is_error);
  // Older version didn't have naif_code_. The default was to always
  // assume EARTH_NAIF_CODE.
  if(version > 0)
    ar& GEOCAL_NVP_(naif_code);
}

GEOCAL_IMPLEMENT(DemMapInfo);
#endif

//-----------------------------------------------------------------------
/// Return distance to surface directly above/below the given point.
/// Distance is in meters. Positive means Gp is above the surface,
/// negative means below.
//-----------------------------------------------------------------------

double DemMapInfo::distance_to_surface(const GroundCoordinate& Gp) const
{
  return Gp.height_reference_surface() - height_reference_surface(Gp);
}

//-----------------------------------------------------------------------
/// Calculate dz_dx and dz_dy, which is the first step in calculating
/// slope and aspect of the DEM.
///
/// This uses the second order ARCINFO method. We handle the grid
/// edges by just using the elevation as Y_index, X_index. Every grid
/// point, 0 to number - 1, has a gradient; at the first and last rows
/// and columns the edge handling makes the slope across the edge half,
/// the same at both edges.
///
/// This is also the method used by richdem (a python package), which
/// references Horn, B.K.P., 1981. Hill shading and the reflectance
/// map. Proceedings of the IEEE 69,
/// 14–47. doi:10.1109/PROC.1981.11918 as the original source of this
/// algorithm
//-----------------------------------------------------------------------

void DemMapInfo::gradient(int Y_index, int X_index, double& dz_dx,
                          double& dz_dy) const
{
  // Note that this isn't really too efficient. We can try to generate
  // a more optimized version of this in a derived class if needed.
  if(X_index < 0 || X_index >= map_info_.number_x_pixel() || Y_index < 0 ||
     Y_index >= map_info_.number_y_pixel()) {
    if(outside_is_error()) {
      Exception e;
      e << "gradient requested outside of the range of the Dem data "
        << "xindex: " << X_index << " (max " << map_info_.number_x_pixel() - 1
        << ") yindex: " << Y_index << " (max " << map_info_.number_y_pixel() - 1
        << ")";
      throw e;
    } else {
      dz_dx = 0;
      dz_dy = 0;
      return;
    }
  }
  std::array<std::array<double, 3>, 3> v{};
  for(int i = -1; i < 2; ++i)
    for(int j = -1; j < 2; ++j) {
      int yi = Y_index + i;
      int xi = X_index + j;
      if(xi < 0 || xi >= map_info_.number_x_pixel() || yi < 0 ||
         yi >= map_info_.number_y_pixel()) {
        v[static_cast<std::size_t>(i) + 1][static_cast<std::size_t>(j) + 1] =
            elevation(Y_index, X_index);
      } else {
        v[static_cast<std::size_t>(i) + 1][static_cast<std::size_t>(j) + 1] =
            elevation(yi, xi);
      }
    }
  double a = v[0][0];
  double b = v[0][1];
  double c = v[0][2];
  double d = v[1][0];
  // Unused, comment out just so we don't get a compiler warning
  //double e = v[1][1];
  double f = v[1][2];
  double g = v[2][0];
  double h = v[2][1];
  double k = v[2][2];
  dz_dx = ((c + 2 * f + k) - (a + 2 * d + g)) / 8 / map_info_.resolution_x();
  dz_dy = ((g + 2 * h + k) - (a + 2 * b + c)) / 8 / map_info_.resolution_y();
}

//-----------------------------------------------------------------------
/// Slope for the given point, as a Rise/Run
//-----------------------------------------------------------------------
double DemMapInfo::slope_riserun(int Y_index, int X_index) const
{
  double dz_dx, dz_dy;
  gradient(Y_index, X_index, dz_dx, dz_dy);
  return hypot(dz_dx, dz_dy);
}

//-----------------------------------------------------------------------
/// Aspect angle. This uses the Horn 1981 definition, in degrees
/// [0, 360). 0 is north, we increase in a clockwise fashion. Note for
/// perfectly flat areas (slope_riserun is 0) this isn't really
/// defined, but by convention we return 270 (directly west).
///
/// Aspect is the downslope direction for the maximum rate of change
/// in value for each pixel.
//-----------------------------------------------------------------------

double DemMapInfo::aspect(int Y_index, int X_index) const
{
  double dz_dx, dz_dy;
  gradient(Y_index, X_index, dz_dx, dz_dy);
  double d = 90 - atan2(dz_dy, -dz_dx) * Constant::rad_to_deg;
  if(d < 0)
    d += 360;
  return d;
}

//-----------------------------------------------------------------------
/// Frequently we want both the slope and aspect, this one function
/// saves a step and returns both.
///
/// There isn't really "one" way to handle slope and aspect for points
/// that don't lie on the DEM grid. MISR had a larger footprint and
/// calculated an average of slopes/aspect that fell in to the
/// footprint. Another approach is to do a bilinear interpolation.
///
/// This particular function just uses the nearest neighbor. Slope and
/// aspect are a bit approximate anyways, so this is probably as good
/// as any other approach if the DEM resolution is similar to your
/// pixel size.
//-----------------------------------------------------------------------

void DemMapInfo::slope_and_aspect_nearest_neighbor(const GroundCoordinate& Gc,
                                                   double& Slope_deg,
                                                   double& Aspect_deg) const
{
  double x, y;
  map_info_.coordinate(Gc, x, y);
  int xi = static_cast<int>(round(x));
  int yi = static_cast<int>(round(y));
  double dz_dx, dz_dy;
  gradient(yi, xi, dz_dx, dz_dy);
  Slope_deg = atan(hypot(dz_dx, dz_dy)) * Constant::rad_to_deg;
  Aspect_deg = 90 - atan2(dz_dy, -dz_dx) * Constant::rad_to_deg;
  if(Aspect_deg < 0)
    Aspect_deg += 360;
}

//-----------------------------------------------------------------------
/// Frequently we want both the slope and aspect, this one function
/// saves a step and returns both.
///
/// There isn't really "one" way to handle slope and aspect for points
/// that don't lie on the DEM grid. MISR had a larger footprint and
/// calculated an average of slopes/aspect that fell in to the
/// footprint. Another approach is to do a bilinear interpolation.
///
/// This particular function uses bilinear interpolation: of the slope
/// angles of the four grid points around the point, and of their
/// gradient vectors for the aspect.
//-----------------------------------------------------------------------

void DemMapInfo::slope_and_aspect(const GroundCoordinate& Gc, double& Slope_deg,
                                  double& Aspect_deg) const
{
  double x, y;
  map_info_.coordinate(Gc, x, y);
  int nx = map_info_.number_x_pixel();
  int ny = map_info_.number_y_pixel();
  // In the DEM's area (RasterImage's pixel convention) the outer half
  // of an edge pixel takes the value at the edge centre. Outside it,
  // gradient raises or gives 0, depending on outside_dem_is_error.
  if(pixel_area_contains(y, x, ny, nx)) {
    x = clamp_to_centres(x, nx);
    y = clamp_to_centres(y, ny);
  }
  int xi = static_cast<int>(floor(x));
  int yi = static_cast<int>(floor(y));
  // At the last centre, the cell before it (with weight 0 on its first
  // point).
  if(xi == nx - 1 && nx > 1)
    --xi;
  if(yi == ny - 1 && ny > 1)
    --yi;
  double fx = x - xi;
  double fy = y - yi;
  std::array<double, 4> dz_dx{}, dz_dy{}, slope{};
  std::array<double, 4> w = {(1 - fx) * (1 - fy), fx * (1 - fy), (1 - fx) * fy,
                             fx * fy};
  std::array<int, 4> di = {0, 0, 1, 1};
  std::array<int, 4> dj = {0, 1, 0, 1};
  Slope_deg = 0;
  double gx = 0;
  double gy = 0;
  for(std::size_t k = 0; k < 4; ++k) {
    if(w[k] == 0.0 && (yi + di[k] >= ny || xi + dj[k] >= nx))
      continue; // A neighbour past the edge that the result doesn't use
    gradient(yi + di[k], xi + dj[k], dz_dx[k], dz_dy[k]);
    slope[k] = atan(hypot(dz_dx[k], dz_dy[k])) * Constant::rad_to_deg;
    Slope_deg += w[k] * slope[k];
    gx += w[k] * dz_dx[k];
    gy += w[k] * dz_dy[k];
  }
  // The aspect of the interpolated gradient: an angle can't be
  // interpolated across north (279 and 81 degrees average to 180, not
  // 0), the gradient vector can.
  Aspect_deg = 90 - atan2(gy, -gx) * Constant::rad_to_deg;
  if(Aspect_deg >= 360)
    Aspect_deg -= 360;
  if(Aspect_deg < 0)
    Aspect_deg += 360;
}

//-----------------------------------------------------------------------
/// Height relative to datum at the map coordinates X and Y (the
/// projection's, not indexes) of the point Gp.
//-----------------------------------------------------------------------

template<class G>
double DemMapInfo::height_datum_at(double X, double Y, const G& Gp) const
{
  double x, y;
  map_info_.coordinate_to_index(X, Y, x, y);
  int nx = map_info_.number_x_pixel();
  int ny = map_info_.number_y_pixel();
  // RasterImage's pixel convention: the DEM covers -0.5 to n - 0.5, and
  // the outer half of an edge pixel takes the edge centre's value.
  if(!pixel_area_contains(y, x, ny, nx)) {
    if(outside_is_error()) {
      Exception e;
      e << "Height requested outside of the range of the Dem data "
        << "xindex: " << x << " (-0.5 to " << nx - 0.5 << ") yindex: " << y
        << " (-0.5 to " << ny - 0.5 << ")";
      throw e;
    } else
      return -datum().undulation(Gp);
  }
  return bilinear_interpolate([this](int I, int J) { return elevation(I, J); },
                              clamp_to_centres(y, ny), clamp_to_centres(x, nx));
}

//-----------------------------------------------------------------------
/// Height relative to datum
//-----------------------------------------------------------------------

double DemMapInfo::height_datum(const GroundCoordinate& Gp) const
{
  double x, y, h;
  map_info_.coordinate_converter().convert_to_coordinate(Gp, x, y, h);
  return height_datum_at(x, y, Gp);
}

double DemMapInfo::height_datum(const Geodetic& Gp) const
{
  double x, y, h;
  map_info_.coordinate_converter().convert_to_coordinate(Gp, x, y, h);
  return height_datum_at(x, y, Gp);
}

//-----------------------------------------------------------------------
/// Return height of surface above/below the reference surface (e.g.,
/// WGS-84 for the earth). Positive means above, negative below. This is
/// in meters.
//-----------------------------------------------------------------------

double DemMapInfo::height_reference_surface(const GroundCoordinate& Gp) const
{
  return height_datum(Gp) + datum().undulation(Gp);
}

//-----------------------------------------------------------------------
/// Specialization of height_reference_surface if GroundCoordinate is
/// already a Geodetic. Since many of our DEMS are in geodetic
/// coordinate, this means that this can often be faster.
//-----------------------------------------------------------------------

double DemMapInfo::height_reference_surface(const Geodetic& Gp) const
{
  return height_datum(Gp) + datum().undulation(Gp);
}

// See base class for description
std::shared_ptr<CartesianFixed>
DemMapInfo::intersect(const CartesianFixed& Cf,
                      const CartesianFixedLookVector& Lv, double Resolution,
                      double Max_height) const
{
  // Regardless of outside_dem_is_error_ value, we allow intersect to
  // explore areas outside of the DEM bounding box. However, the
  // solution found must satisfy the constraint imposed by
  // outside_dem_is_error_.
  const DemMapInfo* intersect_running_save = intersect_running;
  std::shared_ptr<CartesianFixed> res;
  try {
    intersect_running = this;
    res = Dem::intersect(Cf, Lv, Resolution, Max_height);
  } catch(...) {
    intersect_running = intersect_running_save;
    throw;
  }
  intersect_running = intersect_running_save;
  // Side effect of this is to check outside_dem_is_error_ is
  // satisfied.
  height_reference_surface(*res);
  return res; // Make it here, then things are ok.
}

//-----------------------------------------------------------------------
/// Return a GroundCoordinate on the surface directly above or below
/// the given point.
//-----------------------------------------------------------------------

std::shared_ptr<GroundCoordinate>
DemMapInfo::surface_point(const GroundCoordinate& Gp) const
{
  // If Gp is already in the DEM's map projection (a map projected
  // image on its DEM's projection), look the height up from its own
  // coordinates rather than converting the latitude and longitude back
  // (each conversion is a GDAL transform, which also takes a GDAL wide
  // lock).
  double x, y, h;
  const bool native =
      map_info_.coordinate_converter().native_coordinate(Gp, x, y, h);
  if(naif_code_ == Geodetic::EARTH_NAIF_CODE) {
    Geodetic g(Gp);
    const double hd = native ? height_datum_at(x, y, g) : height_datum(g);
    return std::shared_ptr<GroundCoordinate>(
        new Geodetic(g.latitude(), g.longitude(), hd + datum().undulation(g)));
  }
  // The virtual height_reference_surface, which a planetary DEM may
  // override (MolaDemFile, whose file has radii). Given Gp itself when
  // it is native, height_datum's conversion is the same shortcut.
  Planetocentric g(Gp);
  const GroundCoordinate& gh = native ? Gp : g;
  return std::shared_ptr<GroundCoordinate>(
      new Planetocentric(g.latitude(), g.longitude(),
                         height_reference_surface(gh), g.naif_code()));
}

//-----------------------------------------------------------------------
/// Finish initialization of class. The flag Outside_dem_is_error is
/// used to indicate if we should treat requests outside of the Dem as
/// an error (throwing an exception), or just use a default value of a
/// height of 0.
//-----------------------------------------------------------------------

void DemMapInfo::initialize(const std::shared_ptr<Datum>& D, const MapInfo& M,
                            bool Outside_dem_is_error)
{
  datum_ = D;
  map_info_ = M;
  outside_dem_is_error_ = Outside_dem_is_error;
  try {
    naif_code_ = M.ground_coordinate(0, 0)->naif_code();
  } catch(const Exception& E) {
    // We have DEMs where 0,0 is actually invalid point. For example
    // etop02nobath.hlf cover the whole earth including the north pole.
    // 0,0 is actually an invalid value. So if 0,0 fails, try the center
    // as backup.
    naif_code_ =
        M.ground_coordinate(M.number_x_pixel() / 2, M.number_y_pixel() / 2)
            ->naif_code();
  }
}

//-----------------------------------------------------------------------
/// Height range, in meters relative to the reference surface. This is
/// for the area covered by the ULC to LRC. Note that this might be a
/// bit approximate, you might find a height out of this range. But
/// this should give a reasonable range to use for things like
/// generating an RSM etc. An optional "pad" can be given to extend
/// the range a bit to make sure we cover the DEM height range.
///
/// Note that for values outside of the DEM range we handle this
/// either as:
/// 1. If outside_dem_is_error() is false, we just treat this a height
///    of 0.
/// 2. If outside_dem_is_error() is true, we ignore points outside of
///    the range. This is because when creating the area we are
///    working with if we are near the edge of the DEM we could end up
///    going past the edge. In this case, we assume that the range
///    desired is the range actually in the DEM.
//-----------------------------------------------------------------------

void DemMapInfo::height_range(const GroundCoordinate& Ulc,
                              const GroundCoordinate& Lrc, double& Min_h,
                              double& Max_h, double H_pad) const
{
  double x1, y1, x2, y2;
  map_info_.coordinate(Ulc, x1, y1);
  map_info_.coordinate(Lrc, x2, y2);
  int imin = static_cast<int>(floor(std::min(y1, y2)));
  int imax = static_cast<int>(ceil(std::max(y1, y2)));
  int jmin = static_cast<int>(floor(std::min(x1, x2)));
  int jmax = static_cast<int>(ceil(std::max(x1, x2)));
  Min_h = std::numeric_limits<double>::max();
  Max_h = std::numeric_limits<double>::lowest();
  bool had_point = false;
  for(int i = imin; i <= imax; ++i)
    for(int j = jmin; j <= jmax; ++j)
      if(i < 0 || i >= map_info_.number_y_pixel() || j < 0 ||
         j >= map_info_.number_x_pixel()) {
        if(!outside_is_error()) {
          Min_h = std::min(0.0, Min_h);
          Max_h = std::max(0.0, Max_h);
          had_point = true;
        }
      } else {
        // Line i is y, sample j is x
        double h = elevation(i, j) +
                   datum().undulation(*map_info_.ground_coordinate(j, i));
        Min_h = std::min(h, Min_h);
        Max_h = std::max(h, Max_h);
        had_point = true;
      }
  if(!had_point) {
    Min_h = 0;
    Max_h = 0;
  }
  Min_h -= H_pad;
  Max_h += H_pad;
}
