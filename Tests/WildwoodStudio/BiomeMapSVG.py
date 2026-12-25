"""Render actual shared-biome portable sample CSV as a labelled diagnostic SVG."""
import argparse
import csv
import html
import math
from pathlib import Path


def render(rows, field):
    if not rows or field not in rows[0] or field in {"x_m", "y_m", "status"}:
        raise ValueError("select a measured weight or layer column")
    cells = {}
    for row in rows:
        x, y = int(row["x_m"]), int(row["y_m"])
        if (x, y) in cells:
            raise ValueError("duplicate coordinate")
        status = row["status"]
        if status == "dry":
            value = float(row[field])
            if not math.isfinite(value) or not 0 <= value <= 1:
                raise ValueError("invalid weight")
            color = f"#{round(242-205*value):02x}{round(229-93*value):02x}{round(197-120*value):02x}"
        elif status == "water":
            color = "#4d85a0"
        elif status == "missing":
            color = "#919191"
        else:
            raise ValueError("unrecognized status")
        cells[x, y] = color
    xs, ys = sorted({x for x, _ in cells}), sorted({y for _, y in cells})
    if len(cells) != len(xs)*len(ys):
        raise ValueError("incomplete grid")
    if len(xs) < 2 or len(ys) < 2 or any(b-a != xs[1]-xs[0] for a,b in zip(xs,xs[1:])) or any(b-a != ys[1]-ys[0] for a,b in zip(ys,ys[1:])):
        raise ValueError("expected regular signed grid")
    px = {x:i for i,x in enumerate(xs)}
    py = {y:i for i,y in enumerate(reversed(ys))}
    cell = 10
    width, height = len(xs)*cell, len(ys)*cell
    svg = [f'<svg xmlns="http://www.w3.org/2000/svg" width="{max(560,width+56)}" height="{height+102}">',
           '<rect width="100%" height="100%" fill="#faf7ec"/>',
           f'<text x="24" y="22" font-size="15">Actual biome proposal: {html.escape(field)}</text>',
           f'<text x="24" y="41" font-size="12">X {xs[0]} to {xs[-1]}m, Y {ys[0]} to {ys[-1]}m; north up (positive Y)</text>']
    for (x,y), color in sorted(cells.items()):
        svg.append(f'<rect x="{24+px[x]*cell}" y="{52+py[y]*cell}" width="{cell}" height="{cell}" fill="{color}"/>')
    svg.append(f'<text x="24" y="{height+77}" font-size="12">Pale 0 â†’ green 1; blue water; grey missing. Proposed habitat, not occupied assets.</text>')
    return "\n".join(svg+["</svg>"])


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("csv", type=Path)
    parser.add_argument("field")
    parser.add_argument("svg", type=Path)
    args = parser.parse_args()
    with args.csv.open(newline="", encoding="utf-8") as src:
        reader = csv.DictReader(src)
        if not reader.fieldnames or len(set(reader.fieldnames)) != len(reader.fieldnames):
            raise ValueError("duplicate or missing CSV column names")
        rows = list(reader)
    result = render(rows,args.field)
    with args.svg.open("x", encoding="utf-8") as dest:
        dest.write(result)


if __name__ == "__main__":
    main()
