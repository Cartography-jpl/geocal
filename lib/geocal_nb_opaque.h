// The std::vector types bound with nb::bind_vector, declared opaque (a
// python object that refers to the C++ vector, rather than a converted
// list). Every binding file includes this, so all agree.
#pragma once
#include "cxx_python_rules_nb.h"
#include "argus_orbit.h"
#include "ecr.h"
#include "image_ground_connection.h"
#include "raster_image_multi_band_variable.h"
#include "rsm_indirect_covariance_b.h"
#include "rsm_id.h"
#include "coordinate_converter.h"
#include "geocal_time.h"
#include "camera.h"
#include "feature_detector.h"
#include "ground_coordinate.h"
#include "ground_mask.h"
#include "image_coordinate.h"
#include "image_mask.h"
#include "orbit.h"
#include "raster_image.h"
#include "tie_point.h"
#include "auto_derivative.h"
NB_MAKE_OPAQUE(std::vector<std::shared_ptr<GeoCal::ArgusOrbitData>>)
NB_MAKE_OPAQUE(std::vector<std::shared_ptr<GeoCal::RsmBSubgroup>>)
NB_MAKE_OPAQUE(std::vector<std::shared_ptr<GeoCal::Camera>>)
NB_MAKE_OPAQUE(std::vector<GeoCal::InterestPoint>)
NB_MAKE_OPAQUE(std::vector<std::shared_ptr<GeoCal::GroundCoordinate>>)
NB_MAKE_OPAQUE(std::vector<std::shared_ptr<GeoCal::GroundMask>>)
NB_MAKE_OPAQUE(std::vector<GeoCal::ImageCoordinate>)
NB_MAKE_OPAQUE(std::vector<std::shared_ptr<GeoCal::ImageCoordinate>>)
NB_MAKE_OPAQUE(std::vector<std::shared_ptr<GeoCal::ImageGroundConnection>>)
NB_MAKE_OPAQUE(std::vector<std::shared_ptr<GeoCal::ImageMask>>)
NB_MAKE_OPAQUE(std::vector<std::shared_ptr<GeoCal::QuaternionOrbitData>>)
NB_MAKE_OPAQUE(std::vector<std::shared_ptr<GeoCal::RasterImage>>)
NB_MAKE_OPAQUE(std::vector<std::shared_ptr<GeoCal::TiePoint>>)
NB_MAKE_OPAQUE(std::vector<GeoCal::AutoDerivative<double>>)
NB_MAKE_OPAQUE(std::vector<GeoCal::Time>)
NB_MAKE_OPAQUE(std::vector<std::shared_ptr<GeoCal::Time>>)
