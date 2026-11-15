#pragma once
#include <blitz/array.h>

namespace GeoCal {
blitz::Array<double, 2> invert(const blitz::Array<double, 2>& A);
}
