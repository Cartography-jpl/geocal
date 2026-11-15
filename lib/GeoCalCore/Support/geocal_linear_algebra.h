#pragma once
#include <blitz/array.h>

namespace GeoCal {
blitz::Array<double, 2> invert(const blitz::Array<double, 2>& A);
blitz::Array<double, 1> linear_least_squares(const blitz::Array<double, 2>& X,
                                             const blitz::Array<double, 1>& Y,
                                             double* Chisq = nullptr);
blitz::Array<double, 1> linear_least_squares(const blitz::Array<double, 2>& X,
                                             const blitz::Array<double, 1>& W,
                                             const blitz::Array<double, 1>& Y,
                                             double* Chisq = nullptr);
}
