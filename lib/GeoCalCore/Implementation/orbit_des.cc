#include "orbit_des.h"
#include <string_view>
#include "ostream_pad.h"
#include "ecr.h"
#include "eci.h"
#include "planet_coordinate.h"
#include "geocal_serialize_support.h"
#include "tre_support.h"
#include "nitf_support.h"
#include <algorithm>
#include <cmath>
#include <memory>
#include <boost/algorithm/string.hpp>
#include <regex>
#include <utility>
using namespace GeoCal;

#ifdef GEOCAL_HAVE_BOOST_SERIALIZATION
template<class Archive>
void PosCsephb::serialize(Archive& ar,
                          [[maybe_unused]] const unsigned int version)
{
  GEOCAL_GENERIC_BASE(PosCsephb);
  ar& GEOCAL_NVP_(min_time) & GEOCAL_NVP_(tstep) & GEOCAL_NVP_(is_cf) &
      GEOCAL_NVP_(itype) & GEOCAL_NVP_(e_quality) & GEOCAL_NVP_(e_source) &
      GEOCAL_NVP_(lagrange_order) & GEOCAL_NVP(pos);
}

template<class Archive>
void AttCsattb::serialize(Archive& ar,
                          [[maybe_unused]] const unsigned int version)
{
  GEOCAL_GENERIC_BASE(AttCsattb);
  ar& GEOCAL_NVP_(min_time) & GEOCAL_NVP_(tstep) & GEOCAL_NVP_(is_cf) &
      GEOCAL_NVP_(itype) & GEOCAL_NVP_(a_quality) & GEOCAL_NVP_(a_source) &
      GEOCAL_NVP_(lagrange_order) & GEOCAL_NVP(att);
}

template<class Archive>
void OrbitDes::serialize(Archive& ar,
                         [[maybe_unused]] const unsigned int version)
{
  ar& GEOCAL_BASE_OBJECT_NVP(Orbit) & GEOCAL_NVP_(pos) & GEOCAL_NVP_(att) &
      GEOCAL_NVP_(naif_code);
}

GEOCAL_IMPLEMENT(PosCsephb);
GEOCAL_IMPLEMENT(AttCsattb);
GEOCAL_IMPLEMENT(OrbitDes);
#endif

//-----------------------------------------------------------------------
/// Constructor
//-----------------------------------------------------------------------

PosCsephb::PosCsephb(const blitz::Array<double, 2>& Pos, Time Tmin,
                     double Tstep, bool Is_cf, InterpolationType Itype,
                     LagrangeOrder Lagrange_order,
                     EphemerisDataQuality E_quality, EphemerisSource E_source)
  : min_time_(std::move(Tmin)), tstep_(Tstep), is_cf_(Is_cf), itype_(Itype),
    lagrange_order_(Lagrange_order), e_quality_(E_quality), e_source_(E_source),
    pos(Pos.copy())
{
}

//-----------------------------------------------------------------------
/// Constructor. We sample the position of the given Orbit at fixed
/// spaces times. This version goes from the min_time() of the Orbit,
/// up to max_time() (or more accurately, the largest time min_time()
/// + i * Tstep that is <= max_time()).
//-----------------------------------------------------------------------

PosCsephb::PosCsephb(const Orbit& Orb, double Tstep, InterpolationType Itype,
                     LagrangeOrder Lagrange_order,
                     EphemerisDataQuality E_quality, EphemerisSource E_source,
                     PositionType P_type)
  : min_time_(Orb.min_time()), tstep_(Tstep), itype_(Itype),
    lagrange_order_(Lagrange_order), e_quality_(E_quality), e_source_(E_source)
{
  if(P_type == SAME_AS_ORBIT)
    is_cf_ = Orb.orbit_data(min_time_)->prefer_cf();
  else if(P_type == CARTESIAN_FIXED)
    is_cf_ = true;
  else
    is_cf_ = false;
  int sz = static_cast<int>(floor((Orb.max_time() - min_time_) / tstep_)) + 1;
  if((min_time_ + sz * tstep_) <= Orb.max_time())
    sz += 1;
  pos.resize(sz, 3);
  for(int i = 0; i < sz; ++i) {
    Time t = min_time_ + i * tstep_;
    if(is_cf_) {
      std::shared_ptr<CartesianFixed> cf = Orb.position_cf(t);
      pos(i, blitz::Range::all()) = cf->position[0], cf->position[1],
             cf->position[2];
    } else {
      std::shared_ptr<CartesianInertial> ci = Orb.position_ci(t);
      pos(i, blitz::Range::all()) = ci->position[0], ci->position[1],
             ci->position[2];
    }
  }
}

//-----------------------------------------------------------------------
/// Constructor. We sample the position of the given Orbit at fixed
/// spaces times. This version goes from the Min_time,
/// up to Max_time (or more accurately, the largest time Min_time
/// + i * Tstep that is <= Max_time).w
//-----------------------------------------------------------------------

PosCsephb::PosCsephb(const Orbit& Orb, Time Min_time, const Time& Max_time,
                     double Tstep, InterpolationType Itype,
                     LagrangeOrder Lagrange_order,
                     EphemerisDataQuality E_quality, EphemerisSource E_source,
                     PositionType P_type)
  : min_time_(std::move(Min_time)), tstep_(Tstep), itype_(Itype),
    lagrange_order_(Lagrange_order), e_quality_(E_quality), e_source_(E_source)
{
  if(P_type == SAME_AS_ORBIT)
    is_cf_ = Orb.orbit_data(min_time_)->prefer_cf();
  else if(P_type == CARTESIAN_FIXED)
    is_cf_ = true;
  else
    is_cf_ = false;
  int sz = static_cast<int>(floor((Max_time - min_time_) / tstep_)) + 1;
  if((min_time_ + sz * tstep_) <= Max_time)
    sz += 1;
  pos.resize(sz, 3);
  for(int i = 0; i < sz; ++i) {
    Time t = min_time_ + i * tstep_;
    if(is_cf_) {
      std::shared_ptr<CartesianFixed> cf = Orb.position_cf(t);
      pos(i, blitz::Range::all()) = cf->position[0], cf->position[1],
             cf->position[2];
    } else {
      std::shared_ptr<CartesianInertial> ci = Orb.position_ci(t);
      pos(i, blitz::Range::all()) = ci->position[0], ci->position[1],
             ci->position[2];
    }
  }
}

void PosCsephb::print(std::ostream& Os) const
{
  Os << "PosCsephb\n"
     << "  Min time:           " << min_time_ << "\n"
     << "  Max time:           " << max_time() << "\n"
     << "  Tstep:              " << tstep_ << "\n"
     << "  Is_cf:              " << is_cf_ << "\n"
     << "  Interpolation type: "
     << (itype_ == NEAREST_NEIGHBOR
             ? "Nearest Neighbor"
             : (itype_ == LINEAR ? "Linear" : "Lagrange"))
     << "\n"
     << "  Lagrange order:     " << static_cast<int>(lagrange_order_) << "\n"
     << "  Ephemeris quality:  "
     << (e_quality_ == EPHEMERIS_QUALITY_SUSPECT ? "Suspect" : "Good") << "\n"
     << "  Ephemeris source:   "
     << (e_source_ == PREDICTED
             ? "Predicted"
             : (e_source_ == ACTUAL ? "Actual, time of collection" : "Refined"))
     << "\n";
}

//-----------------------------------------------------------------------
/// Check if we need a sign flip.
//-----------------------------------------------------------------------

inline bool need_sign_flip(const blitz::Array<double, 1>& a1,
                           const blitz::Array<double, 1>& a2)
{
  boost::math::quaternion<double> q1 = nitf_to_quaternion(a1);
  boost::math::quaternion<double> q2 = nitf_to_quaternion(a2);
  // See interpolate_quaternion_rotation for the logic here.
  boost::math::quaternion<double> delta_quat = q2 * conj(q1);
  double t = delta_quat.R_component_1();
  if(t < 0)
    return true;
  return false;
}

namespace {
//-----------------------------------------------------------------------
/// The index of the sample nearest T, for samples every Tstep from
/// Min_time (N of them).
//-----------------------------------------------------------------------

int nearest_index(const Time& T, const Time& Min_time, double Tstep, int N)
{
  int i = static_cast<int>(floor((T - Min_time) / Tstep + 0.5));
  return std::clamp(i, 0, N - 1);
}

//-----------------------------------------------------------------------
/// The samples [Istart, Iend) a Lagrange interpolation of order Order
/// uses for the interval starting at sample I, of N samples: Order + 1
/// samples around the interval, shifted (not cut short) at the ends so
/// the order is the same everywhere.
//-----------------------------------------------------------------------

void lagrange_window(int I, int N, int Order, int& Istart, int& Iend)
{
  int d = (Order - 1) / 2;
  int npt = 2 * d + 2;
  Istart = I - d;
  if(Istart + npt > N)
    Istart = N - npt;
  Istart = std::max(Istart, 0);
  Iend = std::min(Istart + npt, N);
}
} // namespace

//-----------------------------------------------------------------------
/// Return attitude quaternion for the given time.
//-----------------------------------------------------------------------

boost::math::quaternion<double> AttCsattb::att_q(const Time& T) const
{
  blitz::Range ra = blitz::Range::all();
  range_check_inclusive(T, min_time_, max_time());
  int i = static_cast<int>(floor((T - min_time_) / tstep_));
  if(i >= att.rows() - 1)
    --i;
  // One record (a step longer than the orbit, or a DES of one record):
  // the attitude is that record, whatever the interpolation (finding 170;
  // the others read row -1).
  InterpolationType itype = (att.rows() == 1 ? NEAREST_NEIGHBOR : itype_);
  blitz::Array<double, 1> res(4);
  if(itype == NEAREST_NEIGHBOR)
    res = att(nearest_index(T, min_time_, tstep_, att.rows()), ra);
  if(itype == LINEAR) {
    double f = (T - min_time_) / tstep_ - i;
    blitz::Array<double, 1> a1 = att(i + 1, ra).copy();
    blitz::Array<double, 1> a0 = att(i, ra).copy();
    // Handle sign change in attitude
    if(need_sign_flip(a0, a1))
      a1 *= -1;
    res = f * a1 + (1 - f) * a0;
  }
  if(itype == LAGRANGE) {
    int istart, iend;
    lagrange_window(i, att.rows(), lagrange_order_, istart, iend);
    std::vector<Time> tm;
    std::vector<blitz::Array<double, 1>> a;
    for(int j = istart; j < iend; ++j) {
      tm.push_back(min_time_ + j * tstep_);
      blitz::Array<double, 1> av = att(j, ra).copy();
      //  Handle sign flips
      if(!a.empty() && need_sign_flip(a[0], av))
        av *= -1;
      a.push_back(av);
    }
    res = Orbit::lagrangian_interpolation(tm.begin(), tm.end(), T, a.begin(),
                                          a.end());
    //  Translate back to whatever sign the closest point has
    if(need_sign_flip(a[0], att(i, ra)))
      res *= -1;
  }
  boost::math::quaternion<double> resq = nitf_to_quaternion(res);
  normalize(resq);
  return resq;
}

//-----------------------------------------------------------------------
/// Return position and velocity for the given time.
//-----------------------------------------------------------------------

blitz::Array<double, 1> PosCsephb::pos_vel(const Time& T) const
{
  blitz::Range ra = blitz::Range::all();
  range_check_inclusive(T, min_time_, max_time());
  check_two_records();
  int i = static_cast<int>(floor((T - min_time_) / tstep_));
  if(i >= pos.rows() - 1)
    --i;
  blitz::Array<double, 1> res(6);
  if(itype_ == NEAREST_NEIGHBOR) {
    res(blitz::Range(0, 2)) =
        pos(nearest_index(T, min_time_, tstep_, pos.rows()), ra);
    // Use linear interpolation for velocity, otherwise this will
    // always be zero.
    res(blitz::Range(3, 5)) = (pos(i + 1, ra) - pos(i, ra)) / tstep_;
  }
  if(itype_ == LINEAR) {
    double f = (T - min_time_) / tstep_ - i;
    res(blitz::Range(0, 2)) = f * pos(i + 1, ra) + (1 - f) * pos(i, ra);
    res(blitz::Range(3, 5)) = (pos(i + 1, ra) - pos(i, ra)) / tstep_;
  }
  if(itype_ == LAGRANGE) {
    int istart, iend;
    lagrange_window(i, pos.rows(), lagrange_order_, istart, iend);
    std::vector<Time> tm;
    std::vector<blitz::Array<double, 1>> p;
    for(int j = istart; j < iend; ++j) {
      tm.push_back(min_time_ + j * tstep_);
      p.push_back(pos(j, ra));
    }
    AutoDerivative<double> twd(T.pgs(), 0, 1);
    TimeWithDerivative t2 = TimeWithDerivative::time_pgs(twd);
    blitz::Array<AutoDerivative<double>, 1> pres =
        Orbit::lagrangian_interpolation(tm.begin(), tm.end(), t2, p.begin(),
                                        p.end());
    res(0) = pres(0).value();
    res(1) = pres(1).value();
    res(2) = pres(2).value();
    res(3) = pres(0).gradient()(0);
    res(4) = pres(1).gradient()(0);
    res(5) = pres(2).gradient()(0);
  }

  return res;
}

//-----------------------------------------------------------------------
/// Return position and velocity for the given time.
//-----------------------------------------------------------------------

blitz::Array<AutoDerivative<double>, 1>
PosCsephb::pos_vel(const TimeWithDerivative& T) const
{
  blitz::Range ra = blitz::Range::all();
  range_check_inclusive(T.value(), min_time_, max_time());
  check_two_records();
  int i = static_cast<int>(floor((T.value() - min_time_) / tstep_));
  if(i >= pos.rows() - 1)
    --i;
  blitz::Array<AutoDerivative<double>, 1> res(6);
  if(itype_ == NEAREST_NEIGHBOR) {
    res(blitz::Range(0, 2)) =
        pos(nearest_index(T.value(), min_time_, tstep_, pos.rows()), ra);
    // Use linear interpolation for velocity, otherwise this will
    // always be zero.
    res(blitz::Range(3, 5)) = (pos(i + 1, ra) - pos(i, ra)) / tstep_;
  }
  if(itype_ == LINEAR) {
    AutoDerivative<double> f = (T - min_time_) / tstep_ - i;
    res(blitz::Range(0, 2)) = f * pos(i + 1, ra) + (1 - f) * pos(i, ra);
    res(blitz::Range(3, 5)) = (pos(i + 1, ra) - pos(i, ra)) / tstep_;
  }
  if(itype_ == LAGRANGE) {
    int istart, iend;
    lagrange_window(i, pos.rows(), lagrange_order_, istart, iend);
    std::vector<Time> tm;
    std::vector<blitz::Array<double, 1>> p;
    for(int j = istart; j < iend; ++j) {
      tm.push_back(min_time_ + j * tstep_);
      p.push_back(pos(j, ra));
    }
    AutoDerivative<double> twd(T.pgs().value(), 0, 1);
    TimeWithDerivative t2 = TimeWithDerivative::time_pgs(twd);
    blitz::Array<AutoDerivative<double>, 1> pres =
        Orbit::lagrangian_interpolation(tm.begin(), tm.end(), T, p.begin(),
                                        p.end());
    blitz::Array<AutoDerivative<double>, 1> pres2 =
        Orbit::lagrangian_interpolation(tm.begin(), tm.end(), t2, p.begin(),
                                        p.end());
    res(0) = pres(0);
    res(1) = pres(1);
    res(2) = pres(2);
    res(3) = pres2(0).gradient()(0);
    res(4) = pres2(1).gradient()(0);
    res(5) = pres2(2).gradient()(0);
  }
  return res;
}

//-----------------------------------------------------------------------
/// Return attitude quaternion for the given time.
//-----------------------------------------------------------------------

boost::math::quaternion<AutoDerivative<double>>
AttCsattb::att_q(const TimeWithDerivative& T) const
{
  blitz::Range ra = blitz::Range::all();
  range_check_inclusive(T.value(), min_time_, max_time());
  int i = static_cast<int>(floor((T.value() - min_time_) / tstep_));
  if(i >= att.rows() - 1)
    --i;
  // One record (a step longer than the orbit, or a DES of one record):
  // the attitude is that record, whatever the interpolation (finding 170;
  // the others read row -1).
  InterpolationType itype = (att.rows() == 1 ? NEAREST_NEIGHBOR : itype_);
  blitz::Array<AutoDerivative<double>, 1> res(4);
  if(itype == NEAREST_NEIGHBOR)
    res = att(nearest_index(T.value(), min_time_, tstep_, att.rows()), ra);
  if(itype == LINEAR) {
    AutoDerivative<double> f = (T - min_time_) / tstep_ - i;
    blitz::Array<double, 1> a1 = att(i + 1, ra).copy();
    blitz::Array<double, 1> a0 = att(i, ra).copy();
    // Handle sign change in attitude
    if(need_sign_flip(a0, a1))
      a1 *= -1;
    res = f * a1 + (1 - f) * a0;
  }
  if(itype == LAGRANGE) {
    int istart, iend;
    lagrange_window(i, att.rows(), lagrange_order_, istart, iend);
    std::vector<Time> tm;
    std::vector<blitz::Array<double, 1>> a;
    for(int j = istart; j < iend; ++j) {
      tm.push_back(min_time_ + j * tstep_);
      blitz::Array<double, 1> av = att(j, ra).copy();
      //  Handle sign flips
      if(!a.empty() && need_sign_flip(a[0], av))
        av *= -1;
      a.push_back(av);
    }
    res = Orbit::lagrangian_interpolation(tm.begin(), tm.end(), T, a.begin(),
                                          a.end());
    //  Translate back to whatever sign the closest point has
    if(need_sign_flip(a[0], att(i, ra)))
      res *= -1;
  }
  boost::math::quaternion<AutoDerivative<double>> resq =
      nitf_to_quaternion(res);
  normalize(resq);
  return resq;
}

namespace {
constexpr std::string_view frontpart = "{:01d}{:01d}";
constexpr std::string_view largangeorder = "{:01d}";
constexpr std::string_view nextpart = "{:01d}{:01d}{:013.9f}{:>8}{:>16}{:05d}";
constexpr std::string_view numformat = "{:+012.2f}";
constexpr std::string_view attnumformat = "{:+18.15f}";
constexpr std::string_view resformat = "{:09d}";
} // namespace

//-----------------------------------------------------------------------
/// Return min_time split into the component pieces the DES requires.
//-----------------------------------------------------------------------

void PosCsephb::min_time_split(std::string& d_mtime, std::string& t_mtime) const
{
  std::string mtime = min_time_.to_string();
  // Split into date and time parts
  // The time string is something like "1998-06-30T10:51:28.32Z"
  std::size_t t = mtime.find('T');
  d_mtime = mtime.substr(0, t);
  t_mtime = mtime.substr(t + 1);
  // Chop off trailing "Z" in time part"
  t_mtime = t_mtime.substr(0, t_mtime.size() - 1);
  // Remove the "-" in the date.
  d_mtime = std::regex_replace(d_mtime, std::regex("-"), "");
  // Remove the ":" in the time.
  t_mtime = std::regex_replace(t_mtime, std::regex(":"), "");
  // Pad with trailing "0" to full size"
  while(t_mtime.size() < 16)
    t_mtime += "0";
}

//-----------------------------------------------------------------------
/// Write out the DES data to the given stream.
//-----------------------------------------------------------------------

void PosCsephb::des_write(std::ostream& Os) const
{
  Os << str_check_size(std::format(frontpart, static_cast<int>(e_quality_),
                                   static_cast<int>(itype_)),
                       2);
  if(itype_ == LAGRANGE)
    Os << str_check_size(
        std::format(largangeorder, static_cast<int>(lagrange_order_)), 1);
  // Indicate 1 for ECF, 0 for ECI
  int coor_frame = (is_cf_ ? 1 : 0);
  std::string d_mtime, t_mtime;
  min_time_split(d_mtime, t_mtime);
  Os << str_check_size(std::format(nextpart, static_cast<int>(e_source_),
                                   coor_frame, tstep_, d_mtime, t_mtime,
                                   pos.rows()),
                       1 + 1 + 13 + 8 + 16 + 5);
  for(int i = 0; i < pos.rows(); ++i)
    Os << str_check_size(std::format(numformat, pos(i, 0)), 12)
       << str_check_size(std::format(numformat, pos(i, 1)), 12)
       << str_check_size(std::format(numformat, pos(i, 2)), 12);
  Os << str_check_size(std::format(resformat, 0), 9);
}

//-----------------------------------------------------------------------
/// Read the DES data  the given stream.
//-----------------------------------------------------------------------

std::shared_ptr<PosCsephb> PosCsephb::des_read(std::istream& In)
{
  std::shared_ptr<PosCsephb> res(new PosCsephb());
  // The codes are checked: one outside its enum's values was stored as it
  // was, and then no interpolation was done (finding 91)
  res->e_quality_ = EphemerisDataQuality(
      read_code(In, 1, "CSEPHB DES field QUAL_FLAG_EPH", {0, 1}));
  res->itype_ = InterpolationType(
      read_code(In, 1, "CSEPHB DES field INTERP_TYPE_EPH", {0, 1, 2}));
  res->lagrange_order_ = NO_LAGRANGE;
  if(res->itype_ == LAGRANGE)
    res->lagrange_order_ = LagrangeOrder(
        read_code(In, 1, "CSEPHB DES field INTERP_ORDER_EPH", {1, 3, 5, 7}));
  res->e_source_ = EphemerisSource(
      read_code(In, 1, "CSEPHB DES field EPHEM_FLAG", {0, 1, 2}));
  int coor_frame = read_code(In, 1, "CSEPHB DES field ECI_ECF_EPHEM", {0, 1});
  res->is_cf_ = (coor_frame == 1);
  res->tstep_ = read_size<double>(In, 13);
  if(!(res->tstep_ > 0) || !std::isfinite(res->tstep_))
    throw Exception(
        "CSEPHB DES field DT_EPHEM is {}, it must be greater than 0",
        res->tstep_);
  std::string d_mtime = read_size<std::string>(In, 8);
  std::string t_mtime = read_size<std::string>(In, 16);
  // Add "-" and ":"
  d_mtime.insert(6, "-");
  d_mtime.insert(4, "-");
  t_mtime.insert(4, ":");
  t_mtime.insert(2, ":");
  res->min_time_ = Time::parse_time(d_mtime + "T" + t_mtime + "Z");
  int sz = read_count(In, 5, "number of records");
  res->pos.resize(sz, 3);
  for(int i = 0; i < sz; ++i) {
    res->pos(i, 0) = read_size<double>(In, 12);
    res->pos(i, 1) = read_size<double>(In, 12);
    res->pos(i, 2) = read_size<double>(In, 12);
  }
  int reserved_len = read_size<int>(In, 9);
  if(reserved_len > 0)
    read_size<std::string>(In, reserved_len); // Skip the reserved field
  return res;
}

//-----------------------------------------------------------------------
/// Constructor
//-----------------------------------------------------------------------

AttCsattb::AttCsattb(const blitz::Array<double, 2>& Att, Time Tmin,
                     double Tstep, bool Is_cf, InterpolationType Itype,
                     LagrangeOrder Lagrange_order,
                     AttitudeDataQuality A_quality, AttitudeSource A_source)
  : min_time_(std::move(Tmin)), tstep_(Tstep), is_cf_(Is_cf), itype_(Itype),
    lagrange_order_(Lagrange_order), a_quality_(A_quality), a_source_(A_source),
    att(Att.copy())
{
}

//-----------------------------------------------------------------------
/// Constructor. We sample the attitude of the given Orbit at fixed
/// spaces times. This version goes from the min_time() of the Orbit,
/// up to max_time() (or more accurately, the largest time min_time()
/// + i * Tstep that is <= max_time()).
//-----------------------------------------------------------------------

AttCsattb::AttCsattb(const Orbit& Orb, double Tstep, InterpolationType Itype,
                     LagrangeOrder Lagrange_order,
                     AttitudeDataQuality A_quality, AttitudeSource A_source,
                     AttitudeType A_type)
  : min_time_(Orb.min_time()), tstep_(Tstep), itype_(Itype),
    lagrange_order_(Lagrange_order), a_quality_(A_quality), a_source_(A_source)
{
  if(A_type == SAME_AS_ORBIT)
    is_cf_ = Orb.orbit_data(min_time_)->prefer_cf();
  else if(A_type == CARTESIAN_FIXED)
    is_cf_ = true;
  else
    is_cf_ = false;
  int sz = static_cast<int>(floor((Orb.max_time() - min_time_) / tstep_)) + 1;
  if((min_time_ + sz * tstep_) <= Orb.max_time())
    sz += 1;
  att.resize(sz, 4);
  for(int i = 0; i < sz; ++i) {
    Time t = min_time_ + i * tstep_;
    std::shared_ptr<QuaternionOrbitData> od =
        std::dynamic_pointer_cast<QuaternionOrbitData>(Orb.orbit_data(t));
    if(!od)
      throw TypeError(
          "AttCsattb only works with orbits that return a QuaternionOrbitData");
    if(is_cf_)
      att(i, blitz::Range::all()) = quaternion_to_nitf(od->sc_to_cf());
    else
      att(i, blitz::Range::all()) = quaternion_to_nitf(od->sc_to_ci());
  }
}

//-----------------------------------------------------------------------
/// Constructor. We sample the attitude of the given Orbit at fixed
/// spaces times. This version goes from the Min_time,
/// up to Max_time (or more accurately, the largest time Min_time
/// + i * Tstep that is <= Max_time).w
//-----------------------------------------------------------------------

AttCsattb::AttCsattb(const Orbit& Orb, Time Min_time, const Time& Max_time,
                     double Tstep, InterpolationType Itype,
                     LagrangeOrder Lagrange_order,
                     AttitudeDataQuality A_quality, AttitudeSource A_source,
                     AttitudeType A_type)
  : min_time_(std::move(Min_time)), tstep_(Tstep), itype_(Itype),
    lagrange_order_(Lagrange_order), a_quality_(A_quality), a_source_(A_source)
{
  if(A_type == SAME_AS_ORBIT)
    is_cf_ = Orb.orbit_data(min_time_)->prefer_cf();
  else if(A_type == CARTESIAN_FIXED)
    is_cf_ = true;
  else
    is_cf_ = false;
  int sz = static_cast<int>(floor((Max_time - min_time_) / tstep_)) + 1;
  if((min_time_ + sz * tstep_) <= Max_time)
    sz += 1;
  att.resize(sz, 4);
  for(int i = 0; i < sz; ++i) {
    Time t = min_time_ + i * tstep_;
    std::shared_ptr<QuaternionOrbitData> od =
        std::dynamic_pointer_cast<QuaternionOrbitData>(Orb.orbit_data(t));
    if(!od)
      throw TypeError(
          "AttCsattb only works with orbits that return a QuaternionOrbitData");
    if(is_cf_)
      att(i, blitz::Range::all()) = quaternion_to_nitf(od->sc_to_cf());
    else
      att(i, blitz::Range::all()) = quaternion_to_nitf(od->sc_to_ci());
  }
}

void AttCsattb::print(std::ostream& Os) const
{
  Os << "AttCsattb\n"
     << "  Min time:           " << min_time_ << "\n"
     << "  Max time:           " << max_time() << "\n"
     << "  Tstep:              " << tstep_ << "\n"
     << "  Is_cf:              " << is_cf_ << "\n"
     << "  Interpolation type: "
     << (itype_ == NEAREST_NEIGHBOR
             ? "Nearest Neighbor"
             : (itype_ == LINEAR ? "Linear" : "Lagrange"))
     << "\n"
     << "  Lagrange order:     " << static_cast<int>(lagrange_order_) << "\n"
     << "  Attitude quality:  "
     << (a_quality_ == ATTITUDE_QUALITY_SUSPECT ? "Suspect" : "Good") << "\n"
     << "  Attitude source:   "
     << (a_source_ == PREDICTED
             ? "Predicted"
             : (a_source_ == ACTUAL ? "Actual, time of collection" : "Refined"))
     << "\n";
}

//-----------------------------------------------------------------------
/// Return min_time split into the component pieces the DES requires.
//-----------------------------------------------------------------------

void AttCsattb::min_time_split(std::string& d_mtime, std::string& t_mtime) const
{
  std::string mtime = min_time_.to_string();
  // Split into date and time parts
  // The time string is something like "1998-06-30T10:51:28.32Z"
  std::size_t t = mtime.find('T');
  d_mtime = mtime.substr(0, t);
  t_mtime = mtime.substr(t + 1);
  // Chop off trailing "Z" in time part"
  t_mtime = t_mtime.substr(0, t_mtime.size() - 1);
  // Remove the "-" in the date.
  d_mtime = std::regex_replace(d_mtime, std::regex("-"), "");
  // Remove the ":" in the time.
  t_mtime = std::regex_replace(t_mtime, std::regex(":"), "");
  // Pad with trailing "0" to full size"
  while(t_mtime.size() < 16)
    t_mtime += "0";
}

//-----------------------------------------------------------------------
/// Write out the DES data to the given stream.
//-----------------------------------------------------------------------

void AttCsattb::des_write(std::ostream& Os) const
{
  Os << str_check_size(std::format(frontpart, static_cast<int>(a_quality_),
                                   static_cast<int>(itype_)),
                       2);
  if(itype_ == LAGRANGE)
    Os << str_check_size(
        std::format(largangeorder, static_cast<int>(lagrange_order_)), 1);
  // Indicate 1 for ECF, 0 for ECI
  int coor_frame = (is_cf_ ? 1 : 0);
  std::string d_mtime, t_mtime;
  min_time_split(d_mtime, t_mtime);
  Os << str_check_size(std::format(nextpart, static_cast<int>(a_source_),
                                   coor_frame, tstep_, d_mtime, t_mtime,
                                   att.rows()),
                       1 + 1 + 13 + 8 + 16 + 5);
  for(int i = 0; i < att.rows(); ++i)
    Os << str_check_size(std::format(attnumformat, att(i, 0)), 18)
       << str_check_size(std::format(attnumformat, att(i, 1)), 18)
       << str_check_size(std::format(attnumformat, att(i, 2)), 18)
       << str_check_size(std::format(attnumformat, att(i, 3)), 18);
  Os << str_check_size(std::format(resformat, 0), 9);
}

//-----------------------------------------------------------------------
/// Read the DES data  the given stream.
//-----------------------------------------------------------------------

std::shared_ptr<AttCsattb> AttCsattb::des_read(std::istream& In)
{
  std::shared_ptr<AttCsattb> res(new AttCsattb());
  // The codes are checked: one outside its enum's values was stored as it
  // was, and then no interpolation was done (finding 91)
  res->a_quality_ = AttitudeDataQuality(
      read_code(In, 1, "CSATTB DES field QUAL_FLAG_ATT", {0, 1}));
  res->itype_ = InterpolationType(
      read_code(In, 1, "CSATTB DES field INTERP_TYPE_ATT", {0, 1, 2}));
  res->lagrange_order_ = NO_LAGRANGE;
  if(res->itype_ == LAGRANGE)
    res->lagrange_order_ = LagrangeOrder(
        read_code(In, 1, "CSATTB DES field INTERP_ORDER_ATT", {1, 3, 5, 7}));
  res->a_source_ =
      AttitudeSource(read_code(In, 1, "CSATTB DES field ATT_TYPE", {0, 1, 2}));
  int coor_frame = read_code(In, 1, "CSATTB DES field ECI_ECF_ATT", {0, 1});
  res->is_cf_ = (coor_frame == 1);
  res->tstep_ = read_size<double>(In, 13);
  if(!(res->tstep_ > 0) || !std::isfinite(res->tstep_))
    throw Exception("CSATTB DES field DT_ATT is {}, it must be greater than 0",
                    res->tstep_);
  std::string d_mtime = read_size<std::string>(In, 8);
  std::string t_mtime = read_size<std::string>(In, 16);
  // Add "-" and ":"
  d_mtime.insert(6, "-");
  d_mtime.insert(4, "-");
  t_mtime.insert(4, ":");
  t_mtime.insert(2, ":");
  res->min_time_ = Time::parse_time(d_mtime + "T" + t_mtime + "Z");
  int sz = read_count(In, 5, "number of records");
  res->att.resize(sz, 4);
  for(int i = 0; i < sz; ++i) {
    res->att(i, 0) = read_size<double>(In, 18);
    res->att(i, 1) = read_size<double>(In, 18);
    res->att(i, 2) = read_size<double>(In, 18);
    res->att(i, 3) = read_size<double>(In, 18);
  }
  int reserved_len = read_size<int>(In, 9);
  if(reserved_len > 0)
    read_size<std::string>(In, reserved_len); // Skip the reserved field
  return res;
}

//-----------------------------------------------------------------------
/// Constructor.
//-----------------------------------------------------------------------

OrbitDes::OrbitDes(const std::shared_ptr<PosCsephb>& Pos,
                   const std::shared_ptr<AttCsattb>& Att, int Naif_code)
  : Orbit(std::max(Pos->min_time(), Att->min_time()),
          std::min(Pos->max_time(), Att->max_time())),
    pos_(Pos), att_(Att), naif_code_(Naif_code)
{
}

std::shared_ptr<OrbitData> OrbitDes::orbit_data(Time T) const
{
  boost::math::quaternion<double> att_q = att_->att_q(T);
  blitz::Array<double, 1> posvel = pos_->pos_vel(T);
  std::array<double, 3> vel{};
  vel[0] = posvel(3);
  vel[1] = posvel(4);
  vel[2] = posvel(5);
  if(!(pos_->is_cf() && att_->is_cf()) && !(!pos_->is_cf() && !att_->is_cf()))
    throw Exception("pos_ and att_ need to either both be for cartesian fixed "
                    "or both for cartesian inertial");
  std::shared_ptr<QuaternionOrbitData> od;
  if(pos_->is_cf()) {
    std::shared_ptr<CartesianFixed> cf;
    if(naif_code_ == Ecr::EARTH_NAIF_CODE)
      cf = std::make_shared<Ecr>(posvel(0), posvel(1), posvel(2));
    else
      cf = std::make_shared<PlanetFixed>(posvel(0), posvel(1), posvel(2),
                                         naif_code_);
    od = std::make_shared<QuaternionOrbitData>(T, cf, vel, att_q);
  } else {
    std::shared_ptr<CartesianInertial> ci;
    if(naif_code_ == Ecr::EARTH_NAIF_CODE)
      ci = std::make_shared<Eci>(posvel(0), posvel(1), posvel(2));
    else
      ci = std::make_shared<PlanetInertial>(posvel(0), posvel(1), posvel(2),
                                            naif_code_);
    od = std::make_shared<QuaternionOrbitData>(T, ci, vel, att_q);
  }
  return od;
}

std::shared_ptr<OrbitData>
OrbitDes::orbit_data(const TimeWithDerivative& T) const
{
  boost::math::quaternion<AutoDerivative<double>> att_q = att_->att_q(T);
  blitz::Array<AutoDerivative<double>, 1> posvel = pos_->pos_vel(T);
  std::array<AutoDerivative<double>, 3> pos;
  std::array<AutoDerivative<double>, 3> vel;
  pos[0] = posvel(0);
  pos[1] = posvel(1);
  pos[2] = posvel(2);
  vel[0] = posvel(3);
  vel[1] = posvel(4);
  vel[2] = posvel(5);
  if(!(pos_->is_cf() && att_->is_cf()) && !(!pos_->is_cf() && !att_->is_cf()))
    throw Exception("pos_ and att_ need to either both be for cartesian fixed "
                    "or both for cartesian inertial");
  std::shared_ptr<QuaternionOrbitData> od;
  if(pos_->is_cf()) {
    std::shared_ptr<CartesianFixed> cf;
    if(naif_code_ == Ecr::EARTH_NAIF_CODE)
      cf = std::make_shared<Ecr>(posvel(0).value(), posvel(1).value(),
                                 posvel(2).value());
    else
      cf = std::make_shared<PlanetFixed>(posvel(0).value(), posvel(1).value(),
                                         posvel(2).value(), naif_code_);
    od = std::make_shared<QuaternionOrbitData>(T, cf, pos, vel, att_q);
  } else {
    std::shared_ptr<CartesianInertial> ci;
    if(naif_code_ == Ecr::EARTH_NAIF_CODE)
      ci = std::make_shared<Eci>(posvel(0).value(), posvel(1).value(),
                                 posvel(2).value());
    else
      ci = std::make_shared<PlanetInertial>(
          posvel(0).value(), posvel(1).value(), posvel(2).value(), naif_code_);
    od = std::make_shared<QuaternionOrbitData>(T, ci, pos, vel, att_q);
  }
  return od;
}

void OrbitDes::print(std::ostream& Os) const
{
  OstreamPad opad(Os, "    ");
  Os << "OrbitDes:\n"
     << "  naif_code: " << naif_code() << "\n"
     << "  pos_csephb:\n";
  opad << *pos_csephb() << "\n";
  opad.strict_sync();
  Os << "  att_csattb:\n";
  opad << *att_csattb() << "\n";
  opad.strict_sync();
}

//-----------------------------------------------------------------------
/// The orbit data used to convert a sample at time T between
/// CartesianFixed and CartesianInertial. Only the rotation between the
/// two at T matters, and that depends on the time alone, so for a
/// sample outside the orbit's range (the attitude DES may have samples
/// past the position DES's, or the other way around) we take the
/// position, velocity and attitude at the nearest end of the range and
/// give them time T (bug hunt finding 147: the conversion failed). A
/// sample inside the range gets the orbit data at T, as before.
//-----------------------------------------------------------------------

namespace {
std::shared_ptr<QuaternionOrbitData>
orbit_data_for_conversion(const OrbitDes& orb, const Time& T)
{
  bool inside = true;
  Time tc = T;
  if(T < orb.min_time()) {
    tc = orb.min_time();
    inside = false;
  }
  if(T > orb.max_time()) {
    tc = orb.max_time();
    inside = false;
  }
  auto od = std::dynamic_pointer_cast<QuaternionOrbitData>(orb.orbit_data(tc));
  if(inside)
    return od;
  if(od->from_cf())
    return std::make_shared<QuaternionOrbitData>(
        T, od->position_cf(), od->velocity_cf(), od->sc_to_cf());
  return std::make_shared<QuaternionOrbitData>(
      T, od->position_ci(), od->velocity_ci(), od->sc_to_ci());
}
} // namespace

//-----------------------------------------------------------------------
/// Switch from CartesianInertial to CartesianFixed or vice versa.
//-----------------------------------------------------------------------

void AttCsattb::convert_cf_and_ci(const OrbitDes& orb)
{
  blitz::Range ra = blitz::Range::all();
  blitz::Array<double, 2> att_new(att.shape());
  for(int i = 0; i < att.rows(); ++i) {
    Time t = min_time_ + tstep_ * i;
    std::shared_ptr<QuaternionOrbitData> od = orbit_data_for_conversion(orb, t);
    boost::math::quaternion<double> attq = nitf_to_quaternion(att(i, ra));
    normalize(attq);
    if(is_cf_) {
      QuaternionOrbitData od2(od->time(), od->position_cf(), od->velocity_cf(),
                              attq);
      att_new(i, ra) = quaternion_to_nitf(od2.sc_to_ci());
    } else {
      QuaternionOrbitData od2(od->time(), od->position_ci(), od->velocity_ci(),
                              attq);
      att_new(i, ra) = quaternion_to_nitf(od2.sc_to_cf());
    }
  }
  att.reference(att_new);
  // We lie briefly. OrbitDes which is a friend of this class sets
  // this once PosCsephb is also converted
  // if(is_cf_)
  //   is_cf_ = false;
  // else
  //   is_cf_ = true;
}

//-----------------------------------------------------------------------
/// Switch from CartesianInertial to CartesianFixed or vice versa.
//-----------------------------------------------------------------------

void PosCsephb::convert_cf_and_ci(const OrbitDes& orb)
{
  blitz::Array<double, 2> pos_new(pos.shape());
  for(int i = 0; i < pos.rows(); ++i) {
    Time t = min_time_ + tstep_ * i;
    std::shared_ptr<QuaternionOrbitData> od = orbit_data_for_conversion(orb, t);
    std::array<double, 3> p{};
    p[0] = pos(i, 0);
    p[1] = pos(i, 1);
    p[2] = pos(i, 2);
    if(is_cf_) {
      QuaternionOrbitData od2(od->time(), od->position_cf()->create(p),
                              od->velocity_cf(), od->sc_to_cf());
      pos_new(i, 0) = od2.position_ci()->position[0];
      pos_new(i, 1) = od2.position_ci()->position[1];
      pos_new(i, 2) = od2.position_ci()->position[2];
    } else {
      QuaternionOrbitData od2(od->time(), od->position_ci()->create(p),
                              od->velocity_ci(), od->sc_to_ci());
      pos_new(i, 0) = od2.position_cf()->position[0];
      pos_new(i, 1) = od2.position_cf()->position[1];
      pos_new(i, 2) = od2.position_cf()->position[2];
    }
  }
  pos.reference(pos_new);
  if(is_cf_)
    is_cf_ = false;
  else
    is_cf_ = true;
}
