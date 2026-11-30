# This contains extensions to give a more python like interface to
# IbisFile.
from __future__ import annotations

from types import TracebackType
from typing import Any

import numpy as np
from geocal_cxx import IbisFile, VicarFile

# We might not have IbisFile defined
have_ibis_file = VicarFile.vicar_available()


def _column(self: IbisFile, cindex: int) -> Any:
    """Return the proper IbisColumn<T> type for the given column index."""
    t = self.column_data_type(cindex)
    if t == IbisFile.VICAR_BYTE:
        return self.column_byte(cindex)
    elif t == IbisFile.VICAR_HALF:
        return self.column_half(cindex)
    elif t == IbisFile.VICAR_FULL:
        return self.column_full(cindex)
    elif t == IbisFile.VICAR_FLOAT:
        return self.column_float(cindex)
    elif t == IbisFile.VICAR_DOUBLE:
        return self.column_double(cindex)
    elif t == IbisFile.VICAR_ASCII:
        return self.column_string(cindex)
    else:
        raise RuntimeError(f"Unrecognized type {t:d}")


def _column_index(self: Any, i: int) -> int:
    """Python's index rules for an IbisColumn: a negative index counts from
    the end, and an index out of range raises IndexError (which also ends a
    for loop over the column)."""
    n = self.data_size
    j = int(i)
    if j < 0:
        j += n
    if j < 0 or j >= n:
        raise IndexError(f"IbisColumn index {i} out of range for size {n}")
    return j


def _column_len(self: Any) -> int:
    """Number of rows of an IbisColumn."""
    return int(self.data_size)


def _column_getitem(self: Any, i: int | slice) -> Any:
    """Element i of an IbisColumn, or a list for a slice (from the SWIG
    .i file's python code)."""
    if isinstance(i, slice):
        return [self.data_get(j) for j in range(*i.indices(self.data_size))]
    return self.data_get(_column_index(self, i))


def _column_setitem(self: Any, i: int | slice, v: Any) -> None:
    """Set element i of an IbisColumn (or a slice, from a sequence), and
    mark the column to be written."""
    self.update = True
    if isinstance(i, slice):
        for j, k in enumerate(range(*i.indices(self.data_size))):
            self.data_set(k, v[j])
    else:
        self.data_set(_column_index(self, i), v)


if have_ibis_file:
    # Python functions are added to the bound classes below. mypy doesn't
    # know about attributes added after a class is defined, so those lines
    # need a type: ignore.
    IbisFile.column = _column  # type: ignore[method-assign]
    import geocal_cxx as _cxx

    for _n in ("byte", "half", "full", "float", "double", "string"):
        _c = getattr(_cxx, f"IbisColumn_{_n}")
        _c.__getitem__ = _column_getitem
        _c.__setitem__ = _column_setitem
        _c.__len__ = _column_len


def _getitem(self: IbisFile, index: tuple[int | slice, int | slice]) -> Any:
    if isinstance(index[1], slice):
        r = range(*index[1].indices(self.number_col))
        if isinstance(index[0], slice):
            r2 = range(*index[0].indices(self.number_row))
            return [[self.column(i)[j] for i in r] for j in r2]
        return [self.column(i)[index[0]] for i in r]
    return self.column(index[1])[index[0]]


if have_ibis_file:
    IbisFile.__getitem__ = _getitem  # type: ignore[method-assign]


def _setitem(
    self: IbisFile, index: tuple[int | slice, int | slice], value: Any
) -> None:
    if isinstance(index[1], slice):
        r = range(*index[1].indices(self.number_col))
        if isinstance(index[0], slice):
            r2 = range(*index[0].indices(self.number_row))
            for i2, j2 in enumerate(r2):
                for i1, j1 in enumerate(r):
                    self.column(j1)[j2] = value[i2][i1]
            return
        for i1, j1 in enumerate(r):
            self.column(j1)[index[0]] = value[i1]
        return
    self.column(index[1])[index[0]] = value


if have_ibis_file:
    IbisFile.__setitem__ = _setitem  # type: ignore[method-assign]


def _shape(self: IbisFile) -> tuple[int, int]:
    return (self.number_row, self.number_col)


if have_ibis_file:
    IbisFile.shape = property(_shape)  # type: ignore[assignment, method-assign]


def _enter(self: IbisFile) -> IbisFile:
    return self


if have_ibis_file:
    IbisFile.__enter__ = _enter  # type: ignore[method-assign]


def _exit(
    self: IbisFile,
    type: type[BaseException] | None,
    value: BaseException | None,
    traceback: TracebackType | None,
) -> None:
    self.close()


if have_ibis_file:
    IbisFile.__exit__ = _exit  # type: ignore[method-assign]


def _create(fname: str, data: np.ndarray, type: str = "DOUB") -> None:
    """Create a ibis file that exactly contains the given array, all of
    the given type."""
    # __enter__, __exit__ and __setitem__ are added to IbisFile above
    with IbisFile(fname, data.shape[0], [type] * data.shape[1]) as f:
        f[:, :] = data


if have_ibis_file:
    IbisFile.create = staticmethod(_create)  # type: ignore[method-assign]

__all__ = []
