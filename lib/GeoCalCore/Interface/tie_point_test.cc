#include "unit_test_support.h"
#include "tie_point.h"
#include "ecr.h"
#include "geodetic.h"
#include "igc_array.h"
#include "orbit_data_image_ground_connection.h"
#include "memory_raster_image.h"
#include "constant_raster_image.h"
#include "simple_dem.h"
#include "ibis_file.h"
#include <boost/make_shared.hpp>
using namespace GeoCal;

BOOST_FIXTURE_TEST_SUITE(tie_point, GlobalFixture)

BOOST_AUTO_TEST_CASE(basic_test)
{
  TiePoint tp(5);
  tp.ground_location(boost::shared_ptr<GroundCoordinate>(new Ecr(1, 2, 3)));
  tp.id(10);
  tp.is_gcp(true);
  tp.image_coordinate(3, boost::make_shared<ImageCoordinate>(1, 2), 0.2, 0.3);
  tp.image_coordinate(1, boost::make_shared<ImageCoordinate>(3, 4), 0.25, 0.35);
  BOOST_CHECK_EQUAL(tp.id(), 10);
  BOOST_CHECK(tp.is_gcp());
  BOOST_CHECK(distance(*tp.ground_location(), Ecr(1, 2, 3)) < 0.1);
  BOOST_CHECK_EQUAL(tp.number_image(), 5);
  BOOST_CHECK_EQUAL(tp.number_image_location(), 2);
  BOOST_CHECK(!tp.image_coordinate(0));
  BOOST_CHECK(*tp.image_coordinate(1) == ImageCoordinate(3, 4));
  BOOST_CHECK(*tp.image_coordinate(3) == ImageCoordinate(1, 2));
  BOOST_CHECK_CLOSE(tp.line_sigma(3), 0.2, 1e-4);
  BOOST_CHECK_CLOSE(tp.line_sigma(1), 0.25, 1e-4);
  BOOST_CHECK_CLOSE(tp.sample_sigma(3), 0.3, 1e-4);
  BOOST_CHECK_CLOSE(tp.sample_sigma(1), 0.35, 1e-4);
}

BOOST_AUTO_TEST_CASE(tiepoint_collection_test)
{
  TiePointCollection tpcol;
  TiePoint tp(5);
  tp.ground_location(boost::shared_ptr<GroundCoordinate>(new Ecr(1, 2, 3)));
  tp.id(10);
  tp.is_gcp(true);
  tp.image_coordinate(3, boost::make_shared<ImageCoordinate>(1, 2), 0.2, 0.3);
  tp.image_coordinate(1, boost::make_shared<ImageCoordinate>(3, 4), 0.25, 0.35);
  tpcol.push_back(boost::make_shared<TiePoint>(tp));
  tp.id(11);
  tpcol.push_back(boost::make_shared<TiePoint>(tp));
  tp.id(12);
  tp.is_gcp(false);
  tpcol.push_back(boost::make_shared<TiePoint>(tp));
  BOOST_CHECK_EQUAL(static_cast<int>(tpcol.size()), 3);
  BOOST_CHECK_EQUAL(tpcol.number_gcp(), 2);
}

BOOST_AUTO_TEST_CASE(serialization)
{
  if(!have_serialize_supported())
    return;
  boost::shared_ptr<TiePoint> tp(new TiePoint(5));
  tp->ground_location(boost::shared_ptr<GroundCoordinate>(new Ecr(1, 2, 3)));
  tp->id(10);
  tp->is_gcp(true);
  tp->image_coordinate(3, boost::make_shared<ImageCoordinate>(1, 2), 0.2, 0.3);
  tp->image_coordinate(1, boost::make_shared<ImageCoordinate>(3, 4), 0.25,
                       0.35);
  std::string d = serialize_write_string(tp);
  if(false)
    std::cerr << d;
  boost::shared_ptr<TiePoint> tp2 = serialize_read_string<TiePoint>(d);
  BOOST_CHECK_EQUAL(tp2->id(), 10);
  BOOST_CHECK(tp2->is_gcp());
  BOOST_CHECK(distance(*tp2->ground_location(), Ecr(1, 2, 3)) < 0.1);
  BOOST_CHECK_EQUAL(tp2->number_image(), 5);
  BOOST_CHECK_EQUAL(tp2->number_image_location(), 2);
  BOOST_CHECK(!tp2->image_coordinate(0));
  BOOST_CHECK(*tp2->image_coordinate(1) == ImageCoordinate(3, 4));
  BOOST_CHECK(*tp2->image_coordinate(3) == ImageCoordinate(1, 2));
  BOOST_CHECK_CLOSE(tp2->line_sigma(3), 0.2, 1e-4);
  BOOST_CHECK_CLOSE(tp2->line_sigma(1), 0.25, 1e-4);
  BOOST_CHECK_CLOSE(tp2->sample_sigma(3), 0.3, 1e-4);
  BOOST_CHECK_CLOSE(tp2->sample_sigma(1), 0.35, 1e-4);
}

BOOST_AUTO_TEST_CASE(serialization_coll)
{
  if(!have_serialize_supported())
    return;
  boost::shared_ptr<TiePointCollection> tpcol(new TiePointCollection);
  TiePoint tp(5);
  tp.ground_location(boost::shared_ptr<GroundCoordinate>(new Ecr(1, 2, 3)));
  tp.id(10);
  tp.is_gcp(true);
  tp.image_coordinate(3, boost::make_shared<ImageCoordinate>(1, 2), 0.2, 0.3);
  tp.image_coordinate(1, boost::make_shared<ImageCoordinate>(3, 4), 0.25, 0.35);
  tpcol->push_back(boost::make_shared<TiePoint>(tp));
  tp.id(11);
  tpcol->push_back(boost::make_shared<TiePoint>(tp));
  tp.id(12);
  tp.is_gcp(false);
  tpcol->push_back(boost::make_shared<TiePoint>(tp));
  std::string d = serialize_write_string(tpcol);
  if(false)
    std::cerr << d;
  boost::shared_ptr<TiePointCollection> tpcol2 =
      serialize_read_string<TiePointCollection>(d);
  BOOST_CHECK_EQUAL(static_cast<int>(tpcol2->size()), 3);
  BOOST_CHECK_EQUAL(tpcol2->number_gcp(), 2);
}

namespace {
boost::shared_ptr<IgcArray> two_image_igc()
{
  Time tmin = Time::parse_time("2003-01-01T11:11:00Z");
  KeplerOrbit orb;
  boost::shared_ptr<Camera> cam(new SimpleCamera);
  boost::shared_ptr<Dem> dem(new SimpleDem(100));
  std::vector<boost::shared_ptr<ImageGroundConnection>> igcv;
  for(int i = 0; i < 2; ++i) {
    boost::shared_ptr<OrbitData> od = orb.orbit_data(tmin + 10.0 * i);
    boost::shared_ptr<RasterImage> img(new ConstantRasterImage(
        cam->number_line(0), cam->number_sample(0), 10));
    igcv.emplace_back(
        boost::make_shared<OrbitDataImageGroundConnection>(od, cam, dem, img));
  }
  return boost::make_shared<IgcArray>(igcv);
}
}

BOOST_AUTO_TEST_CASE(copy_and_assign)
{
  TiePoint tp(3);
  tp.ground_location(boost::make_shared<Geodetic>(10, 20, 30));
  tp.id(7);
  tp.is_gcp(true);
  tp.image_coordinate(2, boost::make_shared<ImageCoordinate>(1, 2), 0.2, 0.3);
  TiePoint tp2(tp);
  BOOST_CHECK_EQUAL(tp2.id(), 7);
  BOOST_CHECK(tp2.is_gcp());
  BOOST_CHECK_EQUAL(tp2.number_image(), 3);
  BOOST_CHECK(!tp2.image_coordinate(0));
  BOOST_CHECK(*tp2.image_coordinate(2) == ImageCoordinate(1, 2));
  // Deep copy: changing the original doesn't change the copy
  BOOST_CHECK(tp2.image_coordinate(2) != tp.image_coordinate(2));
  tp.image_coordinate(2, boost::make_shared<ImageCoordinate>(5, 6), 0.5, 0.6);
  BOOST_CHECK(*tp2.image_coordinate(2) == ImageCoordinate(1, 2));
  BOOST_CHECK_CLOSE(tp2.line_sigma(2), 0.2, 1e-8);
  // Ground location is copied (as cartesian fixed)
  BOOST_CHECK(distance(*tp2.ground_location(), Geodetic(10, 20, 30)) < 1e-4);
  BOOST_CHECK(tp2.ground_location() != tp.ground_location());
  // Assignment
  TiePoint tp3(1);
  tp3.ground_location(boost::make_shared<Geodetic>(0, 0, 0));
  tp3 = tp;
  BOOST_CHECK_EQUAL(tp3.id(), 7);
  BOOST_CHECK_EQUAL(tp3.number_image(), 3);
  BOOST_CHECK(*tp3.image_coordinate(2) == ImageCoordinate(5, 6));
  BOOST_CHECK_CLOSE(tp3.sample_sigma(2), 0.6, 1e-8);
  BOOST_CHECK(!tp3.image_coordinate(1));
  // Assignment leaves nothing of the old value: tp4 has a coordinate for
  // image 0, tp doesn't.
  TiePoint tp4(3);
  tp4.image_coordinate(0, boost::make_shared<ImageCoordinate>(8, 9));
  tp4 = tp;
  BOOST_CHECK(!tp4.image_coordinate(0));
  tp4 = *&tp4; // Self assignment
  BOOST_CHECK(*tp4.image_coordinate(2) == ImageCoordinate(5, 6));
  // A tie point with no ground location yet can be copied and assigned
  // (this was a null pointer dereference).
  TiePoint tp5(2);
  TiePoint tp6(tp5); // NOLINT(performance-unnecessary-copy-initialization)
  BOOST_CHECK(!tp6.ground_location());
  BOOST_CHECK_EQUAL(tp6.number_image(), 2);
  tp4 = tp5;
  BOOST_CHECK(!tp4.ground_location());
  BOOST_CHECK_EQUAL(tp4.number_image(), 2);
  BOOST_CHECK_THROW(TiePoint(-1), Exception);
  // Range check
  BOOST_CHECK_THROW(tp.image_coordinate(3), Exception);
  BOOST_CHECK_THROW(tp.line_sigma(-1), Exception);
  BOOST_CHECK_THROW(tp.sample_sigma(3), Exception);
  BOOST_CHECK_THROW(
      tp.image_coordinate(3, boost::make_shared<ImageCoordinate>(1, 1)),
      Exception);
}

BOOST_AUTO_TEST_CASE(print)
{
  TiePoint tp(2);
  std::ostringstream os0;
  tp.id(3);
  tp.is_gcp(false);
  tp.image_coordinate(1, boost::make_shared<ImageCoordinate>(1, 2), 0.2, 0.3);
  // No ground location
  tp.print(os0);
  BOOST_CHECK(os0.str().contains("Ground location: None"));
  BOOST_CHECK(os0.str().contains("Is GCP:          False"));
  BOOST_CHECK(os0.str().contains("None"));
  tp.ground_location(boost::make_shared<Geodetic>(10, 20, 30));
  tp.is_gcp(true);
  std::ostringstream os;
  os << tp;
  BOOST_CHECK(os.str().contains("Is GCP:          True"));
  BOOST_CHECK(os.str().contains("Id:              3"));
  BOOST_CHECK(os.str().contains("0.2"));
  BOOST_CHECK(!os.str().contains("Ground location: None"));
  TiePointCollection col;
  col.push_back(boost::make_shared<TiePoint>(tp));
  std::ostringstream os2;
  os2 << col;
  BOOST_CHECK(os2.str().contains("Total number tp: 1"));
  BOOST_CHECK(os2.str().contains("Number GCPs:     1"));
}

BOOST_AUTO_TEST_CASE(ic_arrays)
{
  TiePoint tp(3);
  tp.ground_location(boost::make_shared<Geodetic>(10, 20, 30));
  tp.image_coordinate(0, boost::make_shared<ImageCoordinate>(1, 2), 0.2, 0.3);
  tp.image_coordinate(2, boost::make_shared<ImageCoordinate>(3, 4), 0.4, 0.5);
  blitz::Array<double, 2> ic = tp.ic();
  BOOST_CHECK_EQUAL(ic.rows(), 2);
  BOOST_CHECK_EQUAL(ic.cols(), 3);
  BOOST_CHECK_EQUAL(ic(0, 0), 1.0);
  BOOST_CHECK_EQUAL(ic(1, 0), 2.0);
  BOOST_CHECK(std::isnan(ic(0, 1)));
  BOOST_CHECK(std::isnan(ic(1, 1)));
  BOOST_CHECK_EQUAL(ic(0, 2), 3.0);
  BOOST_CHECK_EQUAL(ic(1, 2), 4.0);
  blitz::Array<double, 2> sig = tp.ic_sigma();
  BOOST_CHECK_EQUAL(sig(0, 0), 0.2);
  BOOST_CHECK_EQUAL(sig(1, 0), 0.3);
  BOOST_CHECK(std::isnan(sig(0, 1)));
  BOOST_CHECK_EQUAL(sig(0, 2), 0.4);
  BOOST_CHECK_EQUAL(sig(1, 2), 0.5);
}

BOOST_AUTO_TEST_CASE(ic_pred_and_diff)
{
  boost::shared_ptr<IgcArray> igccol = two_image_igc();
  // A ground point seen in image 0 at (0, 700) and image 1 at (0, 800)
  boost::shared_ptr<GroundCoordinate> gc =
      igccol->ground_coordinate(0, ImageCoordinate(0, 700));
  ImageCoordinate ic1 = igccol->image_coordinate(1, *gc);
  TiePoint tp(2);
  tp.ground_location(gc);
  tp.image_coordinate(0, boost::make_shared<ImageCoordinate>(0.5, 701.0));
  blitz::Array<double, 2> pred = tp.ic_pred(*igccol);
  BOOST_CHECK_SMALL(pred(0, 0) - 0.0, 1e-3);
  BOOST_CHECK_SMALL(pred(1, 0) - 700.0, 1e-3);
  // image 1 has no observation, so is NaN
  BOOST_CHECK(std::isnan(pred(0, 1)));
  // Difference is observed - predicted
  blitz::Array<double, 2> diff = tp.ic_diff(*igccol);
  BOOST_CHECK_SMALL(diff(0, 0) - 0.5, 1e-3);
  BOOST_CHECK_SMALL(diff(1, 0) - 1.0, 1e-3);
  BOOST_CHECK(std::isnan(diff(0, 1)));
  // Now with an observation in image 1 at the predicted location
  tp.image_coordinate(1, boost::make_shared<ImageCoordinate>(ic1));
  diff.reference(tp.ic_diff(*igccol));
  BOOST_CHECK_SMALL(diff(0, 1), 1e-8);
  BOOST_CHECK_SMALL(diff(1, 1), 1e-8);
}

BOOST_AUTO_TEST_CASE(data_array)
{
  TiePointCollection col;
  for(int i = 0; i < 3; ++i) {
    boost::shared_ptr<TiePoint> tp = boost::make_shared<TiePoint>(2);
    tp->id(i + 1);
    tp->is_gcp(i == 0);
    tp->ground_location(
        boost::make_shared<Geodetic>(10.0 + i, 20.0 + 2 * i, 30.0 * i));
    if(i != 1)
      tp->image_coordinate(1, boost::make_shared<ImageCoordinate>(i, i + 0.5),
                           0.1 * (i + 1), 0.2 * (i + 1));
    col.push_back(tp);
  }
  blitz::Array<double, 2> d = col.data_array(boost::shared_ptr<RasterImage>());
  BOOST_CHECK_EQUAL(d.rows(), 3);
  BOOST_CHECK_EQUAL(d.cols(), 5 + 2 * 4);
  for(int i = 0; i < 3; ++i) {
    BOOST_CHECK_EQUAL(d(i, 0), i + 1);
    BOOST_CHECK_EQUAL(d(i, 1), i == 0 ? 1.0 : 0.0);
    BOOST_CHECK_CLOSE(d(i, 2), 20.0 + 2 * i, 1e-6);
    BOOST_CHECK_CLOSE(d(i, 3), 10.0 + i, 1e-6);
    BOOST_CHECK_SMALL(d(i, 4) - 30.0 * i, 1e-4);
    // Image 0 never has an observation
    for(int k = 5; k < 9; ++k)
      BOOST_CHECK(std::isnan(d(i, k)));
  }
  BOOST_CHECK_EQUAL(d(0, 9), 0.0);
  BOOST_CHECK_EQUAL(d(0, 10), 0.5);
  BOOST_CHECK_CLOSE(d(0, 11), 0.1, 1e-8);
  BOOST_CHECK_CLOSE(d(0, 12), 0.2, 1e-8);
  BOOST_CHECK(std::isnan(d(1, 9)));
  BOOST_CHECK_EQUAL(d(2, 9), 2.0);
  BOOST_CHECK_CLOSE(d(2, 11), 0.3, 1e-8);
  // With a reference image, we get the line and sample in it. The
  // image is 0.5 degree pixels, with the ulc at (19, 14).
  MapInfo mi(boost::shared_ptr<CoordinateConverter>(new GeodeticConverter), 19,
             14, 29, 9, 20, 10);
  boost::shared_ptr<RasterImage> ref(new MemoryRasterImage(mi));
  blitz::Array<double, 2> d2 = col.data_array(ref);
  BOOST_CHECK_EQUAL(d2.cols(), 7 + 2 * 4);
  // point 0 is at lon 20, lat 10. Pixel centers are at +0.25, so
  // sample = (20 - 19) / 0.5 - 0.5 = 1.5, line = (14 - 10) / 0.5 - 0.5 = 7.5
  BOOST_CHECK_CLOSE(d2(0, 5), 7.5, 1e-6);
  BOOST_CHECK_CLOSE(d2(0, 6), 1.5, 1e-6);
  BOOST_CHECK_EQUAL(d2(0, 11), 0.0);
  BOOST_CHECK_EQUAL(d2(0, 12), 0.5);
  // The other columns are the same
  for(int i = 0; i < 3; ++i)
    for(int k = 0; k < 5; ++k)
      BOOST_CHECK_EQUAL(d2(i, k), d(i, k));
}

BOOST_AUTO_TEST_CASE(ibis_file)
{
  if(!VicarFile::vicar_available())
    return;
  std::vector<std::string> fmt(4, "DOUB");
  {
    IbisFile f("test_out/tie_point_grid.img", 3, fmt);
    // newline, newsamp, oldline, oldsamp. These are 1 based (vicar).
    double v[3][4] = {{1, 1, 11, 12}, {5, 10, 21, 22}, {3, 4, 31.5, 32.5}};
    for(int i = 0; i < 3; ++i)
      for(int j = 0; j < 4; ++j)
        f.column<VicarDouble>(j).data[static_cast<std::size_t>(i)] = v[i][j];
    f.close();
  }
  MapInfo mi(boost::shared_ptr<CoordinateConverter>(new GeodeticConverter), 19,
             14, 29, 9, 20, 10);
  boost::shared_ptr<RasterImage> img(new MemoryRasterImage(mi));
  TiePointCollection col;
  col.add_ibis_file("test_out/tie_point_grid.img", img,
                    boost::shared_ptr<Dem>());
  BOOST_CHECK_EQUAL(static_cast<int>(col.size()), 3);
  BOOST_CHECK_EQUAL(col.number_gcp(), 3);
  BOOST_CHECK_EQUAL(col[0]->id(), 1);
  BOOST_CHECK_EQUAL(col[2]->id(), 3);
  BOOST_CHECK_EQUAL(col[0]->number_image(), 1);
  // Vicar line 1, sample 1 is the center of the ulc pixel, which is
  // at lon 19.25, lat 13.75
  Geodetic g0(*col[0]->ground_location());
  BOOST_CHECK_CLOSE(g0.longitude(), 19.25, 1e-6);
  BOOST_CHECK_CLOSE(g0.latitude(), 13.75, 1e-6);
  // Old coordinates are converted from vicar to 0 based
  BOOST_CHECK(*col[0]->image_coordinate(0) == ImageCoordinate(10, 11));
  BOOST_CHECK(*col[1]->image_coordinate(0) == ImageCoordinate(20, 21));
  BOOST_CHECK(*col[2]->image_coordinate(0) == ImageCoordinate(30.5, 31.5));
  // line 5, sample 10 is 0 based (4, 9): lon 19 + 9.5 * 0.5, lat 14 - 4.5 * 0.5
  Geodetic g1(*col[1]->ground_location());
  BOOST_CHECK_CLOSE(g1.longitude(), 23.75, 1e-6);
  BOOST_CHECK_CLOSE(g1.latitude(), 11.75, 1e-6);
  // With a Dem the height comes from the Dem
  TiePointCollection col2;
  col2.add_ibis_file("test_out/tie_point_grid.img", img,
                     boost::make_shared<SimpleDem>(100.0));
  BOOST_CHECK_EQUAL(static_cast<int>(col2.size()), 3);
  BOOST_CHECK_CLOSE(
      Geodetic(*col2[1]->ground_location()).height_reference_surface(), 100.0,
      1e-6);
  BOOST_CHECK_CLOSE(Geodetic(*col2[1]->ground_location()).longitude(), 23.75,
                    1e-6);
}

BOOST_AUTO_TEST_SUITE_END()
