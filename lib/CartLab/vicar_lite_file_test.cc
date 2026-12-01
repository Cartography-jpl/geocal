#include "unit_test_support.h"
#include "vicar_lite_file.h"
#include "rsm_fixture.h"
#include <cstring>
#include <cstdio>
#include <memory>
#include <sstream>
#include <iomanip>
#include <filesystem>
#include <array>
#include <fstream>

using namespace GeoCal;
// Initialize before each test
struct VicarLiteFixture : public GlobalFixture {
  std::string fname;
  std::string fname2;
  VicarLiteFixture()
  {
    fname = test_data_dir() + "vicar.img";
    fname2 = test_data_dir() + "rpc.ntf";
  }
};
BOOST_FIXTURE_TEST_SUITE(vicar_lite, VicarLiteFixture)

// We derive from VicarLiteFile because there are some protected
// members we want to test.
class VicarLiteFileTest : public VicarLiteFile {
public:
  explicit VicarLiteFileTest(const std::string& Fname,
                             access_type Access = READ)
    : VicarLiteFile(Fname, Access)
  {
  }
  void do_test()
  {
    char c = 0x01;
    short int si = 0x0102;
    int i = 0x01020304;
    int c2 = to_int<unsigned char, false>(&c);
    int si2 = to_int<short int, false>(reinterpret_cast<char*>(&si));
    int i2 = to_int<int, false>(reinterpret_cast<char*>(&i));
    BOOST_CHECK_EQUAL(c2, static_cast<int>(c));
    BOOST_CHECK_EQUAL(si2, static_cast<int>(si));
    BOOST_CHECK_EQUAL(i2, static_cast<int>(i));
    c2 = static_cast<int>(to_double<unsigned char, false>(&c));
    si2 = static_cast<int>(
        to_double<short int, false>(reinterpret_cast<char*>(&si)));
    i2 = static_cast<int>(to_double<int, false>(reinterpret_cast<char*>(&i)));
    BOOST_CHECK_EQUAL(c2, static_cast<int>(c));
    BOOST_CHECK_EQUAL(si2, static_cast<int>(si));
    BOOST_CHECK_EQUAL(i2, static_cast<int>(i));
    char cb;
    short int sib;
    int ib;
    from_int<unsigned char, false>(c2, (&cb));
    from_int<short int, false>(si2, reinterpret_cast<char*>(&sib));
    from_int<int, false>(i2, reinterpret_cast<char*>(&ib));
    BOOST_CHECK_EQUAL(cb, c);
    BOOST_CHECK_EQUAL(sib, si);
    BOOST_CHECK_EQUAL(ib, i);

    c2 = to_int<unsigned char, true>(&c);
    si2 = to_int<short int, true>(reinterpret_cast<char*>(&si));
    i2 = to_int<int, true>(reinterpret_cast<char*>(&i));
    BOOST_CHECK_EQUAL(c2, static_cast<int>(0x01));
    BOOST_CHECK_EQUAL(si2, static_cast<int>(0x0201));
    BOOST_CHECK_EQUAL(i2, static_cast<int>(0x04030201));
    c2 = static_cast<int>(to_double<unsigned char, true>(&c));
    si2 = static_cast<int>(
        to_double<short int, true>(reinterpret_cast<char*>(&si)));
    i2 = static_cast<int>(to_double<int, true>(reinterpret_cast<char*>(&i)));
    BOOST_CHECK_EQUAL(c2, static_cast<int>(0x01));
    BOOST_CHECK_EQUAL(si2, static_cast<int>(0x0201));
    BOOST_CHECK_EQUAL(i2, static_cast<int>(0x04030201));
    from_int<unsigned char, true>(c2, (&cb));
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
  blitz::Array<int, 2> r(blitz::shape(10, 10));
  f.read_int(0, 0, 0, 1, 10, 10, &r(0, 0));
  for(int i = 0; i < 10; ++i)
    for(int j = 0; j < 10; ++j)
      BOOST_CHECK_EQUAL(r(i, j), i + j);
  Rpc rpc = f.rpc();
  ImageCoordinate ic_expect(5729.22, 27561.36);
  Geodetic g(35.8399968, 45.0770183, 1017);
  BOOST_CHECK_EQUAL(rpc.image_coordinate(g), ic_expect);
  f.do_test(); // Test protected members.
}

BOOST_AUTO_TEST_CASE(missing_file)
{
  // The error names the file and the reason (it was "basic_ios::clear:
  // iostream error"; Phase 10 finding 22).
  BOOST_CHECK_EXCEPTION((void)VicarLiteFile("no_such_file.img"), Exception,
                        [](const Exception& e) {
                          const std::string w = e.what();
                          // The name as given, then the resolved one.
                          return w.contains("Trouble opening file "
                                            "no_such_file.img (resolved to ") &&
                                 w.contains("/no_such_file.img) for reading: ");
                        });
}

BOOST_AUTO_TEST_CASE(not_vicar)
{
  // Files that aren't VICAR give an error naming the file. A text file
  // read past its first word, which an address sanitizer build reports
  // (Phase 10 finding 27).
  std::string text;
  for(int i = 0; i < 100; ++i)
    text += "hello world\n";
  const std::array<std::pair<std::string, std::string>, 5> cases = {{
      {"", "the file ends in the label"},
      {"LBLSIZE=1000  FORMAT='BYTE'", "doesn't fit the file"},
      {"LBLSIZE=-5  " + std::string(200, ' '), "LBLSIZE=-5 doesn't fit"},
      {"LBLSIZE=abc " + std::string(200, ' '), "it has LBLSIZE=abc"},
      {text, "it doesn't start with LBLSIZE="},
  }};
  for(const auto& [content, why] : cases) {
    std::ofstream("not_vicar.img") << content;
    BOOST_CHECK_EXCEPTION((void)VicarLiteFile("not_vicar.img"), Exception,
                          [&](const Exception& e) {
                            const std::string w = e.what();
                            return w.contains("not_vicar.img") &&
                                   w.contains(why);
                          });
  }
  std::filesystem::create_directory("not_vicar_dir.img");
  BOOST_CHECK_THROW((void)VicarLiteFile("not_vicar_dir.img"), Exception);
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
  BOOST_CHECK_CLOSE(
      distance(*fpixel_is_area.ground_coordinate(-0.5, -0.5), ulc), 0, 1e-4);
  BOOST_CHECK_CLOSE(distance(*fpixel_is_point.ground_coordinate(0, 0), ulc), 0,
                    1e-4);
  BOOST_CHECK(fpixel_is_point.map_info().is_point());
  BOOST_CHECK(!fpixel_is_area.map_info().is_point());

  // Check that we can force pixel as point to pixel as area. This is
  // really meant just as a workaround for the SRTM erroneously
  // marking the files as pixel is point when really it is pixel as
  // area, see Srtm class for details.
  VicarLiteRasterImage fpixel_is_point_make_area(
      pixel_is_point, 1, VicarLiteFile::READ, -1, -1, true);
  BOOST_CHECK_CLOSE(
      distance(*fpixel_is_point_make_area.ground_coordinate(-0.5, -0.5), ulc),
      0, 1e-4);
}

BOOST_AUTO_TEST_CASE(serialization_file)
{
  if(!have_serialize_supported())
    return;
  std::shared_ptr<VicarLiteFile> f = std::make_shared<VicarLiteFile>(fname);
  std::string d = serialize_write_string(f);
  if(false)
    std::cerr << d;
  std::shared_ptr<VicarLiteFile> fr = serialize_read_string<VicarLiteFile>(d);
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
  std::shared_ptr<VicarLiteRasterImage> f =
      std::make_shared<VicarLiteRasterImage>(fname);
  std::string d = serialize_write_string(f);
  if(false)
    std::cerr << d;
  std::shared_ptr<VicarLiteRasterImage> fr =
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
  std::shared_ptr<VicarLiteDem> f(new VicarLiteDem(fname));
  std::string d = serialize_write_string(f);
  if(false)
    std::cerr << d;
  std::shared_ptr<VicarLiteDem> fr = serialize_read_string<VicarLiteDem>(d);
  Geodetic g1(35.9, 44.800, 100);
  BOOST_CHECK_CLOSE(fr->height_reference_surface(g1), 1.0, 1e-4);
}

//-----------------------------------------------------------------------
// Support for writing small synthetic VICAR files, so we can test every
// data type, byte order, organization, and the failure paths without
// depending on the VICAR RTL or on files in unit_test_data.
//-----------------------------------------------------------------------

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
  std::array<char, 8> buf{};
  int n = bytes_per_pixel(fmt);
  if(fmt == "BYTE") {
    uint8_t t = static_cast<uint8_t>(static_cast<int>(v));
    std::memcpy(buf.data(), &t, 1);
  } else if(fmt == "HALF") {
    int16_t t = static_cast<int16_t>(static_cast<int>(v));
    std::memcpy(buf.data(), &t, 2);
  } else if(fmt == "FULL") {
    int32_t t = static_cast<int32_t>(v);
    std::memcpy(buf.data(), &t, 4);
  } else if(fmt == "REAL") {
    float t = static_cast<float>(v);
    std::memcpy(buf.data(), &t, 4);
  } else {
    double t = v;
    std::memcpy(buf.data(), &t, 8);
  }
  // buf is in host order. Reverse if file order differs from host.
  if(high != host_is_big_endian())
    std::reverse(buf.begin(), buf.begin() + n);
  out.append(buf.data(), static_cast<std::size_t>(n));
}

// Description of a synthetic file.
struct SynthVicar {
  std::string fmt = "BYTE";
  std::string intfmt = "LOW";
  std::string org = "BSQ";
  int nl = 4, ns = 7, nb = 1;
  int nlb = 0, nbb = 0;
  std::string extra;      // Extra label text, goes after the standard labels
  std::string eol_labels; // If not empty, labels after the data
  bool omit_intfmt = false;
  std::string realfmt;       // REALFMT label, if not empty
  bool realfmt_high = false; // Write real data big endian (with realfmt)
  int truncate_bytes = 0;    // Chop this many bytes off end of the file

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
    if(!realfmt.empty())
      lbl << "  REALFMT='" << realfmt << "'";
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
    if(!realfmt.empty() && (fmt == "REAL" || fmt == "DOUB"))
      high = realfmt_high;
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

// Scalar read_int fails for byte swapped FULL data (see the test
// swapped_full_read_int), so use read_double there for now.
int read_int_scalar(const VicarLiteFile& f, bool avoid, int b, int l, int s)
{
  return avoid ? static_cast<int>(f.read_double(b, l, s)) : f.read_int(b, l, s);
}

double ic_dist(const ImageCoordinate& a, const ImageCoordinate& b)
{
  return std::hypot(a.line - b.line, a.sample - b.sample);
}

ImageCoordinate rsm_ic(const Rsm& R, const Geodetic& G)
{
  ImageCoordinate ic;
  bool success;
  R.image_coordinate(G, ic, success);
  BOOST_CHECK(success);
  return ic;
}

void make_test_out()
{
  std::filesystem::create_directories("test_out");
}
}

BOOST_AUTO_TEST_CASE(synthetic_all_types)
{
  // Read synthetic files in every data type, byte order and
  // organization, and compare to the values we put in.
  make_test_out();
  const auto fmts =
      std::to_array<const char*>({"BYTE", "HALF", "FULL", "REAL", "DOUB"});
  const auto types = std::to_array<VicarLiteFile::data_type>(
      {VicarLiteFile::VICAR_BYTE, VicarLiteFile::VICAR_HALF,
       VicarLiteFile::VICAR_FULL, VicarLiteFile::VICAR_FLOAT,
       VicarLiteFile::VICAR_DOUBLE});
  const auto orgs = std::to_array<const char*>({"BSQ", "BIL", "BIP"});
  for(std::size_t ifmt = 0; ifmt < 5; ++ifmt)
    for(const char* intfmt : {"LOW", "HIGH"})
      for(const char* org : orgs) {
        SynthVicar sv;
        sv.fmt = fmts[ifmt];
        sv.intfmt = intfmt;
        sv.org = org;
        sv.nb = 3;
        sv.write("test_out/synth.img");
        std::string id = std::string(fmts[ifmt]) + " " + intfmt + " " + org;
        BOOST_TEST_CONTEXT(id)
        {
          VicarLiteFile f("test_out/synth.img");
          BOOST_CHECK_EQUAL(f.number_band(), 3);
          BOOST_CHECK_EQUAL(f.number_line(), 4);
          BOOST_CHECK_EQUAL(f.number_sample(), 7);
          BOOST_CHECK_EQUAL(f.number_line_binary(), 0);
          BOOST_CHECK_EQUAL(f.number_byte_binary(), 0);
          BOOST_CHECK(f.type() == types[ifmt]);
          BOOST_CHECK(!f.is_compressed());
          BOOST_CHECK(f.access() == VicarLiteFile::READ);
          BOOST_CHECK(!f.force_area_pixel());
          BOOST_CHECK_EQUAL(f.label_string("ORG"), org);
          BOOST_CHECK_EQUAL(f.file_name(), "test_out/synth.img");
          bool swapped =
              ((std::string(intfmt) == "HIGH") != host_is_big_endian());
          // Byte swapped floating point data are read too (bug hunt
          // finding 135: they raised). With no REALFMT label, real data
          // have INTFMT's byte order.
          for(int b = 0; b < 3; ++b)
            for(int l = 0; l < 4; ++l)
              for(int s = 0; s < 7; ++s) {
                BOOST_CHECK_EQUAL(
                    read_int_scalar(f, swapped && ifmt == 2, b, l, s),
                    static_cast<int>(synth_value_double(fmts[ifmt], b, l, s)));
                BOOST_CHECK_EQUAL(f.read_double(b, l, s),
                                  synth_value_double(fmts[ifmt], b, l, s));
              }
          // Block reads, over more than one band
          std::vector<int> ri(size_t{2} * 3 * 4);
          std::vector<double> rd(size_t{2} * 3 * 4);
          {
            f.read_int(1, 1, 2, 2, 3, 4, &ri[0]);
            f.read_double(1, 1, 2, 2, 3, 4, &rd[0]);
            int k = 0;
            for(int b = 1; b < 3; ++b)
              for(int l = 1; l < 4; ++l)
                for(int s = 2; s < 6; ++s, ++k) {
                  BOOST_CHECK_EQUAL(ri[static_cast<std::size_t>(k)],
                                    static_cast<int>(synth_value_double(
                                        fmts[ifmt], b, l, s)));
                  BOOST_CHECK_EQUAL(rd[static_cast<std::size_t>(k)],
                                    synth_value_double(fmts[ifmt], b, l, s));
                }
          }
        }
      }
}

BOOST_AUTO_TEST_CASE(synthetic_update)
{
  // Write through an UPDATE file and read back, both through the same
  // class and from a new file object.
  make_test_out();
  const auto fmts =
      std::to_array<const char*>({"BYTE", "HALF", "FULL", "REAL", "DOUB"});
  for(std::size_t ifmt = 0; ifmt < 5; ++ifmt)
    for(const char* intfmt : {"LOW", "HIGH"}) {
      SynthVicar sv;
      sv.fmt = fmts[ifmt];
      sv.intfmt = intfmt;
      sv.nb = 2;
      sv.write("test_out/synth_update.img");
      bool swapped = ((std::string(intfmt) == "HIGH") != host_is_big_endian());
      BOOST_TEST_CONTEXT(std::string(fmts[ifmt]) + " " + intfmt)
      {
        {
          VicarLiteFile f("test_out/synth_update.img", VicarLiteFile::UPDATE);
          BOOST_CHECK(f.access() == VicarLiteFile::UPDATE);
          f.write_int(1, 2, 3, 99);
          BOOST_CHECK_EQUAL(f.read_double(1, 2, 3), 99);
          f.write_double(0, 1, 2, 42.0);
          BOOST_CHECK_EQUAL(f.read_double(0, 1, 2), 42.0);
          // Neighbors are not disturbed
          BOOST_CHECK_EQUAL(
              read_int_scalar(f, swapped && ifmt == 2, 1, 2, 4),
              static_cast<int>(synth_value_double(fmts[ifmt], 1, 2, 4)));
        }
        VicarLiteFile f2("test_out/synth_update.img");
        BOOST_CHECK_EQUAL(f2.read_double(1, 2, 3), 99);
        BOOST_CHECK_EQUAL(f2.read_double(0, 1, 2), 42);
        // And a read only file can't be written: it is mapped read only,
        // and a write was a segmentation fault (finding 75)
        BOOST_CHECK(f2.access() == VicarLiteFile::READ);
        BOOST_CHECK_THROW(f2.write_int(1, 2, 3, 5), Exception);
        BOOST_CHECK_THROW(f2.write_double(1, 2, 3, 5.0), Exception);
        BOOST_CHECK_EQUAL(f2.read_double(1, 2, 3), 99);
      }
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

BOOST_AUTO_TEST_CASE(synthetic_realfmt)
{
  // Bug hunt finding 182: real data take their byte order from REALFMT,
  // not INTFMT. A VAX REALFMT is refused when the file is opened, so
  // vicar_open falls back to the VICAR library (finding 135).
  make_test_out();
  for(const char* fmt : {"REAL", "DOUB"})
    for(const char* intfmt : {"LOW", "HIGH"})
      for(bool high : {false, true}) {
        SynthVicar sv;
        sv.fmt = fmt;
        sv.intfmt = intfmt;
        sv.realfmt = high ? "IEEE" : "RIEEE";
        sv.realfmt_high = high;
        sv.write("test_out/synth_realfmt.img");
        BOOST_TEST_CONTEXT(std::string(fmt) + " " + intfmt + " " + sv.realfmt)
        {
          VicarLiteFile f("test_out/synth_realfmt.img");
          BOOST_CHECK_EQUAL(f.read_double(0, 2, 3),
                            synth_value_double(fmt, 0, 2, 3));
          std::vector<double> rd(size_t{2} * 3);
          f.read_double(0, 1, 2, 1, 2, 3, &rd[0]);
          BOOST_CHECK_EQUAL(rd[4], synth_value_double(fmt, 0, 2, 3));
        }
      }
  SynthVicar sv;
  sv.fmt = "REAL";
  sv.realfmt = "VAX";
  sv.write("test_out/synth_vax.img");
  BOOST_CHECK_THROW(VicarLiteFile("test_out/synth_vax.img"), Exception);
  // Integer data don't look at REALFMT
  sv.fmt = "HALF";
  sv.write("test_out/synth_vax_half.img");
  VicarLiteFile fh("test_out/synth_vax_half.img");
  BOOST_CHECK_EQUAL(fh.read_int(0, 2, 3),
                    static_cast<int>(synth_value_double("HALF", 0, 2, 3)));
}

BOOST_AUTO_TEST_CASE(synthetic_float_fractional)
{
  // For floating point, read_int truncates and read_double is exact.
  make_test_out();
  SynthVicar sv;
  sv.fmt = "REAL";
  sv.write("test_out/synth_real.img");
  VicarLiteFile f("test_out/synth_real.img", VicarLiteFile::UPDATE);
  f.write_double(0, 0, 0, -3.75);
  BOOST_CHECK_EQUAL(f.read_double(0, 0, 0), -3.75);
  BOOST_CHECK_EQUAL(f.read_int(0, 0, 0), -3);
  f.write_double(0, 0, 1, 1e10);
  BOOST_CHECK_EQUAL(f.read_double(0, 0, 1), 1e10);
}

BOOST_AUTO_TEST_CASE(synthetic_binary_label)
{
  // Binary header lines (NLB) and binary prefix bytes (NBB) at the start
  // of each line should be skipped.
  make_test_out();
  for(const char* fmt : {"BYTE", "HALF", "FULL"})
    for(const char* org : {"BSQ", "BIL"}) {
      SynthVicar sv;
      sv.fmt = fmt;
      sv.org = org;
      sv.nb = 2;
      sv.nlb = 2;
      sv.nbb = 8; // Even multiple of 1, 2, 4 byte pixels
      sv.write("test_out/synth_bin.img");
      BOOST_TEST_CONTEXT(std::string(fmt) + " " + org)
      {
        VicarLiteFile f("test_out/synth_bin.img");
        BOOST_CHECK_EQUAL(f.number_line_binary(), 2);
        BOOST_CHECK_EQUAL(f.number_byte_binary(), 8);
        for(int b = 0; b < 2; ++b)
          for(int l = 0; l < 4; ++l)
            for(int s = 0; s < 7; ++s)
              BOOST_CHECK_EQUAL(f.read_int(b, l, s), synth_value(fmt, b, l, s));
      }
    }
  // Number of binary bytes that isn't a multiple of the pixel size
  SynthVicar sv;
  sv.fmt = "HALF";
  sv.nbb = 3;
  sv.write("test_out/synth_bin_bad.img");
  BOOST_CHECK_THROW(VicarLiteFile("test_out/synth_bin_bad.img"), Exception);
}

BOOST_AUTO_TEST_CASE(synthetic_labels)
{
  make_test_out();
  SynthVicar sv;
  sv.extra = "USER='some one'  EMPTY=''  FLT=1.5E+01  NEG=-12  "
             "PROPERTY='MYPROP'  PKEY='pval'  ONLYPROP=3  "
             "TASK='DUMMY'  AFTER='x'";
  sv.write("test_out/synth_label.img");
  VicarLiteFile f("test_out/synth_label.img");
  // Quoted values keep their blanks
  BOOST_CHECK_EQUAL(f.label<std::string>("USER"), "some one");
  BOOST_CHECK_EQUAL(f.label<int>("NEG"), -12);
  BOOST_CHECK_CLOSE(f.label<double>("FLT"), 15.0, 1e-8);
  BOOST_CHECK_EQUAL(f.label<std::string>("TYPE"), "IMAGE");
  BOOST_CHECK(f.has_label("USER"));
  BOOST_CHECK(!f.has_label("NOT_THERE"));
  // Properties are stored by property name
  BOOST_CHECK_EQUAL(f.property().count("MYPROP"), 1u);
  BOOST_CHECK_EQUAL(f.property().count("OTHER"), 0u);
  BOOST_CHECK(f.has_label("MYPROP PKEY"));
  BOOST_CHECK_EQUAL(f.label<std::string>("PKEY", "MYPROP"), "pval");
  BOOST_CHECK_EQUAL(f.label_string("PKEY", "MYPROP"), "pval");
  BOOST_CHECK_EQUAL(f.label<int>("ONLYPROP", "MYPROP"), 3);
  BOOST_CHECK(!f.has_label("PKEY"));
  // A TASK ends the property, so the next label is a normal one
  BOOST_CHECK_EQUAL(f.label<std::string>("AFTER"), "x");
  BOOST_CHECK(f.label_map().count("USER") == 1);
  // Missing labels
  BOOST_CHECK_THROW(f.label<int>("NOT_THERE"), Exception);
  BOOST_CHECK_THROW(f.label<double>("NOT_THERE"), Exception);
  BOOST_CHECK_THROW(f.label<std::string>("NOT_THERE"), Exception);
  BOOST_CHECK_THROW(f.label<std::string>("USER", "MYPROP"), Exception);
  // No GEOTIFF information
  BOOST_CHECK(!f.has_map_info());
  BOOST_CHECK(!f.has_rpc());
  BOOST_CHECK(!f.has_rsm());
  BOOST_CHECK(!f.has_igc_glas_gfm());
  BOOST_CHECK_THROW(f.map_info(), Exception);
  // Print includes the size
  std::ostringstream os;
  os << f;
  BOOST_CHECK(os.str().contains("Number line:   4"));
  BOOST_CHECK(os.str().contains("Number sample: 7"));
}

BOOST_AUTO_TEST_CASE(synthetic_end_of_file_labels)
{
  // Labels can also be after the data (EOL=1).
  make_test_out();
  SynthVicar sv;
  sv.fmt = "HALF";
  sv.nb = 2;
  sv.eol_labels = "LATE='at the end'  LATEINT=17  ";
  sv.write("test_out/synth_eol.img");
  VicarLiteFile f("test_out/synth_eol.img");
  BOOST_CHECK_EQUAL(f.label<std::string>("LATE"), "at the end");
  BOOST_CHECK_EQUAL(f.label<int>("LATEINT"), 17);
  // The main labels are still there, and the data is found correctly
  BOOST_CHECK_EQUAL(f.number_band(), 2);
  BOOST_CHECK_EQUAL(f.read_int(1, 3, 6), synth_value("HALF", 1, 3, 6));
}

BOOST_AUTO_TEST_CASE(synthetic_failures)
{
  make_test_out();
  // Nonexistent file
  BOOST_CHECK_THROW(VicarLiteFile("test_out/does_not_exist.img"),
                    std::exception);
  BOOST_CHECK(!VicarLiteFile::is_vicar_file("test_out/does_not_exist.img"));
  // Not a vicar file
  {
    std::ofstream out("test_out/not_vicar.img");
    out << "This is not a VICAR file at all, just some text\n";
  }
  BOOST_CHECK(!VicarLiteFile::is_vicar_file("test_out/not_vicar.img"));
  // Unrecognized format
  SynthVicar sv;
  sv.fmt = "COMP";
  sv.write("test_out/synth_bad.img");
  BOOST_CHECK_THROW(VicarLiteFile("test_out/synth_bad.img"), Exception);
  // Bad byte order
  sv = SynthVicar();
  sv.intfmt = "MIDDLE";
  sv.write("test_out/synth_bad.img");
  BOOST_CHECK_THROW(VicarLiteFile("test_out/synth_bad.img"), Exception);
  // Bad organization
  sv = SynthVicar();
  sv.org = "XYZ";
  sv.write("test_out/synth_bad.img");
  BOOST_CHECK_THROW(VicarLiteFile("test_out/synth_bad.img"), Exception);
  // File is truncated, so data doesn't fit
  sv = SynthVicar();
  sv.fmt = "HALF";
  sv.truncate_bytes = 20;
  sv.write("test_out/synth_bad.img");
  BOOST_CHECK_THROW(VicarLiteFile("test_out/synth_bad.img"), Exception);
  // Missing required label (no NL)
  {
    std::string lbl =
        "LBLSIZE=200 FORMAT='BYTE' NS=3 NB=1 NLB=0 NBB=0 RECSIZE=3";
    lbl.resize(200, ' ');
    std::ofstream out("test_out/synth_bad.img", std::ios::binary);
    out << lbl << "abcdefghi";
  }
  BOOST_CHECK_THROW(VicarLiteFile("test_out/synth_bad.img"), Exception);
  // Not implemented features
  BOOST_CHECK_THROW(VicarLiteFile("test_out/new.img", 10, 10, "BYTE"),
                    Exception);
  sv = SynthVicar();
  sv.write("test_out/synth_ok.img");
  VicarLiteFile f("test_out/synth_ok.img");
  Rpc r;
  BOOST_CHECK_THROW(f.rpc(r), Exception);
  BOOST_CHECK_THROW(f.rsm(std::shared_ptr<Rsm>()), Exception);
  BOOST_CHECK_THROW(f.map_info(MapInfo(std::make_shared<GeodeticConverter>(), 0,
                                       0, 1, -1, 10, 10)),
                    Exception);
}

BOOST_AUTO_TEST_CASE(synthetic_compressed)
{
  // We can read the labels of a compressed file, but not the data.
  make_test_out();
  SynthVicar sv;
  sv.extra = "COMPRESS='BASIC'  ";
  sv.write("test_out/synth_compress.img");
  VicarLiteFile f("test_out/synth_compress.img");
  BOOST_CHECK(f.is_compressed());
  BOOST_CHECK_EQUAL(f.label<std::string>("COMPRESS"), "BASIC");
  BOOST_CHECK_EQUAL(f.number_line(), 4);
  BOOST_CHECK_THROW(f.read_int(0, 0, 0), Exception);
  BOOST_CHECK_THROW(f.read_double(0, 0, 0), Exception);
  std::array<int, 4> ri{};
  std::array<double, 4> rd{};
  BOOST_CHECK_THROW(f.read_int(0, 0, 0, 1, 1, 4, ri.data()), Exception);
  BOOST_CHECK_THROW(f.read_double(0, 0, 0, 1, 1, 4, rd.data()), Exception);
  BOOST_CHECK_THROW(f.write_int(0, 0, 0, 1), Exception);
  BOOST_CHECK_THROW(f.write_double(0, 0, 0, 1.0), Exception);
  VicarLiteRasterImage ri2("test_out/synth_compress.img");
  BOOST_CHECK(ri2.is_compressed());
  // COMPRESS=NONE is the same as no label
  sv.extra = "COMPRESS='NONE'  ";
  sv.write("test_out/synth_compress.img");
  VicarLiteFile f2("test_out/synth_compress.img");
  BOOST_CHECK(!f2.is_compressed());
}

BOOST_AUTO_TEST_CASE(synthetic_default_intfmt)
{
  // Without an INTFMT label, we assume LOW.
  make_test_out();
  SynthVicar sv;
  sv.fmt = "HALF";
  sv.omit_intfmt = true;
  sv.write("test_out/synth_nointfmt.img");
  VicarLiteFile f("test_out/synth_nointfmt.img");
  BOOST_CHECK_EQUAL(f.read_int(0, 2, 3), synth_value("HALF", 0, 2, 3));
}

namespace {
std::string geotiff_extra(const std::string& tags)
{
  return "PROPERTY='GEOTIFF'  " + tags + "  TASK='DUMMY'  ";
}
}

BOOST_AUTO_TEST_CASE(synthetic_map_info)
{
  make_test_out();
  SynthVicar sv; // 7 samples, 4 lines
  const std::string tp = "MODELTIEPOINTTAG='(0.0,0.0,0,1.0E+01,2.0E+01,0.0)'  "
                         "MODELPIXELSCALETAG='(0.5,0.25,0.0)'  "
                         "GTMODELTYPEGEOKEY='2(MODELTYPEGEOGRAPHIC)'  ";
  // Pixel is area. Corner of pixel (0,0) is at 10, 20
  sv.extra = geotiff_extra(tp + "GEOGELLIPSOIDGEOKEY='7030(ELLIPSE_WGS84)'  "
                                "GTRASTERTYPEGEOKEY='1(RASTERPIXELISAREA)'");
  sv.write("test_out/synth_mi.img");
  {
    VicarLiteFile f("test_out/synth_mi.img");
    BOOST_CHECK(f.has_map_info());
    MapInfo mi = f.map_info();
    BOOST_CHECK_EQUAL(mi.number_x_pixel(), 7);
    BOOST_CHECK_EQUAL(mi.number_y_pixel(), 4);
    BOOST_CHECK_CLOSE(mi.ulc_x(), 10.0, 1e-8);
    BOOST_CHECK_CLOSE(mi.ulc_y(), 20.0, 1e-8);
    BOOST_CHECK_CLOSE(mi.lrc_x(), 10.0 + 7 * 0.5, 1e-8);
    BOOST_CHECK_CLOSE(mi.lrc_y(), 20.0 - 4 * 0.25, 1e-8);
    BOOST_CHECK(!mi.is_point());
    // Center of pixel (0,0) is half a pixel in from the corner
    Geodetic g(*mi.ground_coordinate(0, 0));
    BOOST_CHECK_CLOSE(g.longitude(), 10.25, 1e-8);
    BOOST_CHECK_CLOSE(g.latitude(), 19.875, 1e-8);
    // The image gets the same map info
    VicarLiteRasterImage img("test_out/synth_mi.img");
    BOOST_CHECK(img.has_map_info());
    BOOST_CHECK_CLOSE(img.map_info().ulc_x(), 10.0, 1e-8);
  }
  // Pixel is point. Pixel (0,0) is centered at 10,20, so corner is half
  // a pixel away.
  sv.extra = geotiff_extra(tp + "GEOGELLIPSOIDGEOKEY='7030(ELLIPSE_WGS84)'  "
                                "GTRASTERTYPEGEOKEY='2(RASTERPIXELISPOINT)'");
  sv.write("test_out/synth_mi.img");
  {
    VicarLiteFile f("test_out/synth_mi.img");
    MapInfo mi = f.map_info();
    BOOST_CHECK(mi.is_point());
    Geodetic g(*mi.ground_coordinate(0, 0));
    BOOST_CHECK_CLOSE(g.longitude(), 10.0, 1e-8);
    BOOST_CHECK_CLOSE(g.latitude(), 20.0, 1e-8);
  }
  {
    VicarLiteFile f("test_out/synth_mi.img", VicarLiteFile::READ, true);
    BOOST_CHECK(f.force_area_pixel());
    MapInfo mi = f.map_info();
    BOOST_CHECK(!mi.is_point());
    BOOST_CHECK_CLOSE(mi.ulc_x(), 10.0, 1e-8);
  }
  // Geographic type key instead of ellipsoid key
  sv.extra = geotiff_extra(tp + "GEOGRAPHICTYPEGEOKEY='4326(GCS_WGS_84)'");
  sv.write("test_out/synth_mi.img");
  {
    VicarLiteFile f("test_out/synth_mi.img");
    BOOST_CHECK(f.has_map_info());
    BOOST_CHECK_CLOSE(f.map_info().ulc_x(), 10.0, 1e-8);
  }
  // No ellipsoid or geographic type: error, and we say there isn't a map
  // info.
  sv.extra = geotiff_extra(tp);
  sv.write("test_out/synth_mi.img");
  {
    VicarLiteFile f("test_out/synth_mi.img");
    BOOST_CHECK_THROW(f.map_info(), Exception);
    BOOST_CHECK(!f.has_map_info());
    // Raster image then has no map info, but is otherwise fine.
    VicarLiteRasterImage img("test_out/synth_mi.img");
    BOOST_CHECK(!img.has_map_info());
    BOOST_CHECK_THROW(VicarLiteDem("test_out/synth_mi.img"), Exception);
  }
  // Height in tie point isn't supported
  sv.extra =
      geotiff_extra("MODELTIEPOINTTAG='(0.0,0.0,5.0,1.0E+01,2.0E+01,0.0)'  "
                    "MODELPIXELSCALETAG='(0.5,0.25,0.0)'  "
                    "GTMODELTYPEGEOKEY='2(MODELTYPEGEOGRAPHIC)'  "
                    "GEOGELLIPSOIDGEOKEY='7030(ELLIPSE_WGS84)'");
  sv.write("test_out/synth_mi.img");
  {
    VicarLiteFile f("test_out/synth_mi.img");
    BOOST_CHECK_THROW(f.map_info(), Exception);
    BOOST_CHECK(!f.has_map_info());
  }
  // Model transformation tag. Matrix is
  //  0.5   0    0  10
  //  0   -0.25  0  20
  //  0     0    0   0
  //  0     0    0   1
  sv.extra = geotiff_extra(
      "MODELTRANSFORMATIONTAG='(0.5,0,0,10,0,-0.25,0,20,0,0,0,0,0,0,0,1)'  "
      "GTMODELTYPEGEOKEY='2(MODELTYPEGEOGRAPHIC)'  "
      "GEOGELLIPSOIDGEOKEY='7030(ELLIPSE_WGS84)'");
  sv.write("test_out/synth_mi.img");
  {
    VicarLiteFile f("test_out/synth_mi.img");
    BOOST_CHECK(f.has_map_info());
    MapInfo mi = f.map_info();
    BOOST_CHECK_EQUAL(mi.number_x_pixel(), 7);
    BOOST_CHECK_EQUAL(mi.number_y_pixel(), 4);
    BOOST_CHECK_CLOSE(mi.ulc_x(), 10.0, 1e-8);
    BOOST_CHECK_CLOSE(mi.ulc_y(), 20.0, 1e-8);
    BOOST_CHECK_CLOSE(mi.lrc_x(), 13.5, 1e-8);
    BOOST_CHECK_CLOSE(mi.lrc_y(), 19.0, 1e-8);
    // Used as a Dem, the height is the pixel value at the point.
    VicarLiteDem dem("test_out/synth_mi.img");
    BOOST_CHECK_EQUAL(dem.band(), 1);
    // Pixel (line 1, sample 2) has center at lon 10.0 + 2.5*0.5,
    // lat 20 - 1.5 * 0.25. The pixel value is 1 * 5 + 2.
    Geodetic g(20 - 1.5 * 0.25, 10 + 2.5 * 0.5, 0);
    BOOST_CHECK_CLOSE(dem.height_reference_surface(g), 7.0, 1e-6);
    std::ostringstream os;
    os << dem;
    BOOST_CHECK(os.str().contains("Vicar Lite Dem"));
    // Band outside of the file is an error
    BOOST_CHECK_THROW(VicarLiteDem("test_out/synth_mi.img", false,
                                   std::make_shared<NoDatum>(), 2),
                      Exception);
  }
  // The same matrix with pixel is point: it maps the pixel centres, so
  // the map is half a pixel up and left (bug hunt finding 129: it was
  // read as pixel is area). Forcing pixel is area reads it as before.
  sv.extra = geotiff_extra(
      "MODELTRANSFORMATIONTAG='(0.5,0,0,10,0,-0.25,0,20,0,0,0,0,0,0,0,1)'  "
      "GTMODELTYPEGEOKEY='2(MODELTYPEGEOGRAPHIC)'  "
      "GTRASTERTYPEGEOKEY='2(RASTERPIXELISPOINT)'  "
      "GEOGELLIPSOIDGEOKEY='7030(ELLIPSE_WGS84)'");
  sv.write("test_out/synth_mi.img");
  {
    VicarLiteFile f("test_out/synth_mi.img");
    MapInfo mi = f.map_info();
    BOOST_CHECK(mi.is_point());
    BOOST_CHECK_CLOSE(mi.ulc_x(), 10.0 - 0.25, 1e-8);
    BOOST_CHECK_CLOSE(mi.ulc_y(), 20.0 + 0.125, 1e-8);
    std::shared_ptr<GroundCoordinate> g = mi.ground_coordinate(0, 0);
    BOOST_CHECK_CLOSE(g->longitude(), 10.0, 1e-8);
    BOOST_CHECK_CLOSE(g->latitude(), 20.0, 1e-8);
    VicarLiteFile fa("test_out/synth_mi.img", VicarLiteFile::READ, true);
    BOOST_CHECK_CLOSE(fa.map_info().ulc_x(), 10.0, 1e-8);
    BOOST_CHECK(!fa.map_info().is_point());
  }
  // Transformation tag with rotation, which we don't support
  sv.extra = geotiff_extra(
      "MODELTRANSFORMATIONTAG='(0.5,0,0.1,10,0,-0.25,0,20,0,0,0,0,0,0,0,1)'  "
      "GTMODELTYPEGEOKEY='2(MODELTYPEGEOGRAPHIC)'  "
      "GEOGELLIPSOIDGEOKEY='7030(ELLIPSE_WGS84)'");
  sv.write("test_out/synth_mi.img");
  {
    VicarLiteFile f("test_out/synth_mi.img");
    BOOST_CHECK_THROW(f.map_info(), Exception);
    BOOST_CHECK(!f.has_map_info());
  }
}

// Finding 77: a GeoTIFF label value that isn't a number (or a tag with too
// few values) is refused, naming the file and the label. Read with >>, the
// first bad value was 0 and the rest memory never set.
BOOST_AUTO_TEST_CASE(synthetic_map_info_not_a_number)
{
  make_test_out();
  SynthVicar sv;
  const std::string ell = "GEOGELLIPSOIDGEOKEY='7030(ELLIPSE_WGS84)'  ";
  const std::string model = "GTMODELTYPEGEOKEY='2(MODELTYPEGEOGRAPHIC)'  ";
  const std::string tp = "MODELTIEPOINTTAG='(0,0,0,10,20,0)'  ";
  const std::string ps = "MODELPIXELSCALETAG='(0.5,0.25,0)'  ";
  struct Case {
    std::string tags, label;
  };
  const std::array cases = {
      Case{.tags = model + ell + "MODELTIEPOINTTAG='(0,0,0,A,20,0)'  " + ps,
           .label = "MODELTIEPOINTTAG"},
      Case{.tags = model + ell + "MODELTIEPOINTTAG='(0,0,0,10)'  " + ps,
           .label = "MODELTIEPOINTTAG"},
      Case{.tags = model + ell + tp + "MODELPIXELSCALETAG='(0.5,B,0)'  ",
           .label = "MODELPIXELSCALETAG"},
      Case{.tags = model + ell + tp + "MODELPIXELSCALETAG='(0.5x,0.25,0)'  ",
           .label = "MODELPIXELSCALETAG"},
      Case{.tags =
               model + ell +
               "MODELTRANSFORMATIONTAG='(0.5,0,0,X,0,-0.25,0,20,0,0,0,0,0,0,"
               "0,1)'  ",
           .label = "MODELTRANSFORMATIONTAG"},
      Case{.tags =
               "GTMODELTYPEGEOKEY='(MODELTYPEGEOGRAPHIC)'  " + ell + tp + ps,
           .label = "GTMODELTYPEGEOKEY"},
      Case{.tags = model + "GEOGELLIPSOIDGEOKEY='WGS84'  " + tp + ps,
           .label = "GEOGELLIPSOIDGEOKEY"},
      Case{.tags = model + "GEOGRAPHICTYPEGEOKEY='GCS'  " + tp + ps,
           .label = "GEOGRAPHICTYPEGEOKEY"},
      Case{.tags = model + ell + tp + ps + "GTRASTERTYPEGEOKEY='POINT'  ",
           .label = "GTRASTERTYPEGEOKEY"}};
  for(const Case& c : cases) {
    sv.extra = geotiff_extra(c.tags);
    sv.write("test_out/synth_nan.img");
    VicarLiteFile f("test_out/synth_nan.img");
    try {
      f.map_info();
      BOOST_ERROR("Should have thrown for " + c.tags);
    } catch(const Exception& e) {
      std::string msg = e.what();
      BOOST_CHECK_MESSAGE(
          msg.contains(c.label) && msg.contains("synth_nan.img"), msg);
    }
    BOOST_CHECK(!f.has_map_info());
  }
  // A second tie point after the first is still ignored
  sv.extra = geotiff_extra(
      model + ell + "MODELTIEPOINTTAG='(0,0,0,10,20,0,1,1,0,11,19,0)'  " + ps);
  sv.write("test_out/synth_nan.img");
  BOOST_CHECK_CLOSE(VicarLiteFile("test_out/synth_nan.img").map_info().ulc_x(),
                    10.0, 1e-8);
}

BOOST_AUTO_TEST_CASE(synthetic_raster_image)
{
  // Multiple bands, tile sizes, and write through a raster image
  make_test_out();
  SynthVicar sv;
  sv.fmt = "HALF";
  sv.nb = 3;
  sv.write("test_out/synth_ri.img");
  VicarLiteRasterImage r2("test_out/synth_ri.img", 2, VicarLiteFile::UPDATE, 2,
                          3);
  BOOST_CHECK_EQUAL(r2.band_id(), 2);
  BOOST_CHECK_EQUAL(r2.number_tile_line(), 2);
  BOOST_CHECK_EQUAL(r2.number_tile_sample(), 3);
  BOOST_CHECK(!r2.copy_needs_double());
  BOOST_CHECK(!r2.force_map_info());
  BOOST_CHECK_EQUAL(r2.file_ptr()->number_band(), 3);
  BOOST_CHECK_EQUAL(r2.file().number_line(), 4);
  for(int l = 0; l < 4; ++l)
    for(int s = 0; s < 7; ++s)
      BOOST_CHECK_EQUAL(r2(l, s), synth_value("HALF", 1, l, s));
  // read of a block, ints and doubles
  blitz::Array<int, 2> blk = r2.read(1, 2, 2, 4);
  blitz::Array<double, 2> blkd = r2.read_double(1, 2, 2, 4);
  for(int l = 0; l < 2; ++l)
    for(int s = 0; s < 4; ++s) {
      BOOST_CHECK_EQUAL(blk(l, s), synth_value("HALF", 1, 1 + l, 2 + s));
      BOOST_CHECK_EQUAL(blkd(l, s), synth_value("HALF", 1, 1 + l, 2 + s));
    }
  r2.write(2, 3, 1234);
  BOOST_CHECK_EQUAL(r2(2, 3), 1234);
  r2.write(0, 0, 55.0);
  BOOST_CHECK_EQUAL(r2(0, 0), 55);
  // Other bands untouched
  VicarLiteRasterImage r1("test_out/synth_ri.img", 1);
  BOOST_CHECK_EQUAL(r1(2, 3), synth_value("HALF", 0, 2, 3));
  VicarLiteRasterImage r2b("test_out/synth_ri.img", 2);
  BOOST_CHECK_EQUAL(r2b(2, 3), 1234);
  BOOST_CHECK_EQUAL(r2b(0, 0), 55);
  // Bad band
  BOOST_CHECK_THROW(VicarLiteRasterImage("test_out/synth_ri.img", 4),
                    Exception);
  BOOST_CHECK_THROW(VicarLiteRasterImage("test_out/synth_ri.img", 0),
                    Exception);
  // Print
  std::ostringstream os;
  os << r2b;
  BOOST_CHECK(os.str().contains("VicarLiteRasterImage"));
  BOOST_CHECK(os.str().contains("Band:          2"));
  BOOST_CHECK(os.str().contains("Map Info:      None"));
  BOOST_CHECK(os.str().contains("RPC:           None"));
  // Floating point needs double
  sv.fmt = "REAL";
  sv.write("test_out/synth_ri_real.img");
  VicarLiteRasterImage rr("test_out/synth_ri_real.img");
  BOOST_CHECK(rr.copy_needs_double());
  BOOST_CHECK_CLOSE(rr.read_double(0, 0, 1, 1)(0, 0), -69.75, 1e-8);
  sv.fmt = "DOUB";
  sv.write("test_out/synth_ri_real.img");
  VicarLiteRasterImage rd("test_out/synth_ri_real.img");
  BOOST_CHECK(rd.copy_needs_double());
}

BOOST_AUTO_TEST_CASE(synthetic_forced_map_info)
{
  // The constructor with a MapInfo forces that map info on the image.
  make_test_out();
  SynthVicar sv;
  sv.write("test_out/synth_forced.img");
  MapInfo mi(std::make_shared<GeodeticConverter>(), 30, 40, 37, 36, 7, 4);
  VicarLiteRasterImage r("test_out/synth_forced.img", mi, 1,
                         VicarLiteFile::READ, 2, 3);
  BOOST_CHECK(r.force_map_info());
  BOOST_CHECK_EQUAL(r.number_line(), 4);
  BOOST_CHECK_EQUAL(r.number_sample(), 7);
  BOOST_CHECK_EQUAL(r.number_tile_line(), 2);
  BOOST_CHECK_EQUAL(r.number_tile_sample(), 3);
  BOOST_CHECK(r.has_map_info());
  BOOST_CHECK_CLOSE(r.map_info().ulc_x(), 30, 1e-8);
  BOOST_CHECK_CLOSE(r.map_info().lrc_y(), 36, 1e-8);
  // Default tile size is the full image
  VicarLiteRasterImage r2("test_out/synth_forced.img", mi);
  BOOST_CHECK_EQUAL(r2.number_tile_line(), 4);
  BOOST_CHECK_EQUAL(r2.number_tile_sample(), 7);
  if(!have_serialize_supported())
    return;
  std::shared_ptr<VicarLiteRasterImage> rp(
      new VicarLiteRasterImage("test_out/synth_forced.img", mi));
  std::shared_ptr<VicarLiteRasterImage> rr =
      serialize_read_string<VicarLiteRasterImage>(serialize_write_string(rp));
  BOOST_CHECK(rr->force_map_info());
  BOOST_CHECK_EQUAL(rr->number_line(), 4);
  BOOST_CHECK_EQUAL((*rr)(1, 2), 0 * 40 + 1 * 5 + 2);
}

BOOST_FIXTURE_TEST_CASE(synthetic_rpc, RpcFixture)
{
  // Rpc is stored as a pile of labels. Write them from the fixture's
  // rpc and check that we read the same thing back.
  make_test_out();
  std::ostringstream t;
  t << std::setprecision(17);
  t << "PROPERTY='GEOTIFF'  NITF_CETAG='RPC00B'  NAIF_CODE=499  ";
  t << "RPC_FIELD4='" << rpc.line_offset << "'  RPC_FIELD5='"
    << rpc.sample_offset << "'  RPC_FIELD6='" << rpc.latitude_offset
    << "'  RPC_FIELD7='" << rpc.longitude_offset << "'  RPC_FIELD8='"
    << rpc.height_offset << "'  RPC_FIELD9='" << rpc.line_scale
    << "'  RPC_FIELD10='" << rpc.sample_scale << "'  RPC_FIELD11='"
    << rpc.latitude_scale << "'  RPC_FIELD12='" << rpc.longitude_scale
    << "'  RPC_FIELD13='" << rpc.height_scale << "'  ";
  for(int i = 1; i <= 20; ++i) {
    t << "RPC_FIELD14" << i << "='"
      << rpc.line_numerator[static_cast<std::size_t>(i - 1)] << "'  ";
    t << "RPC_FIELD15" << i << "='"
      << rpc.line_denominator[static_cast<std::size_t>(i - 1)] << "'  ";
    t << "RPC_FIELD16" << i << "='"
      << rpc.sample_numerator[static_cast<std::size_t>(i - 1)] << "'  ";
    t << "RPC_FIELD17" << i << "='"
      << rpc.sample_denominator[static_cast<std::size_t>(i - 1)] << "'  ";
  }
  t << "TASK='DUMMY'  ";
  SynthVicar sv;
  sv.extra = t.str();
  sv.write("test_out/synth_rpc.img");
  VicarLiteFile f("test_out/synth_rpc.img");
  BOOST_CHECK(f.has_rpc());
  Rpc r = f.rpc();
  BOOST_CHECK(r.rpc_type == Rpc::RPC_B);
  BOOST_CHECK_EQUAL(r.naif_code(), 499);
  BOOST_CHECK_CLOSE(r.line_offset, rpc.line_offset, 1e-10);
  BOOST_CHECK_CLOSE(r.sample_offset, rpc.sample_offset, 1e-10);
  BOOST_CHECK_CLOSE(r.latitude_offset, rpc.latitude_offset, 1e-10);
  BOOST_CHECK_CLOSE(r.longitude_offset, rpc.longitude_offset, 1e-10);
  BOOST_CHECK_CLOSE(r.height_offset, rpc.height_offset, 1e-10);
  BOOST_CHECK_CLOSE(r.line_scale, rpc.line_scale, 1e-10);
  BOOST_CHECK_CLOSE(r.sample_scale, rpc.sample_scale, 1e-10);
  BOOST_CHECK_CLOSE(r.latitude_scale, rpc.latitude_scale, 1e-10);
  BOOST_CHECK_CLOSE(r.longitude_scale, rpc.longitude_scale, 1e-10);
  BOOST_CHECK_CLOSE(r.height_scale, rpc.height_scale, 1e-10);
  for(std::size_t i = 0; i < 20; ++i) {
    BOOST_CHECK_CLOSE(r.line_numerator[i], rpc.line_numerator[i], 1e-10);
    BOOST_CHECK_CLOSE(r.line_denominator[i], rpc.line_denominator[i], 1e-10);
    BOOST_CHECK_CLOSE(r.sample_numerator[i], rpc.sample_numerator[i], 1e-10);
    BOOST_CHECK_CLOSE(r.sample_denominator[i], rpc.sample_denominator[i],
                      1e-10);
  }
  // So same image coordinates. (Given as numbers: r is a Mars RPC, and
  // an earth Geodetic point is converted to its coordinates, which
  // raises.)
  BOOST_CHECK(ic_dist(rpc.image_coordinate(35.8399968, 45.0770183, 1017),
                      r.image_coordinate(35.8399968, 45.0770183, 1017)) < 1e-6);
  // Raster image picks up the rpc, and prints it.
  VicarLiteRasterImage img("test_out/synth_rpc.img");
  BOOST_CHECK(img.has_rpc());
  std::ostringstream os;
  os << img;
  BOOST_CHECK(os.str().contains("RPC:           \n"));
  // RPC00A is also accepted
  std::string tt = t.str();
  tt.replace(tt.find("RPC00B"), 6, "RPC00A");
  sv.extra = tt;
  sv.write("test_out/synth_rpc.img");
  VicarLiteFile fa("test_out/synth_rpc.img");
  BOOST_CHECK(fa.rpc().rpc_type == Rpc::RPC_A);
  // But not anything else
  tt.replace(tt.find("RPC00A"), 6, "RPC00Z");
  sv.extra = tt;
  sv.write("test_out/synth_rpc.img");
  VicarLiteFile fz("test_out/synth_rpc.img");
  BOOST_CHECK_THROW(fz.rpc(), MetadataMissing);
}

BOOST_FIXTURE_TEST_CASE(synthetic_rsm_and_glas, RsmFixture)
{
  // RSM and GLAS/GFM are stored as detached files in the same directory.
  if(!have_serialize_supported())
    return;
  make_test_out();
  serialize_write("test_out/synth_rsm.xml", rsm);
  // Fixture's igc has an image the size of the full scene, too big to
  // write out; use one with a small image.
  std::shared_ptr<ImageGroundConnection> small_igc =
      std::make_shared<RpcImageGroundConnection>(
          rpc, std::make_shared<SimpleDem>(),
          std::make_shared<MemoryRasterImage>(10, 10, 0));
  serialize_write("test_out/synth_igc.xml", small_igc);
  Geodetic g(35.8399968, 45.0770183, 1017);
  SynthVicar sv;
  sv.extra = geotiff_extra("RSM_XML_FILE='synth_rsm.xml'  "
                           "GLAS_GFM_XML_FILE='synth_igc.xml'");
  sv.write("test_out/synth_rsm.img");
  VicarLiteFile f("test_out/synth_rsm.img");
  BOOST_CHECK(f.has_rsm());
  BOOST_CHECK(f.has_igc_glas_gfm());
  BOOST_CHECK(!f.has_rpc());
  std::shared_ptr<Rsm> rsm2 = f.rsm();
  BOOST_CHECK(ic_dist(rsm_ic(*rsm2, g), rsm_ic(*rsm, g)) < 1e-6);
  std::shared_ptr<ImageGroundConnection> igc2 = f.igc_glas_gfm();
  BOOST_CHECK(ic_dist(igc2->image_coordinate(g), igc->image_coordinate(g)) <
              1e-6);
  VicarLiteRasterImage img("test_out/synth_rsm.img");
  BOOST_CHECK(img.has_rsm());
  BOOST_CHECK(img.has_igc_glas_gfm());
  BOOST_CHECK(ic_dist(rsm_ic(*img.rsm(), g), rsm_ic(*rsm, g)) < 1e-6);
  BOOST_CHECK(ic_dist(img.igc_glas_gfm()->image_coordinate(g),
                      igc->image_coordinate(g)) < 1e-6);
  std::ostringstream os;
  os << img;
  BOOST_CHECK(os.str().contains("RSM:           \n"));
  BOOST_CHECK(os.str().contains("GLAS/GFM:      \n"));
  // Missing detached file
  sv.extra = geotiff_extra("RSM_XML_FILE='no_such_file.xml'");
  sv.write("test_out/synth_rsm.img");
  VicarLiteFile f2("test_out/synth_rsm.img");
  BOOST_CHECK_THROW(f2.rsm(), std::exception);
  BOOST_CHECK(!f2.has_igc_glas_gfm());
}

BOOST_AUTO_TEST_CASE(synthetic_serialization)
{
  // Round trip of files made by us, with non-default access and
  // area flag.
  if(!have_serialize_supported())
    return;
  make_test_out();
  SynthVicar sv;
  sv.fmt = "FULL";
  sv.nb = 2;
  sv.write("test_out/synth_ser.img");
  std::shared_ptr<VicarLiteFile> f(
      new VicarLiteFile("test_out/synth_ser.img", VicarLiteFile::UPDATE, true));
  std::shared_ptr<VicarLiteFile> fr =
      serialize_read_string<VicarLiteFile>(serialize_write_string(f));
  BOOST_CHECK(fr->access() == VicarLiteFile::UPDATE);
  BOOST_CHECK(fr->force_area_pixel());
  // A copy through a string holds the absolute path (ArchivePath).
  BOOST_CHECK_EQUAL(
      fr->file_name(),
      (std::filesystem::current_path() / "test_out/synth_ser.img").string());
  BOOST_CHECK_EQUAL(fr->read_int(1, 2, 3), synth_value("FULL", 1, 2, 3));
  std::shared_ptr<VicarLiteRasterImage> r(new VicarLiteRasterImage(
      "test_out/synth_ser.img", 2, VicarLiteFile::READ, 2, 3));
  std::shared_ptr<VicarLiteRasterImage> rr =
      serialize_read_string<VicarLiteRasterImage>(serialize_write_string(r));
  BOOST_CHECK_EQUAL(rr->band_id(), 2);
  BOOST_CHECK_EQUAL(rr->number_tile_line(), 2);
  BOOST_CHECK_EQUAL(rr->number_tile_sample(), 3);
  BOOST_CHECK_EQUAL((*rr)(2, 3), synth_value("FULL", 1, 2, 3));
}

BOOST_AUTO_TEST_CASE(read_outside)
{
  // Bug hunt finding 45: a block read wasn't checked against the file's
  // size (it read the memory map past the image).
  VicarLiteRasterImage img(fname);
  int nl = img.number_line(), ns = img.number_sample();
  BOOST_CHECK_NO_THROW(img.read_double(nl - 1, ns - 1, 1, 1));
  BOOST_CHECK_THROW(img.read_double(nl, 0, 1, 1), Exception);
  BOOST_CHECK_THROW(img.read_double(0, ns, 1, 1), Exception);
  BOOST_CHECK_THROW(img.read_double(-1, 0, 1, 1), Exception);
  BOOST_CHECK_THROW(img.read_double(0, 0, nl + 1, 1), Exception);
  std::array<int, 4> buf{};
  BOOST_CHECK_THROW(img.file().read_int(0, nl - 1, 0, 1, 2, 2, buf.data()),
                    Exception);
  BOOST_CHECK_THROW(img.file().read_int(1, 0, 0, 1, 1, 1, buf.data()),
                    Exception);
}

BOOST_AUTO_TEST_SUITE_END()
