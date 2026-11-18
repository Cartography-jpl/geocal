from __future__ import annotations

import typing

import numpy as np
from geocal_cxx import (
    CartesianFixedLookVector,
    FrameCoordinate,
    IgcCollectionRollingShutter,
    IgcRollingShutter,
    OrbitOffsetCorrection,
    determine_quat_rot,
)

if typing.TYPE_CHECKING:
    from geocal_cxx import GroundCoordinate, ImageCoordinate


def _determine_orbit_parm(
    self: IgcCollectionRollingShutter,
    gp: GroundCoordinate,
    ic: ImageCoordinate,
    i: int,
) -> None:
    """This adjust the orbit parameters so that the given ground point
    return an image coordinate of ic for igc i.

    Note that this is only done approximately. See the discussion in the
    comments of _determine_orbit_to_match."""
    # Vector that we have now. A rolling shutter collection's igcs are
    # IgcRollingShutter.
    igc = typing.cast(IgcRollingShutter, self.image_ground_connection(i))
    tmpt, _fc = igc.time_table.time(ic)
    tlist = [igc.time_table.min_time, tmpt, igc.time_table.max_time]
    for j, tm in enumerate(tlist):
        od = igc.orbit.orbit_data(tm)
        t = od.sc_look_vector(
            od.cf_look_vector(
                igc.camera.sc_look_vector(FrameCoordinate(ic.line, ic.sample), igc.band)
            )
        )
        v1 = np.array([t.direction[0], t.direction[1], t.direction[2]])

        # Vector that we want
        t = od.sc_look_vector(CartesianFixedLookVector(od.position_cf, gp))
        v2 = np.array([t.direction[0], t.direction[1], t.direction[2]])

        # Quaternion that does that. determine_orbit_to_match made the
        # orbit an OrbitOffsetCorrection.
        orb = typing.cast(OrbitOffsetCorrection, self.orbit)
        orb.update_quaterion(i * len(tlist) + j, determine_quat_rot(v2, v1))


def _determine_orbit_to_match(
    self: IgcCollectionRollingShutter, ic: ImageCoordinate, ind: int
) -> None:
    """This adds an orbit model on top of the existing orbit. We adjust the
    orbit model so that all the image ground connections see the same point
    on the ground, which is whatever image_ground_connection(ind) see from
    the passed in image coordinate ic.

    This is entirely used for generating test data, I don't think there is
    any reason you would want to do this with real data.

    Note that seeing the point on the ground at the image coordinate ic is
    only done approximately. We could probably work at the logic to have this
    match exactly, but there doesn't seem to be much point. What we really
    want is just a bunch of images that are looking at about the same location
    on the ground, the approximate calculation done here should be fine.
    """
    self.orbit = OrbitOffsetCorrection(self.orbit, False, False, False, False, False)
    gp = self.ground_coordinate(ind, ic)
    orb = typing.cast(OrbitOffsetCorrection, self.orbit)
    for i in range(self.number_image):
        igc = typing.cast(IgcRollingShutter, self.image_ground_connection(i))
        tm, _fc = igc.time_table.time(ic)
        orb.insert_attitude_time_point(igc.time_table.min_time)
        orb.insert_attitude_time_point(tm)
        orb.insert_attitude_time_point(igc.time_table.max_time)
    for i in range(self.number_image):
        self._determine_orbit_parm(gp, ic, i)


# Python functions are added to SWIG classes below. mypy doesn't know
# about attributes added after a class is defined, so those lines need
# a type: ignore.
IgcCollectionRollingShutter._determine_orbit_parm = _determine_orbit_parm  # type: ignore[method-assign]
IgcCollectionRollingShutter.determine_orbit_to_match = _determine_orbit_to_match  # type: ignore[method-assign]

__all__ = []
