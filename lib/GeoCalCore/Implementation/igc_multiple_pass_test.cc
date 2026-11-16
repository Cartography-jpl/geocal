#include "unit_test_support.h"
#include "igc_multiple_pass.h"
#include "igc_array.h"
#include "rpc_image_ground_connection.h"
#include "vicar_lite_file.h"
#include "orbit_data_image_ground_connection.h"
#include "memory_raster_image.h"
#include "simple_dem.h"
#include "orbit.h"
#include <memory>
#include <sstream>
using namespace GeoCal;

class IgcMultiplePassFixture : public GlobalFixture {
public:
  IgcMultiplePassFixture()
  {
    std::shared_ptr<Dem> dem(
        new VicarLiteDem(stereo_test_data_dir() + "nevada_elv_aoi.img"));
    std::shared_ptr<RasterImage> img1(
        new VicarLiteRasterImage(stereo_test_data_dir() + "10MAY21-1.img"));
    std::shared_ptr<RasterImage> img2(
        new VicarLiteRasterImage(stereo_test_data_dir() + "10MAY21-2.img"));
    std::shared_ptr<RasterImage> img3(
        new VicarLiteRasterImage(stereo_test_data_dir() + "10MAY21-3.img"));
    std::shared_ptr<RpcImageGroundConnection> igc1(
        new RpcImageGroundConnection(img1->rpc(), dem, img1, "Image 1"));
    igc1->rpc().fit_line_numerator[0] = true;
    igc1->rpc().fit_line_numerator[1] = true;
    igc1->rpc().fit_sample_numerator[0] = true;
    igc1->rpc().fit_sample_numerator[1] = true;
    std::shared_ptr<RpcImageGroundConnection> igc2(
        new RpcImageGroundConnection(img2->rpc(), dem, img2, "Image 2"));
    igc2->rpc().fit_line_numerator[0] = true;
    igc2->rpc().fit_line_numerator[1] = true;
    igc2->rpc().fit_sample_numerator[0] = true;
    igc2->rpc().fit_sample_numerator[1] = true;
    std::shared_ptr<RpcImageGroundConnection> igc3(
        new RpcImageGroundConnection(img3->rpc(), dem, img3, "Image 3"));
    igc3->rpc().fit_line_numerator[0] = true;
    igc3->rpc().fit_line_numerator[1] = true;
    igc3->rpc().fit_sample_numerator[0] = true;
    igc3->rpc().fit_sample_numerator[1] = true;
    std::vector<std::shared_ptr<ImageGroundConnection>> igcv;
    igcv.emplace_back(igc1);
    igcv.emplace_back(igc2);
    igcarr1 = std::make_shared<IgcArray>(igcv);
    igcv.clear();
    igcv.emplace_back(igc3);
    igcarr2 = std::make_shared<IgcArray>(igcv);
    igccol = std::make_shared<IgcMultiplePass>();
    igccol->add_igc(igcarr1);
    igccol->add_igc(igcarr2);
    igccol->add_object(igcarr1);
    igccol->add_object(igcarr2);
  }
  std::shared_ptr<IgcArray> igcarr1;
  std::shared_ptr<IgcArray> igcarr2;
  std::shared_ptr<IgcMultiplePass> igccol;
};

BOOST_FIXTURE_TEST_SUITE(igc_multiple_pass, IgcMultiplePassFixture)

BOOST_AUTO_TEST_CASE(basic)
{
  BOOST_CHECK_EQUAL(igccol->parameter_subset().rows(), 12);
}

BOOST_AUTO_TEST_CASE(serialization)
{
  if(!have_serialize_supported())
    return;
  std::string d = serialize_write_string(igccol);
  if(false)
    std::cerr << d;
  std::shared_ptr<IgcMultiplePass> igccolr =
      serialize_read_string<IgcMultiplePass>(d);
  ImageCoordinate ic(100, 200);
  BOOST_CHECK(igccolr->image_coordinate(0, *igccol->ground_coordinate(0, ic)) ==
              ic);
  BOOST_CHECK_MATRIX_CLOSE(igccol->parameter(), igccolr->parameter());
}

BOOST_AUTO_TEST_SUITE_END()

// Synthetic IGCs that don't depend on test data
class IgcMultiplePassSyntheticFixture : public GlobalFixture {
public:
  IgcMultiplePassSyntheticFixture()
  {
    KeplerOrbit orb;
    cam = std::make_shared<SimpleCamera>();
    dem = std::make_shared<SimpleDem>(0);
    Time tmin = Time::parse_time("2003-01-01T11:11:00Z");
    for(int i = 0; i < 6; ++i) {
      std::shared_ptr<RasterImage> img(
          new MemoryRasterImage(cam->number_line(0), cam->number_sample(0), i));
      // Each IGC at a different time, so different ground location
      igcs.push_back(std::make_shared<OrbitDataImageGroundConnection>(
          orb.orbit_data(tmin + 60.0 * i), cam, dem, img,
          "Image " + std::to_string(i)));
    }
    // 3 collections, with 2, 3 and 1 images
    std::vector<std::shared_ptr<ImageGroundConnection>> v;
    v.emplace_back(igcs[0]);
    v.emplace_back(igcs[1]);
    col1 = std::make_shared<IgcArray>(v);
    v.clear();
    v.emplace_back(igcs[2]);
    v.emplace_back(igcs[3]);
    v.emplace_back(igcs[4]);
    col2 = std::make_shared<IgcArray>(v);
    v.clear();
    v.emplace_back(igcs[5]);
    col3 = std::make_shared<IgcArray>(v);
  }
  std::shared_ptr<SimpleCamera> cam;
  std::shared_ptr<Dem> dem;
  std::vector<std::shared_ptr<OrbitDataImageGroundConnection>> igcs;
  std::shared_ptr<IgcArray> col1, col2, col3;
};

BOOST_FIXTURE_TEST_SUITE(igc_multiple_pass_synthetic,
                         IgcMultiplePassSyntheticFixture)

BOOST_AUTO_TEST_CASE(stacking_of_images)
{
  std::vector<std::shared_ptr<IgcCollection>> cols;
  cols.emplace_back(col1);
  cols.emplace_back(col2);
  IgcMultiplePass mp(cols);
  mp.add_igc(col3);
  BOOST_CHECK_EQUAL(mp.number_image(), 6);
  // Image index is the position when the collections are stacked
  for(int i = 0; i < 6; ++i)
    BOOST_CHECK(mp.image_ground_connection(i) ==
                igcs[static_cast<std::size_t>(i)]);
  BOOST_CHECK_THROW(mp.image_ground_connection(6), Exception);
  BOOST_CHECK_THROW(mp.image_ground_connection(-1), Exception);
  // Ground <-> image round trips for each image
  ImageCoordinate ic(0, 700);
  for(int i = 0; i < 6; ++i) {
    std::shared_ptr<GroundCoordinate> gc = mp.ground_coordinate(i, ic);
    ImageCoordinate ic2 = mp.image_coordinate(i, *gc);
    BOOST_CHECK_SMALL(ic2.line - ic.line, 1e-3);
    BOOST_CHECK_SMALL(ic2.sample - ic.sample, 1e-3);
    // Same as going to the igc directly
    BOOST_CHECK_SMALL(
        distance(*gc,
                 *igcs[static_cast<std::size_t>(i)]->ground_coordinate(ic)),
        1e-6);
  }
  // The images are different locations on the ground
  BOOST_CHECK(distance(*mp.ground_coordinate(0, ic),
                       *mp.ground_coordinate(5, ic)) > 1000);
  // Empty collection
  IgcMultiplePass empty;
  BOOST_CHECK_EQUAL(empty.number_image(), 0);
  BOOST_CHECK_THROW(empty.image_ground_connection(0), Exception);
  std::ostringstream os;
  os << mp;
  BOOST_CHECK(os.str().contains("IgcMultiplePass"));
  // Print gets called for each of the 3 collections
  size_t n = 0, pos = 0;
  while((pos = os.str().find("IgcCollection:", pos)) != std::string::npos) {
    ++n;
    ++pos;
  }
  BOOST_CHECK_EQUAL(static_cast<int>(n), 3);
}

BOOST_AUTO_TEST_CASE(subset)
{
  IgcMultiplePass mp;
  mp.add_igc(col1);
  mp.add_igc(col2);
  mp.add_igc(col3);
  // Pick images from the first, second (2 of them) and last collection
  std::vector<int> idx = {1, 2, 4, 5};
  std::shared_ptr<IgcCollection> sub = mp.subset(idx);
  BOOST_CHECK_EQUAL(sub->number_image(), 4);
  for(int i = 0; i < 4; ++i)
    BOOST_CHECK(
        sub->image_ground_connection(i) ==
        igcs[static_cast<std::size_t>(idx[static_cast<std::size_t>(i)])]);
  // Skipping a whole collection
  std::shared_ptr<IgcCollection> sub2 = mp.subset({3});
  BOOST_CHECK_EQUAL(sub2->number_image(), 1);
  BOOST_CHECK(sub2->image_ground_connection(0) == igcs[3]);
  std::shared_ptr<IgcCollection> sub3 = mp.subset({});
  BOOST_CHECK_EQUAL(sub3->number_image(), 0);
  BOOST_CHECK_THROW(mp.subset({0, 6}), Exception);
  BOOST_CHECK_THROW(mp.subset({-1}), Exception);
}

BOOST_AUTO_TEST_CASE(igc_array)
{
  BOOST_CHECK_EQUAL(col2->number_image(), 3);
  BOOST_CHECK(col2->image_ground_connection(1) == igcs[3]);
  BOOST_CHECK_THROW(col2->image_ground_connection(3), Exception);
  BOOST_CHECK_THROW(col2->image_ground_connection(-1), Exception);
  BOOST_CHECK(col2->assume_igc_independent());
  col2->assume_igc_independent(false);
  BOOST_CHECK(!col2->assume_igc_independent());
  // Adding an igc at the end
  col1->add_igc(igcs[5]);
  BOOST_CHECK_EQUAL(col1->number_image(), 3);
  BOOST_CHECK(col1->image_ground_connection(2) == igcs[5]);
  // subset
  std::shared_ptr<IgcCollection> sub = col2->subset({2, 0});
  BOOST_CHECK_EQUAL(sub->number_image(), 2);
  BOOST_CHECK(sub->image_ground_connection(0) == igcs[4]);
  BOOST_CHECK(sub->image_ground_connection(1) == igcs[2]);
  BOOST_CHECK_THROW(col2->subset({3}), Exception);
  std::ostringstream os;
  os << *col2;
  BOOST_CHECK(os.str().contains("IgcArray"));
  // Serialization keeps the order and the flag
  if(!have_serialize_supported())
    return;
  std::string d = serialize_write_string(col2);
  std::shared_ptr<IgcArray> r = serialize_read_string<IgcArray>(d);
  BOOST_CHECK_EQUAL(r->number_image(), 3);
  BOOST_CHECK(!r->assume_igc_independent());
  ImageCoordinate ic(0, 700);
  for(int i = 0; i < 3; ++i)
    BOOST_CHECK_SMALL(
        distance(*r->ground_coordinate(i, ic), *col2->ground_coordinate(i, ic)),
        1e-6);
}

BOOST_AUTO_TEST_SUITE_END()
