#ifndef AUTO_DERIVATIVE_BEFORE_BLITZ_H
#define AUTO_DERIVATIVE_BEFORE_BLITZ_H
#include "geocal_exception.h"
#include "printable.h"
#include <cmath>
#include <boost/operators.hpp>
#include <boost/foreach.hpp>

// Because of the way blitz expands things, we need to declare these
// functions before including blitz.
namespace GeoCal {
template<class T> class AutoDerivative;
}
// Blitz calls these qualified (std::sqrt, ...), so for blitz arrays of
// AutoDerivative they have to be in std, though adding overloads there
// isn't allowed by the standard.
// NOLINTBEGIN(bugprone-std-namespace-modification)
namespace std { // Math functions are in std:: namespace.
GeoCal::AutoDerivative<double> sqrt(const GeoCal::AutoDerivative<double>& x);
GeoCal::AutoDerivative<double> log(const GeoCal::AutoDerivative<double>& x);
GeoCal::AutoDerivative<double> log10(const GeoCal::AutoDerivative<double>& x);
GeoCal::AutoDerivative<double> exp(const GeoCal::AutoDerivative<double>& x);
GeoCal::AutoDerivative<double> sin(const GeoCal::AutoDerivative<double>& x);
GeoCal::AutoDerivative<double> asin(const GeoCal::AutoDerivative<double>& x);
GeoCal::AutoDerivative<double> cos(const GeoCal::AutoDerivative<double>& x);
GeoCal::AutoDerivative<double> acos(const GeoCal::AutoDerivative<double>& x);
GeoCal::AutoDerivative<double> tan(const GeoCal::AutoDerivative<double>& x);
GeoCal::AutoDerivative<double> atan(const GeoCal::AutoDerivative<double>& x);
GeoCal::AutoDerivative<double> atan2(const GeoCal::AutoDerivative<double>& y,
                                     const GeoCal::AutoDerivative<double>& x);
GeoCal::AutoDerivative<double> pow(const GeoCal::AutoDerivative<double>& x,
                                   const double y);
GeoCal::AutoDerivative<double> pow(const double x,
                                   const GeoCal::AutoDerivative<double>& y);
}
// NOLINTEND(bugprone-std-namespace-modification)
namespace blitz {
GeoCal::AutoDerivative<double> pow2(const GeoCal::AutoDerivative<double>& x);
}
#endif
