"""Pipe the actual planted ends of the authored meadow geometry into RootedPatch.cpp."""
from pathlib import Path
import sys

sys.path.append(str(Path(__file__).resolve().parents[2]/"Tools"/"Landscape"))
import Flora
import Bloom

all_feet=set()
for name in ("Fern","Fescue","Oat","Sorrel","Reed","Lyme","Sedge","Bilberry",
             "Sapling","Fireweed","Yarrow","Rosebay","Milfoil","Litter"):
    art=Bloom if name in Bloom.SLOTS else Flora
    count=len(Bloom.LEVELS if art==Bloom else Flora.lod_sizes(name))
    for level in range(count):
        feet=[p for p in art.model(name,level).points if p[2]<-6.6]
        assert feet
        all_feet.update(feet)
for p in sorted(all_feet):
    print(*p)
