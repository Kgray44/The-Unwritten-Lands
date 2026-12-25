"""Data-only authoring frontend for StudioBiomeRecipe version 1.

No ecology sampler, asset binding or world/save mutation. Native parser remains authority.
"""
from __future__ import annotations
import argparse
import copy
import hashlib
import json
import math
from pathlib import Path
import re
import struct
import sys

ROOT = Path(__file__).resolve().parents[1]
RECIPE_HEADER = ROOT / "Source/UnwrittenLands/WildwoodStudio/StudioBiomeRecipe.h"
PROFILES_HEADER = ROOT / "Source/UnwrittenLands/Verdant/Ecoregions/Profiles.h"
ROLE_KEYS = ("conifer", "hardwood", "pioneer", "wetwood", "age", "density",
             "closure", "shrub", "grass", "tuft_height", "litter", "deadwood", "moss")
GEOMETRY = ("x_m", "y_m", "inner_m", "outer_m", "jitter_m")
CLIMATE = ("offset_c", "rainfall", "wind_x", "wind_y", "storminess", "treeline_m")
ACCENT = ("lineage_id", "share_of_hardwood", "min_temperature_c", "max_temperature_c", "min_soil")
MAX_ID = (1 << 32) - 1
MAX_REGIONS = 8
MAX_LINES = 160
MAX_LINE = 768
MAX_BYTES = 32768


class RecipeError(ValueError):
    pass


def require(ok, text):
    if not ok:
        raise RecipeError(text)


def catalogue():
    """Read canonical native family labels and actual default rows; never drift a second table."""
    h = RECIPE_HEADER.read_text(encoding="utf-8")
    p = PROFILES_HEADER.read_text(encoding="utf-8")
    names = re.search(r'FamilyNames\s*\{(.*?)\};', h, re.S)
    block = re.search(r'Rows\{\{(.*?)\}\};', p, re.S)
    normal = re.search(r'Climate Wildwood\{([^}]+)\}', p)
    require(names and block and normal, "Native v1 catalogue schema changed; review author tool")
    families = re.findall(r'"([a-z-]+)"', names[1])
    rows = [tuple(map(int, re.findall(r'\d+', row)))
            for row in re.findall(r'\{([^{}]+)\}', block[1])]
    require(len(families) == len(rows) == 16 and all(len(x) == 13 for x in rows),
            "Native family catalogue shape changed")
    defaults = dict(zip(families, (dict(zip(ROLE_KEYS, row)) for row in rows)))
    climate = dict(zip(CLIMATE, (float(v.strip().removesuffix("f")) for v in normal[1].split(","))))
    require(len(climate) == len(CLIMATE), "Native climate schema changed")
    return families, defaults, climate


def exact(obj, keys, where):
    require(isinstance(obj, dict) and set(obj) == set(keys), f"{where}: missing or unknown fields")


def name(v, where):
    require(isinstance(v, str) and re.fullmatch(r"[a-z0-9-]{1,48}", v), f"{where}: use 1Ã¢â‚¬â€œ48 lower-case letters, digits or hyphens")


def integer(v, lo, hi, where):
    require(type(v) is int and lo <= v <= hi, f"{where}: integer {lo}Ã¢â‚¬â€œ{hi} required")


def number(v, where):
    require(type(v) in (int, float), f"{where}: finite number required")
    try:
        require(math.isfinite(float(v)), f"{where}: finite number required")
    except (OverflowError, ValueError) as exc:
        raise RecipeError(f"{where}: invalid number") from exc
    return float(v)


def f32(v):
    try:
        return struct.unpack("f", struct.pack("f", v))[0]
    except OverflowError as exc:
        raise RecipeError("Climate value outside native float range") from exc


def climate_values(c):
    exact(c, CLIMATE, "climate")
    a, rain, wx, wy, storm, line = [f32(number(c[k], k)) for k in CLIMATE]
    length2 = f32(f32(wx * wx) + f32(wy * wy))
    require(-15 <= a <= 15 and 0 <= rain <= 1 and f32(.99) <= length2 <= f32(1.01)
            and 0 <= storm <= 1 and 25 <= line <= 160,
            "Climate: offset -15..15 C, rain/storm 0..1, unit downwind vector, treeline 25..160 m")


def family_values(v):
    exact(v, ROLE_KEYS, "family row")
    for k in ROLE_KEYS:
        integer(v[k], 0, 100, k)
    require(sum(v[k] for k in ROLE_KEYS[:4]) == 100, "Four species shares must sum to 100")


def validate(doc):
    families, _, _ = catalogue()
    exact(doc, ("version", "name", "regions"), "recipe")
    require(type(doc["version"]) is int and doc["version"] == 1, "Only native recipe version 1")
    name(doc["name"], "recipe name")
    regions = doc["regions"]
    require(isinstance(regions, list) and 1 <= len(regions) <= MAX_REGIONS, "Recipe needs 1Ã¢â‚¬â€œ8 regions")
    ids, names, backgrounds = set(), set(), 0
    for r in regions:
        exact(r, ("id", "name", "mode", "geometry", "climate", "families", "accent"), "region")
        integer(r["id"], 1, MAX_ID, "region ID")
        name(r["name"], "region name")
        require(r["id"] not in ids and r["name"] not in names, "Duplicate region ID/name")
        ids.add(r["id"]); names.add(r["name"])
        require(r["mode"] in ("background", "local"), "Region mode background/local required")
        exact(r["geometry"], GEOMETRY, "geometry")
        x, y, inner, outer, jitter = [number(r["geometry"][k], k) for k in GEOMETRY]
        if r["mode"] == "background":
            backgrounds += 1
            require(x == y == inner == outer == jitter == 0, "Background geometry must be all zero")
        else:
            require(0 <= inner < outer and 0 <= jitter <= (outer - inner) * .5,
                    "Local radii: 0 <= inner < outer; jitter <= half transition width")
        climate_values(r["climate"])
        require(isinstance(r["families"], dict) and set(r["families"]) <= set(families),
                "Unknown native family")
        for row in r["families"].values():
            family_values(row)
        if r["accent"] is not None:
            v = r["accent"]
            exact(v, ACCENT, "accent")
            integer(v["lineage_id"], 1, MAX_ID, "signature lineage ID")
            share, low, high, soil = [number(v[k], k) for k in ACCENT[1:]]
            require(0 <= share <= 1 and low >= -25 and high <= 45 and high - low >= 4 and 0 <= soil <= 1,
                    "Signature: share/soil 0..1, temperatures within -25..45 C with >=4 C range")
    require(backgrounds == 1, "Exactly one background region")
    return doc


def numeric_text(v):
    n = number(v, "numeric export")
    return "0" if n == 0 else format(n, ".17g")


def encode(doc):
    """Canonical grammar; sort by stable region ID, then canonical family order."""
    validate(doc)
    families, _, _ = catalogue()
    rows = [f'biome-map 1 {doc["name"]}']
    for r in sorted(doc["regions"], key=lambda v: v["id"]):
        vals = [numeric_text(r["geometry"][k]) for k in GEOMETRY]
        vals += [numeric_text(r["climate"][k]) for k in CLIMATE]
        rows.append(" ".join(("region", str(r["id"]), r["name"], r["mode"], *vals)))
    for r in sorted(doc["regions"], key=lambda v: v["id"]):
        for f in families:
            if f in r["families"]:
                v = r["families"][f]
                rows.append(" ".join(("family", r["name"], f, *(str(v[k]) for k in ROLE_KEYS))))
        if r["accent"] is not None:
            a = r["accent"]
            rows.append(" ".join(("accent", r["name"], str(a["lineage_id"]),
                                  *(numeric_text(a[k]) for k in ACCENT[1:]))))
    text = ("\n".join(rows) + "\n").encode("ascii")
    require(len(rows) <= MAX_LINES and max(map(len, rows)) <= MAX_LINE and len(text) <= MAX_BYTES,
            "Native v1 line/byte budget exceeded")
    return text


def int_token(s):
    require(re.fullmatch(r"[+]?[0-9]+", s), f"Invalid integer: {s}")
    return int(s)


def float_token(s):
    require(re.fullmatch(r"[+-]?(?:[0-9]+(?:\.[0-9]*)?|\.[0-9]+)(?:[eE][+-]?[0-9]+)?", s),
            f"Invalid native numeric literal: {s}")
    return number(float(s), s)


def parse_native(raw):
    require(0 < len(raw) <= MAX_BYTES and all(b in (9, 10, 13) or 32 <= b <= 126 for b in raw),
            "Native fixture expects bounded ASCII text, no BOM")
    lines = raw.decode("ascii").splitlines()
    require(len(lines) <= MAX_LINES and all(len(s) <= MAX_LINE for s in lines), "Native line budget")
    d, by_name = None, {}
    for i, line in enumerate(lines, 1):
        a = line.split()
        if not a or a[0].startswith("#"):
            continue
        try:
            if d is None:
                require(len(a) == 3 and a[0] == "biome-map" and int_token(a[1]) == 1, "Missing v1 header")
                d = {"version": 1, "name": a[2], "regions": []}
            elif a[0] == "region":
                require(len(a) == 15, "Region requires ID/name/mode and eleven numeric fields")
                require(a[2] not in by_name, "Duplicate region name")
                vals = list(map(float_token, a[4:]))
                r = {"id": int_token(a[1]), "name": a[2], "mode": a[3],
                     "geometry": dict(zip(GEOMETRY, vals[:5])), "climate": dict(zip(CLIMATE, vals[5:])),
                     "families": {}, "accent": None}
                d["regions"].append(r); by_name[r["name"]] = r
            elif a[0] == "family":
                require(len(a) == 16 and a[1] in by_name, "Family requires declared region and thirteen percentages")
                fam = by_name[a[1]]["families"]
                require(a[2] not in fam, "Duplicate family row")
                fam[a[2]] = dict(zip(ROLE_KEYS, map(int_token, a[3:])))
            elif a[0] == "accent":
                require(len(a) == 7 and a[1] in by_name, "Accent requires declared region and five fields")
                r = by_name[a[1]]
                require(r["accent"] is None, "Duplicate signature row")
                r["accent"] = dict(zip(ACCENT, [int_token(a[2]), *map(float_token, a[3:])]))
            else:
                raise RecipeError("Unknown row")
        except (ValueError, KeyError) as exc:
            raise RecipeError(f"Line {i}: {exc}") from exc
    require(d is not None, "Missing recipe")
    return validate(d)


def unique_pairs(pairs):
    d = {}
    for k, v in pairs:
        require(k not in d, f"Duplicate JSON key: {k}")
        d[k] = v
    return d


def load(path):
    raw = path.read_bytes()
    require(len(raw) <= 256 * 1024, "Authoring document too large")
    if raw.lstrip().startswith(b"{"):
        d = json.loads(raw.decode("utf-8"), object_pairs_hook=unique_pairs)
        return validate(d)
    return parse_native(raw)


def json_bytes(doc):
    # Roundtrip via exact native export before providing editor JSON.
    encode(doc)
    return (json.dumps(doc, indent=2, sort_keys=False, allow_nan=False) + "\n").encode()


def write(path, data):
    # Never overwrite an existing recipe or write to a runtime automatically.
    with path.open("xb") as f:
        f.write(data)


def find(doc, label):
    found = [r for r in doc["regions"] if r["name"] == label]
    require(len(found) == 1, f"Unknown region: {label}")
    return found[0]


def new_region(ident, label, mode, geometry, climate):
    return {"id": ident, "name": label, "mode": mode, "geometry": dict(zip(GEOMETRY, geometry)),
            "climate": dict(zip(CLIMATE, climate)), "families": {}, "accent": None}


def make_new(label, background, ident):
    _, _, climate = catalogue()
    return validate({"version": 1, "name": label, "regions": [
        new_region(ident, background, "background", (0,) * 5, [climate[k] for k in CLIMATE])]})

def update_family(doc, region, family, edits):
    _, defaults, _ = catalogue()
    require(family in defaults, "Unknown family")
    r = find(doc, region)
    v = copy.deepcopy(r["families"].get(family, defaults[family]))
    touched = set()
    for edit in edits:
        field, sep, value = edit.partition("=")
        require(sep and field in ROLE_KEYS and field not in touched, f"Use unique field=value: {field}")
        touched.add(field);v[field] = int_token(value)
    family_values(v)
    r["families"][family] = v
    return validate(doc)


def clone_region(doc, source, label, ident, geometry):
    """Copy a palette/climate into a new zone without reusing stable identity."""
    out = copy.deepcopy(validate(doc))
    r = copy.deepcopy(find(out, source))
    require(len(geometry) == len(GEOMETRY), "Exactly five local region geometry fields required")
    r.update(id=ident, name=label, mode="local", geometry=dict(zip(GEOMETRY, geometry)))
    out["regions"].append(r)
    return validate(out)


def donor_palette(doc, donor, source, signature=None, lineage_id=None):
    """Copy authored ecological intentions, not placement, assets or native IDs."""
    r = find(validate(donor), source)
    accent = copy.deepcopy(r["accent"])
    require(signature in (None, "keep", "clear", "remap"), "Unknown signature policy")
    if accent is not None:
        require(signature is not None, "Donor has a signature: choose keep, clear, or remap explicitly")
    if signature == "remap":
        require(accent is not None, "Cannot remap missing donor signature")
        integer(lineage_id, 1, MAX_ID, "new signature lineage ID")
        require(lineage_id != accent["lineage_id"] and all(
            x["accent"] is None or x["accent"]["lineage_id"] != lineage_id
            for x in doc["regions"]), "Remap needs an unused new lineage ID; keep explicitly to reuse one")
        accent["lineage_id"] = lineage_id
    else:
        require(lineage_id is None, "New lineage ID is only valid with remap")
    if signature == "clear":
        accent = None
    return {"climate": copy.deepcopy(r["climate"]), "families": copy.deepcopy(r["families"]), "accent": accent}


def import_region(doc, donor, source, label, ident, geometry, signature=None, lineage_id=None):
    """Reuse a biome palette across recipes with a deliberately fresh local identity."""
    out = copy.deepcopy(validate(doc))
    require(len(geometry) == len(GEOMETRY), "Exactly five local region geometry fields required")
    palette = donor_palette(out, donor, source, signature, lineage_id)
    out["regions"].append({"id": ident, "name": label, "mode": "local",
        "geometry": dict(zip(GEOMETRY, geometry)), **palette})
    return validate(out)


def apply_palette(doc, donor, source, target, signature=None, lineage_id=None):
    """Change only a selected region's ecological profile, preserving its map geometry and identity."""
    out = copy.deepcopy(validate(doc))
    r = find(out, target)
    r.update(donor_palette(out, donor, source, signature, lineage_id))
    return validate(out)


def remove_region(doc, label):
    """Delete an authored local zone in a new recipe, never the fallback."""
    out = copy.deepcopy(validate(doc))
    r = find(out, label)
    require(r["mode"] == "local", "Cannot remove the required background region")
    out["regions"].remove(r)
    return validate(out)


def geometry_preflight(doc, half_extent_m):
    """Conservative radial support bounds, not a second native sampling engine.

    StudioBiomeField samples distance + EdgeJitterM * Noise, with native
    Noise bounded [-1, 1]. A positive local influence is impossible outside
    outer+jitter and guaranteed full at distance <= inner-jitter, if >=0.
    Terrain contact, seed-dependent shape, climate and realized stand are NOT
    evaluated here. Pairwise circle overlap is a warning, not coverage proof.
    """
    validate(doc)
    h = number(half_extent_m, "terrain half extent")
    require(96 <= h <= 2048, "Studio terrain half extent must be 96..2048 m")
    local, possible = [], []
    for r in sorted(doc["regions"], key=lambda item: item["id"]):
        if r["mode"] == "background":
            continue
        x, y, inner, outer, j = [number(r["geometry"][k], k) for k in GEOMETRY]
        support = outer + j
        positive = outer - j
        core = inner - j if inner >= j else None
        nearest = math.hypot(max(0., abs(x)-h), max(0., abs(y)-h))
        farthest = math.hypot(abs(x)+h, abs(y)+h)
        require(all(math.isfinite(v) for v in (support, positive, nearest, farthest, abs(x)+support, abs(y)+support)),
                f'{r["name"]}: geometry exceeds finite diagnostic arithmetic')
        if nearest >= support:
            relation = "NO_POSSIBLE_INFLUENCE"
        elif abs(x)+support <= h and abs(y)+support <= h:
            relation = "POSSIBLE_SUPPORT_INSIDE"
        else:
            relation = "MAY_CROSS_DOMAIN_EDGE"
        covers = core is not None and farthest <= core
        local.append({"id": r["id"], "name": r["name"], "domain_relation": relation,
                      "blend_width_m": outer-inner, "possible_support_radius_m": support,
                      "guaranteed_positive_influence_radius_m": positive,
                      "guaranteed_full_core_radius_m": core,
                      "guaranteed_full_core_covers_domain": covers,
                      "nearest_domain_distance_m": nearest,
                      "farthest_domain_distance_m": farthest})
        if relation != "NO_POSSIBLE_INFLUENCE":
            possible.append((r["id"], x, y, support))
    overlap = []
    for i, (aid, ax, ay, ar) in enumerate(possible):
        for bid, bx, by, br in possible[i+1:]:
            distance = math.hypot(ax-bx, ay-by)
            summed = ar+br
            require(math.isfinite(distance) and math.isfinite(summed),
                    "Region pair geometry exceeds finite diagnostic arithmetic")
            if distance < summed:
                overlap.append([aid, bid])
    return {"qualification": "AUTHOR_GEOMETRY_BOUNDS_ONLY",
            "terrain_half_extent_m": h, "native_population_sampled": False,
            "support_bound": "Outer+jitter; positive inside Outer-jitter; full core at Inner-jitter when nonnegative",
            "local_regions": local, "possible_overlap_pairs": overlap,
            "background_may_be_globally_suppressed": any(r["guaranteed_full_core_covers_domain"] for r in local),
            "notes": ["Conservative circle overlap can occur outside the domain; inspect native weights for actual transitions.",
                      "No ecology, occupancy, water, collision, habitat or asset admission is inferred."]}


def layout_cells(doc, half_extent_m, resolution=64):
    """Whole-cell conservative support classification, never a native weight sample."""
    audit = geometry_preflight(doc, half_extent_m)
    integer(resolution, 16, 128, "layout resolution")
    h = audit["terrain_half_extent_m"]
    step = 2*h/resolution
    regions = {r["id"]: r for r in doc["regions"]}
    locals_ = [(regions[r["id"]]["geometry"], r) for r in audit["local_regions"]]
    rows = []
    for iy in range(resolution):
        y1 = h-iy*step
        y0 = h-(iy+1)*step
        row = []
        for ix in range(resolution):
            x0 = -h+ix*step
            x1 = -h+(ix+1)*step
            possible, full = [], []
            for geom, bound in locals_:
                x, y = geom["x_m"], geom["y_m"]
                nearest = math.hypot(max(0.,x0-x,x-x1), max(0.,y0-y,y-y1))
                farthest = math.hypot(max(abs(x-x0),abs(x-x1)),max(abs(y-y0),abs(y-y1)))
                # Tangent at the outermost possible radius contributes zero.
                if nearest >= bound["possible_support_radius_m"]:
                    continue
                possible.append(bound["id"])
                core = bound["guaranteed_full_core_radius_m"]
                if core is not None and farthest <= core:
                    full.append(bound["id"])
            if not possible:
                cell = ("background", None)
            elif len(possible)>1:
                cell = ("multiple", None)
            elif full:
                cell = ("core", possible[0])
            else:
                cell = ("possible", possible[0])
            row.append(cell)
        rows.append(row)
    return audit, rows


def render_layout(doc, half_extent_m, resolution=64):
    """Portable author plan SVG: circles are bounded influences, not realized ecology."""
    import html
    audit, cells = layout_cells(doc, half_extent_m, resolution)
    h = audit["terrain_half_extent_m"]
    width, x0, y0 = 640, 28, 92
    cell = width/resolution
    colors = ("#3e7b71","#9a6045","#5276ac","#a87d32","#8268a0","#6e884f","#bc5374")
    region_colors = {r["id"]: colors[i] for i,r in enumerate(audit["local_regions"])}
    def swatch(entry):
        kind, ident = entry
        if kind=="background":return "#efeadd", "1"
        if kind=="multiple":return "url(#overlap)", "1"
        return region_colors[ident], "1" if kind=="core" else ".34"
    bg = next(r for r in doc["regions"] if r["mode"]=="background")
    height=830+max(0,len(audit["local_regions"])-4)*22
    output=[f'<svg xmlns="http://www.w3.org/2000/svg" width="1080" height="{height}" viewBox="0 0 1080 {height}">',
            '<title>Biome authoring layout - conservative spatial support only</title>',
            '<defs><pattern id="overlap" width="8" height="8" patternUnits="userSpaceOnUse"><rect width="8" height="8" fill="#d6d5cf"/><path d="M-2,2L2,-2 M0,8L8,0 M6,10L10,6" stroke="#626b70" stroke-width="1.3"/></pattern></defs>',
            '<rect width="100%" height="100%" fill="#fbf8ef"/>',
            '<g font-family="sans-serif" fill="#2b3836">',
            f'<text x="28" y="31" font-size="22">{html.escape(doc["name"])} - authoring layout</text>',
            '<text x="28" y="54" font-size="14">Geometric bounds only; no native population, terrain, water, material or collision sampled.</text>',
            f'<text x="28" y="75" font-size="12">Canonical recipe SHA256: {hashlib.sha256(encode(doc)).hexdigest()}</text>',
            '<text x="350" y="88" font-size="12" text-anchor="middle">North / +Y</text>']
    # Compress adjacent equal cells. Classification covers the entire cell footprint.
    for iy,row in enumerate(cells):
        start=0
        while start<resolution:
            end=start+1
            while end<resolution and row[end]==row[start]:end+=1
            fill,opacity=swatch(row[start])
            output.append(f'<rect x="{x0+cell*start:.4f}" y="{y0+cell*iy:.4f}" width="{cell*(end-start):.4f}" height="{cell:.4f}" fill="{fill}" fill-opacity="{opacity}"/>')
            start=end
    output.append(f'<rect x="{x0}" y="{y0}" width="{width}" height="{width}" fill="none" stroke="#344442" stroke-width="1.5"/>')
    for i in range(1,4):
        p=x0+width*i/4
        q=y0+width*i/4
        output.append(f'<path d="M{p},{y0}V{y0+width} M{x0},{q}H{x0+width}" stroke="#33433e" stroke-opacity=".25" stroke-dasharray="4 5"/>')
    output.extend([f'<text x="{x0}" y="{y0+width+20}" font-size="12">X {-h:g} m</text>',
                   f'<text x="{x0+width}" y="{y0+width+20}" text-anchor="end" font-size="12">X +{h:g} m</text>',
                   f'<text x="{x0+width/2}" y="{y0+width+20}" text-anchor="middle" font-size="12">South / -Y</text>',
                   f'<text x="692" y="108" font-size="17">Background: {html.escape(bg["name"])} (#{bg["id"]})</text>',
                   '<rect x="692" y="125" width="18" height="18" fill="#efeadd" stroke="#aaa"/><text x="719" y="139" font-size="13">No local support possible in cell</text>',
                   '<rect x="692" y="151" width="18" height="18" fill="#3e7b71" fill-opacity=".34"/><text x="719" y="165" font-size="13">One local support possible somewhere</text>',
                   '<rect x="692" y="177" width="18" height="18" fill="#3e7b71"/><text x="719" y="191" font-size="13">One guaranteed full core across cell</text>',
                   '<rect x="692" y="203" width="18" height="18" fill="url(#overlap)"/><text x="719" y="217" font-size="13">Cell meets multiple possible supports</text>',
                   '<text x="692" y="244" font-size="12">Hatching is not guaranteed native overlap.</text>',
                   '<text x="692" y="266" font-size="12">No ecological weights inferred; native sampler</text>',
                   '<text x="692" y="282" font-size="12">remains authoritative.</text>'])
    by_id={r["id"]:r for r in doc["regions"]}
    for i,r in enumerate(audit["local_regions"]):
        y=320+i*57
        g=by_id[r["id"]]["geometry"]
        output.extend([f'<rect x="692" y="{y-13}" width="18" height="18" fill="{region_colors[r["id"]]}"/>',
                       f'<text x="719" y="{y}" font-size="14">#{r["id"]}: {html.escape(r["name"])}</text>',
                       f'<text x="719" y="{y+16}" font-size="11">Center ({g["x_m"]:g}, {g["y_m"]:g}) m; inner/outer {g["inner_m"]:g}/{g["outer_m"]:g} m</text>',
                       f'<text x="719" y="{y+31}" font-size="11">{r["domain_relation"].replace("_"," ").title()}</text>'])
    counts={k:sum(entry[0]==k for row in cells for entry in row) for k in ("background","possible","core","multiple")}
    output.extend([f'<text x="28" y="{y0+width+43}" font-size="13">{resolution} x {resolution} whole-cell geometric audit; cell width {2*h/resolution:g} m. Not world coverage percentages.</text>',
                   f'<text x="28" y="{y0+width+64}" font-size="12">Cells: background {counts["background"]}; possible {counts["possible"]}; core {counts["core"]}; multiple {counts["multiple"]}.</text>',
                   '</g></svg>'])
    return "\n".join(output).encode("utf-8")


def overview(doc):
    raw = encode(doc)
    return {"name": doc["name"], "schema": 1, "canonical_manifest_sha256": hashlib.sha256(raw).hexdigest(),
            "native_fingerprint": None, "native_qualification_required": True,
            "regions": [{"id": r["id"], "name": r["name"], "mode": r["mode"], "geometry": r["geometry"],
                         "climate": r["climate"], "edited_families": list(r["families"]),
                         "signature": r["accent"], "signature_asset_bound": False}
                        for r in sorted(doc["regions"], key=lambda v: v["id"])]}


def cli(argv=None):
    p = argparse.ArgumentParser(description=__doc__)
    s = p.add_subparsers(dest="cmd", required=True)
    q = s.add_parser("new", help="Create JSON recipe with actual native Wildwood climate defaults")
    q.add_argument("out", type=Path);q.add_argument("name");q.add_argument("--background", default="temperate");q.add_argument("--id", type=int, default=1)
    q = s.add_parser("import", help="Import native TXT to editable JSON")
    q.add_argument("input", type=Path);q.add_argument("out", type=Path)
    q = s.add_parser("export", help="Validate editable JSON and emit native ASCII TXT")
    q.add_argument("input", type=Path);q.add_argument("out", type=Path)
    q = s.add_parser("inspect", help="Validate JSON/TXT and inspect recipe/identity, not native population")
    q.add_argument("input", type=Path);q.add_argument("--half-extent-m", type=float, help="Conservative geometric preflight for explicit square Studio extent, not native sampling")
    q = s.add_parser("layout-svg", help="Preview named geometric support and possible transitions, not native population")
    q.add_argument("input", type=Path);q.add_argument("out", type=Path)
    q.add_argument("--half-extent-m", type=float, required=True);q.add_argument("--resolution", type=int, default=64)
    s.add_parser("families", help="List real native default ecology family rows and field names")
    q = s.add_parser("region-add", help="Add local region with immutable explicit stable ID")
    q.add_argument("input", type=Path);q.add_argument("out", type=Path);q.add_argument("name");q.add_argument("id", type=int)
    q.add_argument("--geometry", type=float, nargs=5, required=True, metavar=GEOMETRY)
    q.add_argument("--climate", type=float, nargs=6, metavar=CLIMATE)
    q = s.add_parser("region-edit", help="Edit geometry/climate, preserving stable region ID")
    q.add_argument("input", type=Path);q.add_argument("out", type=Path);q.add_argument("name")
    q.add_argument("--geometry", type=float, nargs=5, metavar=GEOMETRY);q.add_argument("--climate", type=float, nargs=6, metavar=CLIMATE)
    q = s.add_parser("region-clone", help="Copy climate/family/signature proposals to a fresh local region ID")
    q.add_argument("input", type=Path);q.add_argument("out", type=Path);q.add_argument("source");q.add_argument("name");q.add_argument("id", type=int)
    q.add_argument("--geometry", type=float, nargs=5, required=True, metavar=GEOMETRY)
    q = s.add_parser("region-import", help="Compose a fresh local zone from another recipe's biome palette")
    q.add_argument("input", type=Path);q.add_argument("out", type=Path);q.add_argument("donor", type=Path);q.add_argument("source");q.add_argument("name");q.add_argument("id", type=int)
    q.add_argument("--geometry", type=float, nargs=5, required=True, metavar=GEOMETRY)
    q.add_argument("--signature", choices=("keep","clear","remap"));q.add_argument("--lineage-id", type=int)
    q = s.add_parser("region-palette", help="Apply another recipe's palette to a named existing map region without moving it")
    q.add_argument("input", type=Path);q.add_argument("out", type=Path);q.add_argument("donor", type=Path);q.add_argument("source");q.add_argument("target")
    q.add_argument("--signature", choices=("keep","clear","remap"));q.add_argument("--lineage-id", type=int)
    q = s.add_parser("region-remove", help="Remove a local region in a fresh recipe; retain background")
    q.add_argument("input", type=Path);q.add_argument("out", type=Path);q.add_argument("name")
    q = s.add_parser("family-set", help="Update named family fields, filling unchanged values from actual native defaults/current recipe")
    q.add_argument("input", type=Path);q.add_argument("out", type=Path);q.add_argument("region");q.add_argument("family");q.add_argument("edits", nargs="+")
    q = s.add_parser("family-reset", help="Remove override and use the existing native family")
    q.add_argument("input", type=Path);q.add_argument("out", type=Path);q.add_argument("region");q.add_argument("family")
    q = s.add_parser("accent-set", help="Propose botanical lineage (not an asset binding)")
    q.add_argument("input", type=Path);q.add_argument("out", type=Path);q.add_argument("region")
    q.add_argument("lineage_id", type=int);q.add_argument("share_of_hardwood", type=float);q.add_argument("min_temperature_c", type=float);q.add_argument("max_temperature_c", type=float);q.add_argument("min_soil", type=float)
    q = s.add_parser("accent-clear");q.add_argument("input", type=Path);q.add_argument("out", type=Path);q.add_argument("region")
    a = p.parse_args(argv)
    try:
        if a.cmd == "families":
            print(json.dumps(catalogue()[1], indent=2));return 0
        if a.cmd == "new":
            d = make_new(a.name, a.background, a.id)
        else:
            d = load(a.input)
        if a.cmd == "inspect":
            result=overview(d)
            if a.half_extent_m is not None:result["geometry_preflight"]=geometry_preflight(d,a.half_extent_m)
            print(json.dumps(result, indent=2, allow_nan=False));return 0
        if a.cmd == "layout-svg":
            write(a.out, render_layout(d,a.half_extent_m,a.resolution))
            print(json.dumps({"output":str(a.out),"qualification":"AUTHOR_GEOMETRY_BOUNDS_ONLY","canonical_manifest_sha256":hashlib.sha256(encode(d)).hexdigest(),"native_population_sampled":False},indent=2))
            return 0
        provenance = {}
        if a.cmd == "region-add":
            climate = a.climate or [catalogue()[2][k] for k in CLIMATE]
            d["regions"].append(new_region(a.id, a.name, "local", a.geometry, climate))
        elif a.cmd == "region-edit":
            r = find(d, a.name)
            require(a.geometry or a.climate, "Provide geometry and/or climate")
            if a.geometry is not None:r["geometry"] = dict(zip(GEOMETRY, a.geometry))
            if a.climate is not None:r["climate"] = dict(zip(CLIMATE, a.climate))
        elif a.cmd == "region-clone":
            d = clone_region(d,a.source,a.name,a.id,a.geometry)
        elif a.cmd in ("region-import", "region-palette"):
            donor = load(a.donor)
            provenance = {"palette_composition": {"base_manifest_sha256": hashlib.sha256(encode(d)).hexdigest(),
                "donor_manifest_sha256": hashlib.sha256(encode(donor)).hexdigest(), "donor_region": a.source,
                "signature_policy": a.signature, "native_placement_qualified": False}}
            if a.cmd == "region-import":
                d = import_region(d,donor,a.source,a.name,a.id,a.geometry,a.signature,a.lineage_id)
            else:
                d = apply_palette(d,donor,a.source,a.target,a.signature,a.lineage_id)
        elif a.cmd == "region-remove":
            d = remove_region(d,a.name)
        elif a.cmd == "family-set":
            update_family(d, a.region, a.family, a.edits)
        elif a.cmd == "family-reset":
            r = find(d, a.region);require(a.family in r["families"], "Family has no override");del r["families"][a.family]
        elif a.cmd == "accent-set":
            find(d, a.region)["accent"] = {k: getattr(a, k) for k in ACCENT}
        elif a.cmd == "accent-clear":
            find(d, a.region)["accent"] = None
        raw = encode(d)
        # Replay with native grammar mirror and canonical output before delivery.
        require(encode(parse_native(raw)) == raw, "Canonical export replay differs")
        write(a.out, raw if a.cmd == "export" else json_bytes(d))
        print(json.dumps({"output": str(a.out), **overview(d), **provenance}, indent=2))
        return 0
    except (RecipeError, OSError, UnicodeError, ValueError, OverflowError) as exc:
        print(f"Authoring rejected: {exc}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    raise SystemExit(cli())
