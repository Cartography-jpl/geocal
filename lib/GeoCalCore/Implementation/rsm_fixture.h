#pragma once
#include "unit_test_support.h"
#include "rpc_fixture.h"
#include "rpc_image_ground_connection.h"
#include "coordinate_converter.h"
#include "memory_raster_image.h"
#include "constant_raster_image.h"
#include "simple_dem.h"
#include "rsm.h"
#include "rsm_rational_polynomial.h"
#include "rsm_grid.h"
#include "rsm_low_order_polynomial.h"
#include <memory>

// This is a fixture that sets up a reasonable rpc, igc based on that
// and test point in the image. This is used in several unit tests.

namespace GeoCal {
class RsmFixture : public RpcFixture {
public:
  RsmFixture()
  {
    rp_from_rpc =
        std::make_shared<RsmRationalPolynomial>(3, 3, 3, 3, 3, 3, 3, 3);
    rp_from_rpc->set_rpc_coeff(rpc);
    // The image only gives the igc its size. A ConstantRasterImage
    // doesn't hold any data; a MemoryRasterImage of this size is about
    // 630 MB, which every test case using this fixture used to allocate
    // and fill (half of the C++ test time, mostly page faults).
    std::shared_ptr<RasterImage> image = std::make_shared<ConstantRasterImage>(
        rpc.line_offset * 2, rpc.sample_offset * 2, 0);
    igc = std::make_shared<RpcImageGroundConnection>(
        rpc, std::make_shared<SimpleDem>(), image);
    cconv = std::make_shared<GeodeticConverter>();
    rsm = std::make_shared<Rsm>(rp_from_rpc, cconv);
    rsm->fill_in_ground_domain_vertex(*igc,
                                      rpc.height_offset - rpc.height_scale,
                                      rpc.height_offset + rpc.height_scale);
  }
  std::shared_ptr<CoordinateConverter> cconv;
  std::shared_ptr<RsmRationalPolynomial> rp_from_rpc;
  std::shared_ptr<Rsm> rsm;
  std::shared_ptr<RpcImageGroundConnection> igc;
};

class RsmFixtureRadian : public RsmFixture {
public:
  RsmFixtureRadian()
  {
    cconv = std::make_shared<GeodeticRadianConverter>();
    double hmin = rpc.height_offset - rpc.height_scale;
    double hmax = rpc.height_offset + rpc.height_scale;
    double lmin = 0;
    double smin = 0;
    double lmax = rpc.line_offset * 2;
    double smax = rpc.sample_offset * 2;
    rp_from_rpc->fit(*igc, *cconv, hmin, hmax, static_cast<int>(lmin),
                     static_cast<int>(lmax), static_cast<int>(smin),
                     static_cast<int>(smax));
    rsm = std::make_shared<Rsm>(rp_from_rpc, cconv);
    rsm->fill_in_ground_domain_vertex(*igc,
                                      rpc.height_offset - rpc.height_scale,
                                      rpc.height_offset + rpc.height_scale);
  }
};

class RsmLowOrderPolynomialFixture : public RsmFixture {
public:
  RsmLowOrderPolynomialFixture()
  {
    rlop = std::make_shared<RsmLowOrderPolynomial>();
    double hmin = rpc.height_offset - rpc.height_scale;
    double hmax = rpc.height_offset + rpc.height_scale;
    double lmin = 0;
    double smin = 0;
    double lmax = rpc.line_offset * 2;
    double smax = rpc.sample_offset * 2;
    rlop->fit(*igc, *cconv, hmin, hmax, static_cast<int>(lmin),
              static_cast<int>(lmax), static_cast<int>(smin),
              static_cast<int>(smax));
  }
  std::shared_ptr<RsmLowOrderPolynomial> rlop;
};

class RsmGridFixture : public RsmFixture {
public:
  RsmGridFixture()
  {
    rg_from_rpc = std::make_shared<RsmGrid>(40, 40, 4, false, 7, 7);
    double hmin = rpc.height_offset - rpc.height_scale;
    double hmax = rpc.height_offset + rpc.height_scale;
    double lmin = 0;
    double smin = 0;
    double lmax = rpc.line_offset * 2;
    double smax = rpc.sample_offset * 2;
    rg_from_rpc->fit(*igc, *cconv, hmin, hmax, static_cast<int>(lmin),
                     static_cast<int>(lmax), static_cast<int>(smin),
                     static_cast<int>(smax));
    rsm = std::make_shared<Rsm>(rg_from_rpc, cconv);
  }
  std::shared_ptr<RsmGrid> rg_from_rpc;
};
}
