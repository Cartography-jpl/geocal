"""Candidate F255: WithParameterShare keeps a copy of its first object's
parameter mask, taken when the object is added; WithParameterNested reads
its objects' masks each time.

Run: py.sh python candidates/f255_with_parameter_share_mask.py
(also py128.sh FILE)

WithParameterShare::add_object copies Obj->parameter_mask() once
(with_parameter.cc:283) and parameter_mask() returns that copy (:331);
WithParameterShare.parameter_mask = M sets only the copy, not the objects'
masks (:336). WithParameterNested::parameter_mask asks each object
(:261). So a mask set on the camera (cam.fit_focal_length = False) after
the camera went into a share is seen by a nested collection and by the
camera itself, not by the share; and a mask set on the share isn't seen by
the camera. parameter_subset and add_identity_gradient follow the mask, so
the share fits the focal length the camera says is fixed.

The contract is not written down; the share has a mask setter of its own,
which may mean its mask is meant to be separate. Both readings are given in
the report.
"""

import geocal


def cam():
    return geocal.QuaternionCamera(
        geocal.Quaternion_double(1, 0, 0, 0),
        10,
        10,
        1e-3,
        1e-3,
        100.0,
        geocal.FrameCoordinate(5, 5),
    )


c1, c2 = cam(), cam()
share = geocal.WithParameterShare()
share.add_object(c1)
share.add_object(c2)
nested = geocal.WithParameterNested()
nested.add_object(c1)

c1.fit_focal_length = False
print("after c1.fit_focal_length = False:")
print("  camera mask  ", list(c1.parameter_mask))
print("  nested mask  ", list(nested.parameter_mask))
print("  share mask   ", list(share.parameter_mask))
print("  share subset names", share.parameter_name_subset)
share.add_identity_gradient()
f = c1.focal_length_with_derivative
print(
    "  after share.add_identity_gradient, focal length gradient",
    list(f.gradient),
    "(the camera's own mask says it is fixed)",
)
