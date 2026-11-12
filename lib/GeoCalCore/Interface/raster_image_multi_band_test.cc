#include "unit_test_support.h"
#include "raster_image_multi_band.h"
#include "raster_image_multi_band_variable.h"
#include "memory_raster_image.h"

using namespace GeoCal;
using namespace blitz;

namespace {
// Image that has an "overview", with a size we choose.
class OvImage : public MemoryRasterImage {
public:
  OvImage(int Nl, int Ns, int Ov_nl, int Ov_ns, bool Has_ov = true)
    : MemoryRasterImage(Nl, Ns), has_ov(Has_ov)
  {
    ov.reset(new MemoryRasterImage(Ov_nl, Ov_ns));
  }
  boost::shared_ptr<RasterImage> overview(int) const override
  {
    if(has_ov)
      return ov;
    return boost::shared_ptr<RasterImage>();
  }
  bool has_ov;
  boost::shared_ptr<RasterImage> ov;
};

// Multiband that wants to be copied as double.
class DoubleMb : public RasterImageMultiBandVariable {
public:
  explicit DoubleMb(const std::vector<boost::shared_ptr<RasterImage>>& V)
    : RasterImageMultiBandVariable(V)
  {
  }
  bool copy_needs_double() const override { return true; }
};

boost::shared_ptr<RasterImageMultiBandVariable> make_mb(int Nband, int Nl,
                                                        int Ns)
{
  boost::shared_ptr<RasterImageMultiBandVariable> res =
      boost::make_shared<RasterImageMultiBandVariable>();
  for(int b = 0; b < Nband; ++b) {
    boost::shared_ptr<MemoryRasterImage> im =
        boost::make_shared<MemoryRasterImage>(Nl, Ns);
    for(int i = 0; i < Nl; ++i)
      for(int j = 0; j < Ns; ++j)
        im->write(i, j, 1000 * b + 10 * i + j);
    res->add_raster_image(im);
  }
  return res;
}
}

BOOST_FIXTURE_TEST_SUITE(raster_image_multi_band, GlobalFixture)

BOOST_AUTO_TEST_CASE(read)
{
  auto mb = make_mb(3, 4, 5);
  BOOST_CHECK_EQUAL(mb->number_band(), 3);
  BOOST_CHECK(!mb->copy_needs_double());
  Array<int, 3> d = mb->read(1, 2, 2, 3);
  BOOST_CHECK_EQUAL(d.rows(), 3);
  BOOST_CHECK_EQUAL(d.cols(), 2);
  BOOST_CHECK_EQUAL(d.depth(), 3);
  for(int b = 0; b < 3; ++b)
    for(int i = 0; i < 2; ++i)
      for(int j = 0; j < 3; ++j)
        BOOST_CHECK_EQUAL(d(b, i, j), 1000 * b + 10 * (1 + i) + 2 + j);
  Array<double, 3> dd = mb->read_double(1, 2, 2, 3);
  for(int b = 0; b < 3; ++b)
    for(int i = 0; i < 2; ++i)
      for(int j = 0; j < 3; ++j)
        BOOST_CHECK_CLOSE(dd(b, i, j), 1000 * b + 10 * (1 + i) + 2 + j, 1e-8);
  BOOST_CHECK_THROW(mb->read(3, 0, 2, 2), Exception);
  BOOST_CHECK_THROW(mb->raster_image(3), Exception);
  BOOST_CHECK_THROW(mb->raster_image(-1), Exception);
  BOOST_CHECK_THROW(mb->raster_image_ptr(3), Exception);
  const RasterImageMultiBand& cmb = *mb;
  BOOST_CHECK_EQUAL(cmb.raster_image(2).number_line(), 4);
  BOOST_CHECK_THROW(cmb.raster_image(3), Exception);
  std::ostringstream os;
  os << *mb;
  BOOST_CHECK_EQUAL(os.str(), "RasterImageMultiBandVariable");
}

BOOST_AUTO_TEST_CASE(write)
{
  auto mb = make_mb(2, 4, 5);
  Array<int, 3> d(2, 2, 3);
  for(int b = 0; b < 2; ++b)
    for(int i = 0; i < 2; ++i)
      for(int j = 0; j < 3; ++j)
        d(b, i, j) = -(100 * b + 10 * i + j) - 1;
  mb->write(1, 2, d);
  for(int b = 0; b < 2; ++b)
    for(int i = 0; i < 2; ++i)
      for(int j = 0; j < 3; ++j)
        BOOST_CHECK_EQUAL(mb->raster_image(b)(1 + i, 2 + j), d(b, i, j));
  // Outside of the written region is unchanged
  BOOST_CHECK_EQUAL(mb->raster_image(1)(0, 0), 1000);
  // Not contiguous array, e.g. a transpose. The data written should be
  // the logical contents, not the memory layout.
  Array<int, 3> base(2, 3, 2);
  for(int b = 0; b < 2; ++b)
    for(int i = 0; i < 3; ++i)
      for(int j = 0; j < 2; ++j)
        base(b, i, j) = 500 + 100 * b + 10 * i + j;
  Array<int, 3> t(base.transpose(firstDim, thirdDim, secondDim)); // 2 x 2 x 3
  mb->write(0, 0, t);
  for(int b = 0; b < 2; ++b)
    for(int i = 0; i < 2; ++i)
      for(int j = 0; j < 3; ++j)
        BOOST_CHECK_EQUAL(mb->raster_image(b)(i, j), base(b, j, i));
  // double version
  Array<double, 3> dd(2, 1, 2);
  dd = 1.0, 2.0, 3.0, 4.0;
  mb->write(3, 3, dd);
  BOOST_CHECK_EQUAL(mb->raster_image(0)(3, 3), 1);
  BOOST_CHECK_EQUAL(mb->raster_image(0)(3, 4), 2);
  BOOST_CHECK_EQUAL(mb->raster_image(1)(3, 3), 3);
  BOOST_CHECK_EQUAL(mb->raster_image(1)(3, 4), 4);
  Array<double, 3> ddb(base.shape());
  ddb = cast<double>(base);
  Array<double, 3> ddt(ddb.transpose(firstDim, thirdDim, secondDim));
  mb->write(0, 0, ddt);
  BOOST_CHECK_EQUAL(mb->raster_image(1)(1, 2), base(1, 2, 1));
  // Wrong number of bands
  BOOST_CHECK_THROW(mb->write(0, 0, Array<int, 3>(3, 1, 1)), Exception);
  BOOST_CHECK_THROW(mb->write(0, 0, Array<double, 3>(1, 1, 1)), Exception);
}

BOOST_AUTO_TEST_CASE(overview)
{
  // All bands have overviews of the same size
  boost::shared_ptr<RasterImageMultiBandVariable> mb =
      boost::make_shared<RasterImageMultiBandVariable>();
  boost::shared_ptr<OvImage> b1 = boost::make_shared<OvImage>(10, 10, 5, 5);
  boost::shared_ptr<OvImage> b2 = boost::make_shared<OvImage>(10, 10, 5, 5);
  mb->add_raster_image(b1);
  mb->add_raster_image(b2);
  RasterImageMultiBandVariable ov = mb->overview(3);
  BOOST_CHECK_EQUAL(ov.number_band(), 2);
  BOOST_CHECK_EQUAL(ov.raster_image(0).number_line(), 5);
  BOOST_CHECK(ov.raster_image_ptr(1) == b2->ov);
  // One band has no overview, so we get the original images back
  b2->has_ov = false;
  RasterImageMultiBandVariable ov2 = mb->overview(3);
  BOOST_CHECK_EQUAL(ov2.number_band(), 2);
  BOOST_CHECK(ov2.raster_image_ptr(0) == b1);
  BOOST_CHECK(ov2.raster_image_ptr(1) == b2);
  // Overviews of different size, also gives the originals
  boost::shared_ptr<OvImage> b3 = boost::make_shared<OvImage>(10, 10, 4, 5);
  b2->has_ov = true;
  mb->add_raster_image(b3);
  RasterImageMultiBandVariable ov3 = mb->overview(3);
  BOOST_CHECK_EQUAL(ov3.number_band(), 3);
  BOOST_CHECK(ov3.raster_image_ptr(2) == b3);
  // Plain memory images have no overview
  auto plain = make_mb(2, 4, 4);
  RasterImageMultiBandVariable ov4 = plain->overview(2);
  BOOST_CHECK(ov4.raster_image_ptr(0) == plain->raster_image_ptr(0));
}

BOOST_AUTO_TEST_CASE(copy_function)
{
  auto in = make_mb(2, 5, 7);
  auto out = make_mb(2, 5, 7);
  // overwrite out so we know the copy did something
  for(int b = 0; b < 2; ++b)
    fill_image(out->raster_image(b), -1);
  copy(*in, *out);
  for(int b = 0; b < 2; ++b)
    for(int i = 0; i < 5; ++i)
      for(int j = 0; j < 7; ++j)
        BOOST_CHECK_EQUAL(out->raster_image(b)(i, j),
                          in->raster_image(b)(i, j));
  // Copy using doubles
  std::vector<boost::shared_ptr<RasterImage>> v;
  v.push_back(in->raster_image_ptr(0));
  v.push_back(in->raster_image_ptr(1));
  DoubleMb din(v);
  BOOST_CHECK(din.copy_needs_double());
  for(int b = 0; b < 2; ++b)
    fill_image(out->raster_image(b), -1);
  copy(din, *out, true);
  BOOST_CHECK_EQUAL(out->raster_image(1)(4, 6), 1000 + 40 + 6);
  BOOST_CHECK_EQUAL(out->raster_image(0)(0, 0), 0);
  // Failures: different band count, different size
  auto out3 = make_mb(3, 5, 7);
  BOOST_CHECK_THROW(copy(*in, *out3), Exception);
  auto outsz = make_mb(2, 5, 6);
  BOOST_CHECK_THROW(copy(*in, *outsz), Exception);
  auto outsz2 = make_mb(2, 4, 7);
  BOOST_CHECK_THROW(copy(*in, *outsz2), Exception);
  // Bands in the output that are not all the same size
  boost::shared_ptr<RasterImageMultiBandVariable> mixed =
      boost::make_shared<RasterImageMultiBandVariable>();
  mixed->add_raster_image(boost::make_shared<MemoryRasterImage>(5, 7));
  mixed->add_raster_image(boost::make_shared<MemoryRasterImage>(4, 7));
  BOOST_CHECK_THROW(copy(*in, *mixed), Exception);
}

BOOST_AUTO_TEST_CASE(serialize)
{
  if(!have_serialize_supported())
    return;
  boost::shared_ptr<RasterImageMultiBand> mb = make_mb(2, 3, 4);
  std::string d = serialize_write_string(mb);
  boost::shared_ptr<RasterImageMultiBand> mbr =
      serialize_read_string<RasterImageMultiBand>(d);
  BOOST_CHECK_EQUAL(mbr->number_band(), 2);
  BOOST_CHECK_EQUAL(mbr->raster_image(1)(2, 3), 1000 + 20 + 3);
}

BOOST_AUTO_TEST_SUITE_END()
