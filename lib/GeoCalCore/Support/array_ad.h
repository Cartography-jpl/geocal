#pragma once
#include "auto_derivative.h"
#include "geocal_exception.h"

// Turn on trace messages, useful for debugging problems with this class.
// #define ARRAY_AD_DIAGNOSTIC
#ifdef ARRAY_AD_DIAGNOSTIC
#define ARRAY_AD_DIAGNOSTIC_MSG std::cerr << "In " << __LINE__ << "\n"
#else
#define ARRAY_AD_DIAGNOSTIC_MSG
#endif

namespace GeoCal {
/****************************************************************/ /**
  The AutoDerivative<T> works well, and it works with blitz if you 
  create a blitz::Array<AutoDerivative<T>, D>, however the performance
  tends to be a bit poor for larger Arrays because of all the 
  temporaries that get created.

  This class keeps all the values together in one blitz::Array, and all 
  the gradients in one Jacobian blitz::Array. This is less flexible than
  a blitz::Array<AutoDerivative<T>, D>, but the peformance is much better.
  We can convert to and from AutoDerivative<T> as needed, so this gives us
  the best of both worlds - ArrayAd when we don't need the extra 
  functionality, convert to AutoDerivative<T> when needed.

  A note on the implementation, blitz doesn't handle Range::all() well with 
  a zero size array. So we always ensure that the Jacobian has at least 
  one column, even for constant values with the nvars = 0. We track if
  this is a constant separately.

  We can get odd floating point errors (particularly on Ubuntu), 
  if we copy garbage values. So even though we don't use the
  Jacobian, if the data is constant, we initialize it to 0.
  
*******************************************************************/

template<class T, int D> class ArrayAd : public Printable<ArrayAd<T, D>> {
public:
  // NOLINTNEXTLINE(google-explicit-constructor): an Array of AutoDerivative converts to ArrayAd
  ArrayAd(const blitz::Array<AutoDerivative<T>, D>& V)
    : val(V.shape()), jac(GeoCal::jacobian(V)), is_const(false)
  {
    ARRAY_AD_DIAGNOSTIC_MSG;
    if(number_variable() == 0)
      resize(V.shape(), 0);
    val = blitz::value(V);
  }
  ~ArrayAd() override = default;
  ArrayAd(const ArrayAd<T, D>& V) : val(V.val), jac(V.jac), is_const(V.is_const)
  {
    ARRAY_AD_DIAGNOSTIC_MSG;
  }
  ArrayAd& operator=(const ArrayAd<T, D>& V)
  {
    ARRAY_AD_DIAGNOSTIC_MSG;
    if(val.rows() == 0) { // Special handling for new empty objects
      val.reference(V.val.copy());
      jac.reference(V.jac.copy());
      is_const = V.is_const;
    } else {
      val = V.val;
      if(V.is_const) {
        if(!is_const)
          jac = 0;
      } else {
        // This is such a common error, add a check here.
        if(number_variable() != V.number_variable()) {
          Exception e;
          e << "Trying to assign Jacobian with " << V.number_variable()
            << " variables to size " << number_variable() << "\n";
          throw e;
        }
        jac = V.jac;
      }
    }
    return *this;
  }
  ArrayAd(const blitz::Array<T, D>& Val, const blitz::Array<T, D + 1>& Jac,
          bool Is_const = false, bool Force_copy = false)
    : val(Force_copy ? Val.copy() : Val), jac(Force_copy ? Jac.copy() : Jac),
      is_const(Is_const)
  {
    ARRAY_AD_DIAGNOSTIC_MSG;
    if(jac.extent(D) == 0) {
      is_const = true;
      blitz::TinyVector<int, D + 1> s2;
      for(int i = 0; i < D; ++i)
        s2(static_cast<unsigned int>(i)) =
            val.shape()(static_cast<unsigned int>(i));
      s2(D) = 1;
      jac.resize(s2);
      jac = 0;
    }
  }
  // NOLINTNEXTLINE(google-explicit-constructor): values convert to a constant ArrayAd
  ArrayAd(const blitz::Array<T, D>& Val, bool Force_copy = false)
    : val(Force_copy ? Val.copy() : Val), is_const(true)
  {
    ARRAY_AD_DIAGNOSTIC_MSG;
    blitz::TinyVector<int, D + 1> s2;
    for(int i = 0; i < D; ++i)
      s2(static_cast<unsigned int>(i)) =
          val.shape()(static_cast<unsigned int>(i));
    s2(D) = 1;
    jac.resize(s2);
    jac = 0;
  }
  ArrayAd() : val(0), jac(0, 1), is_const(false) {}
  ArrayAd(int n1, int nvar)
    : val(n1), jac(n1, std::max(nvar, 1)), is_const(nvar == 0)
  {
    static_assert(D == 1, "this constructor is for rank 1");
    // Zero, not uninitialized
    val = 0;
    jac = 0;
  }
  ArrayAd(int n1, int n2, int nvar)
    : val(n1, n2), jac(n1, n2, std::max(nvar, 1)), is_const(nvar == 0)
  {
    static_assert(D == 2, "this constructor is for rank 2");
    // Zero, not uninitialized
    val = 0;
    jac = 0;
  }
  ArrayAd(int n1, int n2, int n3, int nvar)
    : val(n1, n2, n3), jac(n1, n2, n3, std::max(nvar, 1)), is_const(nvar == 0)
  {
    static_assert(D == 3, "this constructor is for rank 3");
    // Zero, not uninitialized
    val = 0;
    jac = 0;
  }
  ArrayAd(int n1, int n2, int n3, int n4, int nvar)
    : val(n1, n2, n3, n4), jac(n1, n2, n3, n4, std::max(nvar, 1)),
      is_const(nvar == 0)
  {
    static_assert(D == 4, "this constructor is for rank 4");
    // Zero, not uninitialized
    val = 0;
    jac = 0;
  }
  ArrayAd(int n1, int n2, int n3, int n4, int n5, int nvar)
    : val(n1, n2, n3, n4, n5), jac(n1, n2, n3, n4, n5, std::max(nvar, 1)),
      is_const(nvar == 0)
  {
    static_assert(D == 5, "this constructor is for rank 5");
    // Zero, not uninitialized
    val = 0;
    jac = 0;
  }
  ArrayAd(const blitz::TinyVector<int, D>& Shape, int nvar)
    : val(Shape), is_const(nvar == 0)
  {
    blitz::TinyVector<int, D + 1> s2;
    for(int i = 0; i < D; ++i)
      s2(static_cast<unsigned int>(i)) = Shape(static_cast<unsigned int>(i));
    s2(D) = std::max(nvar, 1);
    jac.resize(s2);
    val = 0;
    jac = 0;
  }
  void print(std::ostream& Os) const
  {
    Os << "ArrayAd\n"
       << "  Value: " << value() << "\n"
       << "  Jacobian:\n";
    if constexpr(D + 1 <= 4)
      Os << jacobian() << "\n";
    else if constexpr(D == 4) {
      // Blitz only prints up to 4 dimensions, so print the Jacobian one
      // variable at a time.
      blitz::Range a = blitz::Range::all();
      for(int i = 0; i < jacobian().extent(D); ++i)
        Os << "  Variable " << i << ":\n" << jacobian()(a, a, a, a, i) << "\n";
    } else
      Os << "  (shape " << jacobian().shape() << ", too many dimensions to "
         << "print)\n";
  }

  void resize_number_variable(int nvar)
  {
    if(nvar == number_variable())
      return;
    blitz::TinyVector<int, D + 1> s2;
    for(int i = 0; i < D; ++i)
      s2(static_cast<unsigned int>(i)) =
          val.shape()(static_cast<unsigned int>(i));
    s2(D) = std::max(nvar, 1);
    jac.resize(s2);
    jac = 0;
    is_const = (nvar == 0);
  }
  void resize(const blitz::TinyVector<int, D>& Shape, int nvar)
  {
    val.resize(Shape);
    is_const = (nvar == 0);
    blitz::TinyVector<int, D + 1> s2;
    for(int i = 0; i < D; ++i)
      s2(static_cast<unsigned int>(i)) = Shape(static_cast<unsigned int>(i));
    s2(D) = std::max(nvar, 1);
    jac.resize(s2);
    if(is_const)
      jac = 0;
  }
  void resize(int n1, int nvar)
  {
    static_assert(D == 1, "this resize is for rank 1");
    val.resize(n1);
    jac.resize(n1, std::max(nvar, 1));
    is_const = (nvar == 0);
    if(is_const)
      jac = 0;
  }
  void resize(int n1, int n2, int nvar)
  {
    static_assert(D == 2, "this resize is for rank 2");
    val.resize(n1, n2);
    jac.resize(n1, n2, std::max(nvar, 1));
    is_const = (nvar == 0);
    if(is_const)
      jac = 0;
  }
  void resize(int n1, int n2, int n3, int nvar)
  {
    static_assert(D == 3, "this resize is for rank 3");
    val.resize(n1, n2, n3);
    jac.resize(n1, n2, n3, std::max(nvar, 1));
    is_const = (nvar == 0);
    if(is_const)
      jac = 0;
  }
  void resize(int n1, int n2, int n3, int n4, int nvar)
  {
    static_assert(D == 4, "this resize is for rank 4");
    val.resize(n1, n2, n3, n4);
    jac.resize(n1, n2, n3, n4, std::max(nvar, 1));
    is_const = (nvar == 0);
    if(is_const)
      jac = 0;
  }
  void resize(int n1, int n2, int n3, int n4, int n5, int nvar)
  {
    static_assert(D == 5, "this resize is for rank 5");
    val.resize(n1, n2, n3, n4, n5);
    jac.resize(n1, n2, n3, n4, n5, std::max(nvar, 1));
    is_const = (nvar == 0);
    if(is_const)
      jac = 0;
  }
  AutoDerivativeRef<T> operator()(int i1)
  {
    if(is_const)
      return AutoDerivativeRef<T>(val(i1));
    else
      return AutoDerivativeRef<T>(val(i1), jac(i1, blitz::Range::all()));
  }
  AutoDerivativeRef<T> operator()(int i1, int i2)
  {
    if(is_const)
      return AutoDerivativeRef<T>(val(i1, i2));
    else
      return AutoDerivativeRef<T>(val(i1, i2),
                                  jac(i1, i2, blitz::Range::all()));
  }
  AutoDerivativeRef<T> operator()(int i1, int i2, int i3)
  {
    if(is_const)
      return AutoDerivativeRef<T>(val(i1, i2, i3));
    else
      return AutoDerivativeRef<T>(val(i1, i2, i3),
                                  jac(i1, i2, i3, blitz::Range::all()));
  }
  AutoDerivativeRef<T> operator()(int i1, int i2, int i3, int i4)
  {
    if(is_const)
      return AutoDerivativeRef<T>(val(i1, i2, i3, i4));
    else
      return AutoDerivativeRef<T>(val(i1, i2, i3, i4),
                                  jac(i1, i2, i3, i4, blitz::Range::all()));
  }
  AutoDerivativeRef<T> operator()(int i1, int i2, int i3, int i4, int i5)
  {
    if(is_const)
      return AutoDerivativeRef<T>(val(i1, i2, i3, i4, i5));
    else
      return AutoDerivativeRef<T>(val(i1, i2, i3, i4, i5),
                                  jac(i1, i2, i3, i4, i5, blitz::Range::all()));
  }
  AutoDerivative<T> operator()(int i1) const
  {
    if(is_const)
      return AutoDerivative<T>(val(i1));
    else
      return AutoDerivative<T>(val(i1), jac(i1, blitz::Range::all()));
  }
  AutoDerivative<T> operator()(int i1, int i2) const
  {
    if(is_const)
      return AutoDerivative<T>(val(i1, i2));
    else
      return AutoDerivative<T>(val(i1, i2), jac(i1, i2, blitz::Range::all()));
  }
  AutoDerivative<T> operator()(int i1, int i2, int i3) const
  {
    if(is_const)
      return AutoDerivative<T>(val(i1, i2, i3));
    else
      return AutoDerivative<T>(val(i1, i2, i3),
                               jac(i1, i2, i3, blitz::Range::all()));
  }
  AutoDerivative<T> operator()(int i1, int i2, int i3, int i4) const
  {
    if(is_const)
      return AutoDerivative<T>(val(i1, i2, i3, i4));
    else
      return AutoDerivative<T>(val(i1, i2, i3, i4),
                               jac(i1, i2, i3, i4, blitz::Range::all()));
  }
  AutoDerivative<T> operator()(int i1, int i2, int i3, int i4, int i5) const
  {
    if(is_const)
      return AutoDerivative<T>(val(i1, i2, i3, i4, i5));
    else
      return AutoDerivative<T>(val(i1, i2, i3, i4, i5),
                               jac(i1, i2, i3, i4, i5, blitz::Range::all()));
  }
  const blitz::Array<T, D>& value() const { return val; }
  const blitz::Array<T, D + 1> jacobian() const
  {
    if(is_const)
      return blitz::Array<T, D + 1>();
    return jac;
  }
  blitz::Array<T, D>& value() { return val; }
  blitz::Array<T, D + 1>& jacobian() { return jac; }
  blitz::Array<AutoDerivative<T>, D> to_array() const
  {
    if(!is_const)
      return auto_derivative(val, jac);
    blitz::Array<AutoDerivative<T>, D> res(val.shape());
    res = auto_derivative(val);
    return res;
  }
  ArrayAd& operator=(const blitz::Array<T, D>& V)
  {
    ARRAY_AD_DIAGNOSTIC_MSG;
    val = V;
    jac = 0;
    return *this;
  }
  ArrayAd& operator=(const T& V)
  {
    ARRAY_AD_DIAGNOSTIC_MSG;
    val = V;
    jac = 0;
    return *this;
  }
  ArrayAd& operator=(const AutoDerivative<T>& V)
  {
    ARRAY_AD_DIAGNOSTIC_MSG;
    val = V.value();
    blitz::IndexPlaceholder<D> ig;
    if(!is_constant())
      jac = V.gradient()(ig);
    return *this;
  }
  ArrayAd<T, 1> operator()(const blitz::Range& r1) const
  {
    return ArrayAd<T, 1>(val(r1), jac(r1, blitz::Range::all()), is_const);
  }
  template<typename T1, typename T2>
  ArrayAd<T, blitz::SliceInfo<T, T1, T2>::rank> operator()(const T1& r1,
                                                           const T2& r2) const
  {
    return ArrayAd<T, blitz::SliceInfo<T, T1, T2>::rank>(
        val(r1, r2), jac(r1, r2, blitz::Range::all()), is_const);
  }
  template<typename T1, typename T2, typename T3>
  ArrayAd<T, blitz::SliceInfo<T, T1, T2, T3>::rank>
  operator()(T1 r1, T2 r2, const T3& r3) const
  {
    return ArrayAd<T, blitz::SliceInfo<T, T1, T2, T3>::rank>(
        val(r1, r2, r3), jac(r1, r2, r3, blitz::Range::all()), is_const);
  }
  template<typename T1, typename T2, typename T3, typename T4>
  ArrayAd<T, blitz::SliceInfo<T, T1, T2, T3, T4>::rank>
  operator()(T1 r1, T2 r2, T3 r3, const T4& r4) const
  {
    return ArrayAd<T, blitz::SliceInfo<T, T1, T2, T3, T4>::rank>(
        val(r1, r2, r3, r4), jac(r1, r2, r3, r4, blitz::Range::all()),
        is_const);
  }
  template<typename T1, typename T2, typename T3, typename T4, typename T5>
  ArrayAd<T, blitz::SliceInfo<T, T1, T2, T3, T4, T5>::rank>
  operator()(T1 r1, T2 r2, T3 r3, T4 r4, const T5& r5) const
  {
    return ArrayAd<T, blitz::SliceInfo<T, T1, T2, T3, T4, T5>::rank>(
        val(r1, r2, r3, r4, r5), jac(r1, r2, r3, r4, r5, blitz::Range::all()),
        is_const);
  }
  int rows() const { return val.rows(); }
  int cols() const { return val.cols(); }
  int depth() const { return val.depth(); }
  bool is_constant() const { return is_const; }
  void reference(const ArrayAd<T, D>& V)
  {
    // blitz's reference of an array to itself frees its memory first
    if(&V == this)
      return;
    val.reference(V.val);
    jac.reference(V.jac);
    is_const = V.is_const;
  }
  ArrayAd<T, D> copy() const
  {
    return ArrayAd<T, D>(val.copy(), jac.copy(), is_const);
  }
  int number_variable() const
  {
    if(is_const)
      return 0;
    else
      return jac.extent(D);
  }
  const blitz::TinyVector<int, D>& shape() const { return val.shape(); }
private:
  blitz::Array<T, D> val;
  blitz::Array<T, D + 1> jac;
  bool is_const;
  GEOCAL_SERIALIZABLE();
};
// Can extend this to other types as needed.
using ArrayAd_1d = ArrayAd<double, 1>;
using ArrayAd_2d = ArrayAd<double, 2>;
using ArrayAd_3d = ArrayAd<double, 3>;
using ArrayAd_4d = ArrayAd<double, 4>;

}

GEOCAL_EXPORT_KEY(ArrayAd_1d);
GEOCAL_EXPORT_KEY(ArrayAd_2d);
GEOCAL_EXPORT_KEY(ArrayAd_3d);
GEOCAL_EXPORT_KEY(ArrayAd_4d);
