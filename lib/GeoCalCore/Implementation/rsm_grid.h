#pragma once
#include "rsm_base.h"
#include <limits>
#include <vector>

namespace GeoCal {
class ImageGroundConnection;
class CoordinateConverter;

/****************************************************************/ /**
  Use a interpolation grid to map from ground to image.

  The grid is interpolated with Lagrange interpolation of
  interpolation_order() (1, 2 or 3; 3 by default) along each of the
  three axes, the RSMGGA's interpolation order (INTORD). See
  image_coordinate for which grid nodes are used.

  This can contain missing data, either because it is outside of the
  image or because the initial ImageGroundConnection failed for a
  particular point. We record these as NaNs. Near a missing node the
  interpolation falls back to a lower order (at the edges of the grid,
  and of each plane's extent, see plane_extent, the nodes used are
  shifted inside it instead), see image_coordinate.

  Right now this just carries through, we should probably add some
  kind of a status for image_coordinate.

  We plan on using the same grid for a full ground to image map, or
  for doing a correction.
*******************************************************************/

class RsmGrid : public RsmBase {
  // The copy constructor is private: clone uses it (a deep copy).
  // No assignment.
public:
  RsmGrid& operator=(const RsmGrid&) = delete;
  ~RsmGrid() override = default;
  RsmGrid(int N_x, int N_y, int N_z, bool Ignore_igc_error_in_fit = false,
          int Total_number_row_digit = 11, int Total_number_col_digit = 11,
          int Number_fractional_row_digit = 2,
          int Number_fractional_col_digit = 2, int Row_section_number = 1,
          int Col_section_number = 1, const std::string& Image_identifier = "",
          const std::string& Rsm_support_data_edition = "fake-1",
          int Interpolation_order = 3)
    : RsmBase(Image_identifier, Rsm_support_data_edition), have_z_range_(false),
      line_(grid_extent(N_x, N_y, N_z)), sample_(line_.shape()),
      ignore_igc_error_in_fit_(Ignore_igc_error_in_fit),
      total_number_row_digit_(Total_number_row_digit),
      total_number_col_digit_(Total_number_col_digit),
      number_fractional_row_digit_(Number_fractional_row_digit),
      number_fractional_col_digit_(Number_fractional_col_digit),
      row_section_number_(Row_section_number),
      col_section_number_(Col_section_number),
      interpolation_order_(check_interpolation_order(Interpolation_order))
  {
    // NaN is the grid's "no value": a grid that isn't fitted yet has
    // none (Phase 10 finding 14: it was uninitialized memory).
    line_ = std::numeric_limits<double>::quiet_NaN();
    sample_ = std::numeric_limits<double>::quiet_NaN();
    set_full_plane_extent();
  }
  void print(std::ostream& Os) const override;
  //-----------------------------------------------------------------------
  /// A copy, as RsmRationalPolynomial::clone: the image identifier,
  /// edition, section numbers, the grid and its extent are kept (P16
  /// S19; this made a new, unfitted grid of the same shape with
  /// section 1, 1 and edition "fake-1"). A fit of the copy replaces
  /// its grid.
  //-----------------------------------------------------------------------

  std::shared_ptr<RsmBase> clone() const override
  {
    return std::shared_ptr<RsmBase>(new RsmGrid(*this));
  }
  bool check_zero_crossing(
      [[maybe_unused]] double Grid_spacing = 0.01) const override
  {
    return false;
  }
  virtual ImageCoordinate image_coordinate(double X, double Y, double Z,
                                           bool Extrapolate_ok) const;
  ImageCoordinate image_coordinate(double X, double Y, double Z) const override
  {
    return image_coordinate(X, Y, Z, false);
  }

  virtual blitz::Array<double, 2>
  image_coordinate(const blitz::Array<double, 1>& X,
                   const blitz::Array<double, 1>& Y,
                   const blitz::Array<double, 1>& Z, bool Extrapolate_ok) const;
  blitz::Array<double, 2>
  image_coordinate(const blitz::Array<double, 1>& X,
                   const blitz::Array<double, 1>& Y,
                   const blitz::Array<double, 1>& Z) const override
  {
    return image_coordinate(X, Y, Z, false);
  }

  virtual blitz::Array<double, 3>
  image_coordinate(const blitz::Array<double, 2>& X,
                   const blitz::Array<double, 2>& Y,
                   const blitz::Array<double, 2>& Z, bool Extrapolate_ok) const;
  blitz::Array<double, 3>
  image_coordinate(const blitz::Array<double, 2>& X,
                   const blitz::Array<double, 2>& Y,
                   const blitz::Array<double, 2>& Z) const override
  {
    return image_coordinate(X, Y, Z, false);
  }

  virtual blitz::Array<double, 4>
  image_coordinate(const blitz::Array<double, 3>& X,
                   const blitz::Array<double, 3>& Y,
                   const blitz::Array<double, 3>& Z, bool Extrapolate_ok) const;
  blitz::Array<double, 4>
  image_coordinate(const blitz::Array<double, 3>& X,
                   const blitz::Array<double, 3>& Y,
                   const blitz::Array<double, 3>& Z) const override
  {
    return image_coordinate(X, Y, Z, false);
  }

  virtual blitz::Array<double, 2>
  image_coordinate_jacobian(double X, double Y, double Z,
                            bool Extrapolate_ok) const;
  blitz::Array<double, 2> image_coordinate_jacobian(double X, double Y,
                                                    double Z) const override
  {
    return image_coordinate_jacobian(X, Y, Z, false);
  }

  void initial_guess([[maybe_unused]] double Line,
                     [[maybe_unused]] double Sample, double Z, double& X_guess,
                     double& Y_guess) const override
  {
    int z_index = static_cast<int>(floor((Z - z_start()) / z_delta() + 0.5));
    X_guess =
        x_start() + x_delta() * (x_offset(z_index) + number_x(z_index) / 2.0);
    Y_guess =
        y_start() + y_delta() * (y_offset(z_index) + number_y(z_index) / 2.0);
  }
  double initial_guess_z([[maybe_unused]] double Line,
                         [[maybe_unused]] double Sample) const override
  {
    return z_start() + z_delta() * number_z() / 2.0;
  }
  void fit(const ImageGroundConnection& Igc, const CoordinateConverter& Cconv,
           double Min_height, double Max_height, int Min_line, int Max_line,
           int Min_sample, int Max_sample,
           std::optional<double> Max_error = 1.0) override;
  void fit_data([[maybe_unused]] const blitz::Array<double, 2>& Data,
                [[maybe_unused]] int Min_line, [[maybe_unused]] int Max_line,
                [[maybe_unused]] int Min_sample,
                [[maybe_unused]] int Max_sample) override
  {
    throw Exception("Not implemented");
  }
  void fit_corr(const ImageGroundConnection& IGc,
                const CoordinateConverter& Cconv, const RsmBase& Rb);

  void extrapolate_x_direction();
  void extrapolate_y_direction();
  void extrapolate_z_direction();

  //-----------------------------------------------------------------------
  /// Number of X values in grid. This can potentially depend on the z
  /// axis value.
  ///
  /// This, number_y, x_offset, y_offset and initial_guess describe the
  /// padded box geocal keeps every plane in (the whole grid), not the
  /// plane's own extent: a plane read from a TRE with fewer nodes, or
  /// written trimmed, has its extent in plane_extent(Zindex), and the
  /// nodes outside it are NaN.
  //-----------------------------------------------------------------------

  int number_x([[maybe_unused]] int Zindex) const { return line_.rows(); }

  //-----------------------------------------------------------------------
  /// Number of Y values in grid. This can potentially depend on the z
  /// axis value.
  //-----------------------------------------------------------------------

  int number_y([[maybe_unused]] int Zindex) const { return line_.cols(); }

  //-----------------------------------------------------------------------
  /// Number of Z values in grid
  //-----------------------------------------------------------------------

  int number_z() const { return line_.depth(); }

  //-----------------------------------------------------------------------
  /// Offset in X pixels of particular z_index grid relative to the
  /// initial grid
  //-----------------------------------------------------------------------

  int x_offset([[maybe_unused]] int Zindex) const { return 0; }

  //-----------------------------------------------------------------------
  /// Offset in Y pixels of particular z_index grid relative to the
  /// initial grid
  //-----------------------------------------------------------------------

  int y_offset([[maybe_unused]] int Zindex) const { return 0; }

  //-----------------------------------------------------------------------
  /// First X value in grid. This is for the first index, use x_offset
  /// for other z index values.
  //-----------------------------------------------------------------------

  double x_start() const { return x_start_; }

  //-----------------------------------------------------------------------
  /// First Y value in grid.
  //-----------------------------------------------------------------------

  double y_start() const { return y_start_; }

  //-----------------------------------------------------------------------
  /// First Z value in grid.
  //-----------------------------------------------------------------------

  double z_start() const { return z_start_; }

  //-----------------------------------------------------------------------
  /// Spacing of X in grid.
  //-----------------------------------------------------------------------

  double x_delta() const { return x_delta_; }

  //-----------------------------------------------------------------------
  /// Spacing of Y in grid.
  //-----------------------------------------------------------------------

  double y_delta() const { return y_delta_; }

  //-----------------------------------------------------------------------
  /// Spacing of Z in grid.
  //-----------------------------------------------------------------------

  double z_delta() const { return z_delta_; }

  //-----------------------------------------------------------------------
  /// Grid of Line values
  //-----------------------------------------------------------------------

  const blitz::Array<double, 3>& line_grid() const { return line_; }

  //-----------------------------------------------------------------------
  /// Grid of sample values
  //-----------------------------------------------------------------------

  const blitz::Array<double, 3>& sample_grid() const { return sample_; };

  int min_line() const override { return min_line_; }
  int max_line() const override { return max_line_; }
  int min_sample() const override { return min_sample_; }
  int max_sample() const override { return max_sample_; }

  //-----------------------------------------------------------------------
  /// False for a grid read from its TRE (the RSMGGA doesn't hold the
  /// image range, the RSMIDA does) until the range is set, by
  /// image_range or by Rsm::rsm_base from its RsmId. The range is
  /// then empty, so no image coordinate is in the valid range.
  //-----------------------------------------------------------------------

  bool have_image_range() const
  {
    return min_line_ <= max_line_ && min_sample_ <= max_sample_;
  }

  //-----------------------------------------------------------------------
  /// Set the image range the grid covers (min_line to max_line and
  /// min_sample to max_sample, both ends included).
  //-----------------------------------------------------------------------

  void image_range(int Min_line, int Max_line, int Min_sample, int Max_sample)
  {
    min_line_ = Min_line;
    max_line_ = Max_line;
    min_sample_ = Min_sample;
    max_sample_ = Max_sample;
  }
  double min_x() const override { return x_start(); }
  // The last grid node is at number - 1 (this used to be number, one node
  // past the end of the grid).
  double max_x() const override
  {
    return x_start() + x_delta() * (number_x(0) - 1);
  }
  double min_y() const override { return y_start(); }
  double max_y() const override
  {
    return y_start() + y_delta() * (number_y(0) - 1);
  }
  double min_z() const override { return z_start(); }
  double max_z() const override
  {
    return z_start() + z_delta() * (number_z() - 1);
  }

  //-----------------------------------------------------------------------
  /// If true, ignore igc errors in fit.
  //-----------------------------------------------------------------------

  bool ignore_igc_error_in_fit() const { return ignore_igc_error_in_fit_; }

  //-----------------------------------------------------------------------
  /// If true, ignore igc errors in fit.
  //-----------------------------------------------------------------------

  void ignore_igc_error_in_fit(bool V) { ignore_igc_error_in_fit_ = V; }

  //-----------------------------------------------------------------------
  /// Row section number.
  //-----------------------------------------------------------------------
  int row_section_number() const override { return row_section_number_; }
  void row_section_number(int V) override { row_section_number_ = V; }

  //-----------------------------------------------------------------------
  /// Column section number.
  //-----------------------------------------------------------------------
  int col_section_number() const override { return col_section_number_; }
  void col_section_number(int V) override { col_section_number_ = V; }

  //-----------------------------------------------------------------------
  /// The order of the Lagrange interpolation along each axis, 1, 2 or
  /// 3 (the RSMGGA's INTORD). A new grid has 3. A grid read from an
  /// archive of class version 2 or older has 2: it was evaluated with 3
  /// points then (nodes i - 1, i, i + 1, where order 2 now takes the 3
  /// centred on the nearest node, so the numbers differ a little).
  //-----------------------------------------------------------------------

  int interpolation_order() const { return interpolation_order_; }
  void interpolation_order(int V)
  {
    interpolation_order_ = check_interpolation_order(V);
  }

  int total_number_row_digit() const { return total_number_row_digit_; }
  void total_number_row_digit(int v) { total_number_row_digit_ = v; }
  int total_number_col_digit() const { return total_number_col_digit_; }
  void total_number_col_digit(int v) { total_number_col_digit_ = v; }
  int number_fractional_row_digit() const
  {
    return number_fractional_row_digit_;
  }
  void number_fractional_row_digit(int v) { number_fractional_row_digit_ = v; }
  int number_fractional_col_digit() const
  {
    return number_fractional_col_digit_;
  }
  void number_fractional_col_digit(int v) { number_fractional_col_digit_ = v; }

  //-----------------------------------------------------------------------
  /// The nodes a plane (one z index) has, a box of nx by ny nodes from
  /// node (x0, y0) of line_grid() and sample_grid().
  //-----------------------------------------------------------------------

  struct PlaneExtent {
    int x0 = 0, y0 = 0, nx = 0, ny = 0;
  };

  //-----------------------------------------------------------------------
  /// The extent of plane Zindex. The RSMGGA lets each plane have its own
  /// extent (an offset and a number of x and y nodes); a grid read from
  /// its TRE keeps those, and the nodes of line_grid() outside of a
  /// plane's extent are NaN. A fitted grid's planes are the whole grid.
  /// A plane's extent is an edge for the interpolation, as the edges of
  /// the grid are (see image_coordinate).
  //-----------------------------------------------------------------------

  const PlaneExtent& plane_extent(int Zindex) const
  {
    range_check(Zindex, 0, static_cast<int>(plane_extent_.size()));
    return plane_extent_[static_cast<std::size_t>(Zindex)];
  }

  std::string tre_string() const;
  static std::shared_ptr<RsmGrid> read_tre_string(const std::string& Tre_in);

  //-----------------------------------------------------------------------
  /// Calculate the TRE size that we will try to write, so we can check
  /// if it is too big. This is the size that will go into the CEL
  /// field (so the total TRE size - 11).
  //-----------------------------------------------------------------------
  int tre_size() const
  {
    int res = 80 + 40 + 3 + 3 + 21 + 21 + 1 + 3 + 21 + 21 + 21 + 21 + 21 + 21 +
              9 + 9 + 2 + 2 + 1 + 1 + (number_z() - 1) * (4 + 4) +
              (number_z()) * (3 + 3);
    for(int i = 0; i < number_z(); ++i) {
      PlaneExtent e = node_box(i);
      res += e.nx * e.ny * (total_number_row_digit_ + total_number_col_digit_);
    }
    return res;
  }

  //-----------------------------------------------------------------------
  /// Based on examples, the MSP library seems to prefer that all
  /// sections have the same z start and delta. This isn't actually
  /// required from the RSM standard, but seems to be one of the those
  /// "unstated" requirements. This gives access  for RsmMultiSection to
  /// pass the z values to use, rather than computing this in fit.
  //-----------------------------------------------------------------------

  void set_z_range(double Z_min, double Z_max) override
  {
    z_start_ = Z_min;
    z_delta_ = (Z_max - Z_min) / (number_z() - 1);
    have_z_range_ = true;
  }
protected:
  RsmGrid() : have_z_range_(false) {}
private:
  // Deep copy (the arrays aren't shared), for clone
  RsmGrid(const RsmGrid& G)
    : GenericObject(G), RsmBase(G), have_z_range_(G.have_z_range_),
      line_(G.line_.copy()), sample_(G.sample_.copy()),
      plane_extent_(G.plane_extent_), x_start_(G.x_start_),
      y_start_(G.y_start_), z_start_(G.z_start_), x_delta_(G.x_delta_),
      y_delta_(G.y_delta_), z_delta_(G.z_delta_), min_line_(G.min_line_),
      max_line_(G.max_line_), min_sample_(G.min_sample_),
      max_sample_(G.max_sample_),
      ignore_igc_error_in_fit_(G.ignore_igc_error_in_fit_),
      total_number_row_digit_(G.total_number_row_digit_),
      total_number_col_digit_(G.total_number_col_digit_),
      number_fractional_row_digit_(G.number_fractional_row_digit_),
      number_fractional_col_digit_(G.number_fractional_col_digit_),
      row_section_number_(G.row_section_number_),
      col_section_number_(G.col_section_number_),
      interpolation_order_(G.interpolation_order_)
  {
  }
  PlaneExtent node_box(int Zindex) const;
  void set_full_plane_extent()
  {
    plane_extent_.assign(
        static_cast<std::size_t>(line_.depth()),
        PlaneExtent{.x0 = 0, .y0 = 0, .nx = line_.rows(), .ny = line_.cols()});
  }
  static int check_interpolation_order(int V)
  {
    if(V < 1 || V > 3) {
      Exception e;
      e << "RsmGrid interpolation order " << V
        << " isn't implemented (geocal implements 1, 2 and 3)";
      throw e;
    }
    return V;
  }
  // The grid size, checked before the arrays are made: a negative extent
  // made an array that the NaN fill below wrote outside of.
  static blitz::TinyVector<int, 3> grid_extent(int N_x, int N_y, int N_z)
  {
    range_min_check(N_x, 0);
    range_min_check(N_y, 0);
    range_min_check(N_z, 0);
    return {N_x, N_y, N_z};
  }
  bool have_z_range_;
  // Note, by convention we *don't* include the x_offset, y_offset in
  // line_ and sample_. So we always have things relative to the
  // initial plane. The x_offset and y_offset is only used when we
  // store line_ and sample_, we instead use a larger array to fully
  // fit the data and fill the edges in with NaN. This speeds up the
  // code. We can revisit this if needed, this is really just an
  // internal convention we use and we could change this if desired.
  blitz::Array<double, 3> line_, sample_;
  // The extent of each plane in line_ and sample_ (see plane_extent).
  std::vector<PlaneExtent> plane_extent_;
  int min_value_handle_nan(const blitz::Array<double, 3>& D) const
  {
    double r = blitz::min(blitz::where(blitz::blitz_isnan(D),
                                       std::numeric_limits<double>::max(), D));
    if(r == std::numeric_limits<double>::max())
      r = 0; //Handling for all nan data
    return static_cast<int>(floor(r));
  }
  void extrapolate_line_helper(blitz::Array<double, 1>& d)
  {
    const int max_diff = 1000;
    for(int i = 2; i < d.rows(); ++i)
      if(std::isnan(d(i)) && !std::isnan(d(i - 2)) && !std::isnan(d(i - 1))) {
        // For some cases we can get extreme behavior when
        // extrapolating. Since anything outside of the line/sample
        // range is invalid anyways, we switch to a single pixel
        // spacing when we get too far out of the range.
        if(d(i - 1) < min_line_ - max_diff || d(i - 1) > max_line_ + max_diff) {
          if((d(i - 1) - d(i - 2)) < 0)
            d(i) = d(i - 1) - 1;
          else
            d(i) = d(i - 1) + 1;
        } else {
          d(i) = d(i - 1) + (d(i - 1) - d(i - 2));
        }
      }
  }
  void extrapolate_sample_helper(blitz::Array<double, 1>& d)
  {
    const int max_diff = 1000;
    for(int i = 2; i < d.rows(); ++i)
      if(std::isnan(d(i)) && !std::isnan(d(i - 2)) && !std::isnan(d(i - 1))) {
        // For some cases we can get extreme behavior when
        // extrapolating. Since anything outside of the line/sample
        // range is invalid anyways, we switch to a single pixel
        // spacing when we get too far out of the range.
        if(d(i - 1) < min_sample_ - max_diff ||
           d(i - 1) > max_sample_ + max_diff) {
          if((d(i - 1) - d(i - 2)) < 0)
            d(i) = d(i - 1) - 1;
          else
            d(i) = d(i - 1) + 1;
        } else {
          d(i) = d(i - 1) + (d(i - 1) - d(i - 2));
        }
      }
  }
  double x_start_{}, y_start_{}, z_start_{}, x_delta_{}, y_delta_{}, z_delta_{};
  int min_line_{}, max_line_{}, min_sample_{}, max_sample_{};
  bool ignore_igc_error_in_fit_{};
  int total_number_row_digit_{}, total_number_col_digit_{},
      number_fractional_row_digit_{}, number_fractional_col_digit_{};
  int row_section_number_{}, col_section_number_{};
  int interpolation_order_{3};
  GEOCAL_SERIALIZABLE_SPLIT();
};
}

GEOCAL_EXPORT_KEY(RsmGrid);
GEOCAL_CLASS_VERSION(RsmGrid, 4);
