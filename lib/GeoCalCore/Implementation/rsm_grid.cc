#include "rsm_grid.h"
#include <string_view>
#include "image_ground_connection.h"
#include "coordinate_converter.h"
#include "geocal_serialize_support.h"
#include "auto_derivative.h"
#include "tre_support.h"
#include "local_rectangular_coordinate.h"
#include "simple_dem.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <format>
#include <vector>

using namespace GeoCal;
using namespace blitz;

#ifdef GEOCAL_HAVE_BOOST_SERIALIZATION
template<class Archive>
void RsmGrid::load(Archive& ar, const unsigned int version)
{
  // Unfortunately boost serialization doesn't support NaN in XML
  // format (see
  // https://stackoverflow.com/questions/28696663/boost-serialization-1-5-5-crash-when-meets-nan-and-inf)
  // So we map line and sample using a "special" value to indicate
  // NaN.
  blitz::Array<double, 3> line_no_nan;
  blitz::Array<double, 3> sample_no_nan;
  ar& GEOCAL_BASE_OBJECT_NVP(RsmBase) & GEOCAL_NVP2("line", line_no_nan) &
      GEOCAL_NVP2("sample", sample_no_nan) & GEOCAL_NVP_(x_start) &
      GEOCAL_NVP_(y_start) & GEOCAL_NVP_(z_start) & GEOCAL_NVP_(x_delta) &
      GEOCAL_NVP_(y_delta) & GEOCAL_NVP_(z_delta) & GEOCAL_NVP_(min_line) &
      GEOCAL_NVP_(max_line) & GEOCAL_NVP_(min_sample) &
      GEOCAL_NVP_(max_sample) & GEOCAL_NVP_(ignore_igc_error_in_fit);
  line_.resize(line_no_nan.shape());
  sample_.resize(sample_no_nan.shape());
  line_ = where(line_no_nan < -9e19, std::numeric_limits<double>::quiet_NaN(),
                line_no_nan);
  sample_ = where(sample_no_nan < -9e19,
                  std::numeric_limits<double>::quiet_NaN(), sample_no_nan);
  // Older version didn't have number of digits
  if(version >= 1) {
    ar& GEOCAL_NVP_(total_number_row_digit) &
        GEOCAL_NVP_(total_number_col_digit) &
        GEOCAL_NVP_(number_fractional_row_digit) &
        GEOCAL_NVP_(number_fractional_col_digit) &
        GEOCAL_NVP_(row_section_number) & GEOCAL_NVP_(col_section_number);
  } else {
    total_number_row_digit_ = 11;
    total_number_col_digit_ = 11;
    number_fractional_row_digit_ = 11;
    number_fractional_col_digit_ = 11;
    row_section_number_ = 1;
    col_section_number_ = 1;
  }
  if(version >= 2) {
    ar& GEOCAL_NVP_(have_z_range);
  } else {
    have_z_range_ = false;
  }
  // Version 3 added the interpolation order. Older archives were
  // evaluated with a 3 point (order 2) interpolation (findings 206 and
  // 208).
  if(version >= 3) {
    ar& GEOCAL_NVP_(interpolation_order);
    check_interpolation_order(interpolation_order_);
  } else {
    interpolation_order_ = 2;
  }
  // Version 4 added the extent of each plane. An older archive's planes
  // are the whole grid, as they were evaluated then (a grid read from a
  // TRE with planes of different extents fell back to a lower order at
  // the edges of its planes).
  if(version >= 4) {
    std::vector<int> x0, y0, nx, ny;
    ar& GEOCAL_NVP2("plane_x0", x0) & GEOCAL_NVP2("plane_y0", y0) &
        GEOCAL_NVP2("plane_nx", nx) & GEOCAL_NVP2("plane_ny", ny);
    if(x0.size() != static_cast<std::size_t>(line_.depth()) ||
       y0.size() != x0.size() || nx.size() != x0.size() ||
       ny.size() != x0.size())
      throw Exception("RsmGrid archive: the plane extents don't match the "
                      "number of planes");
    plane_extent_.resize(x0.size());
    for(std::size_t i = 0; i < x0.size(); ++i)
      plane_extent_[i] =
          PlaneExtent{.x0 = x0[i], .y0 = y0[i], .nx = nx[i], .ny = ny[i]};
  } else {
    set_full_plane_extent();
  }
}

template<class Archive>
void RsmGrid::save(Archive& ar, const unsigned int version) const
{
  // Unfortunately boost serialization doesn't support NaN in XML
  // format (see
  // https://stackoverflow.com/questions/28696663/boost-serialization-1-5-5-crash-when-meets-nan-and-inf)
  // So we map line and sample using a "special" value to indicate
  // NaN.
  blitz::Array<double, 3> line_no_nan(line_.shape());
  blitz::Array<double, 3> sample_no_nan(sample_.shape());
  line_no_nan = where(blitz_isnan(line_), -1e20, line_);
  sample_no_nan = where(blitz_isnan(sample_), -1e20, sample_);
  ar& GEOCAL_BASE_OBJECT_NVP(RsmBase) & GEOCAL_NVP2("line", line_no_nan) &
      GEOCAL_NVP2("sample", sample_no_nan) & GEOCAL_NVP_(x_start) &
      GEOCAL_NVP_(y_start) & GEOCAL_NVP_(z_start) & GEOCAL_NVP_(x_delta) &
      GEOCAL_NVP_(y_delta) & GEOCAL_NVP_(z_delta) & GEOCAL_NVP_(min_line) &
      GEOCAL_NVP_(max_line) & GEOCAL_NVP_(min_sample) &
      GEOCAL_NVP_(max_sample) & GEOCAL_NVP_(ignore_igc_error_in_fit);

  // Older version didn't have number of digits
  if(version >= 1) {
    ar& GEOCAL_NVP_(total_number_row_digit) &
        GEOCAL_NVP_(total_number_col_digit) &
        GEOCAL_NVP_(number_fractional_row_digit) &
        GEOCAL_NVP_(number_fractional_col_digit) &
        GEOCAL_NVP_(row_section_number) & GEOCAL_NVP_(col_section_number);
  }
  if(version >= 2) {
    ar& GEOCAL_NVP_(have_z_range);
  }
  if(version >= 3) {
    ar& GEOCAL_NVP_(interpolation_order);
  }
  if(version >= 4) {
    std::vector<int> x0, y0, nx, ny;
    for(const PlaneExtent& e : plane_extent_) {
      x0.push_back(e.x0);
      y0.push_back(e.y0);
      nx.push_back(e.nx);
      ny.push_back(e.ny);
    }
    ar& GEOCAL_NVP2("plane_x0", x0) & GEOCAL_NVP2("plane_y0", y0) &
        GEOCAL_NVP2("plane_nx", nx) & GEOCAL_NVP2("plane_ny", ny);
  }
}

GEOCAL_SPLIT_IMPLEMENT(RsmGrid);
#endif

// A grid index within this of a node (in units of the grid step) is
// at the node.
const double node_snap = 1e-6;

namespace {
inline bool missing(double V)
{
  return std::isnan(V);
}
inline bool missing(const AutoDerivative<double>& V)
{
  return std::isnan(V.value());
}
inline double value_of(double V)
{
  return V;
}
inline double value_of(const AutoDerivative<double>& V)
{
  return V.value();
}

//-----------------------------------------------------------------------
// The Lagrange window along one axis of N_node nodes, for a point Delta
// (0 <= Delta < 1, or a round off outside; up to 1 past the last node)
// past node I: its first node (Start) and its number of nodes (N, which
// is Order + 1, or N_node if the axis has fewer nodes).
//
// STDI-0002 App. U (RSMGGA, INTORD) asks for Lagrange interpolation of
// the given order but we couldn't find its wording on which nodes, so
// this uses the window of the independent evaluator of the bug hunt
// (window() in script/bug_hunt/rsm_samples_independent.py): for an odd
// order the Order + 1 nodes around the cell (I - (Order - 1) / 2 on),
// for an even order the Order + 1 nodes centred on the nearest node.
// As the evaluator does, a window that would run past either end of the
// axis is shifted back inside it, so the cells at the edges keep the
// full order, and a point past the last node extrapolates with the
// polynomial of the last window. An axis with fewer than Order + 1 nodes
// uses all of them (the highest order it can). Along x and y the axis is
// the plane's extent (RsmGrid::plane_extent), not the whole grid: I is
// then relative to the plane's first node and can be outside of it. NGA's
// order 3 sample grids (cases 4 and 5) agree with the evaluator.
//
// MSP (checked on rifle, finding 208): in x and z MSP uses this same
// window, 3 nodes centred on the nearest node for order 2 and shifted
// inside the grid at the edges. In y (latitude) MSP's order 2 window is
// one node low and jumps at the cell midpoint (below a fraction of 0.5
// its weights aren't those of any quadratic Lagrange window; at the
// top cells it extrapolates), where this window is continuous
// (script/bug_hunt/findings_rifle/0225_order2_continuity.py). So for
// order 2 grids MSP and geocal differ by up to about 0.1 m or 0.1 pixel
// between nodes (they agree at the nodes); for orders 1 and 3 they
// agree. geocal writes order 3 by default. This is MSP's behaviour, so
// geocal is left as it is.
//-----------------------------------------------------------------------

struct Window {
  int start;
  int n;
};

inline Window window(int I, double Delta, int Order, int N_node)
{
  if(N_node < Order + 1)
    return Window{.start = 0, .n = std::max(N_node, 1)};
  int s = (Order % 2 == 1) ? I - (Order - 1) / 2
                           : (Delta >= 0.5 ? I + 1 : I) - Order / 2;
  s = std::clamp(s, 0, N_node - Order - 1);
  return Window{.start = s, .n = Order + 1};
}

//-----------------------------------------------------------------------
// Lagrange interpolation along one axis. V holds the values of the N
// nodes of the window, node m at Start + m relative to the node I of
// the point's cell, and the point is at Delta past I.
//
// Missing (NaN) nodes make this fall back to a lower order: the nodes
// used are the run of nodes with a value in the window that holds node
// I (or, if I has none, node I + 1 when the point is past I), so a cell
// next to a missing node is interpolated with the nodes it has (linear
// with 2, constant with 1; a run that ends at I extrapolates). If
// neither node has a value, the result is NaN. The independent
// evaluator has no missing nodes, so there is nothing to follow here.
// (The edges of the grid and of a plane don't come here: window()
// shifts the window inside the plane. A point outside of its plane's
// extent has I outside of the window; the run is then the one that holds
// the window's node nearest to I.)
//-----------------------------------------------------------------------

template<class V, class D>
auto lagrange_nan(const std::array<V, 4>& Val, int N, int Start, const D& Delta)
    -> decltype(Val[0] * Delta)
{
  using R = decltype(Val[0] * Delta);
  const auto at = [&](int M) { return Val[static_cast<std::size_t>(M)]; };
  int m0 = -Start;
  int anchor = -1;
  if(m0 < 0 || m0 > N - 1) {
    const int m = std::clamp(m0, 0, N - 1);
    if(!missing(at(m)))
      anchor = m;
  } else if(!missing(at(m0)))
    anchor = m0;
  else if(m0 + 1 < N && value_of(Delta) > node_snap && !missing(at(m0 + 1)))
    anchor = m0 + 1;
  if(anchor < 0)
    return R(std::numeric_limits<double>::quiet_NaN());
  int lo = anchor, hi = anchor;
  while(lo > 0 && !missing(at(lo - 1)))
    --lo;
  while(hi < N - 1 && !missing(at(hi + 1)))
    ++hi;
  if(lo == hi)
    return R(at(lo));
  R res(0.0);
  for(int m = lo; m <= hi; ++m) {
    D w(1.0);
    for(int l = lo; l <= hi; ++l)
      if(l != m)
        w = w * ((Delta - double(Start + l)) / double(m - l));
    res = res + at(m) * w;
  }
  return res;
}

inline double value_or_nan(const blitz::Array<double, 3>& A, int I, int J,
                           int K)
{
  if(I < 0 || J < 0 || K < 0 || I >= A.rows() || J >= A.cols() ||
     K >= A.depth())
    return std::numeric_limits<double>::quiet_NaN();
  return A(I, J, K);
}

//-----------------------------------------------------------------------
// Interpolate grid A at the point Di, Dj, Dk past node (I, J, K), with
// Lagrange interpolation of Order along x, then y, then z.
//
// The window along z picks the planes by the z index alone (every
// plane covers every x and y). Each of those planes is interpolated in
// x and y with its own window, inside its own extent (Ext), as the
// independent evaluator's plane_value() does: so where planes of
// different extents meet, the planes combined along z can use nodes at
// different x and y, each plane giving its own polynomial's value at the
// point (an extrapolation for a point outside of a plane's extent).
//-----------------------------------------------------------------------

template<class D>
auto grid_interpolate(const blitz::Array<double, 3>& A,
                      const std::vector<RsmGrid::PlaneExtent>& Ext, int Order,
                      int I, int J, int K, const D& Di, const D& Dj,
                      const D& Dk) -> decltype(double() * Di)
{
  using R = decltype(double() * Di);
  const Window wk = window(K, value_of(Dk), Order, A.depth());
  const int sk = wk.start - K;
  std::array<R, 4> yinter{};
  for(int c = 0; c < wk.n; ++c) {
    const int k = wk.start + c;
    const RsmGrid::PlaneExtent& e = Ext[static_cast<std::size_t>(k)];
    Window wi = window(I - e.x0, value_of(Di), Order, e.nx);
    Window wj = window(J - e.y0, value_of(Dj), Order, e.ny);
    wi.start += e.x0;
    wj.start += e.y0;
    std::array<R, 4> xinter{};
    for(int b = 0; b < wj.n; ++b) {
      std::array<double, 4> v{};
      for(int a = 0; a < wi.n; ++a)
        v[static_cast<std::size_t>(a)] =
            value_or_nan(A, wi.start + a, wj.start + b, k);
      xinter[static_cast<std::size_t>(b)] =
          lagrange_nan(v, wi.n, wi.start - I, Di);
    }
    yinter[static_cast<std::size_t>(c)] =
        lagrange_nan(xinter, wj.n, wj.start - J, Dj);
  }
  return lagrange_nan(yinter, wk.n, sk, Dk);
}
} // namespace

//-----------------------------------------------------------------------
/// Apply the grid to the given X, Y, and Z value.
///
/// This is Lagrange interpolation of interpolation_order() along each
/// axis. The nodes used along an axis: for order 1 and 3 the 2 or 4
/// nodes around the point (i, i + 1 or i - 1 to i + 2, where i is the
/// node at or below it), for order 2 the 3 nodes centred on the nearest
/// node. At the edges of the grid, and along x and y at the edges of
/// each plane's extent (plane_extent; the RSMGGA lets each plane have its
/// own), those nodes are shifted back inside it (the full order is kept,
/// and a point past the last node extrapolates with the last window's
/// polynomial); an axis with fewer than order + 1 nodes uses all of them.
/// Where some of the nodes inside a plane are missing (NaN) the
/// interpolation falls back to the run of nodes that have a value next to
/// the point's cell, so a lower order.
//-----------------------------------------------------------------------

ImageCoordinate RsmGrid::image_coordinate(double X, double Y, double Z,
                                          bool Extrapolate_ok) const
{
  double iv = (X - x_start_) / x_delta_;
  double jv = (Y - y_start_) / y_delta_;
  double kv = (Z - z_start_) / z_delta_;
  // The grid's range is closed at both ends (decision D2): a point a
  // round off below a node is taken at the node, so the first node
  // isn't refused for a point at it (finding 109).
  int i = static_cast<int>(floor(iv + node_snap));
  int j = static_cast<int>(floor(jv + node_snap));
  int k = static_cast<int>(floor(kv + node_snap));
  double i_delta = iv - i;
  double j_delta = jv - j;
  double k_delta = kv - k;
  if(Extrapolate_ok) {
    if(i < 0) {
      i = 0;
      i_delta = 0;
    }
    if(j < 0) {
      j = 0;
      j_delta = 0;
    }
    if(k < 0) {
      k = 0;
      k_delta = 0;
    }
    if(i > line_.rows() - 2) {
      i = line_.rows() - 2;
      i_delta = 1;
    }
    if(j > line_.cols() - 2) {
      j = line_.cols() - 2;
      j_delta = 1;
    }
    if(k > line_.depth() - 2) {
      k = line_.depth() - 2;
      k_delta = 1;
    }
  }
  if(i < 0 || i >= line_.rows() || j < 0 || j >= line_.cols() || k < 0 ||
     k >= line_.depth())
    return ImageCoordinate(std::numeric_limits<double>::quiet_NaN(),
                           std::numeric_limits<double>::quiet_NaN());
  // Lagrange interpolation of interpolation_order_ along each axis (see
  // grid_interpolate). This was a 3 point interpolation, whatever the
  // order (findings 206 and 208).
  double ln = grid_interpolate(line_, plane_extent_, interpolation_order_, i, j,
                               k, i_delta, j_delta, k_delta);
  double smp = grid_interpolate(sample_, plane_extent_, interpolation_order_, i,
                                j, k, i_delta, j_delta, k_delta);
  return ImageCoordinate(ln, smp);
}

//-----------------------------------------------------------------------
/// Apply the grid to the given X, Y, and Z value. This
/// converts a whole array of points at once. The results have the
/// first dimension of size 2, the first value is the line and the
/// second the sample.
//-----------------------------------------------------------------------

blitz::Array<double, 2> RsmGrid::image_coordinate(
    const blitz::Array<double, 1>& X, const blitz::Array<double, 1>& Y,
    const blitz::Array<double, 1>& Z, bool Extrapolate_ok) const
{
  if(X.rows() != Y.rows() || X.rows() != Z.rows())
    throw Exception("X, Y, and Z need to be the same size");
  Array<double, 2> res(2, X.rows());
  for(int i = 0; i < X.rows(); ++i) {
    ImageCoordinate ic = image_coordinate(X(i), Y(i), Z(i), Extrapolate_ok);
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

blitz::Array<double, 3> RsmGrid::image_coordinate(
    const blitz::Array<double, 2>& X, const blitz::Array<double, 2>& Y,
    const blitz::Array<double, 2>& Z, bool Extrapolate_ok) const
{
  if(X.rows() != Y.rows() || X.rows() != Z.rows() || X.cols() != Y.cols() ||
     X.cols() != Z.cols())
    throw Exception("X, Y, and Z need to be the same size");
  Array<double, 3> res(2, X.rows(), X.cols());
  for(int i = 0; i < X.rows(); ++i)
    for(int j = 0; j < X.cols(); ++j) {
      ImageCoordinate ic =
          image_coordinate(X(i, j), Y(i, j), Z(i, j), Extrapolate_ok);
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

blitz::Array<double, 4> RsmGrid::image_coordinate(
    const blitz::Array<double, 3>& X, const blitz::Array<double, 3>& Y,
    const blitz::Array<double, 3>& Z, bool Extrapolate_ok) const
{
  if(X.rows() != Y.rows() || X.rows() != Z.rows() || X.cols() != Y.cols() ||
     X.cols() != Z.cols() || X.depth() != Y.depth() || X.depth() != Z.depth())
    throw Exception("X, Y, and Z need to be the same size");
  Array<double, 4> res(2, X.rows(), X.cols(), X.depth());
  for(int i = 0; i < X.rows(); ++i)
    for(int j = 0; j < X.cols(); ++j)
      for(int k = 0; k < X.depth(); ++k) {
        ImageCoordinate ic = image_coordinate(X(i, j, k), Y(i, j, k),
                                              Z(i, j, k), Extrapolate_ok);
        res(0, i, j, k) = ic.line;
        res(1, i, j, k) = ic.sample;
      }
  return res;
}

//-----------------------------------------------------------------------
/// Generate a RsmGrid that approximates the calculation
/// done by a ImageGroundConnection.  We determine that X, Y, and Z
/// range to use automatically to cover the range given by the
/// ImageGroundConnection.
///
/// To support sections, you can pass in a restricted number of
/// line/samples to fit over.
//-----------------------------------------------------------------------

void RsmGrid::fit(const ImageGroundConnection& Igc,
                  const CoordinateConverter& Cconv, double Min_height,
                  double Max_height, int Min_line, int Max_line, int Min_sample,
                  int Max_sample,
                  [[maybe_unused]] std::optional<double> Max_error)
{
  bool first = true;
  set_full_plane_extent();
  min_line_ = Min_line;
  max_line_ = Max_line;
  min_sample_ = Min_sample;
  max_sample_ = Max_sample;
  double min_x = 0, max_x = 0, min_y = 0, max_y = 0, min_z = 0, max_z = 0;
  for(int i = 0; i < 2; ++i)
    for(int j = 0; j < 2; ++j)
      for(int k = 0; k < 2; ++k) {
        double ln = (i == 0 ? Min_line : Max_line);
        double smp = (j == 0 ? Min_sample : Max_sample);
        std::shared_ptr<Dem> dem;
        if(have_z_range_) {
          double z = (k == 0 ? z_start_ : z_start_ + number_z() * z_delta_);
          // A z range is in the local rectangular coordinates of Cconv
          const auto* lc = dynamic_cast<const LocalRcConverter*>(&Cconv);
          if(!lc)
            throw Exception("RsmGrid with a z range needs a LocalRcConverter");
          auto lc_cconv = std::make_shared<LocalRcConverter>(lc->parameter());
          dem = std::make_shared<LocalZDem>(lc_cconv, z);
        } else {
          double h = (k == 0 ? Min_height : Max_height);
          dem = std::make_shared<SimpleDem>(h);
        }
        try {
          std::shared_ptr<GroundCoordinate> gc =
              Igc.ground_coordinate_dem(ImageCoordinate(ln, smp), *dem);
          double xv, yv, zv;
          Cconv.convert_to_coordinate(*gc, xv, yv, zv);
          if(first) {
            min_x = max_x = xv;
            min_y = max_y = yv;
            min_z = max_z = zv;
            first = false;
          } else {
            min_x = std::min(min_x, xv);
            max_x = std::max(max_x, xv);
            min_y = std::min(min_y, yv);
            max_y = std::max(max_y, yv);
            min_z = std::min(min_z, zv);
            max_z = std::max(max_z, zv);
          }
        } catch(const ImageGroundConnectionFailed&) {
          // Ignore failures, just go to next point.
        } catch(...) {
          if(!ignore_igc_error_in_fit_)
            throw;
        }
      }
  // The interpolation works better if we go a little past the edges
  // in x and y.
  const int pad = 2;
  // (z_delta_ is set below, unless set_z_range gave it. This used to set
  // it here, which overwrote the set_z_range value.)
  x_delta_ = (max_x - min_x) / (number_x(0) - 1);
  y_delta_ = (max_y - min_y) / (number_y(0) - 1);
  min_x -= pad * x_delta_;
  max_x += pad * x_delta_;
  min_y -= pad * y_delta_;
  max_y += pad * y_delta_;

  x_start_ = min_x;
  y_start_ = min_y;
  x_delta_ = (max_x - min_x) / (number_x(0) - 1);
  y_delta_ = (max_y - min_y) / (number_y(0) - 1);
  if(!have_z_range_) {
    // The z range is closed at both ends (decision D2, finding 109):
    // when z is the height, make sure Min_height and Max_height are
    // in it exactly (the intersections above can be a little inside).
    if(z_is_height(Cconv)) {
      min_z = std::min(min_z, Min_height);
      max_z = std::max(max_z, Max_height);
    }
    z_start_ = min_z;
    z_delta_ = (max_z - min_z) / (number_z() - 1);
  }
  for(int i = 0; i < line_.rows(); ++i)
    for(int j = 0; j < line_.cols(); ++j)
      for(int k = 0; k < line_.depth(); ++k) {
        double x = x_start_ + x_delta_ * i;
        double y = y_start_ + y_delta_ * j;
        double z = z_start_ + z_delta_ * k;
        std::shared_ptr<GroundCoordinate> gc =
            Cconv.convert_from_coordinate(x, y, z);
        ImageCoordinate ic;
        bool success;
        try {
          Igc.image_coordinate_extended(*gc, ic, success);
          if(success) {
            line_(i, j, k) = ic.line;
            sample_(i, j, k) = ic.sample;
          } else {
            line_(i, j, k) = std::numeric_limits<double>::quiet_NaN();
            sample_(i, j, k) = std::numeric_limits<double>::quiet_NaN();
          }
        } catch(const ImageGroundConnectionFailed&) {
          // Ignore failures, just go to next point.
          line_(i, j, k) = std::numeric_limits<double>::quiet_NaN();
          sample_(i, j, k) = std::numeric_limits<double>::quiet_NaN();
        } catch(...) {
          if(!ignore_igc_error_in_fit_)
            throw;
          line_(i, j, k) = std::numeric_limits<double>::quiet_NaN();
          sample_(i, j, k) = std::numeric_limits<double>::quiet_NaN();
        }
      }
  // Fill in the nodes the Igc couldn't give (outside of the image, or
  // where it failed) by extrapolating. Without this the interpolation
  // of the cells at the edge of the image falls back to fewer nodes and
  // can be off by up to a grid step (finding 108).
  extrapolate_y_direction();
  extrapolate_x_direction();
  extrapolate_z_direction();
}

//-----------------------------------------------------------------------
/// Generate a RsmGrid that gives a correction to another RsmBase.
//-----------------------------------------------------------------------

void RsmGrid::fit_corr(const ImageGroundConnection& Igc,
                       const CoordinateConverter& Cconv, const RsmBase& Rb)
{
  set_full_plane_extent();
  min_line_ = Rb.min_line();
  max_line_ = Rb.max_line();
  min_sample_ = Rb.min_sample();
  max_sample_ = Rb.max_sample();
  x_start_ = Rb.min_x();
  y_start_ = Rb.min_y();
  z_start_ = Rb.min_z();
  x_delta_ = (Rb.max_x() - Rb.min_x()) / (number_x(0) - 1);
  y_delta_ = (Rb.max_y() - Rb.min_y()) / (number_y(0) - 1);
  z_delta_ = (Rb.max_z() - Rb.min_z()) / (number_z() - 1);
  for(int i = 0; i < line_.rows(); ++i)
    for(int j = 0; j < line_.cols(); ++j)
      for(int k = 0; k < line_.depth(); ++k) {
        double x = x_start_ + x_delta_ * i;
        double y = y_start_ + y_delta_ * j;
        double z = z_start_ + z_delta_ * k;
        std::shared_ptr<GroundCoordinate> gc =
            Cconv.convert_from_coordinate(x, y, z);
        ImageCoordinate ic;
        bool success;
        try {
          Igc.image_coordinate_extended(*gc, ic, success);
          ImageCoordinate ic_calc;
          ic_calc = Rb.image_coordinate(x, y, z);
          if(success) {
            line_(i, j, k) = ic.line - ic_calc.line;
            sample_(i, j, k) = ic.sample - ic_calc.sample;
          } else {
            line_(i, j, k) = 0;
            sample_(i, j, k) = 0;
          }
        } catch(const ImageGroundConnectionFailed&) {
          // Ignore failures, just go to next point.
          line_(i, j, k) = 0;
          sample_(i, j, k) = 0;
        } catch(...) {
          if(!ignore_igc_error_in_fit_)
            throw;
          line_(i, j, k) = 0;
          sample_(i, j, k) = 0;
        }
      }
}

//-----------------------------------------------------------------------
/// This the jacobian of the line, sample with respect to X, Y, Z.
/// This is a 2x3 matrix.
//-----------------------------------------------------------------------

blitz::Array<double, 2>
RsmGrid::image_coordinate_jacobian(double X, double Y, double Z,
                                   bool Extrapolate_ok) const
{
  Range ra = Range::all();
  Array<double, 2> res(2, 3);
  AutoDerivative<double> xd(X, 0, 3);
  AutoDerivative<double> yd(Y, 1, 3);
  AutoDerivative<double> zd(Z, 2, 3);
  AutoDerivative<double> iv = (xd - x_start_) / x_delta_;
  AutoDerivative<double> jv = (yd - y_start_) / y_delta_;
  AutoDerivative<double> kv = (zd - z_start_) / z_delta_;
  // See image_coordinate for node_snap
  int i = static_cast<int>(floor(iv.value() + node_snap));
  int j = static_cast<int>(floor(jv.value() + node_snap));
  int k = static_cast<int>(floor(kv.value() + node_snap));
  AutoDerivative<double> i_delta = iv - i;
  AutoDerivative<double> j_delta = jv - j;
  AutoDerivative<double> k_delta = kv - k;
  if(Extrapolate_ok) {
    if(i < 0) {
      i = 0;
      i_delta = 0;
    }
    if(j < 0) {
      j = 0;
      j_delta = 0;
    }
    if(k < 0) {
      k = 0;
      k_delta = 0;
    }
    if(i > line_.rows() - 2) {
      i = line_.rows() - 2;
      i_delta = 1;
    }
    if(j > line_.cols() - 2) {
      j = line_.cols() - 2;
      j_delta = 1;
    }
    if(k > line_.depth() - 2) {
      k = line_.depth() - 2;
      k_delta = 1;
    }
  }
  if(i < 0 || i >= line_.rows() || j < 0 || j >= line_.cols() || k < 0 ||
     k >= line_.depth()) {
    res = 0;
    return res;
  }
  // See image_coordinate
  AutoDerivative<double> ln =
      grid_interpolate(line_, plane_extent_, interpolation_order_, i, j, k,
                       i_delta, j_delta, k_delta);
  AutoDerivative<double> smp =
      grid_interpolate(sample_, plane_extent_, interpolation_order_, i, j, k,
                       i_delta, j_delta, k_delta);
  if(ln.is_constant())
    res(0, ra) = 0;
  else
    res(0, ra) = ln.gradient();

  if(smp.is_constant())
    res(1, ra) = 0;
  else
    res(1, ra) = smp.gradient();
  return res;
}

//-----------------------------------------------------------------------
/// Extrapolate data in the x/sample direction
//-----------------------------------------------------------------------

void RsmGrid::extrapolate_x_direction()
{
  blitz::Range ra = blitz::Range::all();
  for(int k = 0; k < line_.depth(); ++k)
    for(int j = 0; j < line_.cols(); ++j) {
      blitz::Array<double, 1> line_col(line_(ra, j, k));
      blitz::Array<double, 1> sample_col(sample_(ra, j, k));
      extrapolate_line_helper(line_col);
      extrapolate_sample_helper(sample_col);
      line_col.reverseSelf(0);
      sample_col.reverseSelf(0);
      extrapolate_line_helper(line_col);
      extrapolate_sample_helper(sample_col);
    }
}

//-----------------------------------------------------------------------
/// Extrapolate data in the y/line direction
//-----------------------------------------------------------------------

void RsmGrid::extrapolate_y_direction()
{
  blitz::Range ra = blitz::Range::all();
  for(int k = 0; k < line_.depth(); ++k)
    for(int i = 0; i < line_.rows(); ++i) {
      blitz::Array<double, 1> line_col(line_(i, ra, k));
      blitz::Array<double, 1> sample_col(sample_(i, ra, k));
      extrapolate_line_helper(line_col);
      extrapolate_sample_helper(sample_col);
      line_col.reverseSelf(0);
      sample_col.reverseSelf(0);
      extrapolate_line_helper(line_col);
      extrapolate_sample_helper(sample_col);
    }
}

//-----------------------------------------------------------------------
/// Extrapolate data in the z/height direction
//-----------------------------------------------------------------------

void RsmGrid::extrapolate_z_direction()
{
  blitz::Range ra = blitz::Range::all();
  for(int j = 0; j < line_.cols(); ++j)
    for(int i = 0; i < line_.rows(); ++i) {
      blitz::Array<double, 1> line_col(line_(i, j, ra));
      blitz::Array<double, 1> sample_col(sample_(i, j, ra));
      extrapolate_line_helper(line_col);
      extrapolate_sample_helper(sample_col);
      line_col.reverseSelf(0);
      sample_col.reverseSelf(0);
      extrapolate_line_helper(line_col);
      extrapolate_sample_helper(sample_col);
    }
}

//-----------------------------------------------------------------------
/// Print to stream.
//-----------------------------------------------------------------------

void RsmGrid::print(std::ostream& Os) const
{
  Os << "RsmGrid:\n"
     << "  Number x: " << number_x(0) << "\n"
     << "  Number y: " << number_y(0) << "\n"
     << "  Number z: " << number_z() << "\n"
     << "  Interpolation order: " << interpolation_order() << "\n"
     << "  Start:    (" << x_start() << ", " << y_start() << ", " << z_start()
     << ")\n"
     << "  Delta:    (" << x_delta() << ", " << y_delta() << ", " << z_delta()
     << ")\n";
}

namespace {
constexpr std::string_view secformat = "{:03d}{:03d}{:>21}{:>21}{:>1}";
constexpr std::string_view gplaneformat =
    "{:03d}{:+21.14E}{:+21.14E}{:+21.14E}{:+21.14E}{:+21.14E}{:+21.14E}{:+09d}{"
    ":+09d}{:02d}{:02d}{:1d}{:1d}";
constexpr std::string_view igoffformat = "{:+04d}{:+04d}";
constexpr std::string_view szformat = "{:03d}{:03d}";
} // namespace

//-----------------------------------------------------------------------
/// The nodes of plane Zindex that have a value (the bounding box of
/// them), or the whole plane if none has. This is what tre_string
/// writes for the plane.
//-----------------------------------------------------------------------

RsmGrid::PlaneExtent RsmGrid::node_box(int Zindex) const
{
  PlaneExtent res;
  int xmin = line_.rows(), xmax = -1, ymin = line_.cols(), ymax = -1;
  for(int i = 0; i < line_.rows(); ++i)
    for(int j = 0; j < line_.cols(); ++j)
      if(!std::isnan(line_(i, j, Zindex)) ||
         !std::isnan(sample_(i, j, Zindex))) {
        xmin = std::min(xmin, i);
        xmax = std::max(xmax, i);
        ymin = std::min(ymin, j);
        ymax = std::max(ymax, j);
      }
  if(xmax < 0) {
    res.x0 = 0;
    res.y0 = 0;
    res.nx = line_.rows();
    res.ny = line_.cols();
  } else {
    res.x0 = xmin;
    res.y0 = ymin;
    res.nx = xmax - xmin + 1;
    res.ny = ymax - ymin + 1;
  }
  return res;
}

//-----------------------------------------------------------------------
/// Write to TRE string.
///
/// Note also that the TRE has a fixed precision which is less than
/// the machine precision. Writing a RsmGrid and then
/// reading it from a TRE does *not* in general give the exact same
/// RsmGrid, rather just one that is close.
///
/// Note that this is all the fields *except* the CETAG and CEL (the
/// front two). It is convenient to treat those special. (We can
/// revisit this in the future if we need to).
///
/// Each plane is written trimmed to its nodes that have a value (the
/// bounding box of them, with the x and y offsets of the plane). The
/// values round trip; the plane's size may not: a plane with blank
/// (NaN) nodes at its edges reads back smaller, and read_tre_string
/// fills the rest of the grid with NaN.
//-----------------------------------------------------------------------

std::string RsmGrid::tre_string() const
{
  // Before starting, check that all the data will fit. Give a better
  // error message for too large size.
  for(int i = 0; i < number_z(); ++i) {
    PlaneExtent e = node_box(i);
    if(e.nx > 999 || e.ny > 999) {
      Exception err;
      err << "The NITF TRE supports a maximum number_x and number_y of 999\n"
          << "  number_x(" << i << "): " << e.nx << "\n"
          << "  number_y(" << i << "): " << e.ny << "\n";
      throw err;
    }
  }
  if(tre_size() > 99999) {
    Exception e;
    e << "Maximimum size of TRE is 99999\n"
      << "  TRE size: " << tre_size() << "\n";
    throw e;
  }
  std::string res = base_tre_string();
  // Don't fill in the row and column fit error
  std::string row_fit_error;
  std::string col_fit_error;
  // The interpolation order (INTORD) the grid is evaluated with. This
  // was always written as 1, so other readers (MSP) interpolated
  // linearly a grid geocal interpolated with 3 points (finding 206).
  std::string int_ord = std::to_string(interpolation_order_);
  res += str_check_size(std::format(secformat, row_section_number_,
                                    col_section_number_, row_fit_error,
                                    col_fit_error, int_ord),
                        3 + 3 + 21 + 21 + 1);
  // This is the value that the line/sample are recorded relative
  // to. The TRE *only* has positive values, so this number needs to
  // be < the minimum value in the array so we don't need negative
  // numbers.
  int refrow = min_value_handle_nan(line_);
  int refcol = min_value_handle_nan(sample_);
  // Each plane is written trimmed to its nodes that have a value, at an
  // offset from the first plane (a grid read from a TRE with offsets and
  // different sizes per plane is held padded with NaN, see
  // read_tre_string; findings 202 and 207). A grid with values at every
  // node (a fitted one) is written whole, with offsets of 0.
  std::vector<PlaneExtent> ext(static_cast<std::size_t>(number_z()));
  for(int i = 0; i < number_z(); ++i)
    ext[static_cast<std::size_t>(i)] = node_box(i);
  res += str_check_size(
      std::format(gplaneformat, number_z(), z_delta_, x_delta_, y_delta_,
                  z_start_, x_start_ + ext[0].x0 * x_delta_,
                  y_start_ + ext[0].y0 * y_delta_, refrow, refcol,
                  total_number_row_digit_, total_number_col_digit_,
                  number_fractional_row_digit_, number_fractional_col_digit_),
      3 + 6 * 21 + 2 * 9 + 2 * 2 + 2 * 1);
  for(std::size_t i = 1; i < ext.size(); ++i) {
    int xoff = ext[i].x0 - ext[0].x0;
    int yoff = ext[i].y0 - ext[0].y0;
    res += str_check_size(std::format(igoffformat, xoff, yoff), 2 * 4);
  }
  // The actual grid value size depends on the total_number_rol_digit_
  // and total_number_col_digit_, so we need to create it here rather
  // than having a static variable defined.
  double lnscale = pow(10, number_fractional_row_digit_);
  double smpscale = pow(10, number_fractional_col_digit_);
  // A value is written as an integer of total_number_*_digit_ digits
  // (finding 105: this used to go through an int, which overflowed
  // with no error for a grid far from its reference row or with many
  // fractional digits).
  auto field = [](double V, int Ref, double Scale, int Ndigit, int Nfrac,
                  const char* Name) {
    if(std::isnan(V))
      return std::string(static_cast<std::size_t>(Ndigit), ' ');
    double f = floor((V - Ref) * Scale + 0.5);
    if(!(f >= 0 && f < pow(10.0, std::min(Ndigit, 18)))) {
      Exception e;
      e << "RsmGrid::tre_string: the " << Name << " value " << V
        << " (relative to the reference " << Name << " " << Ref
        << ") doesn't fit in a field of " << Ndigit << " digits with " << Nfrac
        << " fractional digits. Use fewer fractional digits or "
        << "more total digits (Number_fractional_" << Name
        << "_digit, Total_number_" << Name << "_digit)";
      throw e;
    }
    return str_check_size(
        std::format("{:0{}d}", static_cast<long long>(f), Ndigit), Ndigit);
  };
  for(int i = 0; i < number_z(); ++i) {
    const PlaneExtent& e = ext[static_cast<std::size_t>(i)];
    res += str_check_size(std::format(szformat, e.nx, e.ny), 2 * 3);
    for(int i1 = e.x0; i1 < e.x0 + e.nx; ++i1)
      for(int i2 = e.y0; i2 < e.y0 + e.ny; ++i2) {
        res += field(line_(i1, i2, i), refrow, lnscale, total_number_row_digit_,
                     number_fractional_row_digit_, "row");
        res +=
            field(sample_(i1, i2, i), refcol, smpscale, total_number_col_digit_,
                  number_fractional_col_digit_, "col");
      }
  }
  // Don't fill in the row and column fit error
  // std::string row_fit_error="";
  // std::string col_fit_error="";
  // res += str_check_size(std::format(secformat, row_section_number_,
  //                                   col_section_number_, row_fit_error,
  //                                   col_fit_error),
  // 			3 + 3 + 21 + 21);
  // res += str_check_size(scaleformat % line_offset_ % sample_offset_ %
  // 			x_offset_ % y_offset_ % z_offset_, 5 * 21);
  // res += str_check_size(scaleformat % line_scale_ % sample_scale_ %
  // 			x_scale_ % y_scale_ % z_scale_, 5 * 21);
  // res += line_num_.tre_string();
  // res += line_den_.tre_string();
  // res += sample_num_.tre_string();
  // res += sample_den_.tre_string();
  return res;
}

//-----------------------------------------------------------------------
/// Read a TRE string.
///
/// This should have all the TRE *except* for the front CETAG and CEL.
/// It is convenient to treat these fields as special. (We can
/// revisit this in the future if we need to).
//-----------------------------------------------------------------------

std::shared_ptr<RsmGrid> RsmGrid::read_tre_string(const std::string& Tre_in)
{

  std::stringstream in(Tre_in);
  std::shared_ptr<RsmGrid> res(new RsmGrid);
  res->base_read_tre_string(in);
  res->row_section_number_ = read_size<int>(in, 3);
  res->col_section_number_ = read_size<int>(in, 3);
  std::string trash = read_size<std::string>(in, 21);
  trash = read_size<std::string>(in, 21);
  // The interpolation order is honoured (it was ignored, and the grid
  // interpolated with 3 points whatever it said, finding 208). An order
  // geocal doesn't implement (0) is refused.
  {
    std::string t = read_size<std::string>(in, 1);
    int ord = -1;
    if(t.size() == 1 && t[0] >= '0' && t[0] <= '9')
      ord = t[0] - '0';
    if(ord < 1 || ord > 3) {
      Exception e;
      e << "RSMGGA interpolation order (INTORD) '" << t
        << "' isn't implemented (geocal implements 1, 2 and 3)";
      throw e;
    }
    res->interpolation_order_ = ord;
  }
  int num_z = read_count(in, 3, "number of z planes");
  // 0 planes read as a grid with no data
  if(num_z < 1)
    throw Exception("RSM grid TRE has no z planes");
  res->z_delta_ = read_size<double>(in, 21);
  res->x_delta_ = read_size<double>(in, 21);
  res->y_delta_ = read_size<double>(in, 21);
  res->z_start_ = read_size<double>(in, 21);
  res->x_start_ = read_size<double>(in, 21);
  res->y_start_ = read_size<double>(in, 21);
  int refrow = read_size<int>(in, 9);
  int refcol = read_size<int>(in, 9);
  res->total_number_row_digit_ = read_size<int>(in, 2);
  res->total_number_col_digit_ = read_size<int>(in, 2);
  res->number_fractional_row_digit_ = read_size<int>(in, 1);
  res->number_fractional_col_digit_ = read_size<int>(in, 1);
  // A node of no digits costs no characters, so the planes could ask for
  // any amount of memory (finding 92)
  if(res->total_number_row_digit_ < 1 || res->total_number_col_digit_ < 1)
    throw Exception("RSMGGA field TNUMRD or TNUMCD isn't at least 1 (TNUMRD "
                    "{}, TNUMCD {})",
                    res->total_number_row_digit_, res->total_number_col_digit_);
  // The image range isn't in the RSMGGA: for a single section grid
  // it is in the RSMIDA (Rsm::rsm_base sets it from the RsmId), for a
  // section of a multi-section grid the RsmMultiSection has it. Until
  // then the range is empty (have_image_range() is false), so nothing
  // is in the valid range rather than a wrong range (finding 104).
  res->min_line_ = 0;
  res->max_line_ = -1;
  res->min_sample_ = 0;
  res->max_sample_ = -1;
  res->ignore_igc_error_in_fit_ = true;
  // Each plane after the first can start at an offset in x and y from
  // the first plane, and the planes can have different numbers of
  // points (STDI-0002 allows both; NGA's sample i_6130e has them,
  // findings 202 and 207). We keep the convention of one array for all
  // the planes (see line_ in the header): the array covers every plane,
  // its first node is at the smallest offset, and the nodes a plane
  // doesn't have are NaN. Each plane's extent is kept (plane_extent),
  // the interpolation treats it as an edge.
  std::vector<int> xoff(static_cast<std::size_t>(num_z), 0);
  std::vector<int> yoff(static_cast<std::size_t>(num_z), 0);
  for(std::size_t i = 1; i < static_cast<std::size_t>(num_z); ++i) {
    xoff[i] = read_size<int>(in, 4);
    yoff[i] = read_size<int>(in, 4);
  }
  double lnscale = pow(10, res->number_fractional_row_digit_);
  double smpscale = pow(10, res->number_fractional_col_digit_);
  std::vector<blitz::Array<double, 2>> pline, psample;
  for(std::size_t i = 0; i < static_cast<std::size_t>(num_z); ++i) {
    int num_x = read_count(in, 3, "number of x points");
    int num_y = read_count(in, 3, "number of y points");
    check_characters_left(
        in,
        static_cast<std::uintmax_t>(num_x) *
            static_cast<std::uintmax_t>(num_y) *
            static_cast<std::uintmax_t>(res->total_number_row_digit_ +
                                        res->total_number_col_digit_),
        "RSMGGA grid nodes");
    blitz::Array<double, 2> ln(num_x, num_y), smp(num_x, num_y);
    for(int i1 = 0; i1 < num_x; ++i1)
      for(int i2 = 0; i2 < num_y; ++i2) {
        ln(i1, i2) =
            (read_size_nan(in, res->total_number_row_digit_) / lnscale) +
            refrow;
        smp(i1, i2) =
            (read_size_nan(in, res->total_number_col_digit_) / smpscale) +
            refcol;
      }
    pline.push_back(ln);
    psample.push_back(smp);
  }
  int xmin = 0, xmax = 0, ymin = 0, ymax = 0;
  std::int64_t nnode = 0;
  for(std::size_t i = 0; i < static_cast<std::size_t>(num_z); ++i) {
    xmin = std::min(xmin, xoff[i]);
    ymin = std::min(ymin, yoff[i]);
    xmax = std::max(xmax, xoff[i] + pline[i].rows());
    ymax = std::max(ymax, yoff[i] + pline[i].cols());
    nnode += static_cast<std::int64_t>(pline[i].size());
  }
  // Planes offset far from each other make an array that is almost all
  // padding, a size unrelated to the TRE's (one fuzzed TRE asked for 3.2 GB,
  // finding 92). Refuse a grid with more than 10 times the nodes the TRE
  // gives (any grid of up to a million nodes is kept).
  {
    const std::int64_t nbox = static_cast<std::int64_t>(xmax - xmin) *
                              static_cast<std::int64_t>(ymax - ymin) * num_z;
    if(nbox > std::max<std::int64_t>(10 * nnode, 1000000))
      throw Exception("RSMGGA plane offsets (GRDXO, GRDYO) spread the planes "
                      "over a grid of {} nodes, more than 10 times the {} "
                      "nodes the TRE gives",
                      nbox, nnode);
  }
  res->line_.resize(grid_extent(xmax - xmin, ymax - ymin, num_z));
  res->sample_.resize(res->line_.shape());
  res->line_ = std::numeric_limits<double>::quiet_NaN();
  res->sample_ = std::numeric_limits<double>::quiet_NaN();
  for(std::size_t i = 0; i < static_cast<std::size_t>(num_z); ++i) {
    int k = static_cast<int>(i);
    for(int i1 = 0; i1 < pline[i].rows(); ++i1)
      for(int i2 = 0; i2 < pline[i].cols(); ++i2) {
        res->line_(xoff[i] - xmin + i1, yoff[i] - ymin + i2, k) =
            pline[i](i1, i2);
        res->sample_(xoff[i] - xmin + i1, yoff[i] - ymin + i2, k) =
            psample[i](i1, i2);
      }
  }
  res->plane_extent_.resize(static_cast<std::size_t>(num_z));
  for(std::size_t i = 0; i < static_cast<std::size_t>(num_z); ++i)
    res->plane_extent_[i] = PlaneExtent{.x0 = xoff[i] - xmin,
                                        .y0 = yoff[i] - ymin,
                                        .nx = pline[i].rows(),
                                        .ny = pline[i].cols()};
  res->x_start_ += xmin * res->x_delta_;
  res->y_start_ += ymin * res->y_delta_;
  // res->nline_fit_ = 20;
  // res->nsample_fit_ = 20;
  // res->nheight_fit_ = 20;
  // res->nsecond_pass_fit_ = 20;
  // res->ignore_igc_error_in_fit_ = false;
  // res->row_section_number_ = read_size<int>(in, 3);
  // res->col_section_number_ = read_size<int>(in, 3);
  // std::string trash = read_size<std::string>(in, 21);
  // trash = read_size<std::string>(in, 21);
  // res->line_offset_ = read_size<double>(in, 21);
  // res->sample_offset_ = read_size<double>(in, 21);
  // res->x_offset_ = read_size<double>(in, 21);
  // res->y_offset_ = read_size<double>(in, 21);
  // res->z_offset_ = read_size<double>(in, 21);
  // res->line_scale_ = read_size<double>(in, 21);
  // res->sample_scale_ = read_size<double>(in, 21);
  // res->x_scale_ = read_size<double>(in, 21);
  // res->y_scale_ = read_size<double>(in, 21);
  // res->z_scale_ = read_size<double>(in, 21);
  // res->line_num_.read_tre_string(in);
  // res->line_den_.read_tre_string(in);
  // res->sample_num_.read_tre_string(in);
  // res->sample_den_.read_tre_string(in);
  check_end_of_stream(in);
  return res;
}
