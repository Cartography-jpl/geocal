#pragma once
#include "dem_map_info.h"
#include "bilinear_interpolate.h"
#include <blitz/array.h>
#include <algorithm>

namespace GeoCal {
/****************************************************************/ /**
  This is a DemMapInfo that has everything stored in memory. This 
  Dem can be updated, and we can also supply the jacobian with respect
  to the Dem height values.

  Thread safety: marked thread safe (GEOCAL_THREAD_SAFE): the const functions
  can be called from several threads at once, if the objects it
  holds can (thread_safety() checks the whole object).
*******************************************************************/

class MemoryDem : public DemMapInfo {
public:
  // The const functions only read elevation_data (changing it, or the
  // array it refers to, while other threads use the object isn't
  // allowed).
  GEOCAL_THREAD_SAFE(MemoryDem)

  //-----------------------------------------------------------------------
  /// Constructor.
  //-----------------------------------------------------------------------

  MemoryDem(const std::shared_ptr<Datum>& D, const MapInfo& M,
            bool Outside_dem_is_error = false)
    : DemMapInfo(D, M, Outside_dem_is_error),
      elevation_data(M.number_y_pixel(), M.number_x_pixel())
  {
    elevation_data = 0;
  }

  //-----------------------------------------------------------------------
  /// Return height in meters relative to datum(). Note that the call is
  /// in line, sample order, which means Y and then X.
  //-----------------------------------------------------------------------

  double elevation(int Y_index, int X_index) const override
  {
    range_check(Y_index, 0, elevation_data.rows());
    range_check(X_index, 0, elevation_data.cols());
    return elevation_data(Y_index, X_index);
  }

  //-----------------------------------------------------------------------
  /// Height in meters, number_y_pixel x number_x_pixel. Note that
  /// copying a blitz::Array shares the data; use elevation_data_copy()
  /// for an independent copy.
  //-----------------------------------------------------------------------

  blitz::Array<double, 2> elevation_data;

  //-----------------------------------------------------------------------
  /// Copy of elevation_data, as a blitz array (used by python).
  //-----------------------------------------------------------------------

  blitz::Array<double, 2> elevation_data_copy() const
  {
    return elevation_data.copy();
  }

  //-----------------------------------------------------------------------
  /// Set elevation_data. This needs to be the same size as the
  /// MapInfo.
  //-----------------------------------------------------------------------

  void set_elevation_data(const blitz::Array<double, 2>& V)
  {
    if(V.rows() != elevation_data.rows() || V.cols() != elevation_data.cols()) {
      Exception e;
      e << "elevation_data needs to be " << elevation_data.rows() << " x "
        << elevation_data.cols() << ", got " << V.rows() << " x " << V.cols();
      throw e;
    }
    elevation_data = V;
  }

  //-----------------------------------------------------------------------
  /// Jacobian of how height_reference_surface would vary if we varied
  /// the underlying elevation_data. This fills in a vector. We
  /// index the parameters like a 1 dimensional flattened version of
  /// elevation_data, plus an optional offset (used if these are only a
  /// some of the parameters you are using).
  ///
  /// You can pass in any kind of vector, as long as we can
  /// assign to it by V[i] = b. One example is gmm::wsvector<double>.
  //-----------------------------------------------------------------------

  template<class T>
  void jacobian(const GroundCoordinate& Gc, T V, int parameter_offset = 0) const
  {
    double x, y;
    map_info().coordinate(Gc, x, y);
    int nx = map_info().number_x_pixel();
    int ny = map_info().number_y_pixel();
    // The same area and edge handling as height_datum (DemMapInfo)
    if(!pixel_area_contains(y, x, ny, nx)) {
      if(outside_is_error()) {
        Exception e;
        e << "Height requested outside of the range of the Dem data "
          << "xindex: " << x << " (-0.5 to " << nx - 0.5 << ") yindex: " << y
          << " (-0.5 to " << ny - 0.5 << ")";
        throw e;
      } else
        return; // No dependence
    }
    x = clamp_to_centres(x, nx);
    y = clamp_to_centres(y, ny);
    // The cell whose corners the interpolation uses; at the last centre
    // the one before it (with weight 0 on its first point). A DEM of
    // one row or column has weight 0 on the point past it.
    int xi = std::max(std::min(static_cast<int>(floor(x)), nx - 2), 0);
    int yi = std::max(std::min(static_cast<int>(floor(y)), ny - 2), 0);
    // We have
    // e1 = elevation(yi, xi);
    // e2 = elevation(yi, xi + 1);
    // e3 = elevation(yi + 1, xi);
    // e4 = elevation(yi + 1, xi + 1);
    // This gives:
    int ncol = elevation_data.cols();
    int p1 = yi * ncol + xi + parameter_offset;
    int p2 = p1 + 1;
    int p3 = p1 + ncol;
    int p4 = p3 + 1;
    // We have the equations:
    // t1 = e1 + (e2 - e1) * (x - xi)
    // t2 = e3 + (e4 - e3) * (x - xi)
    // r = t1 + (t2 - t1) * (y - yi)
    //
    // So,
    // dr/de1 = (1 - (y - yi)) * dt1/de1 = (1 - (y - yi)) * (1 - (x - xi))
    // dr/de2 = (1 - (y - yi)) * dt1/de2 = (1 - (y - yi)) * (x - xi)
    // dr/de3 = (y - yi) * dt2 / de3 = (y - yi) * (1 - (x - xi))
    // dr/de4 = (y - yi) * dt2 / de4 = (y - yi) * (x - xi)

    V[p1] = (1 - (y - yi)) * (1 - (x - xi));
    if(nx > 1)
      V[p2] = (1 - (y - yi)) * (x - xi);
    if(ny > 1)
      V[p3] = (y - yi) * (1 - (x - xi));
    if(nx > 1 && ny > 1)
      V[p4] = (y - yi) * (x - xi);
  }

  //-----------------------------------------------------------------------
  /// Print to stream.
  //-----------------------------------------------------------------------

  void print(std::ostream& Os) const override
  {
    Os << "Memory DEM:\n"
       << "  Map info:\n"
       << map_info() << "  Datum:\n"
       << datum() << "  Outside Dem is error: " << outside_dem_is_error()
       << "\n";
  }
protected:
  MemoryDem() = default;
private:
  GEOCAL_SERIALIZABLE_SPLIT();
};
}

GEOCAL_EXPORT_KEY(MemoryDem);
