from __future__ import annotations

import logging
import time
from collections.abc import Callable, Sequence

import numpy as np
import scipy.sparse as sp


def lm_optimize(
    eq_func: Callable[
        [
            np.ndarray,
        ],
        np.ndarray,
    ],
    x0: Sequence[float] | np.ndarray,
    jac_func: Callable[
        [
            np.ndarray,
        ],
        sp.coo_array | sp.coo_matrix | sp.csr_array | sp.csr_matrix,
    ],
    min_chisqr: float = 0.1,
    stopping_criteria: float = 0.001,
    max_iteration: int = 50,
    boost: float = 2,
    drop: float = 3,
    lambda_initial: float = 0.1,
) -> np.ndarray:
    """This is a simple implementation of Levenberg Marquardt for minimizing
    the residuals of a set of equations. scipy already has an optimizer
    called scipy.optimize.leastsq. You should generally use this scipy
    function in preference to this class, it is implemented in Fortran and
    is a more sophisticated algorithm. But unlike that code, this algorithm
    takes advantage of sparse matrixes.

    We use as a stopping criteria one of the following conditions:
    1. We exceed max_iteration. In that case, we quit and raise an exception
    2. The chisqr of the residuals is < min_chisqr,
    3. The change in chisqr from one iteration to the next is
       < stopping_criteria
    """
    start_time = time.process_time()
    # The functions get a numpy array, whatever x0 is
    x = np.asarray(x0, dtype=float)
    t1 = time.process_time()
    res = eq_func(x)
    log = logging.getLogger("geocal-python.lm_optimize")
    log.info("Done with residual.")
    log.info("  Total time: %f " % (time.process_time() - start_time))
    log.info("  Delta time: %f" % (time.process_time() - t1))
    chisq = np.inner(res, res) / (len(res) - len(x0))
    lam = lambda_initial
    for i in range(max_iteration):
        t1 = time.process_time()
        j = jac_func(x).tocsr()
        log.info("Done with jacobian.")
        log.info("  Total time: %f " % (time.process_time() - start_time))
        log.info("  Delta time: %f" % (time.process_time() - t1))
        jtj = j.transpose() * j
        chisqold = chisq
        for k in range(max_iteration):
            c = jtj + lam * sp.eye(jtj.shape[0], jtj.shape[1], format="csr")
            jtres = j.transpose() * res
            t1 = time.process_time()
            # Note permc_spec has *no* effect on umfpack library, but we put
            # this in place in case umf isn't available and we are using
            # superlu. For superlu, this permutation significantly speeds
            # this up.
            xnew = x - sp.linalg.spsolve(
                c, jtres, use_umfpack=True, permc_spec="MMD_ATA"
            )
            log.info("Done with spsolve.")
            log.info("  Total time: %f " % (time.process_time() - start_time))
            log.info("  Delta time: %f" % (time.process_time() - t1))
            t1 = time.process_time()
            resnew = eq_func(xnew)
            log.info("Done with residual.")
            log.info("  Total time: %f " % (time.process_time() - start_time))
            log.info("  Delta time: %f" % (time.process_time() - t1))
            chisq = np.inner(resnew, resnew) / (len(resnew) - len(x0))
            if chisq < chisqold:
                x = xnew
                lam /= drop
                res = resnew
                break
            else:
                lam *= boost
                log.info(f"Rejected Chisq: {chisq:f}")
                log.info(f"Redoing iteration with lambda boosted to {lam:f}")
        else:
            raise RuntimeError("Exceeded maximum number of iterators")
        if chisq < min_chisqr or (chisqold - chisq) / chisq < stopping_criteria:
            break
        log.info(f"Done with iteration {i:d}, chisq {chisq:f}")
    else:
        raise RuntimeError("Exceeded maximum number of iterators")
    log.info("Done with optimize.")
    log.info("  Total time: %f" % (time.process_time() - start_time))
    return x


__all__ = ["lm_optimize"]
