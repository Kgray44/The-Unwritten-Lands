"""Read-only Valley161W display measurements and a separate air/water ray comparison."""
import argparse
from hashlib import sha256
from math import acos, atan2, cos, degrees, hypot, radians, sin, sqrt
from pathlib import Path
from statistics import median

# Left/top inclusive, right/bottom exclusive. Mixed screen windows, not object masks.
REGIONS = ("foam", "band", "above", "pool", "streak", "wall", "shade")
BOXES = {
23: [(244,86,348,191),(377,249,399,300),(375,163,397,214),(207,387,351,443),(94,74,190,174),(568,15,672,117),(457,248,511,320)],
52: [(967,50,1065,165),(919,256,945,307),(892,150,918,201),(973,415,1177,461),(1226,19,1272,69),(183,43,667,173),(795,55,865,280)],
81: [(138,76,266,187),(308,238,341,302),(307,141,340,205),(35,436,269,484),(380,96,489,294),(934,35,1192,209),(609,113,734,248)],
22: [(276,113,369,200),(388,261,416,303),(389,181,417,223),(222,386,344,439),(141,84,205,176),(587,50,694,128),(468,257,517,314)]}
ORIGINALS = {
    22: "d7e65bafd72e9a473a5141b66233a8eb6e532cdad9c6ce6227f4c62dc9f2577e",
    23: "5a4885582cf61be0c8c30756eb9163c658b0a8e99127a0a191c04cfcfdd196ce",
    52: "3cdac94b1c8086f511c85d15e0b148351bbb87593d5321896be90e64df22c4b5",
    81: "0ceef5aa0d1d873401e0b7951cef3686ce8bc8f3eb3f79298ffe455e0c66fe25",
}
HEADS = {23: 10.1449, 52: 9.3316, 81: 8.9751}


def read(path, pin=None):
    from PIL import Image
    import numpy as np
    if path.stat().st_size > 8 * 1024**2:
        raise ValueError("oversize frame")
    if pin and sha256(path.read_bytes()).hexdigest() != pin:
        raise ValueError("expected untouched Valley161W original " + path.name)
    with Image.open(path) as image:
        if image.format != "PNG" or image.size != (1280, 720) or image.mode not in ("RGB", "RGBA"):
            raise ValueError("expected full 1280x720 SDR game PNG")
        return np.asarray(image)[:, :, :3]


def measure(rgb):
    import numpy as np
    y = rgb.astype(float) @ [.2126, .7152, .0722]
    dx, dy = (np.mean(np.abs(np.diff(y, axis=i))) for i in (1, 0))
    return (*np.percentile(y, [10, 50, 90, 99]), 100*np.mean(y >= 235),
            np.count_nonzero(np.any(rgb == 255, axis=2)), dx, dy)


def report(root, trial=False):
    print("frame area p10 p50 p90 p99 pctY235 countAny255 dx dy")
    for frame, pin in ORIGINALS.items():
        a = read(root / f"ScreenShot{frame:05}.png", None if trial else pin)
        for area, (x, y, u, v) in zip(REGIONS, BOXES[frame], strict=True):
            print(frame, area, *(f"{m:.2f}" for m in measure(a[y:v, x:u])))


def dot(a, b):
    return sum(x*y for x, y in zip(a, b, strict=True))


def unit(v):
    length = hypot(*v)
    return tuple(x/length for x in v)


def angle(a, b):
    return degrees(acos(min(1., max(-1., dot(unit(a), unit(b))))))


def reflect(direction, normal):
    k = 2*dot(normal, direction)
    return tuple(x-k*n for x, n in zip(direction, normal, strict=True))


def reflectance(c, ior=1.333):
    """Reference only. Unpolarised smooth air-to-water reflection from the front."""
    if not 0 <= c <= 1.0000001:
        raise ValueError("not a front-facing air-to-water incidence")
    c = min(c, 1.)
    t = sqrt(1-(1-c*c)/(ior*ior))
    s = (c-ior*t)/(c+ior*t)
    p = (ior*c-t)/(ior*c+t)
    return (s*s+p*p)/2


def transport(normal, ripple):
    # SurveyWalk::Divide gives distinct vertices to slope and flat neighbours.
    x, y, z = normal
    if z <= 0:
        raise ValueError("survey requires an upward stage normal")
    tx, _, tz = unit((z, 0., -x))
    side = (y*tz, z*tx-x*tz, -y*tx)  # N cross T, bFlipTangentY=false
    u, v, w = ripple
    return unit(tuple(u*a+v*b+w*c for a, b, c in zip((tx, 0., tz), side, normal, strict=True)))


def rays(grade, azimuth, offset, pitch):
    bearing, view, elevation = map(radians, (azimuth, azimuth+offset, pitch))
    n = unit((-grade*cos(bearing), -grade*sin(bearing), 1.))
    ray = (cos(view)*cos(elevation), sin(view)*cos(elevation), sin(elevation))
    return n, ray


def compare():
    flat = (0., 0., 1.)
    print("smooth front reference only, assumed run 4 m, pitch -6 deg")
    for frame, head in HEADS.items():
        n, ray = rays(head/4, 0, 0, -6)
        def describe(m):
            r = reflect(ray, m)
            return (f"F={100*reflectance(-dot(m, ray)):.2f}% "
                    f"rayXZ={degrees(atan2(r[2], r[0])):.2f}deg")
        print(frame, "stock", describe(flat), "trial", describe(transport(n, flat)))
    old, new, worse = [], [], {}
    behind = [0, 0]
    for grade in (.251, .55, 1.3, 3.7, 9.):
        for bearing in (17, 111, 218, 302):
            for offset in (-65, -31, 21, 53):
                for pitch in (-2, -13, -24):
                    n, ray = rays(grade, bearing, offset, pitch)
                    reference = reflect(ray, n)
                    for ripple in ((.04, .08), (-.11, .03), (.06, -.13), (-.07, -.04)):
                        micro = unit((*ripple, 1.))
                        corrected = transport(n, micro)
                        old.append(angle(reference, reflect(ray, micro)))
                        new.append(angle(reference, reflect(ray, corrected)))
                        if new[-1] >= old[-1]:
                            worse[grade] = worse.get(grade, 0) + 1
                        for i, normal in enumerate((micro, corrected)):
                            behind[i] += int(dot(normal, ray) >= 0)
    for tag, angles in (("stock", old), ("trial", new)):
        print(tag, len(angles), "unsigned ray error against smooth surface, median/max degrees",
              round(median(angles), 3), round(max(angles), 3))
    print("trial closer", sum(a < b for a, b in zip(new, old, strict=True)), "/", len(new))
    print("ties or regressions by grade", worse, "back-facing micro normals (stock,trial)", behind)
    return old, new, worse, behind


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--originals", type=Path, help="original WindowsEditor directory")
    parser.add_argument("--candidate", type=Path, help="same externally registered views and filenames")
    args = parser.parse_args()
    if args.candidate and not args.originals:
        parser.error("provide the pinned originals with the candidate")
    compare()
    if args.originals:
        report(args.originals)
    if args.candidate:
        print("unverified candidate screens, check pose and masks separately")
        report(args.candidate, True)
