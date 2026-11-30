#include "quickbird_time_table.h"
#include "geocal_serialize_support.h"
#include <cmath>
#include <fstream>
#include <sstream>
#include <vector>
#include <regex>

using namespace GeoCal;

#ifdef GEOCAL_HAVE_BOOST_SERIALIZATION
// We save the file name, and read the file again when loading (like
// QuickBirdEphemeris).
template<class Archive>
void QuickBirdTimeTable::save(Archive& ar,
                              [[maybe_unused]] const unsigned int version) const
{
  // The name to write for this archive (ArchivePath::save_name).
  std::string fname_save = fname.save_name();
  ar& GEOCAL_BASE_OBJECT_NVP(TimeTable) & GEOCAL_NVP2("fname", fname_save);
}

template<class Archive>
void QuickBirdTimeTable::load(Archive& ar,
                              [[maybe_unused]] const unsigned int version)
{
  std::string fname_read;
  ar& GEOCAL_BASE_OBJECT_NVP(TimeTable) & GEOCAL_NVP2("fname", fname_read);
  init(fname_read);
}

GEOCAL_SPLIT_IMPLEMENT(QuickBirdTimeTable);
#endif

//-----------------------------------------------------------------------
/// Read the given file.
//-----------------------------------------------------------------------

QuickBirdTimeTable::QuickBirdTimeTable(const std::string& Fname)
{
  init(Fname);
}

void QuickBirdTimeTable::init(const std::string& Fname)
{
  fname = ArchivePath(Fname, true);
  line_to_time.clear();
  time_to_line.clear();
  std::ifstream in(fname.resolved().c_str());
  if(!in) {
    Exception e;
    e << "Can't open file " << fname.description();
    throw e;
  }
  in.exceptions(std::ifstream::eofbit | std::ifstream::failbit |
                std::ifstream::badbit);
  // What we are looking for, for the message if the file ends early or
  // can't be read.
  std::string reading;
  try {
    read_file(in, reading);
  } catch(const std::ios_base::failure&) {
    Exception e;
    e << "File \"" << file_name()
      << "\" ended early or couldn't be read, while looking for " << reading;
    throw e;
  }
}

//-----------------------------------------------------------------------
/// Read the TLC list from the open file. Reading says what we are
/// looking for, for init's message when the stream fails.
//-----------------------------------------------------------------------

void QuickBirdTimeTable::read_file(std::istream& in, std::string& reading)
{
  std::string buf;
  reading = "\"BEGIN_GROUP = IMAGE_1\"";
  while(!buf.contains("BEGIN_GROUP = IMAGE_1"))
    getline(in, buf);
  reading = "TLCTime";
  while(!buf.contains("TLCTime"))
    getline(in, buf);
  std::smatch m;
  if(!std::regex_match(buf, m, std::regex("\\s*TLCTime\\s*=\\s*([^ ]+)\\s*;")))
    throw Exception("File " + file_name() +
                    " seems to be corrupt. Trouble reading TLCTime");
  Time tlctime = Time::parse_time(m[1]);
  reading = "TLCList";
  while(!buf.contains("TLCList"))
    getline(in, buf);
  std::vector<int> larr;
  std::vector<Time> tarr;
  reading = "the end of TLCList, \");\"";
  while(!buf.contains(");")) {
    getline(in, buf);
    // A list closed on a line of its own ("  );") has no entry there
    if(buf.find_first_not_of(" \t\r") != std::string::npos &&
       buf[buf.find_first_not_of(" \t\r")] == ')')
      break;
    std::stringstream ins(buf);
    char t1{}, t2{};
    int line = 0;
    double toffset = 0;
    ins >> t1 >> line >> t2 >> toffset;
    if(!ins || t1 != '(' || t2 != ',') {
      Exception e;
      e << "File \"" << file_name()
        << "\" seems to be corrupt. Trouble reading the TLCList entry \"" << buf
        << "\"";
      throw e;
    }
    larr.push_back(line);
    tarr.push_back(toffset + tlctime);
  }
  if(larr.empty())
    throw Exception("File \"" + file_name() +
                    "\" seems to be corrupt. TLCList has no entries");
  int lsize = static_cast<int>(larr.size());
  minl = larr[0];
  maxl = larr[static_cast<std::size_t>(lsize - 1)];
  mint = tarr[0];
  maxt = tarr[static_cast<std::size_t>(lsize - 1)];
  for(int i = 0; i < lsize - 1; ++i) {
    Interval intv(tarr[static_cast<std::size_t>(i)],
                  larr[static_cast<std::size_t>(i)],
                  (tarr[static_cast<std::size_t>(i) + 1] -
                   tarr[static_cast<std::size_t>(i)]) /
                      (larr[static_cast<std::size_t>(i) + 1] -
                       larr[static_cast<std::size_t>(i)]));
    line_to_time[larr[static_cast<std::size_t>(i) + 1]] = intv;
    time_to_line[tarr[static_cast<std::size_t>(i) + 1]] = intv;
  }
}

//-----------------------------------------------------------------------
/// The interval of the TLC list for time T; before the first time the
/// first, after the last time the last.
//-----------------------------------------------------------------------

const QuickBirdTimeTable::Interval&
QuickBirdTimeTable::interval_for_time(const Time& T) const
{
  if(time_to_line.empty())
    throw Exception("QuickBirdTimeTable has no time intervals");
  auto i = time_to_line.lower_bound(T);
  if(i == time_to_line.end())
    --i;
  return i->second;
}

//-----------------------------------------------------------------------
/// The times of lines min_line() - 0.5 and max_line() + 0.5, the ends of
/// the range time() takes.
//-----------------------------------------------------------------------

Time QuickBirdTimeTable::time_min_area() const
{
  return mint - 0.5 * interval_for_time(mint).tspace;
}

Time QuickBirdTimeTable::time_max_area() const
{
  return maxt + 0.5 * interval_for_time(maxt).tspace;
}

//-----------------------------------------------------------------------
/// Convert from Time and FrameCoordinate to ImageCoordinate.
//-----------------------------------------------------------------------

ImageCoordinate
QuickBirdTimeTable::image_coordinate(Time T, const FrameCoordinate& F) const
{
  // The image covers lines min_line() - 0.5 to max_line() + 0.5 (the
  // pixel convention of RasterImage), the same range time() takes.
  range_check(T, time_min_area(), time_max_area());
  const Interval& intv = interval_for_time(T);
  ImageCoordinate res;
  res.sample = F.sample;
  res.line = (T - intv.tstart) / intv.tspace + intv.lstart + F.line;
  return res;
}

//-----------------------------------------------------------------------
/// Convert from TimeWithDerivative and FrameCoordinateWithDerivative
/// to ImageCoordinateWithDerivative.
//-----------------------------------------------------------------------

ImageCoordinateWithDerivative
QuickBirdTimeTable::image_coordinate_with_derivative(
    const TimeWithDerivative& T, const FrameCoordinateWithDerivative& F) const
{
  range_check(T.value(), time_min_area(), time_max_area());
  const Interval& intv = interval_for_time(T.value());
  ImageCoordinateWithDerivative res;
  res.sample = F.sample;
  res.line = (T - intv.tstart) / intv.tspace + intv.lstart + F.line;
  return res;
}

//-----------------------------------------------------------------------
/// Convert from ImageCoordinate to Time and FrameCoordinate.
//-----------------------------------------------------------------------

void QuickBirdTimeTable::time(const ImageCoordinate& Ic, Time& T,
                              FrameCoordinate& F) const
{
  // Pixel 0 covers lines -0.5 to 0.5 (RasterImage's pixel convention)
  range_check(Ic.line, minl - 0.5, maxl + 0.5);
  std::map<int, Interval>::const_iterator i =
      line_to_time.lower_bound(static_cast<int>(floor(Ic.line + 0.5)));
  if(i == line_to_time.end())
    throw Exception("This should be impossible");
  const Interval& intv = (*i).second;
  F.line = 0;
  F.sample = Ic.sample;
  T = intv.tstart + (Ic.line - intv.lstart) * intv.tspace;
}

//-----------------------------------------------------------------------
/// Convert from ImageCoordinateWithDerivative to TimeWithDerivative
/// and FrameCoordinateWithDerivative.
//-----------------------------------------------------------------------

void QuickBirdTimeTable::time_with_derivative(
    const ImageCoordinateWithDerivative& Ic, TimeWithDerivative& T,
    FrameCoordinateWithDerivative& F) const
{
  range_check(Ic.line.value(), minl - 0.5, maxl + 0.5);
  std::map<int, Interval>::const_iterator i =
      line_to_time.lower_bound(static_cast<int>(floor(Ic.line.value() + 0.5)));
  if(i == line_to_time.end())
    throw Exception("This should be impossible");
  const Interval& intv = (*i).second;
  F.line = 0;
  F.sample = Ic.sample;
  T = TimeWithDerivative(intv.tstart) + (Ic.line - intv.lstart) * intv.tspace;
}

//-----------------------------------------------------------------------
/// Print out time table to stream.
//-----------------------------------------------------------------------

void QuickBirdTimeTable::print(std::ostream& Os) const
{
  Os << "QuickBirdTimeTable:\n"
     << "  File:         " << fname.written() << "\n"
     << "  Minimum line: " << min_line() << "\n"
     << "  Maximum line: " << max_line() << "\n"
     << "  Minimum time: " << min_time() << "\n"
     << "  Maximum time: " << max_time() << "\n";
}
