"""Emit one optional Core change for review. Never import UE or write files."""
import argparse
import difflib
from hashlib import sha256

from .Rings import ASSET, OUTLET, LIMITS, ROOT, stock, variant, verify_binary

REVIEW = "Content/Python/CreekReview.py"
RUNOFF = {
    "01d0098b360859abd8ba2c6581c805fa95901960505b11a35f16e92667b4ce25",  # 062
    "85c81cb599ace90e6edc3871e63f1c43ae0562a10a1aaf6959284242a478bee5",  # 063
    "1763f260f32d7e4a9f078de518e39bc48efcc9d7a7a2a985ae68166f008f6b37",  # 064
    "0e8d08faf55c829d65a286fa60c160ae86a6967330a50e57ef62fd6ee9482167",  # 065
}
BLEND = "c1cabe4725c610a4269d1e41e5de2e619bb9204369da1e4b6a8e1e40fd167deb"
OUTLET_DIGESTS = {"b500e6cb26e237e32329f6178d719542ca66420c0ec98b05e1ee7fbbb20b52cd",
                  "92a15914b3764041af49cccbd64d17f5e0f1e17ecbaa4c88bd00895864822b90",
                  "4a9217f7f97fb5cb504878ff40c0dde470b38850cef71b126045173b103f0326",
                  "66bf54a7cd6cbb67227fe2a1642dcce95b62c78ac1ce3adac04aae2fe6c8d73b"}
DIGEST = "6144c8147d734299ec25d7710d09fbe7d85486430733f0dbac9e63307b37a268"
NAMES = {k: "M_CreekRing"+k.title() for k in LIMITS}
FLAGS = {k: "-Ring"+k.title()+"Trial" for k in LIMITS}


def uses_outlet(text):
    digest = sha256(text.encode()).hexdigest()
    if digest == BLEND or digest in RUNOFF:
        return True
    if digest != DIGEST and digest not in OUTLET_DIGESTS:
        raise ValueError("Recheck water selection and pin validation at the new revision")
    return digest in OUTLET_DIGESTS


def patch(text):
    last = '"M_RiverOutlet"' if uses_outlet(text) else '"M_CreekFacets"'
    trials = ',\n              '.join(f'"{FLAGS[k]}":"{NAMES[k]}"' for k in LIMITS)
    pins = ",".join(f'"{name}"' for name in NAMES.values())
    return (text.replace('"-FacetTrial":"M_CreekFacets"}',
                         '"-FacetTrial":"M_CreekFacets",\n              '+trials+"}")
            .replace(last+"):", last+","+pins+"):"))


def review():
    src = (ROOT/REVIEW).read_text(encoding="utf8")
    return "".join(difflib.unified_diff(src.splitlines(True), patch(src).splitlines(True),
                                        "a/"+REVIEW, "b/"+REVIEW))


def authoring(arm, *, outlet=False, blend=False, runoff=False):
    """Suggestion for a single, exclusive Core authoring session only."""
    if arm not in LIMITS or (blend and not outlet) or (runoff and not blend):
        raise ValueError("Duplicate only a proposed trial")
    options = f"outlet={outlet}, blend={blend}, runoff={runoff}"
    base_name = "M_RiverOutlet" if outlet else "M_CreekFacets"
    asset = "OUTLET" if outlet else "ASSET"
    return f'''# Run only after Core admits an exclusive native asset writer.
import unreal as u
from CoastMaterials import ROOT as directory, MEL
from Spindrift import assets, tools, finish
from Performance.Ocean.Rings.Rings import {asset}, DEFAULTS, ROOT, stock, variant, verify_binary

def duplicate():
    verify_binary(ROOT/{asset}, {options})
    source, rise = stock({options})
    name = "{NAMES[arm]}"
    code = variant(source, "{arm}")
    if directory != "/Game/UnwrittenLands/Environment" or assets.does_asset_exist(directory+"/"+name):
        raise RuntimeError("Unexpected directory or trial exists. Leave it intact.")
    if assets.does_asset_exist(directory+"/M_RiverOutlet") != {outlet}:
        raise RuntimeError("Reviewed river outlet availability changed")
    base = assets.load_asset(directory+"/{base_name}")
    def in_package(mat, asset):
        return mat and mat.get_path_name() == directory+"/"+asset+"."+asset
    if not in_package(base, "{base_name}"):
        raise RuntimeError("Unexpected base material or redirect")
    def check(mat, expected, original=None):
        node = MEL.get_material_property_input_node
        prop = u.MaterialProperty
        color = node(mat, prop.MP_BASE_COLOR)
        offset = node(mat, prop.MP_WORLD_POSITION_OFFSET)
        if {blend}:
            for pin, value in DEFAULTS.items():
                if not abs(MEL.get_material_default_scalar_parameter_value(mat, pin)-value) < 1.e-5:
                    raise RuntimeError("Review changed outlet lighting parameter")
        if (not color or color == original or not offset or node(mat, prop.MP_SPECULAR) != color
                or color.get_editor_property("code").replace("\\r", "") != expected
                or offset.get_editor_property("code").replace("\\r", "") != rise):
            raise RuntimeError("Stop and review material identity, wiring and code")
        return color
    original = check(base, source)
    trial = tools.duplicate_asset(name, directory, base)
    if not in_package(trial, name) or trial == base:
        raise RuntimeError("Duplicate failed")
    check(trial, source, original).set_editor_property("code", code)
    check(base, source)
    check(trial, code, original)
    return finish(trial)

duplicate()
'''


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    mode = cli.add_mutually_exclusive_group(required=True)
    mode.add_argument("--review", action="store_true")
    mode.add_argument("--authoring", choices=LIMITS)
    mode.add_argument("--check-asset", action="store_true")
    opt = cli.parse_args()
    text = (ROOT/REVIEW).read_text(encoding="utf8")
    outlet = uses_outlet(text)
    digest = sha256(text.encode()).hexdigest()
    profile = dict(outlet=outlet, blend=digest == BLEND or digest in RUNOFF, runoff=digest in RUNOFF)
    if opt.check_asset:
        verify_binary(ROOT/(OUTLET if outlet else ASSET), **profile)
        print("PASS creek package and both shader bodies")
    elif opt.review:
        print(review(), end="")
    else:
        variant(stock(**profile)[0], opt.authoring)
        print(authoring(opt.authoring, **profile), end="")


if __name__ == "__main__":
    main()
