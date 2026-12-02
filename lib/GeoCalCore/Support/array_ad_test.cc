#include "array_ad.h"
#include "unit_test_support.h"
#include "derivative_test_support.h"
#include <memory>

using namespace GeoCal;
using namespace blitz;

BOOST_FIXTURE_TEST_SUITE(array_ad, GlobalFixture)

BOOST_AUTO_TEST_CASE(basic_test)
{
  ArrayAd<double, 2> ad(2, 3, 4);
  ad(0, 1) = AutoDerivative<double>(3, 1, 4);
  ad(0, 2) = 5;
  BOOST_CHECK_CLOSE(ad.value()(0, 1), 3.0, 1e-8);
  BOOST_CHECK_CLOSE(ad.value()(0, 2), 5.0, 1e-8);
  Array<double, 1> grad_expect(4);
  grad_expect = 0, 1, 0, 0;
  BOOST_CHECK_MATRIX_CLOSE(ad.jacobian()(0, 1, Range::all()), grad_expect);
  grad_expect = 0;
  BOOST_CHECK_MATRIX_CLOSE(ad.jacobian()(0, 2, Range::all()), grad_expect);
}

BOOST_AUTO_TEST_CASE(serialize)
{
  if(!have_serialize_supported())
    return;
  std::shared_ptr<ArrayAd<double, 1>> ad =
      std::make_shared<ArrayAd<double, 1>>(2, 4);
  (*ad)(0) = AutoDerivative<double>(3, 1, 4);
  (*ad)(1) = AutoDerivative<double>(5, 2, 4);
  std::string d = serialize_write_string(ad);
  if(false)
    // Can dump to screen, if we want to see the text
    std::cerr << d;
  std::shared_ptr<ArrayAd<double, 1>> adr =
      serialize_read_string<ArrayAd<double, 1>>(d);
  BOOST_CHECK_MATRIX_CLOSE(adr->value(), ad->value());
  BOOST_CHECK_MATRIX_CLOSE(adr->jacobian(), ad->jacobian());
}

using AD = AutoDerivative<double>;

BOOST_AUTO_TEST_CASE(constructors)
{
  // From a blitz array of AutoDerivative
  blitz::Array<AD, 1> a(3);
  a(0) = AD(1.0, 0, 2);
  a(1) = AD(2.0, 1, 2);
  a(2) = AD(3.0);
  ArrayAd<double, 1> ad(a);
  BOOST_CHECK_EQUAL(ad.rows(), 3);
  BOOST_CHECK_EQUAL(ad.number_variable(), 2);
  BOOST_CHECK(!ad.is_constant());
  BOOST_CHECK_EQUAL(ad.value()(2), 3.0);
  BOOST_CHECK_EQUAL(ad.jacobian()(0, 0), 1.0);
  BOOST_CHECK_EQUAL(ad.jacobian()(1, 1), 1.0);
  BOOST_CHECK_EQUAL(ad.jacobian()(2, 0), 0.0);
  // All constant AutoDerivative gives a 0 variable ArrayAd
  blitz::Array<AD, 1> ac(2);
  ac = AD(4.0);
  ArrayAd<double, 1> adc(ac);
  BOOST_CHECK_EQUAL(adc.number_variable(), 0);
  BOOST_CHECK_EQUAL(adc.value()(1), 4.0);
  // From value and jacobian
  blitz::Array<double, 1> v(2);
  v = 1.0, 2.0;
  blitz::Array<double, 2> j(2, 3);
  j = 1, 2, 3, 4, 5, 6;
  ArrayAd<double, 1> adj(v, j);
  BOOST_CHECK_EQUAL(adj.number_variable(), 3);
  BOOST_CHECK_EQUAL(adj.jacobian()(1, 2), 6.0);
  // Force copy
  ArrayAd<double, 1> adjc(v, j, false, true);
  v(0) = 100.0;
  j(0, 0) = 100.0;
  BOOST_CHECK_EQUAL(adjc.value()(0), 1.0);
  BOOST_CHECK_EQUAL(adjc.jacobian()(0, 0), 1.0);
  // Without force copy we have a reference
  BOOST_CHECK_EQUAL(adj.value()(0), 100.0);
  // Empty jacobian
  blitz::Array<double, 2> jz(2, 0);
  ArrayAd<double, 1> adz(v, jz);
  BOOST_CHECK_EQUAL(adz.number_variable(), 0);
  // Constant, from only values
  ArrayAd<double, 1> adv(v);
  BOOST_CHECK(adv.is_constant());
  BOOST_CHECK_EQUAL(adv.number_variable(), 0);
  BOOST_CHECK_EQUAL(adv.value()(1), 2.0);
  const ArrayAd<double, 1>& cadv = adv;
  BOOST_CHECK_EQUAL(cadv.jacobian().size(), 0);
  ArrayAd<double, 1> advc(v, true);
  v(1) = -5.0;
  BOOST_CHECK_EQUAL(advc.value()(1), 2.0);
  // Default
  ArrayAd<double, 1> ade;
  BOOST_CHECK_EQUAL(ade.rows(), 0);
  // Sizes for each dimension, with variables and without
  ArrayAd<double, 1> a1(2, 3);
  ArrayAd<double, 2> a2(2, 3, 4);
  ArrayAd<double, 3> a3(2, 3, 4, 5);
  ArrayAd<double, 4> a4(2, 3, 4, 5, 6);
  ArrayAd<double, 5> a5(2, 3, 4, 5, 6, 7);
  BOOST_CHECK_EQUAL(a1.number_variable(), 3);
  BOOST_CHECK_EQUAL(a2.number_variable(), 4);
  BOOST_CHECK_EQUAL(a3.number_variable(), 5);
  BOOST_CHECK_EQUAL(a4.number_variable(), 6);
  BOOST_CHECK_EQUAL(a5.number_variable(), 7);
  BOOST_CHECK_EQUAL(a2.cols(), 3);
  BOOST_CHECK_EQUAL(a3.depth(), 4);
  BOOST_CHECK_EQUAL(a4.value().extent(3), 5);
  BOOST_CHECK_EQUAL(a5.value().extent(4), 6);
  BOOST_CHECK_EQUAL(a5.jacobian().extent(5), 7);
  ArrayAd<double, 2> z2(2, 3, 0);
  ArrayAd<double, 3> z3(2, 3, 4, 0);
  ArrayAd<double, 4> z4(2, 3, 4, 5, 0);
  ArrayAd<double, 5> z5(2, 3, 4, 5, 6, 0);
  BOOST_CHECK_EQUAL(z2.number_variable(), 0);
  BOOST_CHECK(z3.is_constant());
  BOOST_CHECK(z4.is_constant());
  BOOST_CHECK(z5.is_constant());
  // From a shape
  blitz::TinyVector<int, 2> shp(2, 3);
  ArrayAd<double, 2> as(shp, 4);
  BOOST_CHECK_EQUAL(as.shape()(0), 2);
  BOOST_CHECK_EQUAL(as.shape()(1), 3);
  BOOST_CHECK_EQUAL(as.number_variable(), 4);
  ArrayAd<double, 2> asc(shp, 0);
  BOOST_CHECK(asc.is_constant());
  // Constant arrays have their jacobian set to 0 (see the note in
  // array_ad.h). Variable arrays are not initialized.
  BOOST_CHECK_EQUAL(sum(abs(z2.jacobian())), 0.0);
}

BOOST_AUTO_TEST_CASE(resize_and_copy)
{
  ArrayAd<double, 1> a(2, 3);
  a(0) = AD(1.0, 0, 3);
  a.resize(4, 2);
  BOOST_CHECK_EQUAL(a.rows(), 4);
  BOOST_CHECK_EQUAL(a.number_variable(), 2);
  a.resize(3, 0);
  BOOST_CHECK(a.is_constant());
  ArrayAd<double, 2> b(2, 2, 2);
  b.resize(3, 4, 5);
  BOOST_CHECK_EQUAL(b.rows(), 3);
  BOOST_CHECK_EQUAL(b.cols(), 4);
  BOOST_CHECK_EQUAL(b.number_variable(), 5);
  b.resize(3, 4, 0);
  BOOST_CHECK(b.is_constant());
  ArrayAd<double, 3> c(1, 1, 1, 1);
  c.resize(2, 3, 4, 5);
  BOOST_CHECK_EQUAL(c.depth(), 4);
  BOOST_CHECK_EQUAL(c.number_variable(), 5);
  c.resize(2, 3, 4, 0);
  BOOST_CHECK(c.is_constant());
  ArrayAd<double, 4> d(1, 1, 1, 1, 1);
  d.resize(2, 3, 4, 5, 6);
  BOOST_CHECK_EQUAL(d.number_variable(), 6);
  d.resize(2, 3, 4, 5, 0);
  BOOST_CHECK(d.is_constant());
  ArrayAd<double, 5> e(1, 1, 1, 1, 1, 1);
  e.resize(2, 3, 4, 5, 6, 7);
  BOOST_CHECK_EQUAL(e.number_variable(), 7);
  e.resize(2, 3, 4, 5, 6, 0);
  BOOST_CHECK(e.is_constant());
  blitz::TinyVector<int, 2> shp(4, 5);
  b.resize(shp, 3);
  BOOST_CHECK_EQUAL(b.rows(), 4);
  BOOST_CHECK_EQUAL(b.cols(), 5);
  BOOST_CHECK_EQUAL(b.number_variable(), 3);
  b.resize(shp, 0);
  BOOST_CHECK(b.is_constant());
  // resize_number_variable zeros the jacobian
  ArrayAd<double, 1> f(2, 2);
  f(0) = AD(1.0, 1, 2);
  f.resize_number_variable(3);
  BOOST_CHECK_EQUAL(f.number_variable(), 3);
  BOOST_CHECK_EQUAL(f.jacobian()(0, 1), 0.0);
  BOOST_CHECK_EQUAL(f.value()(0), 1.0);
  f.resize_number_variable(3); // no change
  f.resize_number_variable(0);
  BOOST_CHECK(f.is_constant());
  // copy is deep, reference is not
  ArrayAd<double, 1> g(2, 2);
  g(0) = AD(1.0, 0, 2);
  ArrayAd<double, 1> gc = g.copy();
  g(0) = AD(5.0, 1, 2);
  BOOST_CHECK_EQUAL(gc.value()(0), 1.0);
  BOOST_CHECK_EQUAL(gc.jacobian()(0, 0), 1.0);
  ArrayAd<double, 1> gr;
  gr.reference(g);
  g(0) = AD(7.0, 0, 2);
  BOOST_CHECK_EQUAL(gr.value()(0), 7.0);
  BOOST_CHECK_EQUAL(gr.number_variable(), 2);
  // Print
  std::ostringstream os;
  os << g;
  BOOST_CHECK(os.str().contains("ArrayAd"));
  BOOST_CHECK(os.str().contains("Jacobian"));
  // A 4D ArrayAd has a 5D Jacobian, which Blitz can't print. It is printed
  // one variable at a time (it used to print "5D Array is not supported"
  // to stderr).
  ArrayAd<double, 4> g4(1, 2, 1, 2, 2);
  g4.value() = 1;
  g4.jacobian() = 0;
  g4.jacobian()(0, 1, 0, 1, 1) = 3.5;
  std::ostringstream os4;
  os4 << g4;
  BOOST_CHECK(os4.str().contains("Variable 0"));
  BOOST_CHECK(os4.str().contains("Variable 1"));
  BOOST_CHECK(os4.str().contains("3.5"));
}

BOOST_AUTO_TEST_CASE(element_access)
{
  // Writing through operator() for each dimension, reading back with the
  // const version
  ArrayAd<double, 1> a1(2, 2);
  ArrayAd<double, 2> a2(2, 2, 2);
  ArrayAd<double, 3> a3(2, 2, 2, 2);
  ArrayAd<double, 4> a4(2, 2, 2, 2, 2);
  ArrayAd<double, 5> a5(2, 2, 2, 2, 2, 2);
  a1(1) = AD(1.5, 1, 2);
  a2(1, 0) = AD(2.5, 0, 2);
  a3(1, 0, 1) = AD(3.5, 1, 2);
  a4(1, 0, 1, 0) = AD(4.5, 0, 2);
  a5(1, 0, 1, 0, 1) = AD(5.5, 1, 2);
  const ArrayAd<double, 1>& c1 = a1;
  const ArrayAd<double, 2>& c2 = a2;
  const ArrayAd<double, 3>& c3 = a3;
  const ArrayAd<double, 4>& c4 = a4;
  const ArrayAd<double, 5>& c5 = a5;
  BOOST_CHECK_EQUAL(c1(1).value(), 1.5);
  BOOST_CHECK_EQUAL(c1(1).gradient()(1), 1.0);
  BOOST_CHECK_EQUAL(c1(1).gradient()(0), 0.0);
  BOOST_CHECK_EQUAL(c2(1, 0).value(), 2.5);
  BOOST_CHECK_EQUAL(c2(1, 0).gradient()(0), 1.0);
  BOOST_CHECK_EQUAL(c3(1, 0, 1).value(), 3.5);
  BOOST_CHECK_EQUAL(c3(1, 0, 1).gradient()(1), 1.0);
  BOOST_CHECK_EQUAL(c4(1, 0, 1, 0).value(), 4.5);
  BOOST_CHECK_EQUAL(c4(1, 0, 1, 0).gradient()(0), 1.0);
  BOOST_CHECK_EQUAL(c5(1, 0, 1, 0, 1).value(), 5.5);
  BOOST_CHECK_EQUAL(c5(1, 0, 1, 0, 1).gradient()(1), 1.0);
  // Writing an element only changes that element
  a5.value() = 0.0;
  a5.jacobian() = 0.0;
  a5(1, 1, 1, 1, 1) = AD(6.5, 0, 2);
  BOOST_CHECK_EQUAL(c5(0, 0, 0, 0, 0).value(), 0.0);
  BOOST_CHECK_EQUAL(c5(0, 0, 0, 0, 0).gradient()(0), 0.0);
  BOOST_CHECK_EQUAL(c5(1, 1, 1, 1, 1).value(), 6.5);
  // Constant arrays give constant AutoDerivative
  ArrayAd<double, 1> k1(2, 0);
  ArrayAd<double, 2> k2(2, 2, 0);
  ArrayAd<double, 3> k3(2, 2, 2, 0);
  ArrayAd<double, 4> k4(2, 2, 2, 2, 0);
  ArrayAd<double, 5> k5(2, 2, 2, 2, 2, 0);
  k1.value() = 1;
  const ArrayAd<double, 1>& ck1 = k1;
  BOOST_CHECK(ck1(0).is_constant());
  BOOST_CHECK_EQUAL(ck1(0).value(), 1.0);
  const ArrayAd<double, 2>& ck2 = k2;
  const ArrayAd<double, 3>& ck3 = k3;
  const ArrayAd<double, 4>& ck4 = k4;
  const ArrayAd<double, 5>& ck5 = k5;
  BOOST_CHECK(ck2(1, 1).is_constant());
  BOOST_CHECK(ck3(1, 1, 1).is_constant());
  BOOST_CHECK(ck4(1, 1, 1, 1).is_constant());
  BOOST_CHECK(ck5(1, 1, 1, 1, 1).is_constant());
  // Writing a value to a constant array is OK, it doesn't track gradient
  k1(1) = AD(3.0);
  BOOST_CHECK_EQUAL(k1.value()(1), 3.0);
  k2(1, 1) = AD(3.0);
  k3(1, 1, 1) = AD(3.0);
  k4(1, 1, 1, 1) = AD(3.0);
  k5(1, 1, 1, 1, 1) = AD(3.0);
  BOOST_CHECK_EQUAL(k5.value()(1, 1, 1, 1, 1), 3.0);
}

BOOST_AUTO_TEST_CASE(assignment)
{
  // Assignment to an empty object copies everything
  ArrayAd<double, 1> src(3, 2);
  src(0) = AD(1.0, 0, 2);
  src(2) = AD(3.0, 1, 2);
  ArrayAd<double, 1> dest;
  dest = src;
  BOOST_CHECK_EQUAL(dest.rows(), 3);
  BOOST_CHECK_EQUAL(dest.number_variable(), 2);
  src(0) = AD(9.0, 1, 2);
  BOOST_CHECK_EQUAL(dest.value()(0), 1.0); // a copy
  // Assignment into an existing object copies the values
  ArrayAd<double, 1> dest2(3, 2);
  dest2 = src;
  BOOST_CHECK_EQUAL(dest2.value()(0), 9.0);
  BOOST_CHECK_EQUAL(dest2.jacobian()(0, 1), 1.0);
  // Different number of variables is an error
  ArrayAd<double, 1> dest3(3, 3);
  BOOST_CHECK_THROW(dest3 = src, Exception);
  // Assigning a constant zeros the jacobian
  ArrayAd<double, 1> cst(3, 0);
  cst.value() = 5, 6, 7;
  dest2 = cst;
  BOOST_CHECK_EQUAL(dest2.value()(2), 7.0);
  BOOST_CHECK_EQUAL(dest2.jacobian()(2, 1), 0.0);
  // Assign a blitz array of values, and scalar
  blitz::Array<double, 1> v(3);
  v = 1, 2, 3;
  dest2 = v;
  BOOST_CHECK_EQUAL(dest2.value()(1), 2.0);
  BOOST_CHECK_EQUAL(dest2.jacobian()(1, 1), 0.0);
  dest2 = 4.0;
  BOOST_CHECK_EQUAL(dest2.value()(1), 4.0);
  // Assign an AutoDerivative to all elements, with its gradient
  dest2 = AD(2.0, 1, 2);
  BOOST_CHECK_EQUAL(dest2.value()(0), 2.0);
  BOOST_CHECK_EQUAL(dest2.jacobian()(0, 1), 1.0);
  BOOST_CHECK_EQUAL(dest2.jacobian()(2, 1), 1.0);
  BOOST_CHECK_EQUAL(dest2.jacobian()(2, 0), 0.0);
  // Assigning a Range to subset and assigning slices
  ArrayAd<double, 1> big(5, 2);
  big = 0.0;
  ArrayAd<double, 1> sub = big(blitz::Range(1, 2));
  BOOST_CHECK_EQUAL(sub.rows(), 2);
  BOOST_CHECK_EQUAL(sub.number_variable(), 2);
  sub(0) = AD(8.0, 1, 2);
  // Subset references the same data
  BOOST_CHECK_EQUAL(big.value()(1), 8.0);
  BOOST_CHECK_EQUAL(big.jacobian()(1, 1), 1.0);
  ArrayAd<double, 1> restricted = big(blitz::Range(3, 4));
  big(blitz::Range(0, 1)) = dest2(blitz::Range(0, 1));
  BOOST_CHECK_EQUAL(big.value()(0), 2.0);
  BOOST_CHECK_EQUAL(big.value()(1), 2.0);
  BOOST_CHECK_EQUAL(restricted.rows(), 2);
  // 2D slices, two ranges and a range and an index
  ArrayAd<double, 2> m(4, 3, 2);
  for(int i = 0; i < 4; ++i)
    for(int j = 0; j < 3; ++j)
      m(i, j) = AD(10.0 * i + j, i % 2, 2);
  ArrayAd<double, 2> m2 = m(blitz::Range(1, 2), blitz::Range(0, 1));
  BOOST_CHECK_EQUAL(m2.rows(), 2);
  BOOST_CHECK_EQUAL(m2.cols(), 2);
  BOOST_CHECK_EQUAL(m2.value()(1, 1), 21.0);
  BOOST_CHECK_EQUAL(m2.jacobian()(0, 0, 1), 1.0);
  ArrayAd<double, 1> row = m(2, blitz::Range::all());
  BOOST_CHECK_EQUAL(row.rows(), 3);
  BOOST_CHECK_EQUAL(row.value()(2), 22.0);
  BOOST_CHECK_EQUAL(row.jacobian()(2, 0), 1.0);
  ArrayAd<double, 1> col = m(blitz::Range::all(), 1);
  BOOST_CHECK_EQUAL(col.rows(), 4);
  BOOST_CHECK_EQUAL(col.value()(3), 31.0);
  // 3D, 4D, 5D slice
  ArrayAd<double, 3> t3(2, 3, 4, 2);
  t3(1, 2, 3) = AD(5.0, 1, 2);
  ArrayAd<double, 1> s3 = t3(1, 2, blitz::Range::all());
  BOOST_CHECK_EQUAL(s3.rows(), 4);
  BOOST_CHECK_EQUAL(s3.value()(3), 5.0);
  ArrayAd<double, 4> t4(2, 3, 4, 5, 2);
  ArrayAd<double, 1> s4 = t4(1, 2, 3, blitz::Range::all());
  BOOST_CHECK_EQUAL(s4.rows(), 5);
  ArrayAd<double, 5> t5(2, 3, 4, 5, 6, 2);
  ArrayAd<double, 1> s5 = t5(1, 2, 3, 4, blitz::Range::all());
  BOOST_CHECK_EQUAL(s5.rows(), 6);
  // Slice of a constant array stays constant
  ArrayAd<double, 2> mc(3, 3, 0);
  ArrayAd<double, 1> mcrow = mc(1, blitz::Range::all());
  BOOST_CHECK(mcrow.is_constant());
}

BOOST_AUTO_TEST_CASE(to_array_round_trip)
{
  ArrayAd<double, 2> a(2, 3, 2);
  for(int i = 0; i < 2; ++i)
    for(int j = 0; j < 3; ++j)
      a(i, j) = AD(i * 10.0 + j, j % 2, 2);
  blitz::Array<AD, 2> aa = a.to_array();
  BOOST_CHECK_EQUAL(aa(1, 2).value(), 12.0);
  BOOST_CHECK_EQUAL(aa(1, 2).gradient()(0), 1.0);
  ArrayAd<double, 2> back(aa);
  BOOST_CHECK_MATRIX_CLOSE(back.value(), a.value());
  BOOST_CHECK_MATRIX_CLOSE(back.jacobian(), a.jacobian());
  // A constant converts to constant AutoDerivative
  ArrayAd<double, 1> c(3, 0);
  c.value() = 1, 2, 3;
  blitz::Array<AD, 1> ca = c.to_array();
  BOOST_CHECK(ca(1).is_constant());
  BOOST_CHECK_EQUAL(ca(2).value(), 3.0);
}

BOOST_AUTO_TEST_CASE(jacobian_vs_finite_difference)
{
  // A function written with AutoDerivative math, going through the
  // conversions of ArrayAd to and from blitz arrays of AutoDerivative, has
  // a derivative that agrees with finite differences.
  ArrayAdFunction f = [](const ArrayAd<double, 1>& x) {
    blitz::Array<AD, 1> xa = x.to_array();
    blitz::Array<AD, 1> y(2);
    y(0) = xa(0) * xa(1) + std::sin(xa(2));
    y(1) = std::exp(xa(0)) / (1.0 + xa(1) * xa(1)) -
           std::atan2(xa(2), xa(0) + 3.0);
    return ArrayAd<double, 1>(y);
  };
  blitz::Array<double, 1> x(3);
  x = 0.4, -1.3, 2.1;
  double scale = check_derivative_array(f, x, 1e-6, 1e-6, "ArrayAd function");
  BOOST_CHECK(scale > 0.1);
  // A function that returns a constant ArrayAd. All derivatives zero.
  ArrayAdFunction fc = []([[maybe_unused]] const ArrayAd<double, 1>& xin) {
    ArrayAd<double, 1> r(2, 0);
    r.value() = 1.0, 2.0;
    return r;
  };
  BOOST_CHECK_SMALL(check_derivative_array(fc, x), 1e-12);
  // Element access path: write each element through operator()
  ArrayAdFunction fe = [](const ArrayAd<double, 1>& xin) {
    ArrayAd<double, 1> r(2, xin.number_variable());
    r(0) = xin(0) * xin(1) * 2.0;
    r(1) = std::pow(xin(2), 3.0) - xin(0);
    return r;
  };
  BOOST_CHECK(check_derivative_array(fe, x, 1e-6, 1e-6, "element access") > 1);
}

// A copy of SWIG's SwigValueWrapper, kept as SWIG has it.
// NOLINTBEGIN(bugprone-unhandled-self-assignment,bugprone-copy-constructor-mutates-argument,cppcoreguidelines-special-member-functions)
template<typename T> class SwigValueWrapper {
public:
  struct SwigSmartPointer {
    T* ptr;
    explicit SwigSmartPointer(T* p) : ptr(p) {}
    ~SwigSmartPointer() { delete ptr; }
    SwigSmartPointer& operator=(SwigSmartPointer& rhs)
    {
      T* oldptr = ptr;
      ptr = nullptr;
      delete oldptr;
      ptr = rhs.ptr;
      rhs.ptr = nullptr;
      return *this;
    }
    void reset(T* p)
    {
      T* oldptr = ptr;
      ptr = 0;
      delete oldptr;
      ptr = p;
    }
  } pointer;
  SwigValueWrapper& operator=(const SwigValueWrapper<T>& rhs);
  SwigValueWrapper(const SwigValueWrapper<T>& rhs);
  SwigValueWrapper() : pointer(nullptr) {}
  SwigValueWrapper& operator=(const T& t)
  {
    SwigSmartPointer tmp(new T(t));
    pointer = tmp;
    return *this;
  }
#if __cplusplus >= 201103L
  SwigValueWrapper& operator=(T&& t)
  {
    SwigSmartPointer tmp(new T(std::move(t)));
    pointer = tmp;
    return *this;
  }
  explicit operator T&&() const { return std::move(*pointer.ptr); }
#else
  operator T&() const { return *pointer.ptr; }
#endif
  T* operator&() const { return pointer.ptr; }
  static void reset(SwigValueWrapper& t, T* p) { t.pointer.reset(p); }
};
// NOLINTEND(bugprone-unhandled-self-assignment,bugprone-copy-constructor-mutates-argument,cppcoreguidelines-special-member-functions)

BOOST_AUTO_TEST_CASE(move_test)
{
  // swig uses the newer std::move semantics. We initially ran into
  // problems with this, have a unit test which try this out.
  //
  // Turns outs the move works fine, the problem is a bug with
  // swig. See below. We'll need to fix this, but set it aside for
  // now. The fix might just be using a newer version of SWIG, we'll
  // have to investigate this further when we have a little more time.
  ArrayAd<double, 1> ad(2, 4);
  ad(0) = AutoDerivative<double>(3, 1, 4);
  ad(1) = 5;
  BOOST_CHECK_CLOSE(ad.value()(0), 3.0, 1e-8);
  BOOST_CHECK_CLOSE(ad.value()(1), 5.0, 1e-8);
  Array<double, 1> grad_expect(4);
  grad_expect = 0, 1, 0, 0;
  BOOST_CHECK_MATRIX_CLOSE(ad.jacobian()(0, Range::all()), grad_expect);
  grad_expect = 0;
  BOOST_CHECK_MATRIX_CLOSE(ad.jacobian()(1, Range::all()), grad_expect);

  SwigValueWrapper<GeoCal::ArrayAd<double, 1>> result;
  result = ad;

  BOOST_CHECK_CLOSE(ad.value()(0), 3.0, 1e-8);
  BOOST_CHECK_CLOSE(ad.value()(1), 5.0, 1e-8);
  grad_expect = 0, 1, 0, 0;
  BOOST_CHECK_MATRIX_CLOSE(ad.jacobian()(0, Range::all()), grad_expect);
  grad_expect = 0;
  BOOST_CHECK_MATRIX_CLOSE(ad.jacobian()(1, Range::all()), grad_expect);

  // Swig breaks
  //auto admove = new GeoCal::ArrayAd< double,1 >((GeoCal::ArrayAd<
  //double,1 > &)result);
  // Correct
  auto admove = std::make_unique<GeoCal::ArrayAd<double, 1>>(std::move(result));
  BOOST_CHECK_CLOSE(admove->value()(0), 3.0, 1e-8);
  BOOST_CHECK_CLOSE(admove->value()(1), 5.0, 1e-8);
  grad_expect = 0, 1, 0, 0;
  BOOST_CHECK_MATRIX_CLOSE(admove->jacobian()(0, Range::all()), grad_expect);
  grad_expect = 0;
  BOOST_CHECK_MATRIX_CLOSE(admove->jacobian()(1, Range::all()), grad_expect);
}

BOOST_AUTO_TEST_CASE(sized_constructor_is_zero)
{
  // P16 E5: the sized constructors left the value and jacobian
  // uninitialized when there are variables.
  {
    blitz::Array<double, 5> junk(4, 5, 6, 7, 3);
    junk = -1.5e10;
  }
  ArrayAd<double, 4> a(4, 5, 6, 7, 3);
  BOOST_CHECK_EQUAL(blitz::count(a.value() != 0.0), 0);
  BOOST_CHECK_EQUAL(blitz::count(a.jacobian() != 0.0), 0);
  ArrayAd<double, 2> b(blitz::TinyVector<int, 2>(30, 40), 2);
  BOOST_CHECK_EQUAL(blitz::count(b.value() != 0.0), 0);
  BOOST_CHECK_EQUAL(blitz::count(b.jacobian() != 0.0), 0);
}

BOOST_AUTO_TEST_SUITE_END()
