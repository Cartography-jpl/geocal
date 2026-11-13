#include "blitz_array_serialize_support.h"
#include "geocal_serialize_support.h"
#include "geocal_exception.h"

#ifdef GEOCAL_HAVE_BOOST_SERIALIZATION
#include <boost/serialization/array.hpp>

namespace {
// The data to write, in row-major order. Column-major, reversed and
// strided arrays used to be written in memory order (or refused, if not
// contiguous), which read back scrambled. We copy those to a row-major
// array with the same bounds.
template<class T, int N>
blitz::Array<T, N> row_major(const blitz::Array<T, N>& A)
{
  bool ok = A.isStorageContiguous();
  for(int i = 0; i < N; ++i)
    if(A.ordering(i) != N - 1 - i || !A.isRankStoredAscending(i))
      ok = false;
  if(ok)
    return A;
  blitz::Array<T, N> res(A.lbound(), A.extent());
  res = A;
  return res;
}
}

template<class Archive, class T>
void boost::serialization::save(Archive& ar, const blitz::Array<T, 1>& A, 
			      const unsigned UNUSED(version)) 
{
  using boost::serialization::make_array;
  blitz::Array<T, 1> Ac = row_major(A);
  int size = A.rows();
  ar << GEOCAL_NVP(size);
  if(A.size() > 0)
    ar << GEOCAL_NVP2("data", make_array(Ac.data(), Ac.size()));
}

template<typename Archive, class T>
void boost::serialization::load(Archive& ar, blitz::Array<T, 1>& A, 
				const unsigned UNUSED(version)) 
{
  using boost::serialization::make_array;
  int size;
  ar >> GEOCAL_NVP(size);
  // A new row-major array (a column-major target was scrambled)
  A.reference(blitz::Array<T, 1>(size));
  if(A.size() > 0)
    ar >> GEOCAL_NVP2("data", make_array(A.data(), A.size()));
}

template<class Archive, class T>
void boost::serialization::save(Archive& ar, const blitz::Array<T, 2>& A, 
			      const unsigned UNUSED(version)) 
{
  using boost::serialization::make_array;
  blitz::Array<T, 2> Ac = row_major(A);
  int rows = A.rows();
  int cols = A.cols();
  ar << GEOCAL_NVP(rows) << GEOCAL_NVP(cols);
  if(A.size() > 0)
    ar << GEOCAL_NVP2("data", make_array(Ac.data(), Ac.size()));
}

template<typename Archive, class T>
void boost::serialization::load(Archive& ar, blitz::Array<T, 2>& A, 
				const unsigned UNUSED(version)) 
{
  using boost::serialization::make_array;
  int rows, cols;
  ar >> GEOCAL_NVP(rows) >> GEOCAL_NVP(cols);
  // A new row-major array (a column-major target was scrambled)
  A.reference(blitz::Array<T, 2>(rows, cols));
  if(A.size() > 0)
    ar >> GEOCAL_NVP2("data", make_array(A.data(), A.size()));
}

template<class Archive, class T>
void boost::serialization::save(Archive& ar, const blitz::Array<T, 3>& A, 
			      const unsigned UNUSED(version)) 
{
  using boost::serialization::make_array;
  blitz::Array<T, 3> Ac = row_major(A);
  int rows = A.rows();
  int cols = A.cols();
  int depth = A.depth();
  ar << GEOCAL_NVP(rows) << GEOCAL_NVP(cols) << GEOCAL_NVP(depth);
  if(A.size() > 0)
    ar << GEOCAL_NVP2("data", make_array(Ac.data(), Ac.size()));
}

template<typename Archive, class T>
void boost::serialization::load(Archive& ar, blitz::Array<T, 3>& A, 
				const unsigned UNUSED(version)) 
{
  using boost::serialization::make_array;
  int rows, cols, depth;
  ar >> GEOCAL_NVP(rows) >> GEOCAL_NVP(cols) >> GEOCAL_NVP(depth);
  // A new row-major array (a column-major target was scrambled)
  A.reference(blitz::Array<T, 3>(rows, cols, depth));
  if(A.size() > 0)
    ar >> GEOCAL_NVP2("data", make_array(A.data(), A.size()));
}

template<class Archive, class T>
void boost::serialization::save(Archive& ar, const blitz::Array<T, 4>& A, 
			      const unsigned UNUSED(version)) 
{
  using boost::serialization::make_array;
  blitz::Array<T, 4> Ac = row_major(A);
  int shp0 = A.shape()(0);
  int shp1 = A.shape()(1);
  int shp2 = A.shape()(2);
  int shp3 = A.shape()(3);
  ar << GEOCAL_NVP(shp0) << GEOCAL_NVP(shp1) << GEOCAL_NVP(shp2)
     << GEOCAL_NVP(shp3);
  if(A.size() > 0)
    ar << GEOCAL_NVP2("data", make_array(Ac.data(), Ac.size()));
}

template<typename Archive, class T>
void boost::serialization::load(Archive& ar, blitz::Array<T, 4>& A, 
				const unsigned UNUSED(version)) 
{
  using boost::serialization::make_array;
  blitz::TinyVector<int, 4> shp;
  ar >> GEOCAL_NVP2("shp0", shp(0)) 
     >> GEOCAL_NVP2("shp1", shp(1)) 
     >> GEOCAL_NVP2("shp2", shp(2)) 
     >> GEOCAL_NVP2("shp3", shp(3));
  // A new row-major array (a column-major target was scrambled)
  A.reference(blitz::Array<T, 4>(shp));
  if(A.size() > 0)
    ar >> GEOCAL_NVP2("data", make_array(A.data(), A.size()));
}

template<class Archive, class T>
void boost::serialization::save(Archive& ar, const blitz::Array<T, 5>& A, 
			      const unsigned UNUSED(version)) 
{
  using boost::serialization::make_array;
  blitz::Array<T, 5> Ac = row_major(A);
  int shp0 = A.shape()(0);
  int shp1 = A.shape()(1);
  int shp2 = A.shape()(2);
  int shp3 = A.shape()(3);
  int shp4 = A.shape()(4);
  ar << GEOCAL_NVP(shp0) << GEOCAL_NVP(shp1) << GEOCAL_NVP(shp2)
     << GEOCAL_NVP(shp3) << GEOCAL_NVP(shp4);
  if(A.size() > 0)
    ar << GEOCAL_NVP2("data", make_array(Ac.data(), Ac.size()));
}

template<typename Archive, class T>
void boost::serialization::load(Archive& ar, blitz::Array<T, 5>& A, 
				const unsigned UNUSED(version)) 
{
  using boost::serialization::make_array;
  blitz::TinyVector<int, 5> shp;
  ar >> GEOCAL_NVP2("shp0", shp(0)) 
     >> GEOCAL_NVP2("shp1", shp(1)) 
     >> GEOCAL_NVP2("shp2", shp(2)) 
     >> GEOCAL_NVP2("shp3", shp(3))
     >> GEOCAL_NVP2("shp4", shp(4));
  // A new row-major array (a column-major target was scrambled)
  A.reference(blitz::Array<T, 5>(shp));
  if(A.size() > 0)
    ar >> GEOCAL_NVP2("data", make_array(A.data(), A.size()));
}

template void boost::serialization::load(polymorphic_iarchive& ar, 
					 blitz::Array<double, 1>& A, 
					 const unsigned version);
template void boost::serialization::save(polymorphic_oarchive& ar, 
					 const blitz::Array<double, 1>& A, 
					 const unsigned version);

template void boost::serialization::load(polymorphic_iarchive& ar, 
					 blitz::Array<double, 2>& A, 
					 const unsigned version);
template void boost::serialization::save(polymorphic_oarchive& ar, 
					 const blitz::Array<double, 2>& A, 
					 const unsigned version);

template void boost::serialization::load(polymorphic_iarchive& ar, 
					 blitz::Array<double, 3>& A, 
					 const unsigned version);
template void boost::serialization::save(polymorphic_oarchive& ar, 
					 const blitz::Array<double, 3>& A, 
					 const unsigned version);

template void boost::serialization::load(polymorphic_iarchive& ar, 
					 blitz::Array<double, 4>& A, 
					 const unsigned version);
template void boost::serialization::save(polymorphic_oarchive& ar, 
					 const blitz::Array<double, 4>& A, 
					 const unsigned version);

template void boost::serialization::load(polymorphic_iarchive& ar, 
					 blitz::Array<double, 5>& A, 
					 const unsigned version);
template void boost::serialization::save(polymorphic_oarchive& ar, 
					 const blitz::Array<double, 5>& A, 
					 const unsigned version);

template void boost::serialization::load(polymorphic_iarchive& ar, 
					 blitz::Array<float, 1>& A, 
					 const unsigned version);
template void boost::serialization::save(polymorphic_oarchive& ar, 
					 const blitz::Array<float, 1>& A, 
					 const unsigned version);

template void boost::serialization::load(polymorphic_iarchive& ar, 
					 blitz::Array<float, 2>& A, 
					 const unsigned version);
template void boost::serialization::save(polymorphic_oarchive& ar, 
					 const blitz::Array<float, 2>& A, 
					 const unsigned version);

template void boost::serialization::load(polymorphic_iarchive& ar, 
					 blitz::Array<float, 3>& A, 
					 const unsigned version);
template void boost::serialization::save(polymorphic_oarchive& ar, 
					 const blitz::Array<float, 3>& A, 
					 const unsigned version);

template void boost::serialization::load(polymorphic_iarchive& ar, 
					 blitz::Array<float, 4>& A, 
					 const unsigned version);
template void boost::serialization::save(polymorphic_oarchive& ar, 
					 const blitz::Array<float, 4>& A, 
					 const unsigned version);

template void boost::serialization::load(polymorphic_iarchive& ar, 
					 blitz::Array<float, 5>& A, 
					 const unsigned version);
template void boost::serialization::save(polymorphic_oarchive& ar, 
					 const blitz::Array<float, 5>& A, 
					 const unsigned version);

template void boost::serialization::load(polymorphic_iarchive& ar, 
					 blitz::Array<std::string, 1>& A, 
					 const unsigned version);
template void boost::serialization::save(polymorphic_oarchive& ar, 
					 const blitz::Array<std::string, 1>& A, 
					 const unsigned version);

template void boost::serialization::load(polymorphic_iarchive& ar, 
					 blitz::Array<std::string, 2>& A, 
					 const unsigned version);
template void boost::serialization::save(polymorphic_oarchive& ar, 
					 const blitz::Array<std::string, 2>& A, 
					 const unsigned version);

template void boost::serialization::load(polymorphic_iarchive& ar, 
					 blitz::Array<int, 1>& A, 
					 const unsigned version);
template void boost::serialization::save(polymorphic_oarchive& ar, 
					 const blitz::Array<int, 1>& A, 
					 const unsigned version);
template void boost::serialization::load(polymorphic_iarchive& ar, 
					 blitz::Array<int, 2>& A, 
					 const unsigned version);
template void boost::serialization::save(polymorphic_oarchive& ar, 
					 const blitz::Array<int, 2>& A, 
					 const unsigned version);
template void boost::serialization::load(polymorphic_iarchive& ar, 
					 blitz::Array<int, 3>& A, 
					 const unsigned version);
template void boost::serialization::save(polymorphic_oarchive& ar, 
					 const blitz::Array<int, 3>& A, 
					 const unsigned version);
template void boost::serialization::load(polymorphic_iarchive& ar, 
					 blitz::Array<int, 4>& A, 
					 const unsigned version);
template void boost::serialization::save(polymorphic_oarchive& ar, 
					 const blitz::Array<int, 4>& A, 
					 const unsigned version);
template void boost::serialization::load(polymorphic_iarchive& ar, 
					 blitz::Array<int, 5>& A, 
					 const unsigned version);
template void boost::serialization::save(polymorphic_oarchive& ar, 
					 const blitz::Array<int, 5>& A, 
					 const unsigned version);

template void boost::serialization::load(polymorphic_iarchive& ar, 
					 blitz::Array<bool, 1>& A, 
					 const unsigned version);
template void boost::serialization::save(polymorphic_oarchive& ar, 
					 const blitz::Array<bool, 1>& A, 
					 const unsigned version);
template void boost::serialization::load(polymorphic_iarchive& ar, 
					 blitz::Array<bool, 2>& A, 
					 const unsigned version);
template void boost::serialization::save(polymorphic_oarchive& ar, 
					 const blitz::Array<bool, 2>& A, 
					 const unsigned version);
template void boost::serialization::load(polymorphic_iarchive& ar, 
					 blitz::Array<bool, 3>& A, 
					 const unsigned version);
template void boost::serialization::save(polymorphic_oarchive& ar, 
					 const blitz::Array<bool, 3>& A, 
					 const unsigned version);
template void boost::serialization::load(polymorphic_iarchive& ar, 
					 blitz::Array<bool, 4>& A, 
					 const unsigned version);
template void boost::serialization::save(polymorphic_oarchive& ar, 
					 const blitz::Array<bool, 4>& A, 
					 const unsigned version);
template void boost::serialization::load(polymorphic_iarchive& ar, 
					 blitz::Array<bool, 5>& A, 
					 const unsigned version);
template void boost::serialization::save(polymorphic_oarchive& ar, 
					 const blitz::Array<bool, 5>& A, 
					 const unsigned version);

template void boost::serialization::load(polymorphic_iarchive& ar, 
					 blitz::Array<unsigned int, 1>& A, 
					 const unsigned version);
template void boost::serialization::save(polymorphic_oarchive& ar, 
					 const blitz::Array<unsigned int, 1>& A, 
					 const unsigned version);
template void boost::serialization::load(polymorphic_iarchive& ar, 
					 blitz::Array<unsigned int, 2>& A, 
					 const unsigned version);
template void boost::serialization::save(polymorphic_oarchive& ar, 
					 const blitz::Array<unsigned int, 2>& A, 
					 const unsigned version);
template void boost::serialization::load(polymorphic_iarchive& ar, 
					 blitz::Array<unsigned int, 3>& A, 
					 const unsigned version);
template void boost::serialization::save(polymorphic_oarchive& ar, 
					 const blitz::Array<unsigned int, 3>& A, 
					 const unsigned version);
template void boost::serialization::load(polymorphic_iarchive& ar, 
					 blitz::Array<unsigned int, 4>& A, 
					 const unsigned version);
template void boost::serialization::save(polymorphic_oarchive& ar, 
					 const blitz::Array<unsigned int, 4>& A, 
					 const unsigned version);
template void boost::serialization::load(polymorphic_iarchive& ar, 
					 blitz::Array<unsigned int, 5>& A, 
					 const unsigned version);
template void boost::serialization::save(polymorphic_oarchive& ar, 
					 const blitz::Array<unsigned int, 5>& A, 
					 const unsigned version);

template void boost::serialization::load(polymorphic_iarchive& ar, 
					 blitz::Array<short int, 1>& A, 
					 const unsigned version);
template void boost::serialization::save(polymorphic_oarchive& ar, 
					 const blitz::Array<short int, 1>& A, 
					 const unsigned version);
template void boost::serialization::load(polymorphic_iarchive& ar, 
					 blitz::Array<short int, 2>& A, 
					 const unsigned version);
template void boost::serialization::save(polymorphic_oarchive& ar, 
					 const blitz::Array<short int, 2>& A, 
					 const unsigned version);
template void boost::serialization::load(polymorphic_iarchive& ar, 
					 blitz::Array<short int, 3>& A, 
					 const unsigned version);
template void boost::serialization::save(polymorphic_oarchive& ar, 
					 const blitz::Array<short int, 3>& A, 
					 const unsigned version);
template void boost::serialization::load(polymorphic_iarchive& ar, 
					 blitz::Array<short int, 4>& A, 
					 const unsigned version);
template void boost::serialization::save(polymorphic_oarchive& ar, 
					 const blitz::Array<short int, 4>& A, 
					 const unsigned version);
template void boost::serialization::load(polymorphic_iarchive& ar, 
					 blitz::Array<short int, 5>& A, 
					 const unsigned version);
template void boost::serialization::save(polymorphic_oarchive& ar, 
					 const blitz::Array<short int, 5>& A, 
					 const unsigned version);

template void boost::serialization::load(polymorphic_iarchive& ar, 
					 blitz::Array<unsigned short int, 1>& A, 
					 const unsigned version);
template void boost::serialization::save(polymorphic_oarchive& ar, 
					 const blitz::Array<unsigned short int, 1>& A, 
					 const unsigned version);
template void boost::serialization::load(polymorphic_iarchive& ar, 
					 blitz::Array<unsigned short int, 2>& A, 
					 const unsigned version);
template void boost::serialization::save(polymorphic_oarchive& ar, 
					 const blitz::Array<unsigned short int, 2>& A, 
					 const unsigned version);
template void boost::serialization::load(polymorphic_iarchive& ar, 
					 blitz::Array<unsigned short int, 3>& A, 
					 const unsigned version);
template void boost::serialization::save(polymorphic_oarchive& ar, 
					 const blitz::Array<unsigned short int, 3>& A, 
					 const unsigned version);
template void boost::serialization::load(polymorphic_iarchive& ar, 
					 blitz::Array<unsigned short int, 4>& A, 
					 const unsigned version);
template void boost::serialization::save(polymorphic_oarchive& ar, 
					 const blitz::Array<unsigned short int, 4>& A, 
					 const unsigned version);
template void boost::serialization::load(polymorphic_iarchive& ar, 
					 blitz::Array<unsigned short int, 5>& A, 
					 const unsigned version);
template void boost::serialization::save(polymorphic_oarchive& ar, 
					 const blitz::Array<unsigned short int, 5>& A, 
					 const unsigned version);

template void boost::serialization::load(polymorphic_iarchive& ar, 
					 blitz::Array<GeoCal::Time, 1>& A, 
					 const unsigned version);
template void boost::serialization::save(polymorphic_oarchive& ar, 
				 const blitz::Array<GeoCal::Time, 1>& A, 
				 const unsigned version);

#endif
