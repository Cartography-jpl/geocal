from __future__ import annotations

import typing
from typing import Any

import numpy as np
from geocal_cxx import ArchivePath, VicarFile, VicarRasterImage


def _new_memmap(
    version: int, args: tuple[Any, ...], kwargs: dict[str, Any]
) -> memmap_wrap:
    """For use with pickle, covers common case where we just store the
    arguments needed to create an object. See for example HdfFile"""
    cls = memmap_wrap
    if cls.pickle_format_version() != version:
        raise RuntimeError(
            f"Class is expecting a pickled object with version number {cls.pickle_format_version():d}, but we found {version:d}"
        )
    # The file name is relative to the directory of an archive being read
    # (see ArchivePath), not the current directory. Open the resolved
    # name, but keep the ArchivePath, so saving it again writes a name
    # relative to the archive being written.
    fname = _fname_arg(args, kwargs)
    if fname is None:
        return memmap_wrap(*args, **kwargs)
    p = ArchivePath(str(fname), True)
    args, kwargs = _set_fname_arg(args, kwargs, p.resolved)
    res = memmap_wrap(*args, **kwargs)
    res._set_fname(p)
    return res


def _fname_arg(args: tuple[Any, ...], kwargs: dict[str, Any]) -> Any:
    """The file name given to np.memmap, positional or as filename=."""
    if args:
        return args[0]
    return kwargs.get("filename")


def _set_fname_arg(
    args: tuple[Any, ...], kwargs: dict[str, Any], fname: str
) -> tuple[tuple[Any, ...], dict[str, Any]]:
    """args and kwargs with the file name replaced by fname."""
    if args:
        return (fname, *args[1:]), kwargs
    return args, {**kwargs, "filename": fname}


class memmap_wrap(np.memmap):
    """This adds a wrapper for being able to pickle this object"""

    def __init__(self, *args: Any, **kwargs: Any) -> None:
        # Note we don't need to call np.memmap __init__, because there
        # isn't one. Instead the class has __new__ that sets things up
        # We don't override __new__, so nothing special needs to be done
        # by us to ensure the np.memmap base class is created.
        self.__args_save = args
        self.__kwargs_save = kwargs
        # The file name, saved relative to the archive being written.
        fname = _fname_arg(args, kwargs)
        self.__fname = ArchivePath(str(fname), True) if fname is not None else None

    def _set_fname(self, p: ArchivePath) -> None:
        """Set the file name saved by pickle (_new_memmap)."""
        self.__fname = p

    @classmethod
    def pickle_format_version(cls) -> int:
        return 1

    def __reduce__(self) -> tuple[Any, ...]:
        if "_memmap_wrap__args_save" not in self.__dict__:
            # A slice or other view: numpy makes it without calling
            # __init__, and it isn't the whole file. Pickle its data.
            return typing.cast(tuple[Any, ...], np.array(self).__reduce__())
        args, kwargs = self.__args_save, self.__kwargs_save
        if self.__fname is not None:
            args, kwargs = _set_fname_arg(args, kwargs, self.__fname.save_name())
        return _new_memmap, (1, args, kwargs)


def mmap_file(*args: Any, **kwargs: Any) -> memmap_wrap:
    """Open a VICAR file as a memmap. This either opens for reading or
    creates a new Vicar file with the given map info and data type.

    Usage:
      mmap_file(fname) - Open an existing file for reading. If the
         dtype is supplied that is used, otherwise we read the VICAR
         label and use either np.float64, np.float32, np.int8, np.int16,
         or np.int32. VICAR doesn't differentiate between signed and
         unsigned integers, so if you want the unsigned version you need
         to specify that.
      mmap_file(fname, mi, dtype=value) - Create a new file for
         reading and writing. If dtype isn't supplied, we default to
         np.int8.

    The data type should be one of np.float64, np.float32, np.int8, np.int16,
    np.int32, np.uint8, np.uint16, np.uint32

    Note that we actually wrap the np.memmap object up so that we can
    efficiently pickle it (the default is to pickle the underlying array,
    which can be huge)

    In addition to the dtype, you can pass in the mode
         'r'   Open existing file for reading only.
         'r+'  Open existing file for reading and writing.
         'c'   Copy-on-write: assignments affect data in memory, but
               changes are not saved to disk. The file on disk is read-only.

    Default mode if 'r' for existing files, 'r+' for files that we create
    (i.e., passing in the mapinfo).

    A "nodata" value can be passed in, if supplied we write that to the
    VicarFile.
    """

    # Create a file
    if len(args) == 2:
        fname, mi = args
        dtype = kwargs.get("dtype", np.int8)
        if dtype == np.float64:
            t = VicarRasterImage(fname, mi, "DOUB")
        elif dtype == np.float32:
            t = VicarRasterImage(fname, mi, "REAL")
        elif dtype == np.int8 or dtype == np.uint8:
            t = VicarRasterImage(fname, mi, "BYTE")
        elif dtype == np.int16 or dtype == np.uint16:
            t = VicarRasterImage(fname, mi, "HALF")
        elif dtype == np.int32 or dtype == np.uint32:
            t = VicarRasterImage(fname, mi, "FULL")
        else:
            raise ValueError("Unsupport data type")
        if kwargs.get("nodata") is not None:
            t["NODATA"] = kwargs.get("nodata")
        t = None  # type: ignore[assignment]  # Force write to disk
        mode = kwargs.get("mode", "r+")
    else:
        mode = kwargs.get("mode", "r")
        if len(args) != 1:
            raise ValueError("Wrong number of arguments given")
    fname = args[0]
    f = VicarFile(fname)
    lsize = f.label_int("LBLSIZE")[0]
    shp = (f.label_int("NL")[0], f.label_int("NS")[0])
    if kwargs.get("dtype") is None:
        fmt = f.label_string("FORMAT")[0]
        if fmt == "DOUB":
            dtype = np.float64
        elif fmt == "REAL":
            dtype = np.float32
        elif fmt == "FULL":
            dtype = np.int32
        elif fmt == "HALF":
            dtype = np.int16
        elif fmt == "BYTE":
            dtype = np.int8
        else:
            raise ValueError("Unknown file format")
    else:
        dtype = kwargs.get("dtype")
    return memmap_wrap(fname, dtype=dtype, offset=lsize, shape=shp, mode=mode)


__all__ = ["mmap_file"]
