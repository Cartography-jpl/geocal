#include "unit_test_support.h"
#include <memory>
#include "raster_image.h"
#include "raster_image_variable.h"
#include "memory_raster_image.h"
#include "memory_raster_image_float.h"
#include "constant_raster_image.h"
#include "sub_raster_image.h"
#include "gdal_raster_image.h"
#include "vicar_lite_file.h"
#include "geodetic.h"
#include "simple_dem.h"
#include "ecr.h"
#include "geocal_exception.h"

using namespace GeoCal;
using namespace blitz;

namespace {
// Image with a nontrivial tile size, and values we know in closed form
// (value = 10 * line + sample).
class TiledImage : public RasterImageVariable {
public:
  TiledImage(int Nline, int Nsamp, int Ntl, int Nts)
    : RasterImageVariable(Nline, Nsamp, Ntl, Nts)
  {
  }
  int unchecked_read(int L, int S) const override
  {
    return 10 * L + S + offset;
  }
  double unchecked_read_double(int L, int S) const override
  {
    return 10 * L + S + offset;
  }
  void read_into(int Ls, int Ss, const RasterView& Res) const override
  {
    for(int i = 0; i < static_cast<int>(Res.extent(0)); ++i)
      for(int j = 0; j < static_cast<int>(Res.extent(1)); ++j)
        Res[i, j] = unchecked_read(Ls + i, Ss + j);
  }
  void unchecked_write(int, int, int) override { ++nwrite; }
  void unchecked_write(int, int, double) override { ++nwrite; }
  void print(std::ostream& Os) const override { Os << "TiledImage"; }
  int offset = 0;
  int nwrite = 0;
};

// Image that reports it needs double, so copy goes through read_double.
class DoubleImage : public MemoryRasterImage {
public:
  DoubleImage(int Nl, int Ns) : MemoryRasterImage(Nl, Ns) {}
  bool copy_needs_double() const override { return true; }
};
}

BOOST_FIXTURE_TEST_SUITE(raster_image, GlobalFixture)

BOOST_AUTO_TEST_CASE(tile_iterator)
{
  TiledImage im(7, 10, 3, 4);
  RasterImageTileIterator ti(im);
  // Tiles 3 x 4 over 7 x 10: 3 tile rows x 3 tile columns
  int ntile = 0;
  int npix = 0;
  for(; !ti.end(); ++ti) {
    BOOST_CHECK(ti.number_line() >= 1 && ti.number_line() <= 3);
    BOOST_CHECK(ti.number_sample() >= 1 && ti.number_sample() <= 4);
    BOOST_CHECK(ti.iend() <= 7 && ti.jend() <= 10);
    npix += ti.number_line() * ti.number_sample();
    ++ntile;
  }
  BOOST_CHECK_EQUAL(ntile, 9);
  BOOST_CHECK_EQUAL(npix, 70);
  // Incrementing past the end stays at end
  ++ti;
  BOOST_CHECK(ti.end());
  std::ostringstream os;
  os << ti;
  BOOST_CHECK(os.str().contains("RasterImageTileIterator"));
  // Explicit tile size, bigger than image
  RasterImageTileIterator ti2(im, 100, 100);
  BOOST_CHECK_EQUAL(ti2.number_line(), 7);
  BOOST_CHECK_EQUAL(ti2.number_sample(), 10);
  ++ti2;
  BOOST_CHECK(ti2.end());
  // Explicit small tile
  RasterImageTileIterator ti3(im, 2, 5);
  int n3 = 0;
  for(; !ti3.end(); ++ti3)
    ++n3;
  BOOST_CHECK_EQUAL(n3, 8);
  BOOST_CHECK_THROW(RasterImageTileIterator(im, 0, 5), Exception);
  BOOST_CHECK_THROW(RasterImageTileIterator(im, 5, 0), Exception);
  // read by tile iterator
  RasterImageTileIterator ti4(im, 2, 5);
  ++ti4;
  Array<int, 2> d = im.read(ti4);
  BOOST_CHECK_EQUAL(d.rows(), 2);
  BOOST_CHECK_EQUAL(d.cols(), 5);
  BOOST_CHECK_EQUAL(d(1, 2), 10 * 1 + 7);
}

BOOST_AUTO_TEST_CASE(raster_foreach)
{
  TiledImage im(7, 10, 3, 4);
  int n = 0;
  long sum = 0;
  RASTER_FOREACH(im, i, j)
  {
    ++n;
    sum += im.read(i, j);
  }
  BOOST_CHECK_EQUAL(n, 70);
  long expect = 0;
  for(int i = 0; i < 7; ++i)
    for(int j = 0; j < 10; ++j)
      expect += 10 * i + j;
  BOOST_CHECK_EQUAL(sum, expect);
}

BOOST_AUTO_TEST_CASE(interpolate)
{
  TiledImage im(7, 10, 3, 4);
  // Data is linear in line and sample, so bilinear interpolation is exact.
  BOOST_CHECK_CLOSE(im.interpolate(2.25, 3.5), 10 * 2.25 + 3.5, 1e-8);
  BOOST_CHECK_CLOSE(im.interpolate(ImageCoordinate(2.25, 3.5)), 10 * 2.25 + 3.5,
                    1e-8);
  BOOST_CHECK_CLOSE(im.unchecked_interpolate(2.25, 3.5), 10 * 2.25 + 3.5, 1e-8);
  // Out of range
  BOOST_CHECK_THROW(im.interpolate(-0.1, 3.0), Exception);
  BOOST_CHECK_THROW(im.interpolate(2.0, 10.0), Exception);
  // derivative: d/dline = 10, d/dsample = 1
  std::array<double, 2> d = im.interpolate_derivative(2.25, 3.5);
  BOOST_CHECK_CLOSE(d[0], 10.0, 1e-8);
  BOOST_CHECK_CLOSE(d[1], 1.0, 1e-8);
  BOOST_CHECK_THROW(im.interpolate_derivative(-1.0, 3.0), Exception);
  // Block interpolation, including a padded border. Pad value 5.
  Array<double, 2> b = im.interpolate(-1.5, 8.5, 3, 3, 5.0);
  BOOST_CHECK_EQUAL(b.rows(), 3);
  BOOST_CHECK_EQUAL(b.cols(), 3);
  // b(2,0) at line 0.5, sample 8.5: all four neighbors are in the image
  BOOST_CHECK_CLOSE(b(2, 0), 10 * 0.5 + 8.5, 1e-8);
  // b(0,0) at line -1.5: all four neighbors are padding
  BOOST_CHECK_CLOSE(b(0, 0), 5.0, 1e-8);
  // b(0,1) at sample 9.5, line -1.5: all padding
  BOOST_CHECK_CLOSE(b(0, 1), 5.0, 1e-8);
  // b(2,1) at sample 9.5: half image (sample 9) half padding (sample 10)
  BOOST_CHECK_CLOSE(b(2, 1), 0.5 * (10 * 0.5 + 9) + 0.5 * 5.0, 1e-8);
}

BOOST_AUTO_TEST_CASE(read_with_pad)
{
  TiledImage im(7, 10, 3, 4);
  Array<int, 2> r = im.read_with_pad(-2, -1, 4, 4, -99);
  for(int i = 0; i < 4; ++i)
    for(int j = 0; j < 4; ++j) {
      int l = i - 2;
      int s = j - 1;
      if(l < 0 || s < 0)
        BOOST_CHECK_EQUAL(r(i, j), -99);
      else
        BOOST_CHECK_EQUAL(r(i, j), 10 * l + s);
    }
  // Run off the far end
  r.reference(im.read_with_pad(5, 8, 4, 4, -99));
  for(int i = 0; i < 4; ++i)
    for(int j = 0; j < 4; ++j) {
      int l = i + 5;
      int s = j + 8;
      if(l >= 7 || s >= 10)
        BOOST_CHECK_EQUAL(r(i, j), -99);
      else
        BOOST_CHECK_EQUAL(r(i, j), 10 * l + s);
    }
  // Entirely outside
  r.reference(im.read_with_pad(20, 20, 2, 2, 7));
  BOOST_CHECK_EQUAL(sum(r), 28);
  r.reference(im.read_with_pad(-10, 0, 2, 2, 7));
  BOOST_CHECK_EQUAL(sum(r), 28);
  BOOST_CHECK_THROW(im.read_with_pad(0, 0, 0, 2), Exception);
  BOOST_CHECK_THROW(im.read_with_pad(0, 0, 2, 0), Exception);
  // Double version
  Array<double, 2> rd = im.read_double_with_pad(-2, -1, 4, 4, -99.5);
  BOOST_CHECK_CLOSE(rd(0, 0), -99.5, 1e-8);
  BOOST_CHECK_CLOSE(rd(3, 3), 10 * 1 + 2, 1e-8);
  rd.reference(im.read_double_with_pad(5, 8, 4, 4, -99.5));
  BOOST_CHECK_CLOSE(rd(0, 0), 10 * 5 + 8, 1e-8);
  BOOST_CHECK_CLOSE(rd(3, 3), -99.5, 1e-8);
  rd.reference(im.read_double_with_pad(20, 20, 2, 2, 7.5));
  BOOST_CHECK_CLOSE(sum(rd), 30.0, 1e-8);
  rd.reference(im.read_double_with_pad(0, -20, 2, 2, 7.5));
  BOOST_CHECK_CLOSE(sum(rd), 30.0, 1e-8);
  BOOST_CHECK_THROW(im.read_double_with_pad(0, 0, 0, 2), Exception);
  BOOST_CHECK_THROW(im.read_double_with_pad(0, 0, 2, 0), Exception);
}

BOOST_AUTO_TEST_CASE(read_write_arrays)
{
  MemoryRasterImage im(4, 6);
  Array<int, 2> a(3, 2);
  for(int i = 0; i < 3; ++i)
    for(int j = 0; j < 2; ++j)
      a(i, j) = 100 + 7 * i + j;
  im.write(1, 3, a);
  for(int i = 0; i < 3; ++i)
    for(int j = 0; j < 2; ++j)
      BOOST_CHECK_EQUAL(im(1 + i, 3 + j), a(i, j));
  // Non contiguous (transposed) array, written values must match logically.
  Array<int, 2> at(a.transpose(secondDim, firstDim));
  Array<int, 2> b(2, 3);
  for(int i = 0; i < 2; ++i)
    for(int j = 0; j < 3; ++j)
      b(i, j) = 200 + 11 * i + j;
  Array<int, 2> bt(b.transpose(secondDim, firstDim)); // 3 x 2 view
  im.write(0, 0, bt);
  for(int i = 0; i < 3; ++i)
    for(int j = 0; j < 2; ++j)
      BOOST_CHECK_EQUAL(im(i, j), b(j, i));
  // Double arrays
  Array<double, 2> ad(2, 2);
  ad = 3.0, 4.0, 5.0, 6.0;
  im.write(2, 0, ad);
  BOOST_CHECK_EQUAL(im(2, 0), 3);
  BOOST_CHECK_EQUAL(im(3, 1), 6);
  Array<double, 2> adt(ad.transpose(secondDim, firstDim));
  im.write(0, 4, adt);
  BOOST_CHECK_EQUAL(im(0, 5), 5);
  BOOST_CHECK_EQUAL(im(1, 4), 4);
  // Double scalar write
  im.write(0, 0, 9.0);
  BOOST_CHECK_EQUAL(im(0, 0), 9);
  // Range checks
  BOOST_CHECK_THROW(im.read(5, 0), Exception);
  BOOST_CHECK_THROW(im.write(-1, 0, 1), Exception);
  BOOST_CHECK_THROW(im.write(0, 7, 1.0), Exception);
}

BOOST_AUTO_TEST_CASE(read_double_default)
{
  TiledImage im(7, 10, 3, 4);
  Array<double, 2> d = im.read_double(1, 2, 3, 4);
  for(int i = 0; i < 3; ++i)
    for(int j = 0; j < 4; ++j)
      BOOST_CHECK_CLOSE(d(i, j), 10 * (1 + i) + 2 + j, 1e-8);
  blitz::Array<int, 2> ma = im.read(1, 2, 3, 4);
  BOOST_CHECK_EQUAL(ma(2, 3), 10 * 3 + 5);
  // The default ptr write goes through write(), which is range checked.
  std::vector<int> v(4, 3);
  im.write_ptr(0, 0, 2, 2, &v[0]);
  BOOST_CHECK_EQUAL(im.nwrite, 4);
  std::vector<double> vd(4, 3.0);
  im.write_ptr(0, 0, 2, 2, &vd[0]);
  BOOST_CHECK_EQUAL(im.nwrite, 8);
}

BOOST_AUTO_TEST_CASE(no_metadata)
{
  TiledImage im(7, 10, 3, 4);
  BOOST_CHECK(!im.has_map_info());
  BOOST_CHECK(!im.has_rpc());
  BOOST_CHECK(!im.has_rsm());
  BOOST_CHECK(!im.overview(5));
  BOOST_CHECK(!im.copy_needs_double());
  BOOST_CHECK_THROW(im.map_info(), Exception);
  BOOST_CHECK_THROW(im.rpc(), Exception);
  BOOST_CHECK_THROW(im.rpc_ptr(), Exception);
  BOOST_CHECK_THROW(im.rsm(), Exception);
  BOOST_CHECK_THROW(im.ground_coordinate(ImageCoordinate(1, 1)), Exception);
  std::ostringstream os;
  os << im;
  BOOST_CHECK_EQUAL(os.str(), "TiledImage");
}

BOOST_AUTO_TEST_CASE(map_info_functions)
{
  MapInfo mi(std::shared_ptr<CoordinateConverter>(new GeodeticConverter), 50,
             60, 52.5, 57.5, 10, 5);
  MemoryRasterImage im(mi);
  BOOST_CHECK(im.has_map_info());
  // pixel is 0.25 degree in sample, 0.5 degree in line. The center of
  // pixel (0,0) is half a pixel in from the upper left corner (MapInfo
  // documents this convention).
  std::shared_ptr<GroundCoordinate> gc =
      im.ground_coordinate(ImageCoordinate(1.5, 3.5));
  Geodetic g(*gc);
  BOOST_CHECK_CLOSE(g.longitude(), 51.0, 1e-8);
  BOOST_CHECK_CLOSE(g.latitude(), 59.0, 1e-8);
  // With a height
  SimpleDem dem(100.0);
  std::shared_ptr<GroundCoordinate> gc2 =
      im.ground_coordinate(ImageCoordinate(1.5, 3.5), dem);
  BOOST_CHECK_CLOSE(Geodetic(*gc2).height_reference_surface(), 100.0, 1e-8);
  std::shared_ptr<GroundCoordinate> gc2b = im.ground_coordinate(1.5, 3.5, dem);
  BOOST_CHECK(distance(*gc2, *gc2b) < 1e-6);
  // double line, sample versions
  std::shared_ptr<GroundCoordinate> gc3 = im.ground_coordinate(1.5, 3.5);
  BOOST_CHECK(distance(*gc3, *gc) < 1e-6);
  // Round trip
  ImageCoordinate ic = im.coordinate(*gc);
  BOOST_CHECK_CLOSE(ic.line, 1.5, 1e-8);
  BOOST_CHECK_CLOSE(ic.sample, 3.5, 1e-8);
  // Resolutions. Pixel size is 0.5 deg of latitude = about 55.6 km
  double lres = im.grid_center_line_resolution();
  double sres = im.grid_center_sample_resolution();
  BOOST_CHECK(lres > 55000 && lres < 56500);
  // 0.25 degree of longitude at latitude ~58: about 0.25 * 111.3 * cos(58)
  BOOST_CHECK(sres > 14000 && sres < 16500);
  // center pixel is (2, 5)
  BOOST_CHECK_CLOSE(lres,
                    distance(*im.ground_coordinate(ImageCoordinate(2, 5)),
                             *im.ground_coordinate(ImageCoordinate(3, 5))),
                    1e-8);
  BOOST_CHECK_CLOSE(sres,
                    distance(*im.ground_coordinate(ImageCoordinate(2, 5)),
                             *im.ground_coordinate(ImageCoordinate(2, 6))),
                    1e-8);
  // Vectorized coordinate
  Array<double, 1> lat(2), lon(2);
  lat = 59.0, 58.0;
  lon = 51.0, 52.0;
  Array<double, 2> c = im.coordinate(lat, lon);
  BOOST_CHECK_CLOSE(c(0, 0), 1.5, 1e-8);
  BOOST_CHECK_CLOSE(c(0, 1), 3.5, 1e-8);
  BOOST_CHECK_CLOSE(c(1, 0), 3.5, 1e-8);
  BOOST_CHECK_CLOSE(c(1, 1), 7.5, 1e-8);
  Array<double, 1> lat3(3);
  lat3 = 1, 2, 3;
  BOOST_CHECK_THROW(im.coordinate(lat3, lon), Exception);
  // change_to_geodetic360 doesn't change the grid in this case
  im.change_to_geodetic360();
  im.change_to_geodetic();
}

BOOST_AUTO_TEST_CASE(copy_functions)
{
  MemoryRasterImage in(5, 7);
  for(int i = 0; i < 5; ++i)
    for(int j = 0; j < 7; ++j)
      in.write(i, j, i * 7 + j + 1);
  MemoryRasterImage out(5, 7);
  // small tiles so we exercise the tile loops with partial tiles
  copy(in, out, false, 2, 3);
  for(int i = 0; i < 5; ++i)
    for(int j = 0; j < 7; ++j)
      BOOST_CHECK_EQUAL(out(i, j), in(i, j));
  // Via double
  DoubleImage din(5, 7);
  copy(in, din);
  MemoryRasterImage out2(5, 7);
  copy(din, out2);
  for(int i = 0; i < 5; ++i)
    for(int j = 0; j < 7; ++j)
      BOOST_CHECK_EQUAL(out2(i, j), in(i, j));
  // Size mismatch
  MemoryRasterImage bad(4, 7);
  BOOST_CHECK_THROW(copy(in, bad), Exception);
  BOOST_CHECK_THROW(copy_no_fill(in, bad), Exception);
  BOOST_CHECK_THROW(copy_only_to_fill(in, bad), Exception);

  // copy_no_fill: skip values equal to fill (here 0)
  MemoryRasterImage src(5, 7, 0);
  src.write(1, 1, 50);
  src.write(4, 6, 60);
  MemoryRasterImage dest(5, 7, 9);
  copy_no_fill(src, dest, 0);
  for(int i = 0; i < 5; ++i)
    for(int j = 0; j < 7; ++j) {
      int expect = 9;
      if(i == 1 && j == 1)
        expect = 50;
      if(i == 4 && j == 6)
        expect = 60;
      BOOST_CHECK_EQUAL(dest(i, j), expect);
    }
  // double path, with diagnostics (goes to cerr)
  DoubleImage dsrc(5, 7);
  fill_image(dsrc, 0);
  dsrc.write(2, 2, 70);
  MemoryRasterImage dest2(5, 7, 9);
  copy_no_fill(dsrc, dest2, 0, true);
  BOOST_CHECK_EQUAL(dest2(2, 2), 70);
  BOOST_CHECK_EQUAL(dest2(0, 0), 9);

  // copy_only_to_fill: only write where the destination equals the fill
  MemoryRasterImage mosaic(5, 7, 0);
  mosaic.write(0, 0, 11);
  MemoryRasterImage layer(5, 7, 3);
  copy_only_to_fill(layer, mosaic, 0);
  BOOST_CHECK_EQUAL(mosaic(0, 0), 11);
  BOOST_CHECK_EQUAL(mosaic(0, 1), 3);
  BOOST_CHECK_EQUAL(mosaic(4, 6), 3);
  DoubleImage dlayer(5, 7);
  fill_image(dlayer, 0);
  dlayer.write(1, 1, 8);
  MemoryRasterImage mosaic2(5, 7, 0);
  mosaic2.write(1, 2, 12);
  copy_only_to_fill(dlayer, mosaic2, 0, true);
  BOOST_CHECK_EQUAL(mosaic2(1, 1), 8);
  BOOST_CHECK_EQUAL(mosaic2(1, 2), 12);

  // fill_image
  MemoryRasterImage f(5, 7, 1);
  fill_image(f, 42);
  for(int i = 0; i < 5; ++i)
    for(int j = 0; j < 7; ++j)
      BOOST_CHECK_EQUAL(f(i, j), 42);
  fill_image(f, 3, false, 2, 3);
  BOOST_CHECK_EQUAL(f(4, 6), 3);
  BOOST_CHECK_EQUAL(f(0, 0), 3);
}

BOOST_AUTO_TEST_CASE(array_raster_image)
{
  ArrayRasterImage a;
  BOOST_CHECK_EQUAL(a.size(), 0);
  std::shared_ptr<RasterImage> i1(new MemoryRasterImage(2, 2, 1));
  std::shared_ptr<RasterImage> i2(new MemoryRasterImage(3, 3, 2));
  a.push_back(i1);
  a.push_back(i2);
  BOOST_CHECK_EQUAL(a.size(), 2);
  BOOST_CHECK_EQUAL(a(1)->number_line(), 3);
  const ArrayRasterImage& ca = a;
  BOOST_CHECK_EQUAL(ca(0)->number_line(), 2);
  a(0) = i2;
  BOOST_CHECK_EQUAL(a(0)->number_line(), 3);
  BOOST_CHECK_THROW(a(2), Exception);
  BOOST_CHECK_THROW(ca(-1), Exception);
  std::ostringstream os;
  os << a;
  BOOST_CHECK_EQUAL(os.str(), "ArrayRasterImage of 2 images");
}

BOOST_AUTO_TEST_CASE(tile_iterator_keeps_image)
{
  // Phase 10 finding 2: the iterator held only a reference, so it read a
  // freed image once the last shared_ptr to it was gone.
  std::weak_ptr<MemoryRasterImage> w;
  std::unique_ptr<RasterImageTileIterator> it;
  {
    auto img = std::make_shared<MemoryRasterImage>(20, 30);
    w = img;
    it = std::make_unique<RasterImageTileIterator>(*img);
  }
  BOOST_CHECK(!w.expired());
  BOOST_CHECK(!it->end());
  BOOST_CHECK_EQUAL(it->number_line(), 20);
  BOOST_CHECK_EQUAL(it->number_sample(), 30);
  ++*it;
  BOOST_CHECK(it->end());
  it.reset();
  BOOST_CHECK(w.expired());
  // An image not owned by a shared_ptr still works
  MemoryRasterImage m(20, 30);
  RasterImageTileIterator it2(m);
  BOOST_CHECK(!it2.end());
}

// read_into a strided view (every other column of a bigger buffer, a few
// rows down) gives what read gives, for the different kinds of
// implementation: blitz assignment (memory, constant), element loops
// (float, the test TiledImage), forwarding (SubRasterImage), and a C
// library through a temporary (VICAR, GDAL). Phase 7a.3.
BOOST_AUTO_TEST_CASE(read_into_strided)
{
  auto mem = std::make_shared<MemoryRasterImage>(12, 15);
  for(int i = 0; i < 12; ++i)
    for(int j = 0; j < 15; ++j)
      mem->write(i, j, 13 * i + j);
  MemoryRasterImageFloat flt(12, 15);
  for(int i = 0; i < 12; ++i)
    for(int j = 0; j < 15; ++j)
      flt.data()(i, j) = 13.0 * i + j + 0.25;
  GdalRasterImage::save("test_out/read_into.tif", "GTiff", *mem, GDT_Int16);
  GdalRasterImage gd("test_out/read_into.tif");
  VicarLiteRasterImage vl(test_data_dir() + "vicar.img");
  std::vector<std::pair<std::string, const RasterImage*>> imgs;
  ConstantRasterImage cst(12, 15, 7);
  SubRasterImage sub(mem, 2, 3, 9, 10);
  TiledImage tiled(12, 15, 4, 5);
  imgs.emplace_back("memory", mem.get());
  imgs.emplace_back("float", &flt);
  imgs.emplace_back("constant", &cst);
  imgs.emplace_back("sub", &sub);
  imgs.emplace_back("tiled", &tiled);
  imgs.emplace_back("gdal", &gd);
  imgs.emplace_back("vicar_lite", &vl);
  for(auto& [name, img] : imgs) {
    BOOST_TEST_CONTEXT(name)
    {
      const int nl = 4, ns = 5, l0 = 1, s0 = 2;
      Array<int, 2> expect = img->read(l0, s0, nl, ns);
      Array<int, 2> big(nl + 3, 2 * ns);
      big = -1;
      Array<int, 2> view = big(Range(2, nl + 1), Range(0, 2 * ns - 1, 2));
      img->read_into(l0, s0, to_mdspan(view));
      BOOST_CHECK(all(view == expect));
      // The other columns and rows are untouched.
      BOOST_CHECK(all(big(Range(2, nl + 1), Range(1, 2 * ns - 1, 2)) == -1));
      BOOST_CHECK(all(big(Range(0, 1), Range::all()) == -1));
      // A transposed view (column major) as well.
      Array<int, 2> tbuf(ns, nl);
      Array<int, 2> tview = tbuf.transpose(secondDim, firstDim);
      img->read_into(l0, s0, to_mdspan(tview));
      BOOST_CHECK(all(tview == expect));
      // An empty region reads nothing.
      Array<int, 2> empty(0, 3);
      img->read_into(l0, s0, to_mdspan(empty));
      // read_with_pad reads straight into the middle of its result.
      Array<int, 2> pad = img->read_with_pad(-2, -1, nl + 2, ns + 1, -5);
      BOOST_CHECK(
          all(pad(Range(2, nl + 1), Range(1, ns)) == img->read(0, 0, nl, ns)));
      BOOST_CHECK(all(pad(Range(0, 1), Range::all()) == -5));
    }
  }
  // A negative size is an error, before any mdspan is made.
  std::vector<int> buf(10);
  BOOST_CHECK_THROW(mem->read_ptr(0, 0, -1, 2, buf.data()), Exception);
  BOOST_CHECK_THROW(mem->write_ptr(0, 0, 2, -3, buf.data()), Exception);
  // Outside the image is an error.
  Array<int, 2> r(3, 3);
  BOOST_CHECK_THROW(mem->read_into(10, 0, to_mdspan(r)), Exception);
}

// write_from with strided data and reversed blitz arrays (negative
// strides, which mdspan can't view: write copies them), for the default
// (pixel by pixel) and a GDAL file (through a temporary).
BOOST_AUTO_TEST_CASE(write_from_strided)
{
  Array<int, 2> src(6, 8);
  for(int i = 0; i < 6; ++i)
    for(int j = 0; j < 8; ++j)
      src(i, j) = 10 * i + j;
  Array<int, 2> every_other = src(Range(0, 5, 2), Range(1, 7, 2)); // 3 x 4
  Array<int, 2> reversed = src(Range(5, 0, -1), Range::all());
  Array<double, 2> srcd(cast<double>(every_other));
  MemoryRasterImage mem(10, 10);
  GdalRasterImage::save("test_out/write_from.tif", "GTiff", mem, GDT_Int16);
  GdalRasterImage gd("test_out/write_from.tif", 1, 4, true);
  for(RasterImage* img : std::vector<RasterImage*>{&mem, &gd}) {
    img->write(1, 2, every_other);
    BOOST_CHECK(all(img->read(1, 2, 3, 4) == every_other));
    img->write(2, 1, reversed);
    BOOST_CHECK(all(img->read(2, 1, 6, 8) == reversed));
    img->write(0, 0, srcd);
    BOOST_CHECK(all(img->read(0, 0, 3, 4) == every_other));
  }
}

BOOST_AUTO_TEST_SUITE_END()
