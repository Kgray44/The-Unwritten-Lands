"""Offline mesh QA only. Pillow is optional and never imported by the editor.
Project the actual generated triangles. No game capture or lighting is simulated.
"""
from math import cos, sin, tau
from pathlib import Path
import sys
from PIL import Image, ImageDraw, ImageFont
import Vale

W = 240


def triangles(m, angle, scale, base):
    c, s = cos(angle), sin(angle)
    def project(p):
        x, y, z = p
        front = y*c-x*s
        return (W*.5+scale*(x*c+y*s), base-scale*(.94*z-.342*front), .94*front+.342*z)
    points = [project(p) for p in m.points]
    for face in m.faces:
        if min(m.points[i][2] for i in face) < -4.:
            continue
        a, b, c = (points[i] for i in face)
        yield (sum(v[2] for v in (a, b, c)), face, [a[:2], b[:2], c[:2]])


def profile(m, angle, scale, base, draw, origin):
    mask = Image.new("1", (W, W))
    scan = ImageDraw.Draw(mask)
    for _, face, xy in sorted(triangles(m, angle, scale, base), reverse=True):
        scan.polygon(xy, fill=1)
        if draw:
            color = [sum(m.colors[i][k] for i in face)/3 for k in range(3)]
            pigment = tuple(round(255*v**(1/2.2)) for v in color)
            draw.polygon([(x+origin[0], y+origin[1]) for x,y in xy], fill=pigment)
    return mask.histogram()[1]+mask.histogram()[-1]


def main(path):
    canvas = Image.new("RGB", (6*W, 6*(W+28)+72), "#172128")
    draw = ImageDraw.Draw(canvas)
    title = ImageFont.load_default(size=23)
    label = ImageFont.load_default(size=15)
    draw.text((18, 12), "Vale     /     Original understory geometry", "#eeeeeb", font=title)
    draw.text((18, 43), "Offline orthographic projections     /     L0 above L3     /     Separate scale for each form"
              "     /     Vertex pigment only     /     No game capture", "#afbcc0", font=label)
    for i, name in enumerate(Vale.HABITS):
        levels = [Vale.model(name, j) for j in range(4)]
        # Use one scale and framing across all four levels and headings.
        layers = [v for m in levels for v in m.points]
        radius = max((x*x+y*y)**.5 for x,y,z in layers)
        top = max(p[2] for p in layers)
        scale = .88*W/max(2*radius, top+.684*radius)
        base = W*.5+scale*.47*top
        areas = [0]*4
        for n in range(6):
            for j, m in enumerate(levels):
                x, y = (i%6)*W, 72+(2*(i//6)+int(j == 3))*(W+28)
                visible = n == 0 and j in (0, 3)
                areas[j] += profile(m, n*tau/6, scale, base, draw if visible else None, (x, y))
                if visible:
                    draw.text((x+15, y+W-5), f"{name}    L{j}    {len(m.faces):,} tris",
                              "#dee7e4" if j == 0 else "#abc2c7", font=label)
        ratios = [a/areas[0] for a in areas]
        print(name, *(round(r, 3) for r in ratios))
        if not all(.69 <= r <= 1.36 for r in ratios):
            raise ValueError("check silhouette "+name)
    with path.open("xb") as out:
        canvas.save(out, "PNG")


if __name__ == "__main__":
    main(Path(sys.argv[1]))
