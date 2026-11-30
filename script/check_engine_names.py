#!/usr/bin/env python
"""Fail if class code names Boost.Serialization directly.

    script/check_engine_names.py [--root DIR] [--dirs D1,D2] [--allow FILE]...

Class code reaches the serialization library through the project's macros
(SKELETON_SERIALIZABLE, SKELETON_BASE_OBJECT_NVP, SKELETON_NVP_, ...), so a
change of engine, or of how serialize() bodies are written, is a change to
one layer. This script lists every use of boost::serialization,
boost::archive, BOOST_SERIALIZATION_ or BOOST_CLASS_ in the .h and .cc files
under the directories (comments don't count) outside ALLOWED, the engine
layer, and exits non-zero if there are any. The .sample files are copies of
files checked here and are skipped.

ALLOWED below is geocal's list (from cxx-python-skeleton's script, Phase 1
item 11 of claude_notes/cpp_modernization_and_library_plan.md), one
line of reason each.
"""

import argparse
import re
import sys
from pathlib import Path

# File name (or path relative to the root) -> why it names Boost.
ALLOWED = {
    "generic_object.h": "defines the GEOCAL_SERIALIZABLE* and EXPORT macros",
    "geocal_serialize_support.h": "defines GEOCAL_NVP, GEOCAL_IMPLEMENT and the other macros for .cc files",
    "blitz_array_serialize_support.h": "the Blitz array serializers",
    "blitz_array_serialize_support.cc": "the Blitz array serializers",
    "geocal_quaternion.h": "serializers for boost::math::quaternion (not a geocal class)",
    "geocal_quaternion.cc": "serializers for boost::math::quaternion (not a geocal class)",
    "geocal_autoderivative_quaternion.h": "serializer for boost::math::quaternion<AutoDerivative>",
    "rsm_multi_section.cc": "serializer for a blitz::Array of RsmBase pointers",
    "gdal_raster_image.cc": "save/load_construct_data (GdalRasterImage has no default constructor)",
    "gdal_raster_image.h": "declares save/load_construct_data (GdalRasterImage has no default constructor)",
    "gdal_multi_band.cc": "save/load_construct_data (GdalMultiBand has no default constructor)",
    "gdal_multi_band.h": "declares save/load_construct_data (GdalMultiBand has no default constructor)",
    "srtm_dem.h": "load_construct_data (SrtmDem has no default constructor)",
    "array_ad.cc": "registers the template ArrayAd<T, D> as a GenericObject (GEOCAL_BASE takes a name, not a template)",
    "blitz_array_serialize_support_test.cc": "test that reads and writes archives directly",
    "image_coordinate_test.cc": "test that reads and writes archives directly",
    "igc_rolling_shutter_test.cc": "test that reads and writes archives directly",
    "weak_ptr_serialize_support_test.cc": "test classes for the weak_ptr rule, and archives written directly",
}

PATTERN = re.compile(
    r"boost::serialization|boost::archive|BOOST_SERIALIZATION_|BOOST_CLASS_"
)
SUFFIXES = {".h", ".cc"}


def strip_comments(text):
    """The text with // and /* */ comments blanked (line structure kept)."""

    def blank(m):
        return re.sub(r"[^\n]", " ", m.group(0))

    text = re.sub(r"/\*.*?\*/", blank, text, flags=re.DOTALL)
    return re.sub(r"//[^\n]*", blank, text)


def check(root, dirs, allowed):
    bad = []
    for d in dirs:
        for f in sorted((root / d).rglob("*")):
            if f.suffix not in SUFFIXES or not f.is_file():
                continue
            if f.name in allowed or str(f.relative_to(root)) in allowed:
                continue
            for i, line in enumerate(strip_comments(f.read_text()).splitlines(), 1):
                m = PATTERN.search(line)
                if m:
                    bad.append(f"{f.relative_to(root)}:{i}: {m.group(0)}")
    return bad


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    ap.add_argument(
        "--root",
        default=str(Path(__file__).resolve().parent.parent),
        help="the repository (default: the one this script is in)",
    )
    ap.add_argument(
        "--dirs",
        default="lib",
        help="comma separated, relative to root",
    )
    ap.add_argument(
        "--allow",
        action="append",
        default=[],
        help="allowed file (replaces the table at the top of the script when given)",
    )
    args = ap.parse_args()
    allowed = set(args.allow) if args.allow else set(ALLOWED)
    bad = check(Path(args.root), args.dirs.split(","), allowed)
    if bad:
        print("Class code names the serialization engine directly; use the macros")
        print("(or, for engine code, add the file to ALLOWED with a reason):")
        print("\n".join(bad))
        return 1
    print("check_engine_names: ok")
    return 0


if __name__ == "__main__":
    sys.exit(main())
