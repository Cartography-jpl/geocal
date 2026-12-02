#include "unit_test_support.h"
#include "did_datum.h"
#include "geodetic.h"
#include "memory_map_array.h"

using namespace GeoCal;

BOOST_FIXTURE_TEST_SUITE(did_datum, GlobalFixture)

BOOST_AUTO_TEST_CASE(basic_test)
{
  try {
    DidDatum datum("/data/bank/anc/DID/MeanSeaLevel/current/geoid_2160h_4320w.half");
    BOOST_CHECK_CLOSE(datum.undulation(Geodetic(40, -100, 0)), -25.0, 1e-4);
    BOOST_CHECK_CLOSE(datum.undulation(Geodetic(40, -89.9, 0)), -34.0, 1e-4);
    BOOST_CHECK_CLOSE(datum.undulation(Geodetic(40, -79.9, 0)), -33.0, 1e-4);
    BOOST_CHECK_CLOSE(datum.undulation(Geodetic(40, -69.9, 0)), -34.0, 1e-4);
    BOOST_CHECK_CLOSE(datum.undulation(Geodetic(40, -59.9, 0)), -25.0, 1e-4);
  } catch(const Exception&) {
    // Don't worry if we can't find the data.
  }
}

BOOST_AUTO_TEST_CASE(poles_and_date_line)
{
  // Bug hunt finding 56 (the DidDatum part): latitude -90 and longitude
  // 180 gave a row or column past the data. A synthetic file with every
  // point 7.
  std::string fname = "test_out/did_datum_synthetic.half";
  {
    MemoryMapArray<char, 3> m(fname, boost::extents[2160][4320][2],
			      MemoryMapArray<char, 3>::CREATE);
    for(int i = 0; i < 2160; ++i)
      for(int j = 0; j < 4320; ++j) {
	m.data()[i][j][0] = 0;
	m.data()[i][j][1] = 7;
      }
    m.flush();
  }
  DidDatum datum(fname);
  BOOST_CHECK_EQUAL(datum.undulation(Geodetic(-90, 180, 0)), 7.0);
  BOOST_CHECK_EQUAL(datum.undulation(Geodetic(90, -180, 0)), 7.0);
  BOOST_CHECK_EQUAL(datum.undulation(Geodetic(-90, -180, 0)), 7.0);
  BOOST_CHECK_EQUAL(datum.undulation(Geodetic(0, 180, 0)), 7.0);
  BOOST_CHECK_EQUAL(datum.undulation(Geodetic(0, 179.99, 0)), 7.0);
}

BOOST_AUTO_TEST_CASE(serialization)
{
  if(!have_serialize_supported())
    return;

  boost::shared_ptr<Datum> datum;
  try {
    datum.reset(new DidDatum("/data/bank/anc/DID/MeanSeaLevel/current/geoid_2160h_4320w.half"));
  } catch(const Exception&) {
    // Don't worry if we can't find the data.
  }
  if(!datum)
    return;
  std::string d = serialize_write_string(datum);
  if(false)
    std::cerr << d;
  boost::shared_ptr<DidDatum> datumr = 
    serialize_read_string<DidDatum>(d);
  BOOST_CHECK_CLOSE(datumr->undulation(Geodetic(40, -100, 0)), -25.0, 1e-4);
  BOOST_CHECK_CLOSE(datumr->undulation(Geodetic(40, -89.9, 0)), -34.0, 1e-4);
  BOOST_CHECK_CLOSE(datumr->undulation(Geodetic(40, -79.9, 0)), -33.0, 1e-4);
  BOOST_CHECK_CLOSE(datumr->undulation(Geodetic(40, -69.9, 0)), -34.0, 1e-4);
  BOOST_CHECK_CLOSE(datumr->undulation(Geodetic(40, -59.9, 0)), -25.0, 1e-4);
}

BOOST_AUTO_TEST_SUITE_END()
