#ifndef FUNCTOR_H
#define FUNCTOR_H
#include "printable.h"
#include <blitz/array.h>

namespace GeoCal {
/****************************************************************/ /**
  This is a general Functor (Function object). This maps a type T to 
  type S. We have typedefs for common mappings.
*******************************************************************/

template<class T, class S> class Functor : public Printable<Functor<T, S>> {
public:
  //-----------------------------------------------------------------------
  /// Destructor
  //-----------------------------------------------------------------------

  ~Functor() override = default;

  //-----------------------------------------------------------------------
  /// Mapping operator. This takes a T to an S.
  //-----------------------------------------------------------------------

  virtual S operator()(const T& X) const = 0;

  void print(std::ostream& os) const { os << "Functor"; }
private:
  GEOCAL_SERIALIZABLE();
};

/****************************************************************/ /**
  Mapping from a double to a double
*******************************************************************/
using DFunctor = Functor<double, double>;

/****************************************************************/ /**
  Mapping from a vector to a vector
*******************************************************************/
using VFunctor = Functor<blitz::Array<double, 1>, blitz::Array<double, 1>>;
}

GEOCAL_EXPORT_KEY(DFunctor);
GEOCAL_EXPORT_KEY(VFunctor);
#endif
