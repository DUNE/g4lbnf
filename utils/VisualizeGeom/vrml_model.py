#!/usr/bin/env python3
"""Turn the VRML files written by the Geant4 VRML2FILE driver into a model for the web.

The driver writes one file per drawing, with a camera looking down the beam axis.
This script puts the full and the cutaway drawing of a component in one file, as
the two choices of a Switch node named MODEL (0: full, 1: cutaway), and adds a
camera and navigation settings that fit the size of the component.
"""
import argparse
import math
import re
from pathlib import Path

# Direction from the component to the camera: upstream, beam left and above,
# the same as in the pictures made by macros/vis/component_model.mac.
CAMERA_DIRECTION = (-1.0, 0.45, -0.7)
FIELD_OF_VIEW = 0.6
# Width / height of the view the camera is set up for (.geometry-viewer__stage in
# docs/stylesheets/extra.css), and the part of it left free around the model.
ASPECT_RATIO = 2.0
MARGIN = 0.05
# Angle (rad) below which neighbouring faces are shaded as one smooth surface.
CREASE_ANGLE = 0.5

CAMERA_RE = re.compile(r"#-+ CAMERA\s*Viewpoint\s*\{[^}]*\}")
POINTS_RE = re.compile(r"point\s*\[([^\]]*)\]")


def read_shapes(path):
    """The Shape nodes of a Geant4 VRML file, without its header and camera."""
    text = CAMERA_RE.sub("", path.read_text())
    lines = (line.strip() for line in text.splitlines())
    lines = [line for line in lines if line and not line.startswith(("#VRML", "# Generated", "#End of file"))]
    if not any(line.startswith("Shape") for line in lines):
        raise SystemExit(f"{path}: no shapes found, nothing was drawn")
    return "\n".join(lines).replace("solid FALSE", f"solid FALSE\ncreaseAngle {CREASE_ANGLE}")


def bounding_box(shapes):
    points = [
        tuple(float(value) for value in point.split())
        for block in POINTS_RE.findall(shapes)
        for point in block.split(",")
        if point.strip()
    ]
    return [(min(axis), max(axis)) for axis in zip(*points)]


def normalize(vector):
    length = math.sqrt(sum(value * value for value in vector))
    return tuple(value / length for value in vector)


def cross(a, b):
    return (a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0])


def dot(a, b):
    return sum(x * y for x, y in zip(a, b))


def camera_axes(direction):
    """Unit vectors pointing right, up and backwards for a camera that looks
    against `direction` with y up on the screen."""
    back = normalize(direction)
    right = normalize(cross((0.0, 1.0, 0.0), back))
    return right, cross(back, right), back


def camera_distance(box, direction):
    """Distance from the center of the box at which all of the box is in the view."""
    right, up, back = camera_axes(direction)
    # fieldOfView is the angle seen along the smaller side of the view, its height.
    half_height = math.tan(FIELD_OF_VIEW / 2.0) * (1.0 - MARGIN)
    half_sizes = [(high - low) / 2.0 for low, high in box]
    distance = 0.0
    for signs in ((x, y, z) for x in (-1, 1) for y in (-1, 1) for z in (-1, 1)):
        corner = [sign * size for sign, size in zip(signs, half_sizes)]
        distance = max(
            distance,
            dot(corner, back) + abs(dot(corner, up)) / half_height,
            dot(corner, back) + abs(dot(corner, right)) / (half_height * ASPECT_RATIO),
        )
    return distance


def camera_orientation(direction):
    """Axis and angle of the rotation turning the default VRML camera (looking along
    -z, y up) into one looking against `direction` with y still up on the screen."""
    # Rotation matrix with columns right, up, back.
    m = list(zip(*camera_axes(direction)))
    angle = math.acos(max(-1.0, min(1.0, (m[0][0] + m[1][1] + m[2][2] - 1.0) / 2.0)))
    axis = (m[2][1] - m[1][2], m[0][2] - m[2][0], m[1][0] - m[0][1])
    if angle < 1e-9 or sum(abs(value) for value in axis) < 1e-9:
        return (0.0, 1.0, 0.0, 0.0 if angle < 1e-9 else math.pi)
    return (*normalize(axis), angle)


def build_model(title, full, cutaway):
    box = bounding_box(full)
    center = [(low + high) / 2.0 for low, high in box]
    radius = math.sqrt(sum((high - low) ** 2 for low, high in box)) / 2.0
    distance = camera_distance(box, CAMERA_DIRECTION)

    def numbers(values):
        return " ".join(f"{value + 0.0:.6g}" for value in values)

    choices = "\n".join(f"Group {{\nchildren [\n{shapes}\n]\n}}" for shapes in (full, cutaway or full))
    return f"""#VRML V2.0 utf8
# {title}: g4lbnf geometry drawn by the Geant4 VRML2FILE driver, lengths in mm.
# Axes as in the beamline (z along the beam, y up), but the origin is moved to the
# center of the model, which is at ({numbers(center)}) mm in beamline coordinates.
# MODEL.whichChoice selects the full model (0) or the model with a quarter cut away (1).
WorldInfo {{
title "{title}"
}}
NavigationInfo {{
type [ "EXAMINE", "ANY" ]
avatarSize [ {numbers([radius / 100.0, radius / 60.0, radius / 130.0])} ]
visibilityLimit {numbers([radius * 50.0])}
}}
Background {{
skyColor 1 1 1
}}
Viewpoint {{
description "{title}"
fieldOfView {FIELD_OF_VIEW}
position {numbers(distance * d for d in normalize(CAMERA_DIRECTION))}
orientation {numbers(camera_orientation(CAMERA_DIRECTION))}
}}
Transform {{
translation {numbers(-c for c in center)}
children [
DEF MODEL Switch {{
whichChoice {1 if cutaway else 0}
choice [
{choices}
]
}}
]
}}
"""


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("full", type=Path, help="VRML file with the full drawing")
    parser.add_argument("cutaway", type=Path, nargs="?", help="VRML file with the cutaway drawing")
    parser.add_argument("-o", "--output", type=Path, required=True, help="VRML file to write")
    parser.add_argument("-t", "--title", help="name of the model (default: name of the output file)")
    args = parser.parse_args()

    full = read_shapes(args.full)
    cutaway = read_shapes(args.cutaway) if args.cutaway else None
    args.output.write_text(build_model(args.title or args.output.stem, full, cutaway))
    print(f"Wrote {args.output}")


if __name__ == "__main__":
    main()
