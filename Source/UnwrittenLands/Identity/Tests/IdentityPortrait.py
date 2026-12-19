"""Additive native Wren options. Run in the authorized editor only after offline checks.

The input, atlas license and binding are the same as docs/returns/E01/Portrait.md.
Work in local centimetres. Keep the Wren material masks, attachments and animation.
"""
import hashlib
import json
import math
from pathlib import Path
import sys

SOURCE = "79ec667e8c62882851aa5d5bfeec47258745c5abb02c5ca99b00630edeea5b5e"
SCULPTS = ("Wren", "Kite", "Cairn")
STYLES = ("Loose", "Tuck")


def source(path):
    raw = Path(path).read_bytes()
    if hashlib.sha256(raw).hexdigest() != SOURCE:
        raise ValueError("Requalify the changed Wren source before authoring")
    sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "Character" / "Tests"))
    from EmbodimentPortrait import remove_clear_shell
    from EmbodimentTresses import append_wren
    data = json.loads(raw)
    remove_clear_shell(data)
    append_wren(data)
    if len(data["vertices"]) != 22589 or len(data["faces"]) != 32444:
        raise ValueError("Unexpected Wren topology")
    return data


def smooth(low, high, x):
    t = min(1., max(0., (x-low)/(high-low)))
    return t*t*(3.-2.*t)


def lobe(x, centre, span):
    return 1.-smooth(0., span, abs(x-centre))


def head(x, y, z, shape):
    # Stay off the rigid eye spheres, lids, nostril seams at the atlas edge,
    # animated eyebrows, neck binding and the hairline.
    if shape == "Wren" or x <= 1.75 or z >= 2.48 or z <= -8.3:
        return x, y, z
    side = abs(y)
    front = smooth(1.75, 6.7, x)
    cheek = lobe(side, 4.1, 2.8)*lobe(z, .15, 2.25)
    nose = lobe(y, 0., 2.36)*lobe(z, .43, 2.05)*smooth(8.85, 10.65, x)
    jaw = lobe(z, -4.72, 3.48)*smooth(1.1, 4., side)
    chin = lobe(z, -5.55, 2.73)*lobe(y, 0., 4.5)
    mouth = lobe(z, -2.4, 1.48)*lobe(y, 0., 3.75)
    if shape == "Kite":
        dx = .53*nose+.32*cheek+.16*chin-.12*mouth
        dy = -.108*jaw-.08*nose+.045*cheek-.075*mouth
        dz = -.38*chin+.11*cheek+.105*nose
    else:
        dx = -.43*nose-.12*cheek+.42*chin+.15*mouth
        dy = .078*jaw+.105*nose-.027*cheek+.111*mouth+.095*chin
        dz = .29*chin-.09*cheek-.11*nose
    return x+front*dx, y*(1.+front*dy), z+front*dz


def tuck(x, y, z):
    # Taper both temples into the nape with a longer fall on the part side.
    # The continuous map moves the underlying bob and loose locks together.
    low = 1.-smooth(-6., 6., z)
    outer = smooth(5.75, 10.5, abs(y))
    nape = 1.-smooth(-10., -3., x)
    side = smooth(-5., 5., y)
    sweep = outer*(1.-smooth(4., 10., z))
    # Preserve the lower layer over the ears even when wet. Do the taper
    # outside those locks so the free ends can still slide along the jaw.
    ear = lobe(x, .5, 5.5)*lobe(z, -1.35, 5.)*smooth(6., 8.5, abs(y))
    tip = lobe(x, 4.3, 3.2)*lobe(z, -3., 4.)*lobe(abs(y),5.,2.9)
    return (x-sweep*(.62+1.48*low)*smooth(-6., 3., x)+.84*low*nape,
            y*(1.-.072*sweep+.054*ear+.074*tip),
            z+low*(2.05+2.24*(1.-side)*outer+1.08*nape))


def normal(mapping, p, n):
    # Inverse-transpose via the cofactor columns. Compute from the smooth
    # field instead of splitting baked normals along atlas seams.
    def column(i):
        a, b = list(p), list(p)
        a[i] += .001
        b[i] -= .001
        return tuple((u-v)*500. for u, v in zip(mapping(*a), mapping(*b)))

    def cross(a, b):
        return (a[1]*b[2]-a[2]*b[1], a[2]*b[0]-a[0]*b[2], a[0]*b[1]-a[1]*b[0])

    x, y, z = (column(i) for i in range(3))
    axes = (cross(y, z), cross(z, x), cross(x, y))
    if sum(u*v for u, v in zip(x, axes[0])) < .20:
        raise ValueError("Unsafe local compression")
    v = [sum(axis[i]*weight for axis, weight in zip(axes, n)) for i in range(3)]
    norm = math.sqrt(sum(c*c for c in v))
    if norm < 1.e-7:
        raise ValueError("Invalid Wren normal")
    return [c/norm for c in v]


def sculpt(base, shape, style):
    if shape not in SCULPTS or style not in STYLES:
        raise ValueError("Unknown portrait option")
    points, normals = list(base["vertices"]), list(base["normals"])
    def features(x, y, z):
        return head(x, y, z, shape)
    for i, (r, g, b, _) in enumerate(base["colors"]):
        if r and style == "Tuck":
            field = tuck
        elif r == g == b == 0 and shape != "Wren":
            field = features
        else:
            continue
        p = points[i]
        q = field(*p)
        if tuple(p) != q:
            points[i] = q
            normals[i] = normal(field, p, normals[i])
    return dict(base, vertices=points, normals=normals)


def author(u, shape, style):
    # One mesh per explicit authoring admission. Native Geometry Script uses
    # Wren's two LOD settings, collision policy and bounds extensions.
    if shape not in SCULPTS or style not in STYLES or (shape, style) == ("Wren", "Loose"):
        raise ValueError("Choose a new named variant")
    root = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
    base = source(root / "Local/Anatomy/PortraitMesh.json")
    from EmbodimentPortrait import build_face, ROOT
    assets = u.EditorAssetLibrary
    mat = assets.load_asset(ROOT+"/M_ChestnutFace")
    if not isinstance(mat, u.Material):
        raise RuntimeError("Chestnut portrait material absent")
    name = "SM_"+shape+style
    path = ROOT+"/Identity/"+name
    if assets.does_asset_exist(path) or (root/"Content/UnwrittenLands/Characters/Portrait/Identity"/(name+".uasset")).exists():
        raise FileExistsError("Preserving "+path)
    mesh = build_face(u, sculpt(base, shape, style), "Identity/"+name, mat)
    if mesh.get_path_name() != path+"."+name or not assets.save_loaded_asset(mesh, False):
        raise RuntimeError("Portrait save failed")
    u.log("Identity authored "+mesh.get_path_name())


if __name__ == "__main__":
    import unreal
    args = unreal.SystemLibrary.get_command_line().split()
    entries = [s.partition("=")[2].split("-") for s in args if s.startswith("-AuthorIdentityPortrait=")]
    if "-unattended" not in args or len(entries)!=1 or len(entries[0])!=2:
        raise RuntimeError("Expected -unattended -AuthorIdentityPortrait=Kite-Loose or another named combination")
    author(unreal, *entries[0])
