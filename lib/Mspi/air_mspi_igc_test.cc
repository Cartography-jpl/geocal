#include "geocal_build_config.h"
#include "air_mspi_igc.h"
#include "air_mspi_igc_collection.h"
#include "unit_test_support.h"
#include <algorithm>
#include <iostream>
#include <filesystem>

using namespace GeoCal;
BOOST_FIXTURE_TEST_SUITE(air_mspi_igc, GlobalFixture)

#ifdef HAVE_MSPI_SHARED
namespace {
std::shared_ptr<AirMspiIgc> chain_igc(const std::string& Dir)
{
  return std::make_shared<AirMspiIgc>(Dir + "3.master.config",
                                      Dir + "3.nav_gimbal.hdf4",
                                      Dir + "3.l1b1.hdf5", "660-I", Dir);
}
} // namespace
#endif

BOOST_AUTO_TEST_CASE(chain_test)
{
#ifdef HAVE_MSPI_SHARED
  std::shared_ptr<AirMspiIgc> igc = chain_igc(mspi_test_data_dir());
  // The time table covers L1B1 lines 0 to 7 that have navigation data.
  BOOST_CHECK_EQUAL(igc->number_line(), 8);
  BOOST_CHECK_EQUAL(igc->number_sample(), 1536);
  BOOST_CHECK_EQUAL(igc->band(), 6);
  BOOST_CHECK_EQUAL(igc->title(), "Image");
  std::shared_ptr<GroundCoordinate> gc =
      igc->ground_coordinate(ImageCoordinate(4, 768));
  Geodetic g(*gc);
  BOOST_CHECK_CLOSE(g.latitude(), 34.60222895, 1e-6);
  BOOST_CHECK_CLOSE(g.longitude(), -118.01454988, 1e-6);
  // Sample spacing is about 18 m, line spacing (the gimbal sweep) about
  // 1.2 km.
  BOOST_CHECK_CLOSE(
      distance(*gc, *igc->ground_coordinate(ImageCoordinate(4, 769))), 17.94,
      0.5);
  BOOST_CHECK_CLOSE(
      distance(*gc, *igc->ground_coordinate(ImageCoordinate(5, 768))), 1164.0,
      0.5);
  // Round trip over the whole image, not just one point. Aircraft data
  // can be multiple valued, so check the ground point we get back as
  // well as the image coordinate. A line is about 1.2 km, so 0.01 line
  // is about 12 m on the ground.
  for(int ln = 0; ln < igc->number_line(); ++ln)
    for(int smp = 0; smp < igc->number_sample(); smp += 64) {
      ImageCoordinate ic(ln, smp);
      std::shared_ptr<GroundCoordinate> gp = igc->ground_coordinate(ic);
      ImageCoordinate ic2 = igc->image_coordinate(*gp);
      BOOST_CHECK_MESSAGE(fabs(ic2.line - ln) < 0.01 &&
                              fabs(ic2.sample - smp) < 0.01,
                          "Round trip " << ic << " gave " << ic2);
      BOOST_CHECK(distance(*gp, *igc->ground_coordinate(ic2)) < 12.0);
    }
#else
  BOOST_WARN_MESSAGE(false, "Skipping AirMspiIgc test, because we haven't "
                            "build ith MSPI_SHARED support");
#endif
}

BOOST_AUTO_TEST_CASE(serialization)
{
#ifdef HAVE_MSPI_SHARED
  if(!have_serialize_supported())
    return;
  std::shared_ptr<AirMspiIgc> igc = chain_igc(mspi_test_data_dir());
  std::string d = serialize_write_string(igc);
  if(false)
    std::cerr << d;
  std::shared_ptr<AirMspiIgc> igcr = serialize_read_string<AirMspiIgc>(d);
  BOOST_CHECK_EQUAL(igcr->number_line(), igc->number_line());
  BOOST_CHECK_EQUAL(igcr->number_sample(), igc->number_sample());
  BOOST_CHECK_EQUAL(igcr->band(), igc->band());
  for(const ImageCoordinate& ic :
      {ImageCoordinate(0, 0), ImageCoordinate(4, 768),
       ImageCoordinate(7, 1535)})
    BOOST_CHECK(distance(*igc->ground_coordinate(ic),
                         *igcr->ground_coordinate(ic)) < 1e-3);
#else
  BOOST_WARN_MESSAGE(false, "Skipping AirMspiIgc test, because we haven't "
                            "build ith MSPI_SHARED support");
#endif
}
BOOST_AUTO_TEST_CASE(l1b1_file_name)
{
#ifdef HAVE_MSPI_SHARED
  // Finding 139: this was the literal "fake_name"
  std::shared_ptr<AirMspiIgc> igc = chain_igc(mspi_test_data_dir());
  BOOST_CHECK_EQUAL(igc->l1b1_file_name(),
                    mspi_test_data_dir() + "3.l1b1.hdf5");
#endif
}

BOOST_AUTO_TEST_CASE(band_change)
{
#ifdef HAVE_MSPI_SHARED
  // Finding 139: band(B) changed the image's L1B1 row, but not the time
  // table, the number of lines or the Ipi's time range. Each band must
  // look like an AirMspiIgc made for that band's swath.
  std::string dir = mspi_test_data_dir();
  std::shared_ptr<AirMspiIgc> igc = chain_igc(dir);
  int band0 = igc->band();
  ImageCoordinate ic(4, 768);
  std::shared_ptr<GroundCoordinate> gc0 = igc->ground_coordinate(ic);
  std::shared_ptr<AirMspiL1b1File> f = igc->time_table()->l1b1_file();
  int nchecked = 0, nwith_i = 0;
  for(int b = 0; b < igc->camera()->number_band(); ++b) {
    int rnum = igc->camera()->row_number(b);
    int rind;
    try {
      rind = f->row_number_to_row_index(rnum);
    } catch(const Exception&) {
      // The camera band has no row in this file
      BOOST_CHECK_THROW(igc->band(b), Exception);
      continue;
    }
    igc->band(b);
    ++nchecked;
    BOOST_CHECK_EQUAL(igc->band(), b);
    BOOST_CHECK_EQUAL(igc->time_table()->l1b1_file()->row_number_to_use(),
                      rnum);
    std::shared_ptr<AirMspiIgc> igc_b = std::make_shared<AirMspiIgc>(
        dir + "3.master.config", dir + "3.nav_gimbal.hdf4", dir + "3.l1b1.hdf5",
        f->swath_name(rind), dir);
    BOOST_CHECK_EQUAL(igc_b->band(), b);
    BOOST_CHECK_EQUAL(igc->number_line(), igc_b->number_line());
    BOOST_CHECK_EQUAL(igc->time_table()->min_line(),
                      igc_b->time_table()->min_line());
    BOOST_CHECK_EQUAL(igc->time_table()->max_line(),
                      igc_b->time_table()->max_line());
    BOOST_CHECK_SMALL(
        igc->time_table()->min_time() - igc_b->time_table()->min_time(), 1e-9);
    BOOST_CHECK_SMALL(
        igc->time_table()->max_time() - igc_b->time_table()->max_time(), 1e-9);
    BOOST_CHECK_SMALL(igc->ipi()->min_time() - igc_b->ipi()->min_time(), 1e-9);
    BOOST_CHECK_SMALL(igc->ipi()->max_time() - igc_b->ipi()->max_time(), 1e-9);
    BOOST_CHECK_EQUAL(igc->image()->number_line(),
                      igc_b->image()->number_line());
    std::vector<std::string> fields = f->field_names(rind);
    bool have_i = std::ranges::find(fields, "I") != fields.end();
    nwith_i += (have_i ? 1 : 0);
    for(int ln = 0; ln < igc->number_line(); ln += 3) {
      ImageCoordinate icb(ln, 768);
      BOOST_CHECK_SMALL(igc->pixel_time(icb) - igc_b->pixel_time(icb), 1e-9);
      BOOST_CHECK(distance(*igc->ground_coordinate(icb),
                           *igc_b->ground_coordinate(icb)) < 1e-3);
      // The image reads field "I", which the polarization rows (e.g.
      // 470-Q) don't have
      if(have_i)
        BOOST_CHECK_CLOSE(igc->image()->read_double(ln, 768, 1, 1)(0, 0),
                          igc_b->image()->read_double(ln, 768, 1, 1)(0, 0),
                          1e-6);
    }
  }
  BOOST_CHECK(nchecked >= 2);
  BOOST_CHECK(nwith_i >= 2);
  // Out of range
  BOOST_CHECK_THROW(igc->band(-1), Exception);
  BOOST_CHECK_THROW(igc->band(igc->camera()->number_band()), Exception);
  // And back
  igc->band(band0);
  BOOST_CHECK(distance(*igc->ground_coordinate(ic), *gc0) < 1e-3);
#endif
}

BOOST_AUTO_TEST_CASE(gimbal_reaches_orbit)
{
#ifdef HAVE_MSPI_SHARED
  // Finding 139: a gimbal given to AirMspiIgc (or set on the collection)
  // changed the parameter objects, while the AirMspiOrbit kept and
  // observed the gimbal it was made with.
  std::string dir = mspi_test_data_dir();
  std::shared_ptr<AirMspiIgc> igc = chain_igc(dir);
  std::shared_ptr<AirMspiOrbit> orb =
      std::dynamic_pointer_cast<AirMspiOrbit>(igc->orbit());
  BOOST_REQUIRE(orb);
  BOOST_CHECK(orb->gimbal() == igc->gimbal());
  std::shared_ptr<MspiGimbal> g = igc->gimbal();
  auto g2 =
      std::make_shared<MspiGimbal>(g->epsilon() + 0.5, g->psi(), g->theta());
  // Change epsilon (the first parameter) through the parameter interface
  auto bump = [](MspiGimbal& G, double D) {
    blitz::Array<double, 1> p = G.parameter();
    p(0) += D;
    G.parameter(p);
  };
  ImageCoordinate ic(4, 768);
  std::shared_ptr<GroundCoordinate> gc0 = igc->ground_coordinate(ic);
  auto count = std::make_shared<CountObserver<Orbit>>();
  orb->add_observer(*count);
  std::shared_ptr<AirMspiIgc> igc2 = std::make_shared<AirMspiIgc>(
      orb, igc->camera(), g2, igc->dem_ptr(), dir + "3.l1b1.hdf5", 0, -1);
  BOOST_CHECK(orb->gimbal() == g2);
  BOOST_CHECK(igc2->gimbal() == g2);
  // The orbit told its observers, and dropped what it had cached
  BOOST_CHECK(count->count > 0);
  std::shared_ptr<GroundCoordinate> gc2 = igc2->ground_coordinate(ic);
  BOOST_CHECK(distance(*gc0, *gc2) > 1.0);
  // A change of the new gimbal's parameters reaches the orbit (the
  // old one no longer does)
  int c0 = count->count;
  bump(*g, 1.0);
  BOOST_CHECK_EQUAL(count->count, c0);
  bump(*g2, 1.0);
  BOOST_CHECK(count->count > c0);
  BOOST_CHECK(distance(*gc2, *igc2->ground_coordinate(ic)) > 1.0);
  // Setting the old gimbal back gives the old answer (before the
  // epsilon change above)
  bump(*g, -1.0);
  orb->gimbal(g);
  BOOST_CHECK(distance(*gc0, *igc->ground_coordinate(ic)) < 1e-3);
  BOOST_CHECK_THROW(orb->gimbal(std::shared_ptr<MspiGimbal>()), Exception);
#endif
}

BOOST_AUTO_TEST_SUITE_END()
