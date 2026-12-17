"""Bake the Wanderer's head locally from the CC0 MakeHuman hm08 system pack.

Run from the project root with host Python + numpy on Windows. Inputs stay in
Local/Anatomy. The only data sent to Unreal are the cropped head, its accessories
and a single material atlas containing only their sampled UV islands.
"""
from pathlib import Path
import json
import subprocess

import numpy as np

SOURCE = Path("Local/Anatomy")
SKIN = "middleage_lightskinned_female_diffuse2.png"
TARGETS = (
    ("asian-female-young", .32), ("african-female-young", .26),
    ("caucasian-female-young", .26), ("caucasian-female-old", .16),
)
# Texture, x, y, square size in atlas pixels, strand / eye / fine hair masks.
LAYERS = {
    "bob01": ("bob01_diffuse.png", 0, 1024, 1024, (1, 0, 0)),
    "high-poly": ("brown_eye.png", 512, 368, 512, (0, 1, 0)),
    "eyebrow005": ("eyebrow005.png", 0, 0, 352, (0, 0, 1)),
    "eyelashes01": ("eyelashes01.png", 0, 368, 352, (0, 0, 1)),
}


def obj(name):
    points, tex, groups = [], [], {}
    group = None
    for line in (SOURCE / (name + ".obj")).read_text(encoding="utf8").splitlines():
        w = line.split()
        if not w:
            continue
        if w[0] == "v":
            points.append(list(map(float, w[1:4])))
        elif w[0] == "vt":
            tex.append((float(w[1]), 1 - float(w[2])))
        elif w[0] == "g":
            group = w[1]
        elif w[0] == "f":
            groups.setdefault(group, []).append(
                [tuple(int(i)-1 for i in ref.split("/")[:2]) for ref in w[1:]])
    return np.array(points), np.array(tex), {k: np.array(v) for k, v in groups.items()}


def fit(name, body, count):
    """Fit the hm08 helper cage, including direct bindings on the lash margins."""
    scale = np.ones(3)
    points = []
    bound = False
    for line in (SOURCE / (name + ".mhclo")).read_text(encoding="utf8").splitlines():
        w = line.split()
        if not w:
            continue
        if w[0].endswith("_scale"):
            dim = "xyz".index(w[0][0])
            scale[dim] = abs(body[int(w[1]), dim] - body[int(w[2]), dim]) / float(w[3])
        elif w[0] == "verts":
            bound = True
        elif bound and w[0].isdigit():
            if len(w) == 1:
                points.append(body[int(w[0])])
            else:
                assert len(w) == 9
                face = body[np.array(w[:3], int)]
                points.append(np.array(w[3:6], float) @ face + scale * np.array(w[6:], float))
            if len(points) == count:
                break
    assert len(points) == count and np.all((.7 < scale) & (scale < 1.2))
    return np.array(points)


def smooth(x):
    x = np.clip(x, 0, 1)
    return x*x*(3 - 2*x)


def sweep(points):
    """Sweep the long fringe toward the temple, keeping both eyes clear."""
    x, y, z = points.T
    angle = np.arctan2(y / 10, x / 12)
    part = smooth((angle + .97)/.68)
    lift = 3.9 * part * smooth((1.5 - angle)/1.25) * smooth((14 - z)/10)
    turn = .87 * part * smooth((1.8 - angle)/1.9) * smooth((11 - z)/7)
    c, s = np.cos(turn), np.sin(turn)
    return np.column_stack((x*c - 1.2*y*s, y*c + x*s/1.2, z + lift))


def movement(name, points, eye):
    """Free ends sway. Skin and upper lashes share the same lid deformation."""
    x, y, z = points.T
    if name == "bob01":
        # The fringe has less clearance from the face than locks behind the ears.
        return smooth((11 - z)/16) * (1 - .63*smooth((x - 3)/7))
    if name not in ("body", "eyelashes01"):
        return np.zeros(len(x))
    forward = x - eye[0]
    outer = np.abs(y) - abs(eye[1])
    up = z - eye[2]
    arc = np.sqrt(np.maximum(0, 1 - ((outer + .045)/1.46)**2))
    margin = up + .11 - .055*outer
    closed = smooth((margin + .03)/.18) * smooth((1.16 - margin)/.65)
    return closed * arc * smooth((forward - .40)/.80)


def geometry():
    body, uv, groups = obj("base")
    for target, weight in TARGETS:
        changes = np.loadtxt(SOURCE / (target + ".target"))
        body[changes[:, 0].astype(int)] += weight * changes[:, 1:]

    def joint(group):
        return body[np.unique(groups[group][:, :, 0])].mean(axis=0)

    origin = joint("joint-head")

    def to_engine(points):
        return (points - origin)[..., [2, 0, 1]] * [10.7, -10.7, 10.7]

    eye = to_engine(joint("joint-l-eye"))
    out = {"vertices": [], "normals": [], "faces": [], "colors": [], "uv": []}

    def append(name, xyz, tex, quads, flags):
        # A reflection into UE's left-handed frame retains OBJ triangle order.
        # Average normals before splitting seams so chart edges stay smooth.
        refs, inverse = np.unique(quads.reshape(-1, 2), axis=0, return_inverse=True)
        triangles = inverse.reshape(-1, 4)[:, [[0, 1, 2], [0, 2, 3]]].reshape(-1, 3)
        indices, coords = refs.T
        positions = to_engine(xyz)
        if name == "bob01":
            positions = sweep(positions)
        a, b, c = positions[indices[triangles]].transpose(1, 0, 2)
        cross = np.cross(c-a, b-a)
        valid = np.linalg.norm(cross, axis=1) > 1.e-7
        normals = np.zeros_like(positions)
        for corners in indices[triangles].T:
            np.add.at(normals, corners, cross)
        normals = normals[indices]
        lengths = np.linalg.norm(normals, axis=1)
        assert lengths.min() > 1.e-8, (name, lengths.min())
        normals /= lengths[:, None]
        points = positions[indices]
        if name == "body":
            assert normals[points[:, 0].argmax(), 0] > .5
        motion = movement(name, points, eye)
        rgb = np.broadcast_to(flags, points.shape)
        out["faces"].extend((triangles[valid] + len(out["vertices"])).tolist())
        out["vertices"].extend(points.round(5).tolist())
        out["normals"].extend(normals.round(5).tolist())
        out["uv"].extend(tex[coords].round(7).tolist())
        out["colors"].extend(np.column_stack((rgb, motion)).round(4).tolist())
        print(name, int(valid.sum()), "tris", points.min(0).round(2), points.max(0).round(2),
              "mobile", int((motion > 0).sum()))

    skin = groups["body"]
    head = skin[(body[skin[:, :, 0], 1] >= 5.1).all(axis=1)]
    islands = uv[head[:, :, 1]] * 2048
    assert len(head) == 4330
    append("body", body, uv, head, (0, 0, 0))
    for name, (_, x, y, size, flags) in LAYERS.items():
        # Require a gutter between every accessory and every retained skin patch.
        separated = ((islands.max(1) < [x-8, y-8]) |
                     (islands.min(1) > [x+size+8, y+size+8])).any(axis=1)
        assert separated.all(), name
        vertices, coords, parts = obj(name)
        fitted = fit(name, body, len(vertices))
        mapped = (coords * size + [x, y]) / 2048
        append(name, fitted, mapped, parts[None], flags)
    for channel in out.values():
        assert np.isfinite(channel).all()
    return out, islands


# The host's GDI+ texture packer copies only selected UV patches. A four-pixel
# bleed protects the skin against block filtering, preserving accessory alpha.
PACKER = r"""
$ErrorActionPreference = "Stop"
Add-Type -AssemblyName System.Drawing
$atlas = New-Object Drawing.Bitmap 2048, 2048
$g = [Drawing.Graphics]::FromImage($atlas)
$g.CompositingMode = [Drawing.Drawing2D.CompositingMode]::SourceCopy
$skin = [Drawing.Image]::FromFile((Join-Path $PWD '__SKIN__'))
$brush = [Drawing.TextureBrush]::new($skin)
$pen = [Drawing.Pen]::new($brush, 8)
$pen.LineJoin = [Drawing.Drawing2D.LineJoin]::Round
$patches = [IO.BinaryReader]::new([IO.File]::OpenRead((Join-Path $PWD 'PortraitUV.bin')))
try {
    $polygon = [Drawing.PointF[]]::new(4)
    while ($patches.BaseStream.Position -lt $patches.BaseStream.Length) {
        for ($i=0; $i -lt 4; $i++) {
            $polygon[$i] = [Drawing.PointF]::new($patches.ReadSingle(), $patches.ReadSingle())
        }
        $g.FillPolygon($brush, $polygon)
        $g.DrawPolygon($pen, $polygon)
    }
} finally {
    $patches.Dispose()
    $pen.Dispose()
    $brush.Dispose()
    $skin.Dispose()
}
$g.InterpolationMode = [Drawing.Drawing2D.InterpolationMode]::HighQualityBicubic
$g.PixelOffsetMode = [Drawing.Drawing2D.PixelOffsetMode]::Half
function Add-PortraitLayer([string]$file, [int]$x, [int]$y, [int]$size) {
    $layer = [Drawing.Image]::FromFile((Join-Path $PWD $file))
    try {
        $g.DrawImage($layer, [Drawing.Rectangle]::new($x, $y, $size, $size), 0, 0,
                     $layer.Width, $layer.Height, [Drawing.GraphicsUnit]::Pixel)
    } finally {
        $layer.Dispose()
    }
}
__LAYERS__
$g.Dispose()
$atlas.Save((Join-Path $PWD 'T_WandererPortrait.png'), [Drawing.Imaging.ImageFormat]::Png)
$atlas.Dispose()
"""


if __name__ == "__main__":
    data, patches = geometry()
    patches.astype("<f4").tofile(SOURCE / "PortraitUV.bin")
    layers = "\n".join("Add-PortraitLayer '{}' {} {} {}".format(*entry[:4])
                       for entry in LAYERS.values())
    script = PACKER.replace("__SKIN__", SKIN).replace("__LAYERS__", layers)
    subprocess.run(["powershell.exe", "-NoProfile", "-NonInteractive", "-Command", script],
                   cwd=SOURCE, check=True)
    (SOURCE / "PortraitMesh.json").write_text(
        json.dumps(data, allow_nan=False, separators=(",", ":")), encoding="ascii")
    print("EMBODY_PORTRAIT_BAKE PASS", len(data["faces"]), "triangles")
