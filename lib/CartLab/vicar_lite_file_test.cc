#include "unit_test_support.h"
#include "vicar_lite_file.h"
#include <fstream>
#include <cstring>
#include <boost/filesystem.hpp>
#include <boost/foreach.hpp>

using namespace GeoCal;
// Initialize before each test
struct VicarLiteFixture : public GlobalFixture {
  std::string fname;
  std::string fname2;
  VicarLiteFixture() {
    fname = test_data_dir() + "vicar.img";
    fname2 = test_data_dir() + "rpc.ntf";
  }
};
BOOST_FIXTURE_TEST_SUITE(vicar_lite, VicarLiteFixture)

// We derive from VicarLiteFile because there are some protected
// members we want to test.
class VicarLiteFileTest : public VicarLiteFile {
public:
  VicarLiteFileTest(const std::string& Fname, access_type Access = READ)
    : VicarLiteFile(Fname, Access) {}
void do_test()
{
  char c = 0x01;
  short int si = 0x0102;
  int i = 0x01020304;
  int c2 = to_int<unsigned char, false>(&c);
  int si2 = to_int<short int, false>((char*) &si);
  int i2 = to_int<int, false>((char*) &i);
  BOOST_CHECK_EQUAL(c2, (int) c);
  BOOST_CHECK_EQUAL(si2, (int) si);
  BOOST_CHECK_EQUAL(i2, (int) i);
  c2 = (int) to_double<unsigned char, false>(&c);
  si2 = (int) to_double<short int, false>((char*) &si);
  i2 = (int) to_double<int, false>((char*) &i);
  BOOST_CHECK_EQUAL(c2, (int) c);
  BOOST_CHECK_EQUAL(si2, (int) si);
  BOOST_CHECK_EQUAL(i2, (int) i);
  char cb;
  short int sib;
  int ib;
  from_int<unsigned char, false>(c2, reinterpret_cast<char*>(&cb));
  from_int<short int, false>(si2, reinterpret_cast<char*>(&sib));
  from_int<int, false>(i2, reinterpret_cast<char*>(&ib));
  BOOST_CHECK_EQUAL(cb, c);
  BOOST_CHECK_EQUAL(sib, si);
  BOOST_CHECK_EQUAL(ib, i);

  c2 = to_int<unsigned char, true>(&c);
  si2 = to_int<short int, true>((char*) &si);
  i2 = to_int<int, true>((char*) &i);
  BOOST_CHECK_EQUAL(c2, (int) 0x01);
  BOOST_CHECK_EQUAL(si2, (int) 0x0201);
  BOOST_CHECK_EQUAL(i2, (int) 0x04030201);
  c2 = (int) to_double<unsigned char, true>(&c);
  si2 = (int) to_double<short int, true>((char*) &si);
  i2 = (int) to_double<int, true>((char*) &i);
  BOOST_CHECK_EQUAL(c2, (int) 0x01);
  BOOST_CHECK_EQUAL(si2, (int) 0x0201);
  BOOST_CHECK_EQUAL(i2, (int) 0x04030201);
  from_int<unsigned char, true>(c2, reinterpret_cast<char*>(&cb));
  from_int<short int, true>(si2, reinterpret_cast<char*>(&sib));
  from_int<int, true>(i2, reinterpret_cast<char*>(&ib));
  BOOST_CHECK_EQUAL(cb, c);
  BOOST_CHECK_EQUAL(sib, si);
  BOOST_CHECK_EQUAL(ib, i);
}
};

BOOST_AUTO_TEST_CASE(vicar_lite_file)
{
  VicarLiteFileTest f(fname);
  typedef std::pair<std::string, std::string> mt;
  BOOST_CHECK(VicarLiteFile::is_vicar_file(fname));
  BOOST_CHECK(!VicarLiteFile::is_vicar_file(fname2));
  BOOST_CHECK_EQUAL(f.number_band(), 1);
  BOOST_CHECK_EQUAL(f.number_line(), 10);
  BOOST_CHECK_EQUAL(f.number_sample(), 10);
  BOOST_CHECK_CLOSE(f.label<double>("SINC"), 1.0, 1e-4);
  BOOST_CHECK_EQUAL(f.label<int>("RECSIZE"), 10);
  BOOST_CHECK_EQUAL(f.label<std::string>("BINTFMT"), "LOW");
  BOOST_CHECK_EQUAL(f.map_info().number_x_pixel(), 10);
  BOOST_CHECK_EQUAL(f.map_info().number_y_pixel(), 10);
  BOOST_CHECK_CLOSE(f.map_info().ulc_x(), 44.799913294865902, 1e-4);
  BOOST_CHECK_CLOSE(f.map_info().ulc_y(), 35.900027777778142, 1e-4);
  for(int i = 0; i < 10; ++i)
    for(int j = 0; j < 10; ++j)
      BOOST_CHECK_EQUAL(f.read_int(0, i, j), i + j);
  boost::multi_array<int, 2> r(boost::extents[10][10]);
  f.read_int(0, 0, 0, 1, 10, 10, &r[0][0]);
  for(int i = 0; i < 10; ++i)
    for(int j = 0; j < 10; ++j)
      BOOST_CHECK_EQUAL(r[i][j], i + j);
  Rpc rpc = f.rpc();
  ImageCoordinate ic_expect(5729.22, 27561.36);
  Geodetic g(35.8399968, 45.0770183, 1017);
  BOOST_CHECK_EQUAL(rpc.image_coordinate(g), ic_expect);
  f.do_test();			// Test protected members.
}

BOOST_AUTO_TEST_CASE(vicar_lite_raster_image)
{
  VicarLiteRasterImage f(fname);

  BOOST_CHECK_EQUAL(f.number_line(), 10);
  BOOST_CHECK_EQUAL(f.number_sample(), 10);
  BOOST_CHECK_EQUAL(f.number_tile_line(), 10);
  BOOST_CHECK_EQUAL(f.number_tile_sample(), 10);
  BOOST_CHECK(f.has_map_info());
  BOOST_CHECK_EQUAL(f.map_info().number_x_pixel(), 10);
  BOOST_CHECK_EQUAL(f.map_info().number_y_pixel(), 10);
  BOOST_CHECK_CLOSE(f.map_info().ulc_x(), 44.799913294865902, 1e-4);
  BOOST_CHECK_CLOSE(f.map_info().ulc_y(), 35.900027777778142, 1e-4);
  
  for(int i = 0; i < 10; ++i)
    for(int j = 0; j < 10; ++j)
      BOOST_CHECK_EQUAL(f(i, j), (i + j));

  BOOST_CHECK(f.has_rpc());
  Rpc rpc = f.rpc();
  ImageCoordinate ic_expect(5729.22, 27561.36);
  Geodetic g(35.8399968, 45.0770183, 1017);
  BOOST_CHECK_EQUAL(rpc.image_coordinate(g), ic_expect);
}

BOOST_AUTO_TEST_CASE(vicar_lite_dem)
{
  VicarLiteDem d(fname);
  Geodetic g1(35.9, 44.800, 100);
  BOOST_CHECK_CLOSE(d.height_reference_surface(g1), 1.0, 1e-4);
}

BOOST_AUTO_TEST_CASE(vicar_lite_point_vs_area)
{
  // Check correct handling of pixel area vs point.
  
  // These 2 files have the same tiepoint, but in one case this is 
  // for area and in the other point. For area, the geotiff (0,0)
  // corresponds to GeoCal (-0.5,-0.5) (since they use a different
  // convention of (0,0) - for geotiff this is the ulc of the first pixel,
  // for geocal this is the cneter of the first pixel). For pixel is
  // point, geotiff and Geocal both have (0,0) as the pixel.
  std::string pixel_is_area = test_data_dir() + "test_pixel_is_area.img";
  std::string pixel_is_point = test_data_dir() + "test_pixel_is_point.img";
  VicarLiteRasterImage fpixel_is_area(pixel_is_area);
  VicarLiteRasterImage fpixel_is_point(pixel_is_point);
  Geodetic ulc(20, 10);
  BOOST_CHECK_CLOSE(distance(*fpixel_is_area.ground_coordinate(-0.5, -0.5),
			     ulc), 0, 1e-4);
  BOOST_CHECK_CLOSE(distance(*fpixel_is_point.ground_coordinate(0, 0),
			     ulc), 0, 1e-4);
  BOOST_CHECK(fpixel_is_point.map_info().is_point());
  BOOST_CHECK(!fpixel_is_area.map_info().is_point());

  // Check that we can force pixel as point to pixel as area. This is
  // really meant just as a workaround for the SRTM erroneously
  // marking the files as pixel is point when really it is pixel as
  // area, see Srtm class for details.
  VicarLiteRasterImage fpixel_is_point_make_area
    (pixel_is_point, 1, VicarLiteFile::READ, -1, -1, true);
  BOOST_CHECK_CLOSE
    (distance(*fpixel_is_point_make_area.ground_coordinate(-0.5, -0.5),
	      ulc), 0, 1e-4);
}

BOOST_AUTO_TEST_CASE(serialization_file)
{
  if(!have_serialize_supported())
    return;
  boost::shared_ptr<VicarLiteFile> f(new VicarLiteFile(fname));
  std::string d = serialize_write_string(f);
  if(false)
    std::cerr << d;
  boost::shared_ptr<VicarLiteFile> fr = 
    serialize_read_string<VicarLiteFile>(d);
  BOOST_CHECK_EQUAL(fr->number_band(), 1);
  BOOST_CHECK_EQUAL(fr->number_line(), 10);
  BOOST_CHECK_EQUAL(fr->number_sample(), 10);
  BOOST_CHECK_CLOSE(fr->label<double>("SINC"), 1.0, 1e-4);
  BOOST_CHECK_EQUAL(fr->label<int>("RECSIZE"), 10);
  BOOST_CHECK_EQUAL(fr->label<std::string>("BINTFMT"), "LOW");
  BOOST_CHECK_EQUAL(fr->map_info().number_x_pixel(), 10);
  BOOST_CHECK_EQUAL(fr->map_info().number_y_pixel(), 10);
  BOOST_CHECK_CLOSE(fr->map_info().ulc_x(), 44.799913294865902, 1e-4);
  BOOST_CHECK_CLOSE(fr->map_info().ulc_y(), 35.900027777778142, 1e-4);
  for(int i = 0; i < 10; ++i)
    for(int j = 0; j < 10; ++j)
      BOOST_CHECK_EQUAL(fr->read_int(0, i, j), i + j);
}

BOOST_AUTO_TEST_CASE(serialization_raster)
{
  if(!have_serialize_supported())
    return;
  boost::shared_ptr<VicarLiteRasterImage> f(new VicarLiteRasterImage(fname));
  std::string d = serialize_write_string(f);
  if(false)
    std::cerr << d;
  boost::shared_ptr<VicarLiteRasterImage> fr = 
    serialize_read_string<VicarLiteRasterImage>(d);
  BOOST_CHECK_EQUAL(fr->number_line(), 10);
  BOOST_CHECK_EQUAL(fr->number_sample(), 10);
  BOOST_CHECK_EQUAL(fr->number_tile_line(), 10);
  BOOST_CHECK_EQUAL(fr->number_tile_sample(), 10);
  BOOST_CHECK(fr->has_map_info());
  BOOST_CHECK_EQUAL(fr->map_info().number_x_pixel(), 10);
  BOOST_CHECK_EQUAL(fr->map_info().number_y_pixel(), 10);
  BOOST_CHECK_CLOSE(fr->map_info().ulc_x(), 44.799913294865902, 1e-4);
  BOOST_CHECK_CLOSE(fr->map_info().ulc_y(), 35.900027777778142, 1e-4);
  
  for(int i = 0; i < 10; ++i)
    for(int j = 0; j < 10; ++j)
      BOOST_CHECK_EQUAL((*fr)(i, j), (i + j));

  BOOST_CHECK(fr->has_rpc());
  Rpc rpc = fr->rpc();
  ImageCoordinate ic_expect(5729.22, 27561.36);
  Geodetic g(35.8399968, 45.0770183, 1017);
  BOOST_CHECK_EQUAL(rpc.image_coordinate(g), ic_expect);
}

BOOST_AUTO_TEST_CASE(serialization_dem)
{
  if(!have_serialize_supported())
    return;
  boost::shared_ptr<VicarLiteDem> f(new VicarLiteDem(fname));
  std::string d = serialize_write_string(f);
  if(false)
    std::cerr << d;
  boost::shared_ptr<VicarLiteDem> fr = 
    serialize_read_string<VicarLiteDem>(d);
  Geodetic g1(35.9, 44.800, 100);
  BOOST_CHECK_CLOSE(fr->height_reference_surface(g1), 1.0, 1e-4);
}

// Helpers to write synthetic VICAR files (from develop_2_0's vicar_lite_file_test.cc).
namespace {
bool host_is_big_endian()
{
  const int one = 1;
  return *reinterpret_cast<const char*>(&one) == 0;
}

// Pixel value we put in a synthetic file. Negative for the signed types,
// to make sure sign handling works.
int synth_value(const std::string& fmt, int b, int l, int s)
{
  int v = b * 40 + l * 5 + s;
  return (fmt == "BYTE" ? v : v - 70);
}

// Value as a double, which for floating point types has a fractional
// part.
double synth_value_double(const std::string& fmt, int b, int l, int s)
{
  double v = synth_value(fmt, b, l, s);
  if(fmt == "REAL" || fmt == "DOUB")
    v += 0.25;
  return v;
}

int bytes_per_pixel(const std::string& fmt)
{
  if(fmt == "BYTE")
    return 1;
  if(fmt == "HALF")
    return 2;
  if(fmt == "DOUB")
    return 8;
  return 4;
}

// Append the bytes for one pixel.
void append_pixel(std::string& out, const std::string& fmt, bool high, double v)
{
  char buf[8];
  int n = bytes_per_pixel(fmt);
  if(fmt == "BYTE") {
    uint8_t t = static_cast<uint8_t>(static_cast<int>(v));
    std::memcpy(buf, &t, 1);
  } else if(fmt == "HALF") {
    int16_t t = static_cast<int16_t>(static_cast<int>(v));
    std::memcpy(buf, &t, 2);
  } else if(fmt == "FULL") {
    int32_t t = static_cast<int32_t>(v);
    std::memcpy(buf, &t, 4);
  } else if(fmt == "REAL") {
    float t = static_cast<float>(v);
    std::memcpy(buf, &t, 4);
  } else {
    double t = v;
    std::memcpy(buf, &t, 8);
  }
  // buf is in host order. Reverse if file order differs from host.
  if(high != host_is_big_endian())
    std::reverse(buf, buf + n);
  out.append(buf, static_cast<std::size_t>(n));
}

// Description of a synthetic file.
struct SynthVicar {
  std::string fmt = "BYTE";
  std::string intfmt = "LOW";
  std::string org = "BSQ";
  int nl = 4, ns = 7, nb = 1;
  int nlb = 0, nbb = 0;
  std::string extra = ""; // Extra label text, goes after the standard labels
  std::string eol_labels = ""; // If not empty, labels after the data
  bool omit_intfmt = false;
  int truncate_bytes = 0; // Chop this many bytes off end of the file

  // Write the file
  void write(const std::string& fname) const
  {
    int bpp = bytes_per_pixel(fmt);
    int recsize = ns * bpp + nbb;
    if(org == "BIP")
      recsize = ns * nb * bpp + nbb;
    std::ostringstream lbl;
    lbl << "FORMAT='" << fmt
        << "'  TYPE='IMAGE'  EOL=" << (eol_labels.empty() ? 0 : 1)
        << "  RECSIZE=" << recsize << "  ORG='" << org << "'  NL=" << nl
        << "  NS=" << ns << "  NB=" << nb << "  NBB=" << nbb << "  NLB=" << nlb;
    if(!omit_intfmt)
      lbl << "  INTFMT='" << intfmt << "'";
    lbl << "  " << extra << "  ";
    std::string body = lbl.str();
    int lblsize = 100 + static_cast<int>(body.size());
    lblsize = (lblsize / recsize + 1) * recsize; // Multiple of recsize
    std::ostringstream hdr;
    hdr << "LBLSIZE=" << lblsize << " ";
    std::string label = hdr.str() + body;
    label.resize(static_cast<std::size_t>(lblsize), ' ');
    std::string data = label;
    bool high = (intfmt == "HIGH");
    std::string rec_binary(static_cast<std::size_t>(nbb), '\x07');
    data.append(std::string(
        static_cast<size_t>(nlb) * static_cast<std::size_t>(recsize), '\x05'));
    auto px = [&](int b, int l, int s) {
      append_pixel(data, fmt, high, synth_value_double(fmt, b, l, s));
    };
    if(org == "BSQ") {
      for(int b = 0; b < nb; ++b)
        for(int l = 0; l < nl; ++l) {
          data += rec_binary;
          for(int s = 0; s < ns; ++s)
            px(b, l, s);
        }
    } else if(org == "BIL") {
      for(int l = 0; l < nl; ++l)
        for(int b = 0; b < nb; ++b) {
          data += rec_binary;
          for(int s = 0; s < ns; ++s)
            px(b, l, s);
        }
    } else {
      for(int l = 0; l < nl; ++l) {
        data += rec_binary;
        for(int s = 0; s < ns; ++s)
          for(int b = 0; b < nb; ++b)
            px(b, l, s);
      }
    }
    if(!eol_labels.empty()) {
      std::ostringstream h2;
      h2 << "LBLSIZE=" << 600 << " ";
      std::string l2 = h2.str() + eol_labels;
      l2.resize(600, ' ');
      data += l2;
    }
    data.resize(data.size() - static_cast<std::size_t>(truncate_bytes));
    std::ofstream out(fname.c_str(), std::ios::binary);
    out.write(data.data(), static_cast<std::streamsize>(data.size()));
  }
};
void make_test_out()
{
  boost::filesystem::create_directories("test_out");
}
}

BOOST_AUTO_TEST_CASE(synthetic_swapped_full_read_int)
{
  // Scalar read_int of big endian FULL data on a little endian host (or
  // the reverse). The block version of read_int and read_double handle
  // this, so the scalar read_int should too.
  make_test_out();
  SynthVicar sv;
  sv.fmt = "FULL";
  sv.intfmt = host_is_big_endian() ? "LOW" : "HIGH";
  sv.write("test_out/synth_swapped_full.img");
  VicarLiteFile f("test_out/synth_swapped_full.img");
  BOOST_CHECK_EQUAL(f.read_double(0, 2, 3), synth_value("FULL", 0, 2, 3));
  BOOST_CHECK_EQUAL(f.read_int(0, 2, 3), synth_value("FULL", 0, 2, 3));
}

BOOST_AUTO_TEST_CASE(read_only_write)
{
  // A read only file can't be written: it is mapped read only, and a
  // write was a segmentation fault (finding 75)
  VicarLiteFile f(fname);
  BOOST_CHECK(f.access() == VicarLiteFile::READ);
  double v = f.read_double(0, 1, 2);
  BOOST_CHECK_THROW(f.write_int(0, 1, 2, 5), Exception);
  BOOST_CHECK_THROW(f.write_double(0, 1, 2, 5.0), Exception);
  BOOST_CHECK_EQUAL(f.read_double(0, 1, 2), v);
}

BOOST_AUTO_TEST_SUITE_END()
