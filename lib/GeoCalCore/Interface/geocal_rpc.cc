#include "geocal_rpc.h"
#include "planet_coordinate.h"
#include "raster_image.h"
#include "geocal_linear_algebra.h"
#include "geocal_root.h"
#include "simple_dem.h"
#include "image_ground_connection.h"
#include "geocal_serialize_support.h"
#include "denominator_check.h"
#include "rational_fit.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <format>
#include <limits>
#include <memory>
#include <utility>
using namespace GeoCal;
using namespace blitz;

#ifdef GEOCAL_HAVE_BOOST_SERIALIZATION
template<class Archive>
void Rpc::serialize(Archive& ar, const unsigned int version)
{
  GEOCAL_GENERIC_BASE(Rpc);
  ar& GEOCAL_NVP(error_bias) & GEOCAL_NVP(error_random) & GEOCAL_NVP(rpc_type) &
      GEOCAL_NVP(height_offset) & GEOCAL_NVP(height_scale) &
      GEOCAL_NVP(latitude_offset) & GEOCAL_NVP(latitude_scale) &
      GEOCAL_NVP(longitude_offset) & GEOCAL_NVP(longitude_scale) &
      GEOCAL_NVP(line_offset) & GEOCAL_NVP(line_scale) &
      GEOCAL_NVP(sample_offset) & GEOCAL_NVP(sample_scale) &
      GEOCAL_NVP(line_denominator) & GEOCAL_NVP(line_numerator) &
      GEOCAL_NVP(sample_denominator) & GEOCAL_NVP(sample_numerator) &
      GEOCAL_NVP(fit_line_numerator) & GEOCAL_NVP(fit_sample_numerator);
  // Older version didn't have coordinate_converter. The default of a
  // null point uses Geodetic, so we can just skip setting this for
  // older versions.
  if(version > 0)
    ar& GEOCAL_NVP(coordinate_converter);
}

GEOCAL_IMPLEMENT(Rpc);
#endif

std::shared_ptr<CoordinateConverter>
    Rpc::default_coordinate_converter(new GeodeticConverter);

const double Rpc::denominator_tolerance = 0.05;

//-----------------------------------------------------------------------
/// Generate a RPC that approximates the calculation done by a
/// ImageGroundConnection.  We determine that latitude and longitude
/// range to use automatically to cover the range given by the
/// ImageGroundConnection.
///
/// This routine always ignores ImageGroundConnectionFailed
/// exceptions, and just skips to the next point. But if we are using
/// python code for the ImageGroundConnection we can't translate
/// errors to ImageGroundConnectionFailed (this is a limitation of
/// SWIG). So you can optionally specify Ignore_error as true, in
/// which case we ignore *all* exceptions and just skip to the next
/// point.
///
/// We normally look at all image points when generating the RPC. You
/// can optionally specify Skip_masked_point to skip all image points
/// that are masked.
///
/// The fit grid has Nln + 1 lines from the first to the last line of
/// the image, Nsmp + 1 samples from the first to the last sample, and
/// Nheight heights from Min_height to Max_height (both included).
///
/// The fit is regularized (ridge on the denominator coefficients,
/// decision D5 of the Phase 11 fix plan; see rational_fit.h for the
/// method and its source, Tao and Hu 2001, and
/// claude_notes/d5_regularized_fit_experiment.md). The regularization
/// is chosen with validation points that are not fit points: the
/// centres of the fit grid's cells (Nln x Nsmp x (Nheight - 1)
/// points), with their true image coordinates from Igc. This about
/// doubles the number of Igc calls (8820 fit points and 7600 validation
/// points with the defaults), so generate_rpc takes about twice as
/// long as it did before the regularization.
///
/// The errors at the validation points are recorded in error_bias and
/// error_random, which the RPC00B TRE (STDI-0002 Appendix E, ERR_BIAS
/// and ERR_RAND) and GDAL's RPC metadata give in meters: the RMS per
/// horizontal axis of the mean error (bias) and of the error about
/// the mean (random), converted from pixels with the fit grid's mean
/// ground distance per pixel in the line and sample directions. These
/// are the error of the RPC as an approximation of Igc only (not of
/// Igc itself), and the TRE keeps 2 decimals, so a good fit shows as 0.
///
/// If the largest line or sample error at the validation points is
/// more than Max_error pixels (1 by default), we throw an exception: an
/// RPC can't represent Igc that well over this image and height range
/// (for example a staring camera over a wide field, igc_staring). Pass
/// std::nullopt (None in python, igc_to_rpc --max-error=none) to turn
/// the check off and return the RPC whatever its error (error_bias and
/// error_random still say how good it is).
///
/// After the fit, the line and sample denominators are checked over
/// the image and height range on a grid finer than the fit's. If
/// either changes sign, or comes close to 0 (see
/// denominator_tolerance), the RPC has a pole inside the image and we
/// throw an exception rather than return it. With the regularization
/// this should not happen.
//-----------------------------------------------------------------------

Rpc Rpc::generate_rpc(const ImageGroundConnection& Igc, double Min_height,
                      double Max_height, int Nln, int Nsmp, int Nheight,
                      bool Skip_masked_point, bool Ignore_error,
                      std::optional<double> Max_error)
{
  // The spacing divides by these
  range_min_check(Nln, 1);
  range_min_check(Nsmp, 1);
  range_min_check(Nheight, 1);
  // The fit grid covers the image, so an empty image leaves nothing to
  // fit (finding 210: this gave "linear_least_squares was given a NaN
  // or infinite value")
  if(Igc.number_line() < 1 || Igc.number_sample() < 1) {
    Exception e;
    e << "Rpc::generate_rpc: the ImageGroundConnection's image is "
      << Igc.number_line() << " x " << Igc.number_sample()
      << " (number_line x number_sample), so there is nothing to fit. "
      << "Give the ImageGroundConnection an image (or a size).";
    throw e;
  }
  Rpc rpc;
  rpc.error_bias = 0;
  rpc.error_random = 0;
  rpc.rpc_type = Rpc::RPC_B;

  // The NITF convention is to have these be integers.
  rpc.height_offset = floor((Max_height + Min_height) / 2.0 + 0.5);
  rpc.height_scale = floor((Max_height - Min_height) / 2.0 + 0.5);
  rpc.line_offset = floor(Igc.number_line() / 2.0 + 0.5);
  rpc.line_scale = floor(Igc.number_line() / 2.0 + 0.5);
  rpc.sample_offset = floor(Igc.number_sample() / 2.0 + 0.5);
  rpc.sample_scale = floor(Igc.number_sample() / 2.0 + 0.5);

  std::vector<double> ln, smp, lat, lon, h;
  // The ground points of the fit grid, for the ground distance per pixel
  std::vector<std::shared_ptr<GroundCoordinate>> node_gc;
  // The fit grid, kept to check the denominators after the fit. Index
  // (ih, i, j) of the node, or -1 where the point is missing.
  Array<int, 3> node_index(Nheight, Nln + 1, Nsmp + 1);
  node_index = -1;
  // The validation points
  std::vector<double> vln, vsmp, vlat, vlon, vh;

  auto height = [&](double Ih) {
    return (Nheight == 1 ? (Min_height + Max_height) / 2.0
                         : Min_height + (Max_height - Min_height) * Ih /
                                            (Nheight - 1.0));
  };
  // The ground point of an image point and height, or null if it is
  // masked or Igc fails there
  auto ground_point = [&](double Lnv, double Smpv,
                          double Hv) -> std::shared_ptr<GroundCoordinate> {
    try {
      if(Skip_masked_point &&
         Igc.image_mask()->mask(static_cast<int>(floor(Lnv + 0.5)),
                                static_cast<int>(floor(Smpv + 0.5))))
        return nullptr;
      return Igc.ground_coordinate_approx_height(ImageCoordinate(Lnv, Smpv),
                                                 Hv);
    } catch(const ImageGroundConnectionFailed&) {
      // Ignore failures, just go to next point.
    } catch(...) {
      if(!Ignore_error)
        throw;
    }
    return nullptr;
  };

  // Make sure to nail down the edges of the image, since RPC
  // polynomial extrapolates poorly. The grid goes from the first to the
  // last line and sample, and from Min_height to Max_height, both
  // included.
  double min_lat = -999, max_lat = -999, min_lon = -999, max_lon = -999;
  bool first = true;
  for(int ih = 0; ih < Nheight; ++ih)
    for(int i = 0; i < Nln + 1; ++i)
      for(int j = 0; j < Nsmp + 1; ++j) {
        double lnv = (Igc.number_line() - 1) * static_cast<double>(i) / Nln;
        double smpv = (Igc.number_sample() - 1) * static_cast<double>(j) / Nsmp;
        std::shared_ptr<GroundCoordinate> pt =
            ground_point(lnv, smpv, height(ih));
        if(!pt)
          continue;
        if(first) {
          rpc.naif_code(pt->convert_to_cf()->naif_code());
          first = false;
        }
        double ptlat, ptlon, pth;
        rpc.rpc_lat_lon_height(*pt, ptlat, ptlon, pth);
        node_index(ih, i, j) = static_cast<int>(lat.size());
        node_gc.push_back(pt);
        lat.push_back(ptlat);
        lon.push_back(ptlon);
        h.push_back(pth);
        ln.push_back(lnv);
        smp.push_back(smpv);
        if(lat.size() == 1) {
          min_lat = max_lat = ptlat;
          min_lon = max_lon = ptlon;
        } else {
          min_lat = std::min(min_lat, ptlat);
          max_lat = std::max(max_lat, ptlat);
          min_lon = std::min(min_lon, ptlon);
          max_lon = std::max(max_lon, ptlon);
        }
      }
  if(first)
    throw Exception("Did not get any points for RPC fitting in fit_rpc");
  // The validation points: the centres of the fit grid's cells (with
  // one height, the centres of the cells of the image grid).
  for(int ih = 0; ih < std::max(Nheight - 1, 1); ++ih)
    for(int i = 0; i < Nln; ++i)
      for(int j = 0; j < Nsmp; ++j) {
        double lnv = (Igc.number_line() - 1) * (i + 0.5) / Nln;
        double smpv = (Igc.number_sample() - 1) * (j + 0.5) / Nsmp;
        std::shared_ptr<GroundCoordinate> pt =
            ground_point(lnv, smpv, height(Nheight == 1 ? 0 : ih + 0.5));
        if(!pt)
          continue;
        double ptlat, ptlon, pth;
        rpc.rpc_lat_lon_height(*pt, ptlat, ptlon, pth);
        vlat.push_back(ptlat);
        vlon.push_back(ptlon);
        vh.push_back(pth);
        vln.push_back(lnv);
        vsmp.push_back(smpv);
      }
  rpc.latitude_offset = (max_lat + min_lat) / 2.0;
  rpc.latitude_scale = (max_lat - min_lat) / 2.0;
  rpc.longitude_offset = (max_lon + min_lon) / 2.0;
  rpc.longitude_scale = (max_lon - min_lon) / 2.0;

  // The NITF convention is to have these have 4 digits after
  // the decimal point.
  rpc.latitude_offset = floor(rpc.latitude_offset * 10000.0 + 0.5) / 10000.0;
  rpc.latitude_scale = floor(rpc.latitude_scale * 10000.0 + 0.5) / 10000.0;
  rpc.longitude_offset = floor(rpc.longitude_offset * 10000.0 + 0.5) / 10000.0;
  rpc.longitude_scale = floor(rpc.longitude_scale * 10000.0 + 0.5) / 10000.0;

  // The regularized fit of the line and of the sample (rational_fit.h)
  Array<double, 2> ln_jac, smp_jac;
  Array<double, 1> ln_lhs, smp_lhs;
  rpc.fit_matrix(ln, smp, lat, lon, h, ln_jac, smp_jac, ln_lhs, smp_lhs);
  std::array<Array<double, 1>, 2> verr;
  for(bool line_coord : {true, false}) {
    const std::vector<double>& vtrue = (line_coord ? vln : vsmp);
    auto has_pole = [&](const Array<double, 1>& C) {
      std::array<double, 20> den{};
      den[0] = 1;
      for(int k = 0; k < 19; ++k)
        den[static_cast<std::size_t>(k) + 1] = C(k + 20);
      return rpc.denominator_range_on_grid(den, node_index, lat, lon, h)
          .has_pole(denominator_tolerance);
    };
    auto validation_error = [&](const Array<double, 1>& C) {
      Array<double, 1> e(static_cast<int>(vtrue.size()));
      for(int k = 0; k < e.rows(); ++k) {
        auto kk = static_cast<std::size_t>(k);
        e(k) =
            rpc.fitted_coordinate(line_coord, C, vlat[kk], vlon[kk], vh[kk]) -
            vtrue[kk];
      }
      return e;
    };
    RationalFit::Result r = RationalFit::fit(
        (line_coord ? ln_jac : smp_jac), (line_coord ? ln_lhs : smp_lhs), 19,
        RationalFit::lambda_start(line_coord ? rpc.line_scale
                                             : rpc.sample_scale),
        has_pole,
        (vtrue.empty() ? RationalFit::ValidationError()
                       : RationalFit::ValidationError(validation_error)));
    rpc.set_fitted_coefficient(line_coord, r.coefficient);
    verr[line_coord ? 0 : 1].reference(r.error);
  }
  rpc.check_denominator_on_grid(node_index, lat, lon, h);

  // The ground distance per pixel along the lines and samples of the fit
  // grid, for error_bias and error_random in meters
  double gsd_line = 0, gsd_sample = 0;
  int nline_pair = 0, nsample_pair = 0;
  double dln = (Igc.number_line() - 1) / static_cast<double>(Nln);
  double dsmp = (Igc.number_sample() - 1) / static_cast<double>(Nsmp);
  for(int ih = 0; ih < Nheight; ++ih)
    for(int i = 0; i < Nln + 1; ++i)
      for(int j = 0; j < Nsmp + 1; ++j) {
        int k = node_index(ih, i, j);
        if(k < 0)
          continue;
        const GroundCoordinate& g = *node_gc[static_cast<std::size_t>(k)];
        if(i < Nln && node_index(ih, i + 1, j) >= 0 && dln > 0) {
          gsd_line += distance(g, *node_gc[static_cast<std::size_t>(
                                      node_index(ih, i + 1, j))]) /
                      dln;
          ++nline_pair;
        }
        if(j < Nsmp && node_index(ih, i, j + 1) >= 0 && dsmp > 0) {
          gsd_sample += distance(g, *node_gc[static_cast<std::size_t>(
                                        node_index(ih, i, j + 1))]) /
                        dsmp;
          ++nsample_pair;
        }
      }
  if(nline_pair > 0)
    gsd_line /= nline_pair;
  if(nsample_pair > 0)
    gsd_sample /= nsample_pair;
  // With a single line or sample, use the other direction's
  if(nline_pair == 0)
    gsd_line = gsd_sample;
  if(nsample_pair == 0)
    gsd_sample = gsd_line;
  int nv = verr[0].rows();
  if(nv > 0) {
    double mean_l = sum(verr[0]) / nv;
    double mean_s = sum(verr[1]) / nv;
    double var_l = sum((verr[0] - mean_l) * (verr[0] - mean_l)) / nv;
    double var_s = sum((verr[1] - mean_s) * (verr[1] - mean_s)) / nv;
    double bl = mean_l * gsd_line;
    double bs = mean_s * gsd_sample;
    rpc.error_bias = std::sqrt((bl * bl + bs * bs) / 2);
    rpc.error_random = std::sqrt(
        (var_l * gsd_line * gsd_line + var_s * gsd_sample * gsd_sample) / 2);
    if(Max_error) {
      double emax = std::max(max(abs(verr[0])), max(abs(verr[1])));
      if(!(emax <= *Max_error))
        throw Exception(std::format(
            "Rpc::generate_rpc: the RPC's largest error at the validation "
            "points (the centres of the fit grid's cells) is {} pixels, "
            "more than Max_error = {} pixels. An RPC can't represent this "
            "image ground connection that well over this image and height "
            "range. Split the image (fit sections, e.g. an Rsm with a "
            "RsmMultiSection, or a grid), use a smaller height range or a "
            "physical sensor model (GLAS/GFM); or pass Max_error=None "
            "(std::nullopt in C++, igc_to_rpc --max-error=none) to accept "
            "this RPC",
            emax, *Max_error));
    }
  }
  return rpc;
}

//-----------------------------------------------------------------------
/// The range of a denominator (Den, the line or sample denominator)
/// over the fit grid of generate_rpc, on a grid 4 times finer than the
/// fit's (the ground points between the nodes interpolated trilinearly
/// from the nodes', so no more ground points are computed).
//-----------------------------------------------------------------------

DenominatorRange Rpc::denominator_range_on_grid(
    const std::array<double, 20>& Den, const blitz::Array<int, 3>& Node_index,
    const std::vector<double>& Latitude, const std::vector<double>& Longitude,
    const std::vector<double>& Height) const
{
  DenominatorRange res;
  for_each_refined_grid_point(Node_index, Latitude, Longitude, Height, 4,
                              [&](double Lat, double Lon, double H) {
                                double x =
                                    (Lat - latitude_offset) / latitude_scale;
                                double y =
                                    (Lon - longitude_offset) / longitude_scale;
                                double z = (H - height_offset) / height_scale;
                                res.add(evaluate_polynomial(Den, x, y, z));
                              });
  return res;
}

//-----------------------------------------------------------------------
/// Check the line and sample denominators of a fitted RPC over the
/// fit grid of generate_rpc, on a grid 4 times finer than the fit's
/// (the ground points between the nodes interpolated trilinearly from
/// the nodes', so no more ground points are computed). If either
/// denominator changes sign, or comes closer to 0 than
/// denominator_tolerance times its largest absolute value, the RPC has
/// a pole (or nearly one) inside the image and height range, and we
/// throw an exception that says so (finding 158, decision D5).
///
/// Node_index gives the index into Latitude, Longitude and Height of
/// the point at each node (height, line, sample), or -1 for a node
/// with no point.
//-----------------------------------------------------------------------

void Rpc::check_denominator_on_grid(const blitz::Array<int, 3>& Node_index,
                                    const std::vector<double>& Latitude,
                                    const std::vector<double>& Longitude,
                                    const std::vector<double>& Height) const
{
  const std::string advice =
      "An RPC can't represent this image ground connection well over this "
      "image and height range: try a smaller height range or a larger image";
  denominator_range_on_grid(line_denominator, Node_index, Latitude, Longitude,
                            Height)
      .check("Rpc::generate_rpc", "line", denominator_tolerance, advice);
  denominator_range_on_grid(sample_denominator, Node_index, Latitude, Longitude,
                            Height)
      .check("Rpc::generate_rpc", "sample", denominator_tolerance, advice);
}

//-----------------------------------------------------------------------
/// Default constructor. Initializes fit_line_numerator and
/// fit_sample_numerator to all false.
//-----------------------------------------------------------------------

Rpc::Rpc()
{
  std::ranges::fill(fit_line_numerator, false);
  std::ranges::fill(fit_sample_numerator, false);
}

//-----------------------------------------------------------------------
/// Set the coordinate_converter based on the given NAIF code.
//-----------------------------------------------------------------------

void Rpc::naif_code(int Naif_code)
{
  // Default is earth/geodetic
  if(Naif_code != CoordinateConverter::EARTH_NAIF_CODE)
    coordinate_converter = std::make_shared<PlanetocentricConverter>(Naif_code);
  else
    coordinate_converter.reset(static_cast<CoordinateConverter*>(nullptr));
}

//-----------------------------------------------------------------------
///  Print a Rpc to a stream
//-----------------------------------------------------------------------

void Rpc::print(std::ostream& Os) const
{
  Os << "RPC:\n"
     << "  Type:             "
     << (rpc_type == RPC_A ? "A" : (rpc_type == RPC_B ? "B" : "Unknown"))
     << "\n"
     << "  Planet:           " << PlanetConstant::name(naif_code()) << "\n"
     << "  Error Bias:       " << error_bias << "\n"
     << "  Error Random:     " << error_random << "\n"
     << "  Line offset:      " << line_offset << "\n"
     << "  Line scale:       " << line_scale << "\n"
     << "  Sample offset:    " << sample_offset << "\n"
     << "  Sample scale:     " << sample_scale << "\n"
     << "  Longitude offset: " << longitude_offset << " degrees\n"
     << "  Longitude scale:  " << longitude_scale << " degrees\n"
     << "  Latitude offset:  " << latitude_offset << " degrees\n"
     << "  Latitude scale:   " << latitude_scale << " degrees\n"
     << "  Height offset:    " << height_offset << " m\n"
     << "  Height scale:     " << height_scale << " m\n";
  Os << "  Line Numerator:   ";
  for(double i : line_numerator)
    Os << i << " ";
  Os << "\n  Line Denominator: ";
  for(double i : line_denominator)
    Os << i << " ";
  Os << "\n  Sample Numerator:   ";
  for(double i : sample_numerator)
    Os << i << " ";
  Os << "\n  Sample Denominator: ";
  for(double i : sample_denominator)
    Os << i << " ";
  Os << "\n";
}

//-----------------------------------------------------------------------
/// This uses the RPC to project a RasterImage to a
/// MapInfo. On entry, the RasterImage Res should
/// already have the size and MapInfo that we want to project to.
///
/// In some cases, Img might be a lower resolution image than is
/// described by the RPC (e.g., we are imaging matching 60 cm
/// Quickbird data to 5 m CIB data, so we down sample by a factor of
/// 9). In those cases, a scale to apply to the line and sample
/// returned by the RPC before looking into Img can be given. The
/// default value is to not scale.
//-----------------------------------------------------------------------

void Rpc::rpc_project(RasterImage& Res, const RasterImage& Img, const Dem& D,
                      double Line_scale, double Sample_scale) const
{
  blitz::Array<double, 2> lat(Res.number_line(), Res.number_sample());
  blitz::Array<double, 2> lon(Res.number_line(), Res.number_sample());
  blitz::Array<double, 2> height(Res.number_line(), Res.number_sample());
  for(int i = 0; i < Res.number_line(); ++i)
    for(int j = 0; j < Res.number_sample(); ++j) {
      std::shared_ptr<GroundCoordinate> gc =
          Res.map_info().ground_coordinate(j, i);
      double h;
      rpc_lat_lon_height(*gc, lat(i, j), lon(i, j), h);
      height(i, j) = D.height_reference_surface(*gc);
    }
  blitz::Array<double, 3> ic = image_coordinate(lat, lon, height);
  for(int i = 0; i < Res.number_line(); ++i)
    for(int j = 0; j < Res.number_sample(); ++j) {
      double l = ic(0, i, j) / Line_scale;
      double s = ic(1, i, j) / Sample_scale;
      if(pixel_area_contains(l, s, Img.number_line(), Img.number_sample()))
        Res.write(i, j,
                  static_cast<int>(Img.interpolate(
                      clamp_to_centres(l, Img.number_line()),
                      clamp_to_centres(s, Img.number_sample()))));
    }
}

//-----------------------------------------------------------------------
/// This return a Rpc that has type RPC_A. If this rpc is already type
/// RPC_A, then this is just a copy. Otherwise we rearrange the
/// coefficients to give a type RPC_A.
//-----------------------------------------------------------------------

Rpc Rpc::rpc_type_a() const
{
  check_valid();
  if(rpc_type == RPC_A)
    return *this;
  else {
    Rpc res(*this);
    res.rpc_type = RPC_A;
    res.line_numerator[10] = line_numerator[7];
    res.line_numerator[7] = line_numerator[8];
    res.line_numerator[8] = line_numerator[9];
    res.line_numerator[9] = line_numerator[10];
    res.line_numerator[14] = line_numerator[12];
    res.line_numerator[17] = line_numerator[13];
    res.line_numerator[12] = line_numerator[14];
    res.line_numerator[18] = line_numerator[16];
    res.line_numerator[13] = line_numerator[17];
    res.line_numerator[16] = line_numerator[18];

    res.line_denominator[10] = line_denominator[7];
    res.line_denominator[7] = line_denominator[8];
    res.line_denominator[8] = line_denominator[9];
    res.line_denominator[9] = line_denominator[10];
    res.line_denominator[14] = line_denominator[12];
    res.line_denominator[17] = line_denominator[13];
    res.line_denominator[12] = line_denominator[14];
    res.line_denominator[18] = line_denominator[16];
    res.line_denominator[13] = line_denominator[17];
    res.line_denominator[16] = line_denominator[18];

    res.sample_numerator[10] = sample_numerator[7];
    res.sample_numerator[7] = sample_numerator[8];
    res.sample_numerator[8] = sample_numerator[9];
    res.sample_numerator[9] = sample_numerator[10];
    res.sample_numerator[14] = sample_numerator[12];
    res.sample_numerator[17] = sample_numerator[13];
    res.sample_numerator[12] = sample_numerator[14];
    res.sample_numerator[18] = sample_numerator[16];
    res.sample_numerator[13] = sample_numerator[17];
    res.sample_numerator[16] = sample_numerator[18];

    res.sample_denominator[10] = sample_denominator[7];
    res.sample_denominator[7] = sample_denominator[8];
    res.sample_denominator[8] = sample_denominator[9];
    res.sample_denominator[9] = sample_denominator[10];
    res.sample_denominator[14] = sample_denominator[12];
    res.sample_denominator[17] = sample_denominator[13];
    res.sample_denominator[12] = sample_denominator[14];
    res.sample_denominator[18] = sample_denominator[16];
    res.sample_denominator[13] = sample_denominator[17];
    res.sample_denominator[16] = sample_denominator[18];
    return res;
  }
}

//-----------------------------------------------------------------------
/// Calculate the approximate resolution on the ground. This finds the
/// intersection for the center pixel with the surface + 1 in the line
/// and sample direction. We find the difference in meters between
/// these points, and select the maximum value. We the height from
/// the Dem.
//-----------------------------------------------------------------------

double Rpc::resolution_meter(const Dem& D) const
{
  std::shared_ptr<GroundCoordinate> g1 =
      ground_coordinate(ImageCoordinate(line_offset, sample_offset), D);
  std::shared_ptr<GroundCoordinate> g2 =
      ground_coordinate(ImageCoordinate(line_offset + 1, sample_offset), D);
  std::shared_ptr<GroundCoordinate> g3 =
      ground_coordinate(ImageCoordinate(line_offset, sample_offset + 1), D);
  double d1 = distance(*g1, *g2);
  double d2 = distance(*g1, *g3);
  return std::max(d1, d2);
}

//-----------------------------------------------------------------------
/// This return a Rpc that has type RPC_B. If this rpc is already type
/// RPC_B, then this is just a copy. Otherwise we rearrange the
/// coefficients to give a type RPC_B.
//-----------------------------------------------------------------------

Rpc Rpc::rpc_type_b() const
{
  check_valid();
  if(rpc_type == RPC_B)
    return *this;
  else {
    Rpc res(*this);
    res.rpc_type = RPC_B;
    res.line_numerator[7] = line_numerator[10];
    res.line_numerator[8] = line_numerator[7];
    res.line_numerator[9] = line_numerator[8];
    res.line_numerator[10] = line_numerator[9];
    res.line_numerator[12] = line_numerator[14];
    res.line_numerator[13] = line_numerator[17];
    res.line_numerator[14] = line_numerator[12];
    res.line_numerator[16] = line_numerator[18];
    res.line_numerator[17] = line_numerator[13];
    res.line_numerator[18] = line_numerator[16];

    res.line_denominator[7] = line_denominator[10];
    res.line_denominator[8] = line_denominator[7];
    res.line_denominator[9] = line_denominator[8];
    res.line_denominator[10] = line_denominator[9];
    res.line_denominator[12] = line_denominator[14];
    res.line_denominator[13] = line_denominator[17];
    res.line_denominator[14] = line_denominator[12];
    res.line_denominator[16] = line_denominator[18];
    res.line_denominator[17] = line_denominator[13];
    res.line_denominator[18] = line_denominator[16];

    res.sample_numerator[7] = sample_numerator[10];
    res.sample_numerator[8] = sample_numerator[7];
    res.sample_numerator[9] = sample_numerator[8];
    res.sample_numerator[10] = sample_numerator[9];
    res.sample_numerator[12] = sample_numerator[14];
    res.sample_numerator[13] = sample_numerator[17];
    res.sample_numerator[14] = sample_numerator[12];
    res.sample_numerator[16] = sample_numerator[18];
    res.sample_numerator[17] = sample_numerator[13];
    res.sample_numerator[18] = sample_numerator[16];

    res.sample_denominator[7] = sample_denominator[10];
    res.sample_denominator[8] = sample_denominator[7];
    res.sample_denominator[9] = sample_denominator[8];
    res.sample_denominator[10] = sample_denominator[9];
    res.sample_denominator[12] = sample_denominator[14];
    res.sample_denominator[13] = sample_denominator[17];
    res.sample_denominator[14] = sample_denominator[12];
    res.sample_denominator[16] = sample_denominator[18];
    res.sample_denominator[17] = sample_denominator[13];
    res.sample_denominator[18] = sample_denominator[16];
    return res;
  }
}

//-----------------------------------------------------------------------
/// The fit matrices of fit_all: for the line and the sample, the
/// linearized equations v D = N (D's constant term 1) in the RPC's
/// normalized coordinates, the 20 numerator coefficients first, then
/// the 19 denominator coefficients after the constant.
//-----------------------------------------------------------------------

void Rpc::fit_matrix(
    const std::vector<double>& Line, const std::vector<double>& Sample,
    const std::vector<double>& Latitude, const std::vector<double>& Longitude,
    const std::vector<double>& Height, blitz::Array<double, 2>& Ln_jac,
    blitz::Array<double, 2>& Smp_jac, blitz::Array<double, 1>& Ln_lhs,
    blitz::Array<double, 1>& Smp_lhs) const
{
  if(Line.size() != Sample.size() || Line.size() != Latitude.size() ||
     Line.size() != Longitude.size() || Line.size() != Height.size())
    throw Exception("Line, Sample, Latitude, Longitude and Height all need to "
                    "be the same size");
  int n = static_cast<int>(Line.size());
  if(n == 0)
    throw Exception("The rational polynomial fit needs at least one point");
  Ln_lhs.resize(n);
  Smp_lhs.resize(n);
  Ln_jac.resize(n, 39);
  Smp_jac.resize(n, 39);
  Ln_jac = 0.0;
  Smp_jac = 0.0;
  for(int i = 0; i < n; ++i) {
    auto ii = static_cast<std::size_t>(i);
    double x = (Latitude[ii] - latitude_offset) / latitude_scale;
    double y = (Longitude[ii] - longitude_offset) / longitude_scale;
    double z = (Height[ii] - height_offset) / height_scale;
    Ln_lhs(i) = (Line[ii] - line_offset) / line_scale;
    Smp_lhs(i) = (Sample[ii] - sample_offset) / sample_scale;
    std::array<double, 20> pjac{};
    polynomial_jac(x, y, z, pjac);
    for(int j = 0; j < 20; ++j) {
      Ln_jac(i, j) = pjac[static_cast<std::size_t>(j)];
      Smp_jac(i, j) = pjac[static_cast<std::size_t>(j)];
    }
    for(int j = 0; j < 19; ++j) {
      Ln_jac(i, j + 20) = -Ln_lhs(i) * pjac[static_cast<std::size_t>(j) + 1];
      Smp_jac(i, j + 20) = -Smp_lhs(i) * pjac[static_cast<std::size_t>(j) + 1];
    }
  }
}

//-----------------------------------------------------------------------
/// Set the line (or sample) numerator and denominator from the 39
/// coefficients of a fit (fit_matrix's order).
//-----------------------------------------------------------------------

void Rpc::set_fitted_coefficient(bool Line_coordinate,
                                 const blitz::Array<double, 1>& C)
{
  std::array<double, 20>& num =
      (Line_coordinate ? line_numerator : sample_numerator);
  std::array<double, 20>& den =
      (Line_coordinate ? line_denominator : sample_denominator);
  for(int i = 0; i < 20; ++i)
    num[static_cast<std::size_t>(i)] = C(i);
  den[0] = 1.0;
  for(int i = 0; i < 19; ++i)
    den[static_cast<std::size_t>(i) + 1] = C(i + 20);
}

//-----------------------------------------------------------------------
/// The line (or sample) in pixels at a point for the 39 coefficients
/// of a fit (fit_matrix's order), with this RPC's offsets and scales.
//-----------------------------------------------------------------------

double Rpc::fitted_coordinate(bool Line_coordinate,
                              const blitz::Array<double, 1>& C, double Latitude,
                              double Longitude, double Height) const
{
  std::array<double, 20> num{}, den{};
  for(int i = 0; i < 20; ++i)
    num[static_cast<std::size_t>(i)] = C(i);
  den[0] = 1.0;
  for(int i = 0; i < 19; ++i)
    den[static_cast<std::size_t>(i) + 1] = C(i + 20);
  double x = (Latitude - latitude_offset) / latitude_scale;
  double y = (Longitude - longitude_offset) / longitude_scale;
  double z = (Height - height_offset) / height_scale;
  double v =
      evaluate_polynomial(num, x, y, z) / evaluate_polynomial(den, x, y, z);
  return (Line_coordinate ? v * line_scale + line_offset
                          : v * sample_scale + sample_offset);
}

//-----------------------------------------------------------------------
/// You may not want to use this function directly, but rather use
/// Rpc::generate_rpc which sets up the entire RPC.
///
/// This is a low level function used to create an RPC that matches a
/// set of data. The RPC should have already had the various offset
/// and scales filled in. This function then fills in
/// line_denominator, line_numerator, sample_denominator, and
/// sample_numerator.
///
/// This fits all of the rpc parameters (the full 78 parameters) doing
/// a linear least squares fit, regularized on the denominator
/// coefficients (decision D5, see rational_fit.h and
/// generate_rpc). There are no validation points here apart from the
/// data, so one point in 5 is held out to choose the regularization
/// (RationalFit::fit_hold_out), and the denominators are checked at the
/// data points. This doesn't throw for a pole (generate_rpc does) and
/// doesn't do any blunder detection, or allow a subset to be used.
///
/// The idea is that through some other method you can determine
/// latitude, longitude, height vs line, sample (e.g., using a Orbit
/// and Camera). You then generate a regular set of points, set up the
/// offset and scale, and finally call this function to fit the RPC.
//-----------------------------------------------------------------------

void Rpc::fit_all(const std::vector<double>& Line,
                  const std::vector<double>& Sample,
                  const std::vector<double>& Latitude,
                  const std::vector<double>& Longitude,
                  const std::vector<double>& Height)
{
  Array<double, 2> ln_jac, smp_jac;
  Array<double, 1> ln_lhs, smp_lhs;
  fit_matrix(Line, Sample, Latitude, Longitude, Height, ln_jac, smp_jac, ln_lhs,
             smp_lhs);
  for(bool line_coord : {true, false}) {
    const std::vector<double>& vtrue = (line_coord ? Line : Sample);
    auto has_pole = [&](const Array<double, 1>& C) {
      std::array<double, 20> den{};
      den[0] = 1;
      for(int k = 0; k < 19; ++k)
        den[static_cast<std::size_t>(k) + 1] = C(k + 20);
      DenominatorRange r;
      for(std::size_t k = 0; k < Latitude.size(); ++k)
        r.add(evaluate_polynomial(
            den, (Latitude[k] - latitude_offset) / latitude_scale,
            (Longitude[k] - longitude_offset) / longitude_scale,
            (Height[k] - height_offset) / height_scale));
      return r.has_pole(denominator_tolerance);
    };
    auto row_error = [&](const Array<double, 1>& C,
                         const std::vector<int>& Rows) {
      Array<double, 1> e(static_cast<int>(Rows.size()));
      for(int i = 0; i < e.rows(); ++i) {
        auto k = static_cast<std::size_t>(Rows[static_cast<std::size_t>(i)]);
        e(i) = fitted_coordinate(line_coord, C, Latitude[k], Longitude[k],
                                 Height[k]) -
               vtrue[k];
      }
      return e;
    };
    RationalFit::Result r = RationalFit::fit_hold_out(
        (line_coord ? ln_jac : smp_jac), (line_coord ? ln_lhs : smp_lhs), 19,
        RationalFit::lambda_start(line_coord ? line_scale : sample_scale),
        has_pole, row_error);
    set_fitted_coefficient(line_coord, r.coefficient);
  }
}

//-----------------------------------------------------------------------
/// The conditioning of fit_all's line and sample fits for this data
/// (see FitConditioning): a diagnostic of how well the data determine
/// the coefficients. With Regularized true, the ridge rows of the
/// starting regularization (lambda_0, see rational_fit.h) are
/// included. Returns the line's and the sample's.
//-----------------------------------------------------------------------

std::vector<std::shared_ptr<FitConditioning>> Rpc::fit_conditioning(
    const std::vector<double>& Line, const std::vector<double>& Sample,
    const std::vector<double>& Latitude, const std::vector<double>& Longitude,
    const std::vector<double>& Height, bool Regularized) const
{
  Array<double, 2> ln_jac, smp_jac;
  Array<double, 1> ln_lhs, smp_lhs;
  fit_matrix(Line, Sample, Latitude, Longitude, Height, ln_jac, smp_jac, ln_lhs,
             smp_lhs);
  return {std::make_shared<FitConditioning>(
              ln_jac, 19, line_scale,
              (Regularized ? RationalFit::lambda_start(line_scale) : 0.0)),
          std::make_shared<FitConditioning>(
              smp_jac, 19, sample_scale,
              (Regularized ? RationalFit::lambda_start(sample_scale) : 0.0))};
}

//-----------------------------------------------------------------------
/// This updates the RPC parameters to better match a given set of
/// data. This class takes a list of GroundCoordinates, and the
/// ImageCoordinate that should be returned by the RPC. Each of the
/// ImageCoordinate has an associated line and sample sigma used to
/// weight it (i.e., the line and sigma returned by ImageMatcher).
///
/// We update the set of parameters given by fit_line_numerator and
/// fit_sample_numerator. Right now, we only do a linear fit and don't
/// try to fit the nonlinear denominator pieces. We can add that in
/// the future if it is needed.
///
/// The blunder detection used is iterative data snooping, where the
/// point with the largest standardized residual is removed. If the
/// Chisq of the match improves by the Chisq_threshold, we toss the
/// point out, otherwise we keep it. We then proceed to the next
/// largest residual, and so.
///
/// However, if we expect large numbers of blunders in otherwise well
/// matched data (e.g., image matching between two images with lots of
/// differences), it might be preferable to toss out all large
/// outliers. So, if Chisq_threshold is >= 1 we just toss out all
/// points outside of the Blunder_threshold.
///
/// Blunder is an output: the indexes of the points found to be
/// blunders. In python it is a set, filled in place and also returned
/// (so it can be left out).
//-----------------------------------------------------------------------

void Rpc::fit(const std::vector<std::shared_ptr<GroundCoordinate>>& Gc,
              const std::vector<ImageCoordinate>& Ic,
              const std::vector<double>& Line_sigma,
              const std::vector<double>& Sample_sigma, std::set<int>& Blunder,
              double Blunder_threshold, double Chisq_threshold,
              bool Blunder_detect)
{
  if(Gc.size() != Ic.size() || Gc.size() != Line_sigma.size() ||
     Gc.size() != Sample_sigma.size())
    throw Exception(
        "Gc, Ic, Line_sigma, and Sample_sigma all need to be the same length");
  for(std::size_t i = 0; i < Line_sigma.size(); ++i)
    if(!(Line_sigma[i] > 0) || !(Sample_sigma[i] > 0))
      throw Exception(std::format("Rpc::fit needs sigmas greater than 0, got "
                                  "line sigma {} and sample sigma {} at {}",
                                  Line_sigma[i], Sample_sigma[i], i));

  //-----------------------------------------------------------------------
  // Set up equation to solve. y = Ic - rpc calculated, the weight w are
  // 1 / sigma, and the Jacobian jac is for the parameters to be varied. We
  // solve for y = jac * (parameter updates)
  //-----------------------------------------------------------------------

  Array<double, 1> y(static_cast<int>(2 * Gc.size()));
  Array<double, 1> w(static_cast<int>(2 * Gc.size()));
  std::vector<bool> blund(2 * Gc.size(), false);
  int nlparm = static_cast<int>(
      std::count(fit_line_numerator.begin(), fit_line_numerator.end(), true));
  int nsparm = static_cast<int>(std::count(fit_sample_numerator.begin(),
                                           fit_sample_numerator.end(), true));
  if(nlparm < 1 || nsparm < 1)
    throw Exception(
        "Need to fit at least one of the line and sample numerator parameters");
  int nparm = nlparm + nsparm;
  Range rline(0, nlparm - 1);
  Range rsamp(nlparm, nparm - 1);
  Array<double, 2> jac(static_cast<int>(2 * Gc.size()), nparm);
  jac = 0.0;
  for(int i = 0; i < y.extent(0); i += 2) {
    w(i) = 1.0 / Line_sigma[static_cast<std::size_t>(i / 2)];
    w(i + 1) = 1.0 / Sample_sigma[static_cast<std::size_t>(i / 2)];
    ImageCoordinate ic_calc =
        image_coordinate(*(Gc[static_cast<std::size_t>(i / 2)]));
    y(i) = Ic[static_cast<std::size_t>(i / 2)].line - ic_calc.line;
    y(i + 1) = Ic[static_cast<std::size_t>(i / 2)].sample - ic_calc.sample;
    double glat, glon, gh;
    rpc_lat_lon_height(*Gc[static_cast<std::size_t>(i / 2)], glat, glon, gh);
    double xt = (glat - latitude_offset) / latitude_scale;
    double yt = (glon - longitude_offset) / longitude_scale;
    double zt = (gh - height_offset) / height_scale;
    Array<double, 1> ljac(jac(i, rline));
    Array<double, 1> sjac(jac(i + 1, rsamp));
    jac_line(xt, yt, zt, ljac);
    jac_sample(xt, yt, zt, sjac);
  }

  //-----------------------------------------------------------------------
  // Solve equations, and update parameters.
  //-----------------------------------------------------------------------

  Array<double, 1> c;
  double chisq;
  Array<double, 1> std_res;
  std::vector<int> res_index_map;
  fit_no_blunder(y, w, jac, blund, std_res, res_index_map, chisq, c);

  //-----------------------------------------------------------------------
  // If Chisq_threshold >= 1, then don't do data snooping.
  //-----------------------------------------------------------------------

  if(Blunder_detect) {
    if(Chisq_threshold >= 1.0) {
      for(int i = 0; i < std_res.extent(0); ++i)
        if(fabs(std_res(i)) > Blunder_threshold) {
          int bi = 2 * res_index_map[static_cast<std::size_t>(i)];
          blund[static_cast<std::size_t>(bi)] = true;
          blund[static_cast<std::size_t>(bi) + 1] = true;
        }
      fit_no_blunder(y, w, jac, blund, std_res, res_index_map, chisq, c);
    } else {

      //-----------------------------------------------------------------------
      // Otherwise, proceed with iterative data snooping.
      //-----------------------------------------------------------------------

      bool blunder_found = true; // Value to start loop
      while(blunder_found) {

        //-----------------------------------------------------------------------
        // Search for blunders. Sort from smallest to largest absolute residual.
        //-----------------------------------------------------------------------

        std::vector<std::pair<double, int>> potential_blunder;
        for(int i = 0; i < std_res.extent(0); ++i)
          if(fabs(std_res(i)) > Blunder_threshold)
            potential_blunder.emplace_back(
                fabs(std_res(i)), res_index_map[static_cast<std::size_t>(i)]);
        std::ranges::sort(potential_blunder);

        //-----------------------------------------------------------------------
        // Try removing blunders, starting with the one with the largest
        // residual. If chi squared is not reduced by the required amount,
        // toss out the blunder and go to the next one. If it is, then the
        // trial blunder is considered a real blunder and we go back to the
        // last step.
        //-----------------------------------------------------------------------

        blunder_found = false;
        while(!blunder_found && !potential_blunder.empty()) {
          int trial_blunder = potential_blunder.back().second;
          potential_blunder.pop_back();
          blund[static_cast<size_t>(2) *
                static_cast<std::size_t>(trial_blunder)] = true;
          blund[2 * static_cast<std::size_t>(trial_blunder) + 1] = true;
          double chisq_new;
          Array<double, 1> c_new;
          fit_no_blunder(y, w, jac, blund, std_res, res_index_map, chisq_new,
                         c_new);
          if(chisq_new / chisq < Chisq_threshold) {
            chisq = chisq_new;
            c.reference(c_new);
            blunder_found = true;
          } else {
            blund[static_cast<size_t>(2) *
                  static_cast<std::size_t>(trial_blunder)] = false;
            blund[2 * static_cast<std::size_t>(trial_blunder) + 1] = false;
          }
        }
      }
    }
  }
  int cindex = 0;
  for(std::array<bool, 20>::size_type i = 0; i < fit_line_numerator.size(); ++i)
    if(fit_line_numerator[i]) {
      line_numerator[i] += c(cindex);
      ++cindex;
    }
  for(std::array<bool, 20>::size_type i = 0; i < fit_sample_numerator.size();
      ++i)
    if(fit_sample_numerator[i]) {
      sample_numerator[i] += c(cindex);
      ++cindex;
    }
  Blunder.clear();
  for(int i = 0; i < static_cast<int>(blund.size()); ++i)
    if(blund[static_cast<std::size_t>(i)])
      Blunder.insert(i / 2);
}

//-----------------------------------------------------------------------
/// Invert the RPC to find the ground coordinate that maps to a give
/// ImageCoordinate.
///
/// This routine may fail to find a solution, in which case a
/// ConvergenceFailure exception will be thrown.
//-----------------------------------------------------------------------

std::shared_ptr<GroundCoordinate>
Rpc::ground_coordinate(const ImageCoordinate& Ic, const Dem& D) const
{
  // This is a common enough special case to treat specially:
  const SimpleDem* sdem = dynamic_cast<const SimpleDem*>(&D);
  if(sdem)
    return ground_coordinate(Ic, sdem->h());
  std::shared_ptr<GroundCoordinate> gc1 = ground_coordinate(Ic, height_offset);
  double delta_h = 10;
  std::shared_ptr<GroundCoordinate> gc2 =
      ground_coordinate(Ic, height_offset + delta_h);
  std::shared_ptr<CartesianFixed> p = gc1->convert_to_cf();
  std::shared_ptr<CartesianFixed> p2 = gc2->convert_to_cf();
  CartesianFixedLookVector lv;
  lv.look_vector[0] = p->position[0] - p2->position[0];
  lv.look_vector[1] = p->position[1] - p2->position[1];
  lv.look_vector[2] = p->position[2] - p2->position[2];
  double resolution = 1.0;
  std::shared_ptr<CartesianFixed> surfp = D.intersect(*p, lv, resolution);
  return coor_conv_or_default()->create(*surfp);
}

//-----------------------------------------------------------------------
/// Invert the RPC to find the ground coordinate that maps to a give
/// ImageCoordinate.
///
/// This routine may fail to find a solution, in which case a
/// ConvergenceFailure exception will be thrown.
//-----------------------------------------------------------------------

std::shared_ptr<GroundCoordinate>
Rpc::ground_coordinate(const ImageCoordinate& Ic, double Height) const
{
  //-----------------------------------------------------------------------
  // Class describing RcpEquation. This just takes the latitude and
  // longitude in, uses a supplied Dem to get a height, and then
  // calculate image coordinates using the Rpc. We then return the
  // difference between this and the desired ImageCoordinates.
  //-----------------------------------------------------------------------

  class RpcEq : public VFunctorWithDerivative {
  public:
    RpcEq(const Rpc& R, ImageCoordinate Ic, double Height)
      : r_(R), ic_(std::move(Ic)), h_(Height)
    {
    }
    blitz::Array<double, 1>
    operator()(const blitz::Array<double, 1>& X) const override
    {
      ImageCoordinate icres = r_.image_coordinate(X(0), X(1), h_);
      blitz::Array<double, 1> res(2);
      res(0) = icres.line - ic_.line;
      res(1) = icres.sample - ic_.sample;
      return res;
    }
    blitz::Array<double, 2> df(const blitz::Array<double, 1>& X) const override
    {
      blitz::Array<double, 2> jac = r_.image_coordinate_jac(X(0), X(1), h_);
      blitz::Array<double, 2> res(jac(Range::all(), Range(0, 1)));
      return res;
    }
  private:
    const Rpc& r_;
    ImageCoordinate ic_;
    double h_;
  };

  //-----------------------------------------------------------------------
  // Solve the equation to get the latitude and longitude. We only look
  // for a 0.01 pixel accuracy (the sum of the absolute line and sample
  // residuals, the root's stopping test).
  //-----------------------------------------------------------------------

  RpcEq eq(*this, Ic, Height);

  // Initial guess is solution to linear approximation of Rpc. This
  // gives the rough latitude and longitude.

  double f1 = (Ic.line - line_offset) / line_scale;
  double f3 = (Ic.sample - sample_offset) / sample_scale;
  f1 -= line_numerator[0];
  f3 -= sample_numerator[0];
  double y = (f1 * sample_numerator[2] - f3 * line_numerator[2]) /
             (line_numerator[1] * sample_numerator[2] -
              line_numerator[2] * sample_numerator[1]);
  double x = (f3 * line_numerator[1] - f1 * sample_numerator[1]) /
             (sample_numerator[2] * line_numerator[1] -
              line_numerator[2] * sample_numerator[1]);
  blitz::Array<double, 1> xint(2);
  xint = x * latitude_scale + latitude_offset,
  y * longitude_scale + longitude_offset;
  blitz::Array<double, 1> res = root(eq, xint, 0.01);
  return coor_conv_or_default()->convert_from_coordinate(res(1), res(0),
                                                         Height);
}

//-----------------------------------------------------------------------
/// Calculate Jacobian of polynomial wrt to each coefficient. This is
/// the full Jacobian, not just the parameters listed in
/// fit_line_numerator or fit_sample_numerator.
//-----------------------------------------------------------------------

void Rpc::polynomial_jac(double x, double y, double z,
                         std::array<double, 20>& jac) const
{
  if(rpc_type == RPC_B) {
    jac[0] = 1;
    jac[1] = y;
    jac[2] = x;
    jac[3] = z;
    jac[4] = x * y;
    jac[5] = y * z;
    jac[6] = z * x;
    jac[7] = y * y;
    jac[8] = x * x;
    jac[9] = z * z;
    jac[10] = x * y * z;
    jac[11] = y * y * y;
    jac[12] = x * x * y;
    jac[13] = z * z * y;
    jac[14] = y * y * x;
    jac[15] = x * x * x;
    jac[16] = z * z * x;
    jac[17] = y * y * z;
    jac[18] = x * x * z;
    jac[19] = z * z * z;
  } else {
    jac[0] = 1;
    jac[1] = y;
    jac[2] = x;
    jac[3] = z;
    jac[4] = x * y;
    jac[5] = y * z;
    jac[6] = z * x;
    jac[7] = x * x;
    jac[8] = z * z;
    jac[9] = x * y * z;
    jac[10] = y * y;
    jac[11] = y * y * y;
    jac[12] = y * y * x;
    jac[13] = y * y * z;
    jac[14] = y * x * x;
    jac[15] = x * x * x;
    jac[16] = x * x * z;
    jac[17] = y * z * z;
    jac[18] = x * z * z;
    jac[19] = z * z * z;
  }
}

//-----------------------------------------------------------------------
/// Calculate Jacobian of line wrt to each coefficient. This includes
/// only those parameters listed in fit_line_numerator.
//-----------------------------------------------------------------------

void Rpc::jac_line(double x, double y, double z,
                   blitz::Array<double, 1> jac) const
{
  std::array<double, 20> pjac{};
  polynomial_jac(x, y, z, pjac);
  double f2 = evaluate_polynomial(line_denominator, x, y, z);
  int jind = 0;
  for(std::array<bool, 20>::size_type i = 0; i < fit_line_numerator.size(); ++i)
    if(fit_line_numerator[i]) {
      jac(jind) = pjac[i] / f2 * line_scale;
      ++jind;
    }
}

//-----------------------------------------------------------------------
/// Calculate Jacobian of sample wrt to each coefficient. This includes
/// only those parameters listed in fit_sample_numerator.
//-----------------------------------------------------------------------

void Rpc::jac_sample(double x, double y, double z,
                     blitz::Array<double, 1> jac) const
{
  std::array<double, 20> pjac{};
  polynomial_jac(x, y, z, pjac);
  double f3 = evaluate_polynomial(sample_denominator, x, y, z);
  int jind = 0;
  for(std::array<bool, 20>::size_type i = 0; i < fit_sample_numerator.size();
      ++i)
    if(fit_sample_numerator[i]) {
      jac(jind) = pjac[i] / f3 * sample_scale;
      ++jind;
    }
}

//-----------------------------------------------------------------------
/// This does a coarse fit to the RPC parameters to better match a
/// given set of data. This class takes a list of GroundCoordinates,
/// and the ImageCoordinate that should be returned by the RPC.
///
/// This does an coarse fit, changing just the line_offset and
/// sample_offset. This is used to get the RPC roughly right so we can do
/// a more careful fit using fit().
//-----------------------------------------------------------------------

void Rpc::fit_coarse(const std::vector<std::shared_ptr<GroundCoordinate>>& Gc,
                     const std::vector<ImageCoordinate>& Ic)
{
  if(Gc.size() != Ic.size())
    throw Exception("Gc and Ic need to be the same length");
  double lcorr = 0;
  double scorr = 0;
  for(std::vector<std::shared_ptr<GroundCoordinate>>::size_type i = 0;
      i < Gc.size(); ++i) {
    ImageCoordinate iref = image_coordinate(*(Gc[i]));
    lcorr += (Ic[i].line - iref.line);
    scorr += (Ic[i].sample - iref.sample);
  }
  lcorr /= static_cast<double>(Gc.size());
  scorr /= static_cast<double>(Gc.size());
  line_offset += lcorr;
  sample_offset += scorr;
}

//-----------------------------------------------------------------------
/// This does a fit for the solution, w/o doing blunder detection. The
/// function fit() uses this to do the full solution. The vector
/// Blunder indicates which points have been marked as blunders.
///
/// On exit, c contains the updates to the rpc parameters for this
/// particular fit, Standard_residual is the standardized residual of
/// the solution
/// Res_index_to_ic_index maps the index number of Standard_residual
/// to the index that should be used in Blunder
//-----------------------------------------------------------------------

void Rpc::fit_no_blunder(const Array<double, 1>& y, const Array<double, 1>& w,
                         const Array<double, 2>& jac,
                         const std::vector<bool>& Blunder,
                         Array<double, 1>& Standard_residual,
                         std::vector<int>& Res_index_map, double& Chisq,
                         Array<double, 1>& C)
{
  int gpoint =
      static_cast<int>(std::count(Blunder.begin(), Blunder.end(), false));
  Array<double, 1> yp(gpoint);
  Array<double, 1> wp(gpoint);
  Array<double, 2> jacp(gpoint, jac.extent(1));
  Res_index_map.resize(static_cast<std::size_t>(gpoint));
  Standard_residual.resize(gpoint);
  int j = 0;
  for(int i = 0; i < y.extent(0); ++i)
    if(Blunder[static_cast<std::size_t>(i)] == false) {
      yp(j) = y(i);
      wp(j) = w(i);
      jacp(j, Range::all()) = jac(i, Range::all());
      Res_index_map[static_cast<std::size_t>(j)] = i / 2;
      ++j;
    }
  C.reference(linear_least_squares(jacp, wp, yp, &Chisq));
  firstIndex i1;
  secondIndex i2;
  Standard_residual = (yp - sum(jacp(i1, i2) * C(i2), i2)) * wp;
  Standard_residual /= mean(fabs(Standard_residual));
}

//-----------------------------------------------------------------------
/// Jacobian of image_coordinate with respect to the parameters that
/// are marked as ones we are fitting. This has two rows, the first is
/// for line and the second sample. The columns are first the true
/// values in fit_line_numerator, and then fit_sample_numerator.
//-----------------------------------------------------------------------

Array<double, 2> Rpc::image_coordinate_jac_parm(double Latitude,
                                                double Longitude,
                                                double Height_ellipsoid) const
{
  int nlparm = static_cast<int>(
      std::count(fit_line_numerator.begin(), fit_line_numerator.end(), true));
  int nsparm = static_cast<int>(std::count(fit_sample_numerator.begin(),
                                           fit_sample_numerator.end(), true));
  Array<double, 2> res(2, nlparm + nsparm);
  res = 0;
  double x = (Latitude - latitude_offset) / latitude_scale;
  double y = (Longitude - longitude_offset) / longitude_scale;
  double z = (Height_ellipsoid - height_offset) / height_scale;
  // An empty Range (no parameters fitted) is an error in a Blitz debug
  // build, so leave the Jacobian empty then.
  Array<double, 1> ljac, sjac;
  if(nlparm > 0)
    ljac.reference(res(0, Range(0, nlparm - 1)));
  if(nsparm > 0)
    sjac.reference(res(1, Range(nlparm, nlparm + nsparm - 1)));
  jac_line(x, y, z, ljac);
  jac_sample(x, y, z, sjac);
  return res;
}
