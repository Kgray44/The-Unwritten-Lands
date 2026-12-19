"""Instrument a private 0080b3d3 scratch export only, for DryStudy.cpp."""
from pathlib import Path
import subprocess
import sys

here = Path(__file__).resolve().parent
root = Path(sys.argv[1]).resolve()
assert not (root/".git").exists() and (root/"core.tar").exists()
target = root/"Tests/Verdant/Biosphere"
src = "Source/UnwrittenLands/Verdant/Biosphere"
assert target.is_dir()
(target/"StandView.inl").write_bytes((here/"StandView.inl").read_bytes())


def between(name, a, b):
    data = (here/name).read_text()
    return data[data.index(a):data.index(b)]


# Use the same sightline geometry and dry clearance checks as the earlier controls.
(target/"Probe.inl").write_text(between("SampleSites.cpp", "using Point=", "enum Kind") +
                               between("YoungReceipt.cpp", "enum Mask", "using Rows="))


def hook(file, pairs, test=False):
    path = target/file if test else root/src/file
    if test:
        raw = (target/(file+".prior"))
        if not raw.exists():
            raw.write_bytes(path.read_bytes())
        data = raw.read_text()
    elif file == "AdvanceGrowth.h":
        data = (here.parents[2]/src/file).read_text()
    else:
        data = subprocess.check_output(["git", "show", "0080b3d3:"+src+"/"+file], text=True)
    for original, change in pairs:
        assert data.count(original) == 1, original
        data = data.replace(original, change)
    path.write_text(data)


def skip(line, label, xy="x,y"):
    original = line + " continue;"
    return original, line + ' {::Trace('+xy+',"'+label+'"); continue;}'


hook("WoodlandFloor.inl", [
    ("if (R(2)>ClumpCover", '::Trace(X,Y,"anchor"); if (R(2)>ClumpCover'),
    ("const int StemsHere=", '::Trace(X,Y,"growing"); const int StemsHere='),
    ("const double Height=Ground", '::Trace(U,V,"primary"); const double Height=Ground'),
    skip("OnStone(U,V,.44))", "primary_rockOrFlood", "U,V"),
    skip("if (Gap<.65)", "primary_tree", "U,V"),
    skip("if (!Seat)", "primary_seat", "U,V"),
], test=True)
hook("Colonies.h", [
    ("const auto s=w.At(x,y);", 'if (!litter) ::Trace(x,y,"herb"); const auto s=w.At(x,y);'),
    skip("if (draw(n+3)>=chance*Coast::PathCover(x,y))", "herb_chance"),
    skip("else", "herb_niche"),
    ("if (!Offer(tree,slot", 'if (!litter) ::Trace(x,y,"herb_offer"); if (!Offer(tree,slot'),
])
hook("Thicket.h", [
    ("if (Corridor(x,y,0.))", '::Trace(x,y,"brush"); if (Corridor(x,y,0.))'),
    skip("s->Substrate==Terra::Cover::Strand || s->Substrate==Terra::Cover::Scree)", "brush_site"),
    skip("if (draw(n+2)>=chance)","brush_chance"),
    skip("!Open(prior,x,y,edge))","brush_space"),
])
hook("AdvanceGrowth.h", [
    ("if (Thicket::Corridor(x,y,0.)", '::Trace(x,y,"juvenile"); if (Thicket::Corridor(x,y,0.)'),
    skip("p->Substrate==Terra::Cover::Strand || p->Substrate==Terra::Cover::Scree)", "juvenile_site"),
    skip("if (draw(n+2)>=chance*(k ? .78 : 1.))","juvenile_chance"),
    skip("|| Crowded(x,y,edge))","juvenile_space"),
])
