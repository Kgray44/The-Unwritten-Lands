"""Reconstruct and verify the Core 053 fir graph without importing Unreal."""
import argparse
import ast
from difflib import unified_diff
from hashlib import sha256
from pathlib import Path

from Tools.WindField import FIELD
from . import Sprays as s

ROOT = Path(__file__).resolve().parents[4]
MATERIAL = Path("Content/UnwrittenLands/Environment/M_NeedleSprays.uasset")
ASSET = "d1721a510eec6c72fbee139229977f9c44715c19c3908a8a1f21e1eadcfa6a8d"


def literal(module, key):
    source = (ROOT/"Tools"/(module+".py")).read_text(encoding="utf-8")
    expr, = [n.value for n in ast.parse(source).body if isinstance(n, ast.Assign) and
             any(isinstance(t, ast.Name) and t.id == key for t in n.targets)]
    return ast.literal_eval(expr)


def stock():
    fir = literal("ForestDetail", "FIR")
    shoots = literal("NeedleSprays", "SHOOTS")
    surface = fir[:fir.index("    float x =")]+shoots+fir[fir.index("}\nelse\n{"):]
    prefix, stem = (literal("Gale", key) for key in ("AIR", "FIR"))
    frame, timing, pressure, branches = (literal("CanopyBreak", key)
                                         for key in ("ROOT_FRAME", "TREE_TIMING", "PRESSURE", "BRANCHES"))
    wind = (prefix[:prefix.index("float3x3 axes")]+frame.replace("LAG", ".65")+FIELD
            +stem[:stem.index("float roll =")]+timing+pressure+branches)
    wind = s.once(wind, "return offset*min(", s.FADE+"return windFade*offset*min(")
    return s.candidate(surface, wind, "control")


def verify_asset(root):
    path = root/MATERIAL
    if path.stat().st_size != 37949:
        raise ValueError("Need the reviewed material, not a pointer or edited graph")
    data = path.read_bytes()
    if sha256(data).hexdigest() != ASSET or any(data.count(v.encode()+b"\0") != 1 for v in stock()):
        raise ValueError("Serialized fir expressions do not match the reviewed source")


def diff(arm):
    original = stock()
    variant = s.candidate(*original, arm)
    return "".join("".join(unified_diff(a.splitlines(True), b.splitlines(True), "stock/"+tag, arm+"/"+tag))
                   for tag, a, b in zip(("surface", "wind"), original, variant))


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("arm", choices=s.ARMS)
    cli.add_argument("--verify-asset", type=Path, help="Core checkout with hydrated material")
    args = cli.parse_args()
    if args.verify_asset:
        verify_asset(args.verify_asset)
    print(diff(args.arm), end="")
