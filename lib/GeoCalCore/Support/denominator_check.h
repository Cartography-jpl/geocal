#pragma once
#include "geocal_exception.h"
#include <blitz/array.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <format>
#include <limits>
#include <string>
#include <vector>

namespace GeoCal {
//-----------------------------------------------------------------------
/// Call F(x, y, z) at the nodes of a fit grid and at the points of a
/// grid Nsub times finer, the points between the nodes interpolated
/// trilinearly from the nodes' (so no more ground points need to be
/// computed). Node_index gives, for each node of the fit grid (first
/// index the line, second the sample, third the height, or any other
/// three grid directions), the index into X, Y and Z of its point, or
/// -1 for a node with no point (an image ground connection failure);
/// cells with a missing corner are skipped. A dimension of size 1
/// isn't refined.
///
/// This is used to check the denominators of a fitted RPC or RSM
/// rational polynomial over the image and height range it was fitted
/// for (decision D5 of the Phase 11 fix plan).
//-----------------------------------------------------------------------

template<class F>
void for_each_refined_grid_point(const blitz::Array<int, 3>& Node_index,
                                 const std::vector<double>& X,
                                 const std::vector<double>& Y,
                                 const std::vector<double>& Z, int Nsub, F f)
{
  auto at = [](const std::vector<double>& V, int K) {
    return V[static_cast<std::size_t>(K)];
  };
  for(int k : Node_index)
    if(k >= 0)
      f(at(X, k), at(Y, k), at(Z, k));
  int n0 = Node_index.extent(0);
  int n1 = Node_index.extent(1);
  int n2 = Node_index.extent(2);
  for(int i0 = 0; i0 < std::max(n0 - 1, 1); ++i0)
    for(int i1 = 0; i1 < std::max(n1 - 1, 1); ++i1)
      for(int i2 = 0; i2 < std::max(n2 - 1, 1); ++i2) {
        int j0 = std::min(i0 + 1, n0 - 1);
        int j1 = std::min(i1 + 1, n1 - 1);
        int j2 = std::min(i2 + 1, n2 - 1);
        std::array<int, 8> corner = {
            Node_index(i0, i1, i2), Node_index(i0, i1, j2),
            Node_index(i0, j1, i2), Node_index(i0, j1, j2),
            Node_index(j0, i1, i2), Node_index(j0, i1, j2),
            Node_index(j0, j1, i2), Node_index(j0, j1, j2)};
        if(std::ranges::any_of(corner, [](int k) { return k < 0; }))
          continue;
        int s0 = (j0 == i0 ? 0 : Nsub);
        int s1 = (j1 == i1 ? 0 : Nsub);
        int s2 = (j2 == i2 ? 0 : Nsub);
        for(int a = 0; a <= s0; ++a)
          for(int b = 0; b <= s1; ++b)
            for(int c = 0; c <= s2; ++c) {
              double f0 = (s0 == 0 ? 0.0 : static_cast<double>(a) / s0);
              double f1 = (s1 == 0 ? 0.0 : static_cast<double>(b) / s1);
              double f2 = (s2 == 0 ? 0.0 : static_cast<double>(c) / s2);
              std::array<double, 8> w = {(1 - f0) * (1 - f1) * (1 - f2),
                                         (1 - f0) * (1 - f1) * f2,
                                         (1 - f0) * f1 * (1 - f2),
                                         (1 - f0) * f1 * f2,
                                         f0 * (1 - f1) * (1 - f2),
                                         f0 * (1 - f1) * f2,
                                         f0 * f1 * (1 - f2),
                                         f0 * f1 * f2};
              std::array<double, 3> p = {0, 0, 0};
              for(std::size_t m = 0; m < 8; ++m) {
                p[0] += w[m] * at(X, corner[m]);
                p[1] += w[m] * at(Y, corner[m]);
                p[2] += w[m] * at(Z, corner[m]);
              }
              f(p[0], p[1], p[2]);
            }
      }
}

//-----------------------------------------------------------------------
/// Keeps the smallest and largest finite value of a denominator, and
/// throws an exception if it changed sign or came closer to 0 than
/// Tolerance times its largest absolute value.
//-----------------------------------------------------------------------

class DenominatorRange {
public:
  void add(double V)
  {
    if(!std::isfinite(V))
      return;
    vmin = std::min(vmin, V);
    vmax = std::max(vmax, V);
  }
  bool has_value() const { return vmin <= vmax; }
  bool has_pole(double Tolerance) const
  {
    if(!has_value())
      return false;
    if(vmin <= 0 && vmax >= 0)
      return true;
    double vabs_max = std::max(std::abs(vmin), std::abs(vmax));
    double vabs_min = std::min(std::abs(vmin), std::abs(vmax));
    return vabs_min < Tolerance * vabs_max;
  }

  //-----------------------------------------------------------------------
  /// Throw an exception if has_pole. Where says what was fitted, Name
  /// which denominator, Advice what to try.
  //-----------------------------------------------------------------------

  void check(const std::string& Where, const std::string& Name,
             double Tolerance, const std::string& Advice) const
  {
    if(!has_pole(Tolerance))
      return;
    bool sign_change = (vmin <= 0 && vmax >= 0);
    throw Exception(std::format(
        "{}: the fitted {} denominator {} over the image and height range "
        "it was fitted for (it goes from {} to {}; it must not change sign "
        "or come closer to 0 than {} times its largest absolute value), so "
        "the fit has a pole there. {}",
        Where, Name, (sign_change ? "changes sign" : "comes close to 0"), vmin,
        vmax, Tolerance, Advice));
  }
  double vmin = std::numeric_limits<double>::max();
  double vmax = -std::numeric_limits<double>::max();
};
}
