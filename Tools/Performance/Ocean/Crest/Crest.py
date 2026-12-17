"""Print a localized WPO trial on a verified 062–065 graph. No editor or asset writes."""
import argparse
from difflib import unified_diff
from hashlib import sha256
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[4]
# Bytes, whole native package and normalized displacement expression.
GRAPHS = {
    "outlet": (46687, "f2d5a0ff20e94046b2d3430ed0a2650c539e57efbda81c03f289073d3e6170c1",
               "56c0e7b2b66ce609619ab847a6c38f8149715f3eb7262ebaa870380aafde2f78"),
    "surf": (65192, "3f69120d6409272ee2de591d748e96304d36d3dd515fe543b7979cdfb80fda93",
             "5c5c64504519172b4a890bf193cc78eb4bb4b128c40687cf3491274541f8f254"),
}
# 063/064 changed the foam package but retained the exact displacement expression.
LACE = (66728, "4d4c751fb8dfc9a189265f894568165f344284a437fbc6e4f22f861e78a8ca56")
JOIN = (67664, "e34c987c1bfdd029eecdbd26fece80e79a565488c4c669a1e90dedcc479d59ba")
REGION = "4dc375e6448e97fd2fba42f9751a09410d98ddfa06d354ddccf6cdc0dce88bc9"
SWASH = "772d10d7058446462cecc2fd32f4b6b46cb94487247b30b956a326a2e0fc85b7"
ARMS = ("control", "crest", "extent")
GATES = {"crest": "jet != 0.", "extent": "along > -8.01 && along < 20.01 && abs(across) < 7.65"}


def stock():
    sys.path.insert(0, str(ROOT/"Tools"))
    try:
        from RiverMouth import motion, plume, surface, water_code
    finally:
        sys.path.pop(0)
    wave = surface(motion(), False)
    jet, crest = plume(), water_code("CREST", "swashZ")
    if (sha256(wave.encode()).hexdigest() != SWASH or wave.count(jet+crest) != 1
            or sha256((jet+crest).encode()).hexdigest() != REGION):
        raise ValueError("Review the runoff, swash or jet support before changing displacement")
    return wave, jet, crest


def read_graph(path, name):
    size, package, graph = GRAPHS[name]
    actual = path.stat().st_size
    reviewed = {size: package}
    if name == "surf":
        reviewed.update((LACE, JOIN))
    if actual not in reviewed:
        raise ValueError("Expected the reviewed hydrated package")
    package = reviewed[actual]
    with path.open("rb") as stream:
        raw = stream.read(actual+1)
    if sha256(raw).hexdigest() != package:
        raise ValueError("Changed water material")
    data = raw.replace(b"\r", b"")
    if package == JOIN[1] and (data.count(b"float overRiver=") != 1 or
                               data.count(b"OutletFoamJoin") != 2):
        raise ValueError("Review the 065 surface color controls")
    pivot = data.index(b"float swashZ=0.;")
    source = data[data.rindex(b"\0", 0, pivot)+1:data.index(b"\0", pivot)].decode("utf-8")
    if sha256(source.encode()).hexdigest() != graph or source.count(stock()[0]) != 1:
        raise ValueError("Unexpected displacement expression")
    return source


def variant(source, arm):
    wave, jet, crest = stock()
    if (sha256(source.encode()).hexdigest() not in (SWASH, *(v[2] for v in GRAPHS.values()))
            or source.count(wave) != 1 or arm not in ARMS):
        raise ValueError("Unreviewed graph or experiment")
    if arm == "control":
        return source
    # The wider arm keeps the original products even for zero jet inside the
    # rectangle. It tests a single outer branch independently of the exact gate.
    start = source.index(jet+crest)
    start += len(jet) if arm == "crest" else jet.index("float spread=")
    stop = source.index(jet+crest)+len(jet+crest)
    return (source[:start]+"[branch] if ("+GATES[arm]+") {\n        "+
            source[start:stop]+"\n        }"+source[stop:])


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("name", choices=GRAPHS)
    cli.add_argument("package", type=Path)
    cli.add_argument("arm", choices=ARMS[1:])
    args = cli.parse_args()
    old = read_graph(args.package, args.name)
    new = variant(old, args.arm)
    sys.stdout.buffer.write("".join(unified_diff(old.splitlines(True), new.splitlines(True),
                                                 args.name, args.arm)).encode("utf-8"))
