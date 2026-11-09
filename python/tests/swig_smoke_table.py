# The table for swig_smoke_test.py: how to get an instance of each wrapped
# class. Use only public behavior (see swig_smoke_infra.py).
#
# Classes that need data not available everywhere are marked with the
# require_* markers from fixtures/require_check.py, so they are skipped when
# the data (MSP, ISIS, Mars kernels, AirMSPI data, /raid, ...) is missing.
import os

import numpy as np
import pytest
from fixtures.require_check import (
    require_hdf5,
    require_spice,
    require_vicar,
)
from swig_smoke_infra import SKIPPED, TABLE, reg, reg_simple

import geocal
from geocal import (
    AutoDerivativeDouble,
    FrameCoordinate,
    Geodetic,
    ImageCoordinate,
    KeplerOrbit,
    MapInfo,
    MemoryRasterImage,
    QuaternionCamera,
    Quaternion_double,
    SimpleDem,
    Time,
)

# ----------------------------------------------------------------------
# Building blocks. Small versions of the objects the other classes need.
# ----------------------------------------------------------------------


def mk_time():
    return Time.parse_time("2015-02-03T10:00:00Z")


def mk_times(n=3):
    t = mk_time()
    return geocal.Vector_Time([t + 10.0 * i for i in range(n)])


def mk_camera(nsamp=256):
    return QuaternionCamera(
        Quaternion_double(1, 0, 0, 0),
        1,
        nsamp,
        2e-3,
        2e-3,
        2.85e3,
        FrameCoordinate(0, nsamp / 2),
    )


def mk_time_table(nline=256):
    t = mk_time()
    td = 7.5e-5
    return geocal.ConstantSpacingTimeTable(t, t + td * nline, td)


def mk_ipi():
    tt = mk_time_table()
    return geocal.Ipi(KeplerOrbit(), mk_camera(), 0, tt.min_time, tt.max_time, tt)


def mk_igc():
    """A small pushbroom IGC, 257 x 256"""
    return geocal.IpiImageGroundConnection(
        mk_ipi(), SimpleDem(), MemoryRasterImage(257, 256), "Title"
    )


def mk_mapinfo():
    return mk_igc().cover(geocal.cib01_mapinfo(30))


def mk_raster(nline=20, nsamp=30):
    img = MemoryRasterImage(nline, nsamp)
    img.write(
        0, 0, np.arange(nline * nsamp, dtype=np.int32).reshape(nline, nsamp) % 200
    )
    return img


def mk_multiband(nband=2):
    return geocal.MemoryMultiBand(
        geocal.RasterImageMultiBandVariable([mk_raster() for _ in range(nband)])
    )


def mk_geodetic():
    return Geodetic(35.0, -118.0, 100.0)


def mk_orbit_data():
    return KeplerOrbit().orbit_data(mk_time())


def mk_rpc():
    r = geocal.Rpc()
    r.error_bias = 0
    r.error_random = 0
    r.rpc_type = geocal.Rpc.RPC_B
    r.line_offset = 2881
    r.line_scale = 2921
    r.sample_offset = 13763
    r.sample_scale = 14238
    r.latitude_offset = 35.8606
    r.latitude_scale = 0.0209
    r.longitude_offset = 44.9534
    r.longitude_scale = 0.1239
    r.height_offset = 1017
    r.height_scale = 634
    return r


def mk_igc_rpc(c):
    return c.fx("igc_rpc")


# ----------------------------------------------------------------------
# Value types: numbers, arrays, vectors
# ----------------------------------------------------------------------

# Blitz arrays. The wrappers only have constructors with up to 4 extents,
# even for the rank 5 to 8 arrays (the unspecified extents are empty). None of
# them can be pickled.
for _t in (
    "bool",
    "char",
    "double",
    "float",
    "int",
    "short",
    "uchar",
    "uint",
    "ushort",
):
    for _n in range(1, 9):
        reg_simple(f"BlitzArray_{_t}_{_n}", *([2] * min(_n, 4)), pickle=False)

for _n in (1, 2, 3, 4):
    reg_simple(f"ArrayAd_double_{_n}", *([2] * _n), 2, pickle=False)
for _n in (3, 12, 14, 20):
    reg_simple(f"Array_double_{_n}", pickle=False)
reg_simple("Array_bool_20", pickle=False)
reg_simple("ArrayAutoDerivativeDouble_1", 3, pickle=False)
reg_simple("BoostArrayAutoDerivativeDouble_3", pickle=False)


def _ad():
    return AutoDerivativeDouble(1.0, 0, 2)


reg("AutoDerivativeDouble")(lambda c: _ad())
SKIPPED["AutoDerivativeRefDouble"] = (
    "constructor takes a C++ double reference, which can't be made from Python"
)
reg_simple("Quaternion_double", 1, 0, 0, 0)
reg_simple("Quaternion_AutoDerivative_double", _ad(), _ad(), _ad(), _ad())

reg("vector_double", pickle=False)(lambda c: geocal.vector_double([1.0, 2.0]))
reg("vector_float", pickle=False)(lambda c: geocal.vector_float([1.0, 2.0]))
reg("vector_int", pickle=False)(lambda c: geocal.vector_int([1, 2]))
reg("vector_short_int", pickle=False)(lambda c: geocal.vector_short_int([1, 2]))
reg("vector_string", pickle=False)(lambda c: geocal.vector_string(["a", "b"]))
reg("vector_unsigned_char", pickle=False)(lambda c: geocal.vector_unsigned_char([1, 2]))


# ----------------------------------------------------------------------
# Time, coordinates, look vectors
# ----------------------------------------------------------------------
reg("Time")(lambda c: mk_time())
reg_simple("TimeWithDerivative", mk_time())
reg_simple("Geodetic", 35.0, -118.0, 100.0)
reg_simple("Geodetic360", 35.0, 242.0, 100.0)
reg_simple("Geocentric", 35.0, -118.0, 100.0)
reg_simple("Ecr", 1.0e6, 2.0e6, 3.0e6)
reg_simple("Eci", 1.0e6, 2.0e6, 3.0e6)
reg("EciTod")(lambda c: geocal.EciTod(1.0e6, 2.0e6, 3.0e6))
reg_simple("EciTodBurl", 1.0e6, 2.0e6, 3.0e6)
reg_simple("PlanetFixed", 1.0e6, 2.0e6, 3.0e6, 499)
reg_simple("PlanetInertial", 1.0e6, 2.0e6, 3.0e6, 499)
reg_simple("Planetocentric", 10.0, 20.0, 30.0, 499)
reg_simple("PlanetocentricConverter", 499)
reg_simple("PlanetSimpleDem", 10.0, 499)
reg_simple("GeodeticConverter")
reg_simple("Geodetic360Converter")
reg_simple("GeodeticRadianConverter")
reg_simple("GeodeticRadian2piConverter")
reg_simple("LocalRcParameter")
reg("LocalRcConverter")(
    lambda c: geocal.LocalRcConverter(geocal.LocalRcParameter(mk_igc()))
)
reg("LocalRectangularCoordinate")(
    lambda c: geocal.LocalRectangularCoordinate(
        geocal.LocalRcParameter(mk_igc()), 1.0, 2.0, 3.0
    )
)
reg("LocalZDem")(
    lambda c: geocal.LocalZDem(
        geocal.LocalRcConverter(geocal.LocalRcParameter(mk_igc())), 10
    )
)
reg("OgrWrapper", bad_props=("projected_cs_type_geo_key",))(
    lambda c: geocal.OgrWrapper.from_epsg(4326)
)
reg("OgrCoordinateConverter")(
    lambda c: geocal.OgrCoordinateConverter(geocal.OgrWrapper.from_epsg(32611))
)
reg("OgrCoordinate")(
    lambda c: geocal.OgrCoordinate(
        geocal.OgrWrapper.from_epsg(32611), 400000.0, 3900000.0, 10.0
    )
)

for _cls in ("Dcs", "Ln", "Sc"):
    reg_simple(f"{_cls}LookVector", 1.0, 2.0, 3.0)
    reg_simple(
        f"{_cls}LookVectorWithDerivative",
        _ad(),
        _ad(),
        _ad(),
    )
reg_simple("CartesianFixedLookVector", 1.0, 2.0, 3.0)
reg_simple("CartesianInertialLookVector", 1.0, 2.0, 3.0)
reg_simple("CartesianFixedLookVectorWithDerivative", _ad(), _ad(), _ad())
reg_simple("CartesianInertialLookVectorWithDerivative", _ad(), _ad(), _ad())
reg_simple("ImageCoordinate", 10.5, 20.5)
reg_simple("ImageCoordinateWithDerivative", _ad(), _ad())
reg_simple("FrameCoordinate", 10.5, 20.5)
reg_simple("FrameCoordinateWithDerivative", _ad(), _ad())
reg_simple("VicarImageCoordinate", 10.5, 20.5)
reg_simple("InterestPoint", ImageCoordinate(1.0, 2.0), 0.5)

# ----------------------------------------------------------------------
# Cameras, orbits, time tables
# ----------------------------------------------------------------------
_q1 = Quaternion_double(1, 0, 0, 0)

reg("QuaternionCamera")(lambda c: mk_camera())
# The derived cameras ArgusCamera and QuickBirdCamera have an empty
# parameter_mask_, so the fit_* properties read past the end of the array and
# crash (segmentation fault), and parameter_subset and
# parameter_with_derivative_subset raise. Bug reported, so
# don't read those here.
_FIT_PROPS = (
    "fit_epsilon",
    "fit_beta",
    "fit_delta",
    "fit_line_pitch",
    "fit_sample_pitch",
    "fit_focal_length",
)
reg_simple(
    "ArgusCamera",
    bad_props=_FIT_PROPS + ("parameter_subset", "parameter_with_derivative_subset", "parameter_name_subset"),
)
reg("CameraRadialDistortion")(
    lambda c: geocal.CameraRadialDistortion(
        _q1,
        np.array([1e-5, 1e-8]),
        1,
        256,
        2e-3,
        2e-3,
        2.85e3,
        FrameCoordinate(0, 128),
    )
)
reg("CameraRadialDistortionAndTransform")(
    lambda c: geocal.CameraRadialDistortionAndTransform(
        _q1,
        np.array([1e-5, 1e-8]),
        1,
        256,
        2e-3,
        2e-3,
        2.85e3,
        1,
        np.array([0.0, 0.0]),
        np.array([0.0, 0.0]),
        np.array([0.0, 0.0]),
        np.eye(2),
        np.array([0.0, 0.0]),
        np.eye(2),
    )
)
reg("CameraRationalPolyomial")(
    lambda c: geocal.CameraRationalPolyomial(
        3,
        3,
        1.0,
        0.0,
        0.0,
        _q1,
        np.zeros((2, 2)),
        np.zeros((2, 2)),
    )
)
reg_simple("GalileoCamera")
reg_simple("GlasGfmCamera")
reg_simple(
    "QuickBirdCamera",
    bad_props=_FIT_PROPS + ("parameter_subset", "parameter_with_derivative_subset", "parameter_name_subset"),
)
reg_simple("SimpleCamera")
reg("SensrbCamera")(
    lambda c: geocal.SensrbCamera(
        _q1,
        0,
        0,
        0,
        0,
        0,
        0,
        0,
        1e3,
        1,
        256,
        2e-3,
        2e-3,
        2.85e3,
        FrameCoordinate(0, 128),
    )
)
reg("SpotCamera")(
    lambda c: geocal.SpotCamera(
        geocal.vector_double([1e-5 * i for i in range(10)]),
        geocal.vector_double([1e-5 * i for i in range(10)]),
    )
)
reg("SubCamera")(lambda c: geocal.SubCamera(mk_camera(), 0, 10, 1, 100))
for _n in ("Camera", "Orbit", "OrbitCorrection"):
    SKIPPED[_n] = (
        "abstract base class, the constructor is protected so it can't be "
        "called from Python (instances come from derived classes)"
    )
reg_simple("ObserverCamera", pickle=False)
reg_simple("ObserverOrbit", pickle=False)

# Orbits
reg_simple("KeplerOrbit")
reg_simple("CombineOrbit")
reg("OrbitOffsetCorrection")(
    lambda c: geocal.OrbitOffsetCorrection(KeplerOrbit(mk_time(), mk_time() + 1000.0))
)
reg("OrbitScCoorOffset")(
    lambda c: geocal.OrbitScCoorOffset(KeplerOrbit(), np.array([1.0, 2.0, 3.0]))
)
reg("OrbitTimeShift")(lambda c: geocal.OrbitTimeShift(KeplerOrbit(), 0.5))
reg("OrbitPiecewiseCorrection")(
    lambda c: geocal.OrbitPiecewiseCorrection(
        KeplerOrbit(mk_time(), mk_time() + 1000.0),
        geocal.PiecewiseLinear(mk_times(), np.array([0, 0], dtype=np.int32)),
        geocal.PiecewiseLinear(mk_times(), np.array([0, 0], dtype=np.int32)),
        geocal.PiecewiseLinear(mk_times(), np.array([0, 0], dtype=np.int32)),
    )
)
reg("PiecewiseLinear")(
    lambda c: geocal.PiecewiseLinear(mk_times(), np.array([0, 0], dtype=np.int32))
)
reg("OrbitListCache")(
    lambda c: geocal.OrbitListCache(KeplerOrbit(), mk_time_table(), 0.0)
)


def mk_vector_orbit_data():
    return [KeplerOrbit().orbit_data(mk_time() + 10.0 * i) for i in range(3)]


reg("OrbitQuaternionList")(lambda c: geocal.OrbitQuaternionList(mk_vector_orbit_data()))
reg("OrbitQuaternionListOffset")(
    lambda c: geocal.OrbitQuaternionListOffset(
        TABLE["OrbitQuaternionList"].make(c), np.array([1.0, 2.0, 3.0])
    )
)
reg("TleOrbit")(
    lambda c: geocal.TleOrbit(
        "1 25544U 98067A   08264.51782528 -.00002182  00000-0 -11606-4 0  2927\n"
        "2 25544  51.6416 247.4627 0006703 130.5360 325.0288 15.72125391563537"
    )
)
reg("PosCsephb")(
    lambda c: geocal.PosCsephb(
        KeplerOrbit(),
        mk_time(),
        mk_time() + 20.0,
        0.5,
        geocal.PosCsephb.LINEAR,
        geocal.PosCsephb.NO_LAGRANGE,
        geocal.PosCsephb.EPHEMERIS_QUALITY_GOOD,
        geocal.PosCsephb.ACTUAL,
        geocal.PosCsephb.CARTESIAN_FIXED,
    )
)
reg("AttCsattb")(
    lambda c: geocal.AttCsattb(
        KeplerOrbit(),
        mk_time(),
        mk_time() + 20.0,
        0.5,
        geocal.AttCsattb.LINEAR,
        geocal.AttCsattb.NO_LAGRANGE,
        geocal.AttCsattb.ATTITUDE_QUALITY_GOOD,
        geocal.AttCsattb.ACTUAL,
        geocal.AttCsattb.CARTESIAN_FIXED,
    )
)
reg("OrbitDes")(
    lambda c: geocal.OrbitDes(TABLE["PosCsephb"].make(c), TABLE["AttCsattb"].make(c))
)
reg_simple("YprOrbitData", mk_orbit_data())
reg("QuaternionOrbitData")(lambda c: mk_orbit_data())
reg("AircraftOrbitData")(
    lambda c: geocal.AircraftOrbitData(
        mk_time(), mk_geodetic(), np.array([1.0, 2.0, 3.0]), 0.1, 0.2, 0.3
    )
)
reg("ArgusOrbitData")(
    lambda c: geocal.ArgusOrbitData(
        mk_time(),
        "file.jpg",
        1,
        mk_geodetic(),
        np.array([1.0, 2.0, 3.0]),
        0.1,
        0.2,
        0.3,
    )
)

# Time tables
reg("ConstantSpacingTimeTable")(lambda c: mk_time_table())
reg("RollingShutterConstantTimeTable")(
    lambda c: geocal.RollingShutterConstantTimeTable(mk_time(), mk_time() + 1.0)
)
reg("ConstantSpacingFrameletTimeTable")(
    lambda c: geocal.ConstantSpacingFrameletTimeTable(
        mk_time(), mk_time() + 1.0, 4, 1e-3
    )
)
reg_simple("MeasuredTimeTable", mk_times())
# QuickBirdTimeTable can't be pickled ("unregistered class"), probably it
# is missing from the serialization registration. Bug reported.
reg("QuickBirdTimeTable", pickle=False)(
    lambda c: geocal.QuickBirdTimeTable(
        str(c.data / "06JAN06033849-P1BS-005545519120_01_P001.IMD")
    )
)

# ----------------------------------------------------------------------
# Datums, DEMs, map info
# ----------------------------------------------------------------------
reg_simple("MapInfo", geocal.GeodeticConverter(), -118.0, 36.0, -117.9, 35.9, 100, 100)
reg("SimpleDem")(lambda c: SimpleDem(10.0))
reg_simple("SimpleDatum", 5.0)
reg_simple("DatumGeoid96", "")
_did_file = "/data/bank/anc/DID/MeanSeaLevel/current/geoid_2160h_4320w.half"
reg(
    "DidDatum",
    marks=(
        pytest.mark.skipif(
            not os.path.exists(_did_file), reason="need the AFIDS DID geoid file"
        ),
    ),
)(lambda c: geocal.DidDatum(_did_file))
reg("GdalDatum")(lambda c: geocal.GdalDatum(str(c.data / "egm96.img")))
# Reading MemoryDem.elevation_data corrupts the heap (the wrapper returns a
# boost::multi_array it then can't destroy correctly). Bug reported.
reg("MemoryDem", pickle=False, bad_props=("elevation_data",))(
    lambda c: geocal.MemoryDem(geocal.SimpleDatum(), mk_mapinfo(), False)
)
reg("DemMapInfoOffset")(
    lambda c: geocal.DemMapInfoOffset(TABLE["GdalDem"].make(c), 5.0)
)
reg("GdalDem")(lambda c: geocal.GdalDem(str(c.data / "dem_foot.tif")))
reg("VicarLiteDem")(lambda c: geocal.VicarLiteDem(str(c.data / "Stereo/nevada_elv_aoi.img")))


# ----------------------------------------------------------------------
# Raster images
# ----------------------------------------------------------------------
# MagnifyReplicate and SmoothImage have a number_tile property that raises
# AttributeError, and can't be pickled for the same reason. Bug reported.
# The multiband classes built on MemoryMultiBand can't be pickled
# ("unregistered class"), nor can the ones wrapping them.
# Reading the "data" property of a raster that isn't a MemoryRasterImage
# crashes (segmentation fault), as does RasterImageTileIterator.end. Bugs
# reported, so those aren't read here.
_NO_DATA = ("data",)
reg("MemoryRasterImage")(lambda c: mk_raster())
reg_simple("MemoryRasterImageFloat", 20, 30)
reg_simple("ConstantRasterImage", 20, 30, 5)
reg_simple("ArrayRasterImage")
for _n in ("CalcRaster", "CalcRasterMultiBand"):
    SKIPPED[_n] = "abstract base class, the constructor is protected"
reg("RasterImageMultiBandVariable")(
    lambda c: geocal.RasterImageMultiBandVariable([mk_raster(), mk_raster()])
)
reg("MemoryMultiBand", pickle=False)(lambda c: mk_multiband())
reg("ApplyMask", bad_props=_NO_DATA)(lambda c: geocal.ApplyMask(mk_raster(), mk_raster(), 0))
reg("ContextSqrtDecodeImage", bad_props=_NO_DATA)(lambda c: geocal.ContextSqrtDecodeImage(mk_raster()))
reg("DemToRaster", bad_props=_NO_DATA)(lambda c: geocal.DemToRaster(SimpleDem(10.0), mk_mapinfo()))
reg("DoughnutAverage", pickle=False, bad_props=_NO_DATA)(
    lambda c: geocal.DoughnutAverage(mk_multiband(), 5, 3, True)
)
reg("MagnifyBilinear", bad_props=_NO_DATA)(lambda c: geocal.MagnifyBilinear(mk_raster(), 2))
reg("MagnifyReplicate", pickle=False, bad_props=_NO_DATA + ("number_tile",))(lambda c: geocal.MagnifyReplicate(mk_raster(), 2))
reg("MapReprojectedImage", pickle=False)(
    lambda c: geocal.MapReprojectedImage(
        MemoryRasterImage(mk_mapinfo()), mk_mapinfo()
    )
)
reg("RasterAveraged", bad_props=_NO_DATA)(lambda c: geocal.RasterAveraged(mk_raster(), 2, 2))
reg("RasterAveragedMultiBand", pickle=False, bad_props=_NO_DATA)(
    lambda c: geocal.RasterAveragedMultiBand(mk_multiband(), 2, 2)
)
reg("RasterSubSample")(lambda c: geocal.RasterSubSample(mk_raster(), 2, 2))
reg("ScaleImage", bad_props=_NO_DATA)(lambda c: geocal.ScaleImage(mk_raster(), 2.0))
reg("ScaleImageMultiBand", pickle=False, bad_props=_NO_DATA)(lambda c: geocal.ScaleImageMultiBand(mk_multiband(), 2.0))
reg("SmoothImage", pickle=False, bad_props=_NO_DATA + ("number_tile",))(lambda c: geocal.SmoothImage(mk_raster(), 3))
reg("SubRasterImage")(lambda c: geocal.SubRasterImage(mk_raster(), 2, 3, 10, 12))
reg("SubRasterImageMultiBand", pickle=False)(
    lambda c: geocal.SubRasterImageMultiBand(mk_multiband(), 2, 3, 10, 12)
)
reg("QuickMosaic", bad_props=_NO_DATA)(
    lambda c: geocal.QuickMosaic(
        mk_mapinfo(),
        [MemoryRasterImage(mk_mapinfo())],
    )
)
reg("RasterImageWrapCvdNorm", pickle=False, bad_props=_NO_DATA)(
    lambda c: geocal.RasterImageWrapCvdNorm(TABLE["DoughnutAverage"].make(c), 0)
)
reg("RasterImageWrapPandif", pickle=False, bad_props=_NO_DATA)(
    lambda c: geocal.RasterImageWrapPandif(TABLE["DoughnutAverage"].make(c))
)
reg("PanSharpen", pickle=False, bad_props=_NO_DATA)(
    lambda c: geocal.PanSharpen(
        MemoryRasterImage(mk_mapinfo()),
        geocal.RasterImageMultiBandVariable(
            [MemoryRasterImage(mk_mapinfo()), MemoryRasterImage(mk_mapinfo())]
        ),
        False,
        False,
    )
)
reg("PaintClass", bad_props=_NO_DATA)(
    lambda c: geocal.PaintClass(
        mk_raster(), mk_raster(), np.zeros((3, 3), dtype=np.int32), 1
    )
)
reg("WorldView2CloudMask", pickle=False, bad_props=_NO_DATA)(
    lambda c: geocal.WorldView2CloudMask(mk_multiband(8), 10, 0.5, 0.5)
)
def _make_ibis(c):
    fname = str(c.tmp_path / "md.ibis")
    geocal.IbisFile(fname, 10, ["FULL", "FULL"] + ["DOUB"] * 8)
    return fname


reg("MaterialDetect", pickle=False, bad_props=_NO_DATA)(
    lambda c: geocal.MaterialDetect(
        mk_raster(),
        mk_raster(),
        mk_multiband(),
        np.array([1.0]),
        np.array([1.0]),
        np.array([1], dtype=np.int32),
        _make_ibis(c),
        1.0,
    )
)
reg("RasterImageTileIterator", pickle=False, bad_props=("end",))(lambda c: geocal.RasterImageTileIterator(mk_raster()))
reg("GeometricModelImage", bad_props=_NO_DATA)(
    lambda c: geocal.GeometricModelImage(
        mk_raster(), geocal.QuadraticGeometricModel(), 20, 30
    )
)
reg("GdalRasterImage")(lambda c: geocal.GdalRasterImage(str(c.data / "pan.tif")))
reg("GdalMultiBand")(lambda c: geocal.GdalMultiBand(str(c.data / "mul.tif")))

# ----------------------------------------------------------------------
# Image ground connections, IGC collections, ray casting
# ----------------------------------------------------------------------
reg("Ipi")(lambda c: mk_ipi())
reg("IpiImageGroundConnection")(lambda c: mk_igc())
reg("ImageGroundConnectionCopy")(lambda c: geocal.ImageGroundConnectionCopy(mk_igc()))
reg("AveragedImageGroundConnection")(
    lambda c: geocal.AveragedImageGroundConnection(mk_igc(), 2, 2)
)
reg("MagnifyBilinearImageGroundConnection")(
    lambda c: geocal.MagnifyBilinearImageGroundConnection(mk_igc(), 2)
)
reg("ScaleImageGroundConnection")(
    lambda c: geocal.ScaleImageGroundConnection(mk_igc(), 2.0)
)
reg("OffsetImageGroundConnection")(
    lambda c: geocal.OffsetImageGroundConnection(mk_igc(), 1.0, 2.0)
)
reg("MapInfoImageGroundConnection")(
    lambda c: geocal.MapInfoImageGroundConnection(
        MemoryRasterImage(mk_mapinfo()), SimpleDem()
    )
)
reg("OrbitDataImageGroundConnection")(
    lambda c: geocal.OrbitDataImageGroundConnection(
        mk_orbit_data(), mk_camera(), SimpleDem(), MemoryRasterImage(1, 256), "T"
    )
)
reg("RpcImageGroundConnection")(lambda c: c.fx("igc_rpc"))
reg("RsmImageGroundConnection")(
    lambda c: geocal.RsmImageGroundConnection(
        c.fx("rsm"), SimpleDem(), MemoryRasterImage(100, 100)
    )
)
reg("IgcRollingShutter")(
    lambda c: geocal.IgcRollingShutter(
        KeplerOrbit(),
        geocal.RollingShutterConstantTimeTable(mk_time(), mk_time() + 1.0),
        mk_camera(),
        SimpleDem(),
        MemoryRasterImage(100, 256),
    )
)
reg("IgcMapProjected", bad_props=_NO_DATA)(
    lambda c: geocal.IgcMapProjected(mk_mapinfo(), mk_igc(), 1, 1, False)
)
def _igc_mb():
    return geocal.MapInfoImageGroundConnection(
        geocal.RasterImageMultiBandVariable(
            [MemoryRasterImage(mk_mapinfo()), MemoryRasterImage(mk_mapinfo())]
        ),
        SimpleDem(),
    )


reg("IgcMapProjectedMultiBand", pickle=False, bad_props=_NO_DATA)(
    lambda c: geocal.IgcMapProjectedMultiBand(mk_mapinfo(), _igc_mb(), 1, 1, False)
)
reg("IgcSimulated", bad_props=_NO_DATA)(
    lambda c: geocal.IgcSimulated(mk_igc(), MemoryRasterImage(mk_mapinfo()), 1, False)
)
reg("IgcSimulatedRayCaster", bad_props=_NO_DATA)(
    lambda c: geocal.IgcSimulatedRayCaster(mk_igc(), MemoryRasterImage(mk_mapinfo()))
)
reg("IgcRayCaster")(lambda c: geocal.IgcRayCaster(mk_igc()))
reg("RayCasterResampler")(
    lambda c: geocal.RayCasterResampler(
        geocal.IgcRayCaster(mk_igc()), mk_mapinfo()
    )
)
reg("RayIntersect")(lambda c: geocal.RayIntersect(mk_igc(), mk_igc()))
for _n in ("ImageGroundConnection", "IgcCollection"):
    SKIPPED[_n] = "abstract base class, the constructor is protected"
reg("IgcArray")(lambda c: geocal.IgcArray([mk_igc(), mk_igc()]))
reg_simple("IgcMultiplePass")
reg("IgcCollectionOrbitData")(
    lambda c: geocal.IgcCollectionOrbitData(KeplerOrbit(), mk_camera(), SimpleDem())
)
reg("IgcCollectionRollingShutter")(
    lambda c: geocal.IgcCollectionRollingShutter(
        KeplerOrbit(), mk_camera(), SimpleDem()
    )
)
reg_simple("GeometricTiePoints")
reg_simple("QuadraticGeometricModel")

# ----------------------------------------------------------------------
# Matchers, masks, tie points, misc algorithms
# ----------------------------------------------------------------------
reg_simple("CcorrMatcher")
reg_simple("LsmMatcher")
reg_simple("CcorrLsmMatcher")
reg_simple("PhaseCorrelationMatcher")
reg("PyramidImageMatcher")(
    lambda c: geocal.PyramidImageMatcher(geocal.CcorrMatcher(), 2)
)
reg_simple("ForstnerFeatureDetector")
reg("IgcImageToImageMatch")(
    lambda c: geocal.IgcImageToImageMatch(mk_igc(), mk_igc(), geocal.CcorrMatcher())
)
reg("SurfaceImageToImageMatch")(
    lambda c: geocal.SurfaceImageToImageMatch(
        mk_igc(), mk_igc(), mk_mapinfo(), geocal.CcorrMatcher()
    )
)
reg("DemMatch")(
    lambda c: geocal.DemMatch(
        geocal.IgcImageToImageMatch(mk_igc(), mk_igc(), geocal.CcorrMatcher()),
        geocal.RayIntersect(mk_igc(), mk_igc()),
        10.0,
    )
)
reg("GroundMaskImage")(lambda c: geocal.GroundMaskImage(MemoryRasterImage(mk_mapinfo())))
reg("ImageMaskImage")(lambda c: geocal.ImageMaskImage(mk_raster()))
reg("ImageMaskAveraged", pickle=False)(
    lambda c: geocal.ImageMaskAveraged(geocal.ImageMaskImage(mk_raster()), 2, 2)
)
reg_simple("CombinedGroundMask")
reg_simple("CombinedImageMask")
reg_simple("TiePoint", 2)
reg_simple("TiePointCollection")
reg_simple("TiePointVector", pickle=False)
reg_simple("Statistic")
reg_simple("Covariance", pickle=False)
reg_simple("RefractionMsp")
reg_simple("RefractionSdp", 1000.0, 35.0)
reg_simple("NoVelocityAberration")
reg_simple("VelocityAberrationExact")
reg_simple("VelocityAberrationFirstOrder")
reg_simple("Fftw2dForward", 4, 4, pickle=False)
reg_simple("Fftw2dBackward", 4, 4, pickle=False)
reg("IterativeMorphologicalDilation", pickle=False)(
    lambda c: geocal.IterativeMorphologicalDilation(
        np.ones((10, 10)), np.ones((10, 10), dtype=bool)
    )
)
def _resampler(c):
    jj, ii = np.meshgrid(np.arange(30), np.arange(20))
    return geocal.Resampler(
        149.019 + 2e-3 * jj / 30, -21.4811 - 1.9e-3 * ii / 20, mk_mapinfo()
    )


reg("Resampler", pickle=False)(_resampler)
reg_simple("JiaSample", 1, pickle=False)
reg_simple("GenericObject", pickle=False)
reg_simple("GenericObjectMap", pickle=False)
reg_simple("GeoCalTempFile", pickle=False)
reg_simple("WithParameter", pickle=False)
reg_simple("WithParameterNested", pickle=False)
# An empty WithParameterShare raises from all its parameter properties
reg_simple("WithParameterShare", pickle=False, read_props=False)
reg_simple("PlanetConstant", pickle=False)
reg_simple("SpiceHelper", pickle=False)
reg_simple("GdalBase", pickle=False, read_props=False)
reg_simple("VicarOgr", pickle=False)
for _n in ("ios", "iostream", "istream", "ostream"):
    SKIPPED[_n] = "std stream wrapper, needs a C++ stream buffer, not constructible in Python"

# Exceptions
for _n in (
    "Exception",
    "ConvergenceFailure",
    "ImageGroundConnectionFailed",
    "MetadataMissing",
    "NoCoverage",
):
    reg_simple(_n, "test message", pickle=False)

# Vectors of wrapped objects. Elements are added by append.
for _n, _el in (
    ("Vector_Camera", lambda: mk_camera()),
    ("Vector_GroundCoordinate", lambda: mk_geodetic()),
    ("Vector_GroundMask", lambda: geocal.GroundMaskImage(MemoryRasterImage(mk_mapinfo()))),
    ("Vector_ImageCoordinate", lambda: ImageCoordinate(1.0, 2.0)),
    ("Vector_ImageCoordinatePtr", lambda: ImageCoordinate(1.0, 2.0)),
    ("Vector_ImageGroundConnection", lambda: mk_igc()),
    ("Vector_ImageMask", lambda: geocal.ImageMaskImage(mk_raster())),
    ("Vector_InterestPoint", lambda: geocal.InterestPoint(ImageCoordinate(1.0, 2.0), 0.5)),
    ("Vector_RasterImage", lambda: mk_raster()),
    ("Vector_Time", lambda: mk_time()),
):
    reg_simple(_n, pickle=False)
reg_simple("Vector_Time2", pickle=False)
reg_simple("Vector_QuaternionOrbitData", pickle=False)
reg_simple("Vector_ArgusOrbitData", pickle=False)
reg_simple("Vector_RsmBSubgroup", pickle=False)

# ----------------------------------------------------------------------
# RPC and RSM
# ----------------------------------------------------------------------
reg("Rpc")(lambda c: c.fx("rpc"))
reg_simple("RsmPolynomial", 1, 1, 1)
reg_simple("RsmLowOrderPolynomial")
reg_simple("RsmIdTiming", 1, 1, 0.1, 0.1)
reg("RsmRationalPolynomial")(lambda c: c.fx("rsm_rational_polynomial"))
reg("RsmGrid")(lambda c: c.fx("rsm_grid"))
reg("RsmMultiSection")(lambda c: c.fx("rsm_ms_polynomial"))
reg("RsmRpPlusGrid")(
    lambda c: geocal.RsmRpPlusGrid(c.fx("rsm_rational_polynomial"), c.fx("rsm_grid"))
)
reg("Rsm")(lambda c: c.fx("rsm"))
reg("RsmId")(
    lambda c: geocal.RsmId(
        c.fx("rsm_rational_polynomial"), geocal.GeodeticRadianConverter()
    )
)
# The default constructed versions of these crash (segmentation fault) when
# printed, so use the constructors that take an image ground connection. Bug
# reported.
def _rsm_id(c):
    return geocal.RsmId(
        c.fx("rsm_rational_polynomial"), geocal.GeodeticRadianConverter()
    )


def _hrange(c):
    rpc = c.fx("igc_rpc").rpc
    return rpc.height_offset - rpc.height_scale, rpc.height_offset + rpc.height_scale


reg("RsmAdjustableParameterA")(
    lambda c: geocal.RsmAdjustableParameterA(c.fx("igc_rpc"), _rsm_id(c))
)
reg("RsmAdjustableParameterB")(
    lambda c: geocal.RsmAdjustableParameterB(c.fx("igc_rpc"), *_hrange(c), _rsm_id(c))
)
reg("RsmBParameterDesc")(
    lambda c: geocal.RsmBParameterDesc(c.fx("igc_rpc"), *_hrange(c))
)
reg("RsmDirectCovarianceA")(
    lambda c: geocal.RsmDirectCovarianceA(c.fx("igc_rpc"), _rsm_id(c))
)
reg("RsmIndirectCovarianceB")(
    lambda c: geocal.RsmIndirectCovarianceB(c.fx("igc_rpc"), *_hrange(c), _rsm_id(c))
)
reg("RsmBSubgroup")(
    lambda c: geocal.RsmBSubgroup(np.eye(2), 0, 1.0, 0.5, 0.5, 10.0)
)
reg("RsmBUnmodeledCovariance")(
    lambda c: geocal.RsmBUnmodeledCovariance(
        np.eye(2), 1.0, 0.5, 0.5, 10.0, 1.0, 0.5, 0.5, 10.0
    )
)

# ----------------------------------------------------------------------
# Orbits from arrays and files
# ----------------------------------------------------------------------
_eph_t = np.array([0.0, 10.0, 20.0, 30.0])
_eph_pos = np.array([[7.0e6, 0, 0]] * 4)
_eph_vel = np.array([[0, 7.0e3, 0]] * 4)
_att_t = np.array([0.0, 10.0, 20.0, 30.0])
_att_q = np.array([[1.0, 0, 0, 0]] * 4)
for _n in ("EciTod_TimeAcs", "EciTod_TimeJ2000", "Eci_TimeJ2000", "Eci_TimePgs"):
    reg_simple(
        f"OrbitArray_{_n}",
        _eph_t,
        _eph_pos,
        _eph_vel,
        _att_t,
        _att_q,
        pickle=False,
    )
for _n in (
    "EciTodBurl_TimeAcs",
    "EciTod_TimeAcs",
    "EciTod_TimeJ2000",
    "Eci_TimeJ2000",
    "Eci_TimePgs",
):
    # The Burl version can't be pickled ("unregistered class")
    reg(f"HdfOrbit_{_n}", marks=(require_hdf5,), pickle=_n != "EciTodBurl_TimeAcs")(
        lambda c, _n=_n: getattr(geocal, f"HdfOrbit_{_n}")(
            str(c.data / "sample_orbit.h5")
        )
    )
reg("HdfFile", marks=(require_hdf5,), pickle=False)(
    lambda c: geocal.HdfFile(str(c.data / "sample_orbit.h5"))
)
reg("PosExportOrbit", marks=(require_spice,))(
    lambda c: geocal.PosExportOrbit(
        str(c.data / "s251_sbet_subset.txt"), mk_time()
    )
)
reg("ArgusOrbit")(lambda c: geocal.ArgusOrbit(str(c.data / "argus.csv")))

# Planetary / SPICE based
def _klist(c):
    return geocal.SpiceKernelList([str(c.data / "spice/geocal.ker")])


reg("SpiceKernelList", marks=(require_spice,), pickle=False)(_klist)
reg("SpiceKeplerOrbit", marks=(require_spice,))(
    lambda c: geocal.SpiceKeplerOrbit(
        np.array([7.0e6, 0.001, 1.0, 1.0, 1.0, 1.0, 0.0, 398600.44]),
        mk_time(),
        mk_time() + 1000.0,
    )
)
reg("SpiceDem", marks=(require_spice,))(
    lambda c: geocal.SpiceDem(499, mk_time(), geocal.vector_string([str(c.data / "spice/geocal.ker")]))
)
reg("SpiceOrbit", marks=(require_spice,))(lambda c: geocal.SpiceOrbit(-82, ""))
reg("SpicePlanetOrbit", marks=(require_spice,))(
    lambda c: geocal.SpicePlanetOrbit(
        "GLL",
        "GLL_SCAN_PLANE",
        geocal.vector_string([str(c.data / "galileo_kernel/galileo.ker")]),
        geocal.PlanetConstant.EUROPA_NAIF_CODE,
    )
)

# ----------------------------------------------------------------------
# File based: VICAR, IBIS, GDAL, DEMs, multifile rasters, MSPI
# ----------------------------------------------------------------------
reg("VicarFile", marks=(require_vicar,), pickle=False)(
    lambda c: geocal.VicarFile(str(c.data / "vicar.img"))
)
reg("VicarLiteFile", pickle=False)(
    lambda c: geocal.VicarLiteFile(str(c.data / "vicar.img"))
)
reg("VicarLiteRasterImage")(
    lambda c: geocal.VicarLiteRasterImage(str(c.data / "vicar.img"))
)
reg("VicarRasterImage", marks=(require_vicar,))(
    lambda c: geocal.VicarRasterImage(str(c.data / "vicar.img"))
)
reg("VicarDem", marks=(require_vicar,))(
    lambda c: geocal.VicarDem(str(c.data / "Stereo/nevada_elv_aoi.img"))
)
reg("VicarException", pickle=False)(lambda c: geocal.VicarException(1, "message"))
SKIPPED["VicarArgument"] = (
    "only works inside a VICAR/TAE program (the programs use "
    "VicarArgument(sys.argv)); outside one the constructor crashes (segmentation fault)"
)
reg("VicarCartLabMultifileSetup", marks=(require_vicar,), pickle=False)(
    lambda c: geocal.VicarCartLabMultifileSetup(mk_mapinfo())
)
reg("IbisFile", pickle=False)(
    lambda c: geocal.IbisFile(str(c.tmp_path / "t.ibis"), 5, ["FULL", "DOUB"])
)
reg("GeotiffFile", pickle=False)(
    lambda c: geocal.GeotiffFile(str(c.data / "dem_foot.tif"), "r")
)
reg("ImagePointDisplay", pickle=False)(
    lambda c: geocal.ImagePointDisplay(
        str(c.tmp_path / "ipd.tif"), "GTiff", 10, 10, geocal.GdalRasterImage.Byte
    )
)
reg("MolaDemFile", pickle=False)(lambda c: geocal.MolaDemFile(str(c.data / "dem_foot.tif")))
reg("Srtm90mData")(lambda c: geocal.Srtm90mData(str(c.data / "srtm_90m_dem")))
reg("Srtm90mDem")(lambda c: geocal.Srtm90mDem(str(c.data / "srtm_90m_dem"), True, geocal.SimpleDatum()))
reg("UsgsDemData")(lambda c: geocal.UsgsDemData(str(c.data / "usgs_dem")))
reg("UsgsDem")(lambda c: geocal.UsgsDem(str(c.data / "usgs_dem"), True, geocal.SimpleDatum()))
