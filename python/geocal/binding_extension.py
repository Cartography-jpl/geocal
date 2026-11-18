# Python methods of the C++ classes that the SWIG .i files had as
# %pythoncode. The nanobind bindings (lib/**/*_nb.cc) bind the C++; these
# are added to the bound classes here, grouped by the .i file they came
# from. (Python code that has a module of its own, e.g.
# ibis_file_extension.py, stays there.)
from __future__ import annotations

from collections.abc import Callable, Iterator
from typing import Any

import geocal_cxx
import numpy as np
from geocal_cxx import VicarArgument, VicarFile, VicarRasterImage


def add_to_virtual_base(base: type, name: str, f: Any) -> None:
    """Add a python method to a bound class and to the bound classes that
    have it as a virtual (or second) C++ base. (Such a base isn't a nanobind
    base, so they don't inherit from it in python; each such class has the
    base's name in _cxx_bases, see cxx_python_rules_nb::cxx_bases.)"""
    setattr(base, name, f)
    for c in vars(geocal_cxx).values():
        if isinstance(c, type) and base.__name__ in vars(c).get("_cxx_bases", ()):
            setattr(c, name, f)


# -- vicar_file.i ---------------------------------------------------------


def _vicar_file_rsm_save_xml(self: VicarFile, value: Any) -> None:
    """Save an Rsm in the file, as XML."""
    self._v_rsm(value, self.RSM_XML_FILE)


def _vicar_file_igc_glas_gfm_save_xml(self: VicarFile, value: Any) -> None:
    """Save an IgcGlasGfm in the file, as XML."""
    self._v_igc_glas_gfm(value, self.GLAS_GFM_XML_FILE)


def _vicar_file_getitem(self: VicarFile, key: Any) -> Any:
    """A label: f["NL"], or with a property f["PROP", "KEY"]."""
    if isinstance(key, (list, tuple)):
        prop, ky = key
        tp = self.ltype(prop + " " + ky)
        if tp == VicarFile.VICAR_INT:
            return self.label_int(ky, prop)
        if tp == VicarFile.VICAR_REAL:
            return self.label_double(ky, prop)
        return self.label_string(ky, prop)
    tp = self.ltype(key)
    if tp == VicarFile.VICAR_INT:
        return self.label_int(key)
    if tp == VicarFile.VICAR_REAL:
        return self.label_double(key)
    return self.label_string(key)


def _vicar_file_setitem(self: VicarFile, key: Any, v: Any) -> None:
    """Set a label: f["NL"] = v, or with a property f["PROP", "KEY"] = v."""
    if isinstance(key, (list, tuple)):
        prop, ky = key
        self.label_set(ky, v, prop)
    else:
        self.label_set(key, v)


VicarFile.rsm_save_xml = _vicar_file_rsm_save_xml  # type: ignore[method-assign]
VicarFile.igc_glas_gfm_save_xml = _vicar_file_igc_glas_gfm_save_xml  # type: ignore[method-assign]
VicarFile.__getitem__ = _vicar_file_getitem  # type: ignore[method-assign]
VicarFile.__setitem__ = _vicar_file_setitem  # type: ignore[method-assign]

# -- vicar_raster_image.i -------------------------------------------------


def _vicar_raster_image_getitem(self: VicarRasterImage, key: Any) -> Any:
    """A label of the file (see VicarFile.__getitem__)."""
    return self.vicar_file[key]


def _vicar_raster_image_setitem(self: VicarRasterImage, key: Any, v: Any) -> None:
    """Set a label of the file (see VicarFile.__setitem__)."""
    self.vicar_file[key] = v


VicarRasterImage.__getitem__ = _vicar_raster_image_getitem  # type: ignore[method-assign]
VicarRasterImage.__setitem__ = _vicar_raster_image_setitem  # type: ignore[method-assign]

# -- vicar_argument.i -----------------------------------------------------


def _vicar_argument_getitem(self: VicarArgument, key: Any) -> Any:
    """The value of a VICAR argument (a list, or a single value if it has
    one)."""
    k = str(key).upper()
    t = self.type_string(k)
    r: Any = None
    if t == "STRING":
        r = self.arg_str(k)
    elif t == "REAL":
        r = self.arg_real(k)
    elif t == "INT":
        r = self.arg_int(k)
    if self.type_count(k) == 1:
        r = r[0]
    return r


def _vicar_argument_setitem(self: VicarArgument, key: Any, val: Any) -> None:
    """Write an output argument."""
    k = str(key).upper()
    t = self.type_string(k)
    if t == "STRING":
        self.write_out(k, str(val))
    elif t == "REAL":
        self.write_out(k, float(val))
    elif t == "INT":
        self.write_out(k, int(val))


VicarArgument.__getitem__ = _vicar_argument_getitem  # type: ignore[method-assign]
VicarArgument.__setitem__ = _vicar_argument_setitem  # type: ignore[method-assign]

# -- resampler.i ----------------------------------------------------------


def _resampler_line_range(self: Any) -> slice:
    """Slice of the swath lines that the data passed to resample_field
    should be subset to. This is all the lines if we don't have a
    swath range."""
    if not self.has_swath_range:
        return slice(0, None)
    return slice(self.swath_line_start, self.swath_line_start + self.swath_number_line)


def _resampler_sample_range(self: Any) -> slice:
    """Slice of the swath samples that the data passed to resample_field
    should be subset to. This is all the samples if we don't have a
    swath range."""
    if not self.has_swath_range:
        return slice(0, None)
    return slice(
        self.swath_sample_start, self.swath_sample_start + self.swath_number_sample
    )


geocal_cxx.Resampler.line_range = property(_resampler_line_range)  # type: ignore[assignment, method-assign]
geocal_cxx.Resampler.sample_range = property(_resampler_sample_range)  # type: ignore[assignment, method-assign]

# -- gdal_raster_image.i --------------------------------------------------

if hasattr(geocal_cxx, "GdalRasterImage"):

    def _gdal_getitem(self: Any, key: Any) -> Any:
        """Metadata: img["KEY"], or with a domain img["DOMAIN", "KEY"]."""
        if isinstance(key, (list, tuple)):
            domain, ky = key
            return self.metadata(ky, domain)
        return self.metadata(key)

    def _gdal_setitem(self: Any, key: Any, v: Any) -> None:
        """Set metadata: img["KEY"] = v, or img["DOMAIN", "KEY"] = v."""
        if isinstance(key, (list, tuple)):
            domain, ky = key
            self.set_metadata(ky, v, domain)
        else:
            self.set_metadata(key, v)

    def _gdal_contains(self: Any, key: Any) -> bool:
        """True if the metadata is there ("KEY" or ("DOMAIN", "KEY"))."""
        if isinstance(key, (list, tuple)):
            domain, ky = key
            return self.has_metadata(ky, domain)
        return self.has_metadata(key)

    geocal_cxx.GdalRasterImage.__getitem__ = _gdal_getitem  # type: ignore[method-assign]
    geocal_cxx.GdalRasterImage.__setitem__ = _gdal_setitem  # type: ignore[method-assign]
    geocal_cxx.GdalRasterImage.__contains__ = _gdal_contains  # type: ignore[method-assign]

# -- orbit_quaternion_list.i ----------------------------------------------


def _quaternion_orbit_data_gen(self: Any) -> Iterator[Any]:
    """Generator version of quaternion_orbit_data."""
    for i in range(self.quaternion_orbit_data_size):
        yield self.quaternion_orbit_data_i(i)


geocal_cxx.OrbitQuaternionList.quaternion_orbit_data_gen = _quaternion_orbit_data_gen  # type: ignore[method-assign]

# -- orbit_des.i: the NITF DES field names --------------------------------


def _props(cls: Any, fields: dict[str, Callable[[Any], Any]]) -> None:
    for name, f in fields.items():
        setattr(cls, name, property(f))


_props(
    geocal_cxx.PosCsephb,
    {
        "qual_flag_eph": lambda s: s.ephemeris_data_quality,
        "interp_type_eph": lambda s: s.interpolation_type,
        "interp_order_eph": lambda s: s.lagrange_order,
        "ephem_flag": lambda s: s.ephemeris_source,
        "eci_ecf_ephem": lambda s: 1 if s.is_cf else 0,
        "dt_ephem": lambda s: s.time_step,
        "date_ephem": lambda s: int(s.min_time_split()[0]),
        "t0_ephem": lambda s: float(s.min_time_split()[1]),
        "reserved_len": lambda s: 0,
        "num_ephem": lambda s: s.position_data.shape[0],
        "ephem_x": lambda s: s.position_data[:, 0],
        "ephem_y": lambda s: s.position_data[:, 1],
        "ephem_z": lambda s: s.position_data[:, 2],
    },
)
_props(
    geocal_cxx.AttCsattb,
    {
        "qual_flag_att": lambda s: s.attitude_data_quality,
        "interp_type_att": lambda s: s.interpolation_type,
        "interp_order_att": lambda s: s.lagrange_order,
        "att_type": lambda s: s.attitude_source,
        "eci_ecf_att": lambda s: 1 if s.is_cf else 0,
        "dt_att": lambda s: s.time_step,
        "date_att": lambda s: int(s.min_time_split()[0]),
        "t0_att": lambda s: float(s.min_time_split()[1]),
        "reserved_len": lambda s: 0,
        "num_att": lambda s: s.attitude_data.shape[0],
        "q1": lambda s: s.attitude_data[:, 0],
        "q2": lambda s: s.attitude_data[:, 1],
        "q3": lambda s: s.attitude_data[:, 2],
        "q4": lambda s: s.attitude_data[:, 3],
    },
)

# -- array_ad.i -----------------------------------------------------------


def np_to_array_ad(a: np.ndarray) -> Any:
    """Convert a numpy array of AutoDerivatives to a ArrayAd"""
    nvar = 0
    for i in a.flat:
        if i.number_variable > 0:
            nvar = i.number_variable
            break
    res: (
        geocal_cxx.ArrayAd_double_1
        | geocal_cxx.ArrayAd_double_2
        | geocal_cxx.ArrayAd_double_3
    )
    if len(a.shape) == 1:
        res = geocal_cxx.ArrayAd_double_1(a.shape[0], nvar)
        for i1 in range(res.rows):
            res[i1] = a[i1]
    elif len(a.shape) == 2:
        res = geocal_cxx.ArrayAd_double_2(a.shape[0], a.shape[1], nvar)
        for i1 in range(res.rows):
            for i2 in range(res.cols):
                res[i1, i2] = a[i1, i2]
    elif len(a.shape) == 3:
        res = geocal_cxx.ArrayAd_double_3(a.shape[0], a.shape[1], a.shape[2], nvar)
        for i1 in range(res.rows):
            for i2 in range(res.cols):
                for i3 in range(res.depth):
                    res[i1, i2, i3] = a[i1, i2, i3]
    else:
        raise IndexError("np_to_array_ad only implemented for dimension <= 3")
    return res


def _array_ad_array(self: Any, dtype: Any = None, copy: Any = None) -> np.ndarray:
    """A numpy array of AutoDerivative objects."""
    shape = self.value.shape
    res = np.empty(shape, object)
    for idx in np.ndindex(*shape):
        res[idx] = self.read(*idx)
    return res


def _array_ad_slice_data(self: Any, key: Any) -> Any:
    """The ArrayAd for a slice."""
    if not isinstance(key, tuple):
        key = (key,)
    ad_val = self.value[key]
    ad_jac = self.jacobian[(*key, slice(None))]
    return getattr(geocal_cxx, f"ArrayAd_double_{len(ad_val.shape)}")(ad_val, ad_jac)


def _array_ad_getitem(self: Any, index: Any) -> Any:
    """An element (an AutoDerivative), or an ArrayAd for a slice."""
    t = index if isinstance(index, tuple) else (index,)
    if any(isinstance(x, slice) for x in t):
        return self.slice_data(index)
    return self.read(*t)


def _array_ad_setitem(self: Any, index: Any, val: Any) -> None:
    """Set an element (not a slice)."""
    t = index if isinstance(index, tuple) else (index,)
    if any(isinstance(x, slice) for x in t):
        raise NotImplementedError(
            "__setitem__ can not be used for setting values to slices"
        )
    self.write(*t, val)


for _n in (1, 2, 3, 4):
    _c = getattr(geocal_cxx, f"ArrayAd_double_{_n}")
    _c.__array__ = _array_ad_array
    _c.slice_data = _array_ad_slice_data
    _c.__getitem__ = _array_ad_getitem
    _c.__setitem__ = _array_ad_setitem

__all__ = ["add_to_virtual_base", "np_to_array_ad"]
