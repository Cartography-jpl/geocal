#include "datum_geoid96.h"
#include "geocal_serialize_support.h"
#include "geodetic.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <limits>
#include <memory>
using namespace GeoCal;

#ifdef GEOCAL_HAVE_BOOST_SERIALIZATION
template<class Archive>
void DatumGeoid96::save(Archive& ar,
                        [[maybe_unused]] const unsigned int version) const
{
  GEOCAL_GENERIC_BASE(Datum);
  GEOCAL_BASE(DatumGeoid96, Datum);
  // The name to write for this archive (ArchivePath::save_name).
  std::string fname =
      (lite_ ? lite_->file().archive_path() : rtl_->vicar_file().archive_path())
          .save_name();
  ar& GEOCAL_NVP(fname);
}

template<class Archive>
void DatumGeoid96::load(Archive& ar,
                        [[maybe_unused]] const unsigned int version)
{
  GEOCAL_GENERIC_BASE(Datum);
  GEOCAL_BASE(DatumGeoid96, Datum);
  std::string fname;
  ar& GEOCAL_NVP(fname);
  // VicarFile and VicarLiteFile resolve a relative name against the
  // archive's directory.
  open(fname);
}

GEOCAL_SPLIT_IMPLEMENT(DatumGeoid96);
#endif

//-----------------------------------------------------------------------
/// Constructor. You can pass the datum file to read, but if you leave
/// this as blank we use the file ${AFIDS_VDEV_DATA}/EGM96_20_x100.HLF.
//-----------------------------------------------------------------------

DatumGeoid96::DatumGeoid96(const std::string& Fname)
{
  std::string fname = Fname;
  if(fname.empty()) {
    char* t = getenv("AFIDS_VDEV_DATA");
    if(!t)
      throw Exception("Need to either pass in the EGM96 file name or set the "
                      "environment variable AFIDS_VDEV_DATA");
    fname = t + std::string("/EGM96_20_x100.HLF");
  }
  open(fname);
}

//-----------------------------------------------------------------------
/// Open the file: through VicarLiteRasterImage (memory mapped, thread
/// safe) if it can read it, otherwise (a compressed file) through
/// VicarRasterImage, which also gives the error for a file that can't
/// be opened at all.
//-----------------------------------------------------------------------

void DatumGeoid96::open(const std::string& Fname)
{
  lite_.reset();
  rtl_.reset();
  try {
    lite_ = std::make_shared<VicarLiteRasterImage>(Fname);
    // VicarLiteRasterImage opens a compressed file (for its labels) but
    // can't read its data (finding 135)
    if(lite_->is_compressed())
      lite_.reset();
  } catch(const Exception&) {
    lite_.reset();
  }
  if(!lite_)
    rtl_ = std::make_shared<VicarRasterImage>(Fname);
  // Each pole is one point, so one value: the mean of the grid line
  // nearest it. undulation_at goes from the edge line's value to it
  // between the edge line's centre and the pole (the south pole varied
  // with longitude by 0.11 m, the edge line's spread).
  const RasterImage& d = data();
  int nl = d.number_line();
  int ns = d.number_sample();
  auto line_mean = [&](int ln) {
    double sum = 0;
    for(int j = 0; j < ns; ++j)
      sum += d.unchecked_read_double(ln, j);
    return sum / ns * 0.01;
  };
  north_pole_ = line_mean(0);
  south_pole_ = line_mean(nl - 1);
  north_pole_line_ = d.coordinate(Geodetic(90, 0)).line;
  south_pole_line_ = d.coordinate(Geodetic(-90, 0)).line;
  // The grid could run either way, or reach a pole with its edge line
  if(north_pole_line_ > south_pole_line_) {
    std::swap(north_pole_, south_pole_);
    std::swap(north_pole_line_, south_pole_line_);
  }
  if(!(north_pole_line_ < 0))
    north_pole_line_ = std::numeric_limits<double>::quiet_NaN();
  if(!(south_pole_line_ > nl - 1))
    south_pole_line_ = std::numeric_limits<double>::quiet_NaN();
}

//-----------------------------------------------------------------------
/// The undulation at the file's image coordinate Ic. The grid covers
/// the whole globe: samples wrap at the date line (sample -0.5 is
/// sample number_sample() - 0.5, and between the last sample and the
/// first the value is interpolated across the wrap), and the lines are
/// clamped at the poles (the half pixel between the first or last
/// line's centre and the pole goes from that line's value to the
/// pole's, the mean of that line, so each pole has one value).
//-----------------------------------------------------------------------

double DatumGeoid96::undulation_at(const ImageCoordinate& Ic) const
{
  double v = edge_undulation(Ic);
  int nl = data().number_line();
  if(Ic.line < 0 && !std::isnan(north_pole_line_)) {
    double f = std::min(Ic.line / north_pole_line_, 1.0);
    return v + (north_pole_ - v) * f;
  }
  if(Ic.line > nl - 1 && !std::isnan(south_pole_line_)) {
    double f =
        std::min((Ic.line - (nl - 1)) / (south_pole_line_ - (nl - 1)), 1.0);
    return v + (south_pole_ - v) * f;
  }
  return v;
}

//-----------------------------------------------------------------------
/// The undulation_at, with the lines clamped at the first and last
/// line's centre.
//-----------------------------------------------------------------------

double DatumGeoid96::edge_undulation(const ImageCoordinate& Ic) const
{
  const RasterImage& d = data();
  int nl = d.number_line();
  int ns = d.number_sample();
  double ln = clamp_to_centres(Ic.line, nl);
  // Wrap the sample to [0, ns)
  double smp = std::fmod(Ic.sample, static_cast<double>(ns));
  if(smp < 0)
    smp += ns;
  if(!std::isfinite(ln) || !std::isfinite(smp)) {
    Exception e;
    e << "DatumGeoid96: undulation at a coordinate that isn't finite";
    throw e;
  }
  int i = std::min(static_cast<int>(floor(ln)), std::max(nl - 2, 0));
  int j = std::min(static_cast<int>(floor(smp)), ns - 1);
  double fl = ln - i;
  double fs = smp - j;
  int i2 = std::min(i + 1, nl - 1);
  int j2 = (j + 1) % ns;
  double v1 = d.unchecked_read_double(i, j);
  double v2 = d.unchecked_read_double(i, j2);
  double v3 = d.unchecked_read_double(i2, j);
  double v4 = d.unchecked_read_double(i2, j2);
  double t1 = v1 + (v2 - v1) * fs;
  double t2 = v3 + (v4 - v3) * fs;
  // Data is scaled by 100 to fit into a integer. So we multiple by
  // 0.01 to get back the orginal data.
  return (t1 + (t2 - t1) * fl) * 0.01;
}

//-----------------------------------------------------------------------
/// Return the undulation for a given location.
//-----------------------------------------------------------------------

double DatumGeoid96::undulation(const GroundCoordinate& Gc) const
{
  return undulation_at(data().coordinate(Gc));
}

double DatumGeoid96::undulation(const Geodetic& Gc) const
{
  return undulation_at(data().coordinate(Gc));
}

//-----------------------------------------------------------------------
/// Print a description of the class.
//-----------------------------------------------------------------------

void DatumGeoid96::print(std::ostream& Os) const
{
  Os << "Geoid 96 Datum\n"
     << "  File: " << file_name() << "\n";
}
