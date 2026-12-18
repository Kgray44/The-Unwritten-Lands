"""Check authored Windward root samples and paired source geometry costs.

No editor, rendering, imports, texture writes or saved-world mutations.
"""
import argparse
import csv
from collections import Counter
from hashlib import sha256
from html import escape
import json
from math import hypot
from pathlib import Path
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[3]
sys.path[:0] = [str(ROOT), str(ROOT / "Tools/Landscape")]
import Flora
from Tools.Performance.Fidelity.Adaptive import Advisor, Tier, PROTECT


def geometry(module, name, levels):
    meshes = [module.model(name, lod) for lod in range(levels)]
    return [(len(m.faces), max(z for x, y, z in m.points),
             max(hypot(x, y) for x, y, z in m.points)) for m in meshes], meshes


def pressure():
    # Both forest and meadow remain protected through a combined camera cut.
    scene = {"forest", "meadow"}
    protected = set.union(*(PROTECT[s] for s in scene))
    controls = {k: Tier(0, 3, 4, False) for k in protected | {"clouds"}}
    advisor = Advisor(60)
    for tick in range(21):
        change = advisor.observe(tick/10, contexts=scene, controls=controls,
                                 pass_ms={k: 1 for k in controls}, rendered_ms=22,
                                 gpu_ms=20, cpu_ms=8, trusted=True, opted_in=True)
    assert change and change.control == "clouds"
    assert protected >= {"shadows", "canopy_motion", "grass_motion", "indirect_light"}


def main(args):
    pressure()
    rows = [row for row in csv.reader(args.survey.read_text().splitlines()) if row[0] == "plant"]
    assert rows and len({row[3] for row in rows}) == len(rows)
    counts = Counter(row[4] for row in rows)
    digest = sha256(repr(rows).encode()).hexdigest()
    feet, geometry_by_name = [], {}
    for name in (*Flora.FLOOR[:-1], "Shale"):
        levels, meshes = geometry(Flora, name, len(Flora.lod_sizes(name)))
        geometry_by_name[name] = levels
        # Deepest authored vertices in each level. Reject any sampled
        # foot protruding above the corresponding triangle.
        threshold = -0.9 if name == "Shale" else -5.
        for mesh in meshes:
            roots = {(x, y, z) for x, y, z in mesh.points if z < threshold}
            assert roots
            feet.extend(f"{name} {x} {y} {z}" for x, y, z in sorted(roots))
    subprocess.run([args.contacts], input="\n".join(feet)+"\n", text=True, check=True)
    assert set(counts) <= geometry_by_name.keys()
    total = [sum(counts[name]*levels[lod][0] for name, levels in geometry_by_name.items())
             for lod in (0, -1)]
    print("plants", len(rows), "source_triangles_near_far", total, "manifest_sha256", digest)

    sys.path.insert(0, str(args.arbor))
    import Spruce
    spruce = {}
    for name in Spruce.HABITS:
        levels, _ = geometry(Spruce, name, len(Spruce.SIZES))
        assert levels[-1][0] < levels[0][0]
        spruce[name] = levels
        print(name, "near_far", levels[0], levels[-1])
    # Aesthetica's existing world projection scales are appearance-only.
    # No sampling of a texture to infer a rock, contact or wet resource.
    sys.path.insert(0, str(args.aesthetica))
    import Surfaces
    for file, cm in (("F1", Surfaces.PARAMS["TileCm"]), ("F2", Surfaces.BAR_PARAMS["ShingleCm"])):
        receipt = json.loads((args.aesthetica / (file+".json")).read_text())
        assert cm*10 == receipt["width_mm"] == 1280 and receipt["size_px"] == 1024
        print(file, "mm_per_texel", cm*10/receipt["size_px"])
    # Data graphic only. Each point is a real emitted position in the
    # controlled fixture. Never label the plot as a rendered game frame.
    groups = [
        ("Woodland", "#305d47", "Fern Bilberry Sapling Sorrel"),
        ("Forest floor", "#9a603a", "Fungi Moss Litter Deadfall"),
        ("Meadow", "#bf8b18", "Yarrow Fireweed Oat Fescue"),
        ("Wet ground", "#0c7889", "Sedge Reed"),
        ("Shore and rock", "#796996", "Lyme Shale")]
    colors = {name: color for label, color, names in groups for name in names.split()}
    content = ["""<!doctype html><html lang="en"><meta charset="utf-8">
<title>Windward • Biosphere field measurements</title>
<style>
body{font:16px/1.5 system-ui;background:#f6f5ef;color:#183c36;max-width:980px;margin:3em auto;padding:0 2em}
h1{font:2.3rem Georgia;margin:.2em 0} h2{font:1.5rem Georgia} span{display:inline-block;margin:0 1.4em .8em 0}
svg{width:100%;background:#fffefa;border:1px solid #dddcd2}table{width:100%;font-variant-numeric:tabular-nums;border-collapse:collapse}
th,td{text-align:right;padding:.45em;border-bottom:1px solid #d7dad3}td:first-child,th:first-child{text-align:left}
small{letter-spacing:.12em}tr:hover{background:#ebeadf}</style>
<small>VERDANT &nbsp; / &nbsp; BIOSPHERE &nbsp; / &nbsp; PORTABLE FIXTURE</small>
<h1>Windward’s understory</h1>
<p>These are measured placement coordinates on the recipe 7 terrain and fitted creek.
Tree, rock and structure masks are controlled inputs. This plot does not show gameplay or the private editor preview.</p>"""]
    content.extend(f'<span style="color:{color}">● {label}</span>' for label, color, _ in groups)
    content.append('<svg viewBox="0 0 960 720" aria-label="Root positions on the central 96 by 72 metre survey grid">')
    for x in range(0, 961, 120):
        content.append(f'<path stroke="#deded7" d="M{x} 0V720 M0 {x}H960"/>')
    central = 0
    for row in rows:
        x, y = map(float, row[5:7])
        if -24 <= x < 72 and -36 <= y < 36:
            central += 1
            content.append(f'<circle fill="{colors[row[4]]}" cx="{240+x*10:.2f}" cy="{360-y*10:.2f}" '
                           f'r="{float(row[13])*10:.2f}"><title>{escape(row[4])} · {x:.2f}, {y:.2f} m</title></circle>')
    content.append(f'</svg><p>{central} roots in the central 48 tiles. Each square spans 12 m. '
                   'Circle radius shows root pad size. Hover for species and coordinates.</p>')
    content.append(f'<h2>Near and far source geometry</h2><p>The same {len(rows):,} plants on all 58 tiles use '
                   f'{total[0]:,} triangles at the most detailed level and {total[1]:,} at the coarsest authored level. '
                   'These are mesh counts before culling. Spruce rows show a single reference mesh outside the planting totals.</p>')
    content.append('<table><tr><th>Mesh</th><th>Roots</th><th>Triangles near / far</th>'
                   '<th>Top, cm near / far</th><th>Radius, cm near / far</th></tr>')
    for name, levels in (geometry_by_name | spruce).items():
        cells = [f'{levels[0][i]:,.0f} / {levels[-1][i]:,.0f}' for i in range(3)]
        content.append(f'<tr><td>{escape(name)}</td><td>{counts.get(name, "—")}</td>'+
                       ''.join(f'<td>{s}</td>' for s in cells)+'</tr>')
    content.append('</table><p>Planting and mesh measures are independent of frame time, visibility and hardware. '
                   'Root checks cover selected buried vertices on the central grid.</p></html>')
    args.output.write_text("\n".join(content), encoding="utf-8")


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    for key in ("survey", "contacts", "arbor", "aesthetica", "output"):
        parser.add_argument(key, type=Path)
    main(parser.parse_args())
