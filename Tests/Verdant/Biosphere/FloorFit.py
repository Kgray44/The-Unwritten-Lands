"""Measure Arbor A2F at existing v1 poses. No asset or placement writes.

Use Survey manifest and the Arbor checkout at dea42fe2. The fixture has
moisture proxies and no substrate witnesses, so no pose is authorized.
"""
import csv
from itertools import product
from math import cos, hypot, radians, sin, sqrt
from pathlib import Path
import re
import sys

import numpy as np


def project(row, vertices, moving, padding):
    # Same MakeFromZX basis as WindwardUE::Pose, here in centimetres.
    east, north, yaw, width, height, pad, space = map(float, row[8:15])
    nz = 1 / hypot(east, north, 1)
    nx, ny = -east*nz, -north*nz
    c, s = cos(radians(yaw)), sin(radians(yaw))
    dot = c*nx + s*ny
    stretch = width / sqrt(1-dot*dot)
    u, v, w = vertices.T
    a, b = u*stretch, v*stretch
    h = w*height - a*dot
    x, y = a*c-b*nz*s+h*nx, a*s+b*nz*c+h*ny
    reach = np.hypot(x, y)
    # Independently check the fitted basis, including nonuniform Z scale.
    normal = np.asarray([nx, ny, nz])
    side = np.cross(normal, [c, s, 0.])
    side /= np.linalg.norm(side)
    axes = np.asarray([np.cross(side, normal)*width, side*width, normal*height])[:, :2]
    xy = vertices @ axes
    np.testing.assert_allclose(xy, np.column_stack((x, y)), atol=1e-10)
    # Tissue.LIMIT clamps in local mesh space. Transform all eight corners
    # of the authored padding box for flexible vertices only. A bound on
    # displacement is not evidence of simultaneous wind or actual contact.
    feet = reach[w <= 0].max()
    envelope = reach.max()
    if moving.any():
        corners = np.asarray(list(product((-1., 1.), repeat=3))) * padding
        live = xy[moving]
        for dx, dy in corners @ axes:
            radii2 = (live[:, 0]+dx)**2 + (live[:, 1]+dy)**2
            envelope = max(envelope, sqrt(radii2.max()))
    return feet - pad*100, reach.max() - space*100, envelope - space*100


def review(manifest, checkout):
    sys.path[:0] = [str(checkout/"Tools/Verdant/Arbor"),
                    str(Path(__file__).resolve().parents[3]/"Tools/Landscape")]
    import ForestFloor as art
    header = (checkout/"Source/UnwrittenLands/Verdant/Arbor/ForestFloor.h").read_text()
    data = list(csv.reader(manifest.read_text().splitlines()))
    poses = [p for p in data if p[0] == "plant"]
    proxies = {p[1]: tuple(map(float, p[2:])) for p in data if p[0] == "proxy"}
    assert len(poses) == len({p[3] for p in poses}) == 1095
    assert any("digest=e99af84327796534" in p[0] for p in data)
    assert len(art.HABITS) == 8
    print("variant support poses proxy_match root_over rest_over padded_over both_pass_proxy max_over_cm")
    for name, form in art.HABITS.items():
        # Read the real profile beside the authored mesh. Don't infer a
        # substrate from a fallback label, neighbouring species or wetness.
        record, = [part for part in header.split("}") if f'TEXT("{name}")' in part]
        labels = re.findall(r'TEXT\("([^"]+)"\)', record)
        assert labels == [form.species, name, form.stage, form.stock, form.support]
        fields = list(map(float, re.findall(r"-?\d*\.?\d+", record.split("FBox(")[1])))
        rest, root, compliance, lo, hi, dry, wet, drain, salt = fields[6:]
        assert compliance == form.compliance
        meshes = [art.model(name, i) for i in range(len(art.SIZES))]
        points = np.concatenate([np.asarray(m.points) for m in meshes])
        flex = np.concatenate([np.asarray(m.colors)[:, 3] for m in meshes])
        padding = np.asarray(art.padding(name))
        moving = flex > 0
        assert not moving[points[:, 2] <= 0].any()
        radius = np.hypot(points[:, 0], points[:, 1])
        assert radius.max() <= rest and radius[points[:, 2] <= 0].max() <= root
        chosen = [p for p in poses if p[4] == form.stock]
        assert chosen
        matches = []
        for p in chosen:
            sun, water, drainage, salinity = proxies[p[3]]
            matches.append(lo <= sun <= hi and dry <= water <= wet and
                           drainage >= drain and salinity <= salt)
        errors = np.asarray([project(p, points, moving, padding) for p in chosen])
        # Ignore under 0.001 cm of manifest decimal roundoff.
        over = errors > .001
        print(name, form.support, len(chosen), sum(matches), *over.sum(axis=0),
              int((matches & ~over.any(axis=1)).sum()), round(max(0., errors.max()), 2))
        assert not over[:, 0].any(), f"{name} exceeds a root pad"
    print("Support and measured moisture unavailable. Stock retained.")


if __name__ == "__main__":
    review(Path(sys.argv[1]), Path(sys.argv[2]))
