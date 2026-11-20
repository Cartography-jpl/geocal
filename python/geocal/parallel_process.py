# This contains support for doing parallel processing.

from __future__ import annotations

import logging
import os
import pickle
from collections.abc import Callable, Sequence
from functools import partial
from multiprocessing import get_context
from typing import Any

import geocal_cxx
import numpy as np

from .misc import makedirs_p


def parallel_process_tile(
    img_in: Any, lstart: int, sstart: int, nline: int, nsamp: int, out: np.ndarray
) -> None:
    log = logging.getLogger("geocal-python.parallel_process")
    log.info(
        f"Processing ({lstart:d}, {sstart:d}) to ({lstart + nline:d}, {sstart + nsamp:d})"
    )
    # Initialize to 0 in case an error occurs. Better to have a blank
    # block in an image than a block with mangled data
    out[lstart : (lstart + nline), sstart : (sstart + nsamp)] = 0
    for h in logging.getLogger("geocal-python").handlers:
        h.flush()
    if out.dtype == np.float32 or out.dtype == np.float64:
        out[lstart : (lstart + nline), sstart : (sstart + nsamp)] = img_in.read_double(
            lstart, sstart, nline, nsamp
        )
    else:
        out[lstart : (lstart + nline), sstart : (sstart + nsamp)] = img_in.read(
            lstart, sstart, nline, nsamp
        )
    for h in logging.getLogger("geocal-python").handlers:
        h.flush()


# Variation where img_in in a RasterImageMultiBand.
def parallel_process_tile2(
    img_in: Any,
    lstart: int,
    sstart: int,
    nline: int,
    nsamp: int,
    out: Sequence[np.ndarray],
) -> None:
    log = logging.getLogger("geocal-python.parallel_process")
    log.info(
        f"Processing ({lstart:d}, {sstart:d}) to ({lstart + nline:d}, {sstart + nsamp:d})"
    )
    for h in logging.getLogger("geocal-python").handlers:
        h.flush()
    if out[0].dtype == np.float32 or out[0].dtype == np.float64:
        t = img_in.read_double(lstart, sstart, nline, nsamp)
    else:
        t = img_in.read(lstart, sstart, nline, nsamp)
    for i in range(img_in.number_band):
        out[i][lstart : (lstart + nline), sstart : (sstart + nsamp)] = t[i, :, :]
    for h in logging.getLogger("geocal-python").handlers:
        h.flush()


def do_parallel_process(p: Callable[[], Any]) -> bool:
    p()
    return True


def parallel_process_image(
    img_in: geocal_cxx.RasterImage | geocal_cxx.RasterImageMultiBand,
    out: np.ndarray | Sequence[np.ndarray],
    process_nline: int,
    process_nsamp: int,
    number_process: int,
    job_dir: str | None = None,
) -> int | None:
    """This processes an input image, writing to a mmap_file output file. We
    process the data by tiles of the given number of lines and samples, using
    the given number of processes to run.

    Instead of actually processing, you can supply a job directory name. We
    then pickle each job to "<job_dir>/job_<N>.pkl" (the directory is
    created if needed), suitable for use by shelve_job_run. In this case, we
    return the number of jobs stored, so you can use this to then actually
    process the jobs."""
    process_list = []
    job_index = 0
    if job_dir is not None:
        makedirs_p(job_dir)
    if isinstance(img_in, geocal_cxx.RasterImageMultiBand):
        nline = img_in.raster_image(0).number_line
        nsamp = img_in.raster_image(0).number_sample
    else:
        nline = img_in.number_line
        nsamp = img_in.number_sample
    # The tile function takes out as given: one array, or one per band
    func: Callable[..., None] = (
        parallel_process_tile2
        if isinstance(img_in, geocal_cxx.RasterImageMultiBand)
        else parallel_process_tile
    )
    for lstart in range(0, nline, process_nline):
        tile_nline = process_nline
        if lstart + tile_nline > nline:
            tile_nline = nline - lstart
        for sstart in range(0, nsamp, process_nsamp):
            tile_nsamp = process_nsamp
            if sstart + tile_nsamp > nsamp:
                tile_nsamp = nsamp - sstart
            job = partial(func, img_in, lstart, sstart, tile_nline, tile_nsamp, out)
            if job_dir is not None:
                with open(os.path.join(job_dir, f"job_{job_index:d}.pkl"), "wb") as fh:
                    pickle.dump(job, fh)
            job_index += 1
            process_list.append(job)
    if job_dir is None:
        if number_process == 1:
            _ = list(map(do_parallel_process, process_list))
        else:
            # fork, not python 3.14's default forkserver: the jobs write to
            # out, a memory mapped file, which only fork shares with the
            # workers (pickling a np.memmap copies it).
            with get_context("fork").Pool(number_process) as pool:
                _ = pool.map(do_parallel_process, process_list)
    return job_index


__all__ = ["parallel_process_image"]
