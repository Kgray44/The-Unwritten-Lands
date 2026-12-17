"""Print a review-only Development Editor diff for the pinned creek sources."""
import argparse
from difflib import unified_diff
from hashlib import sha256
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[3]
SOURCE = Path("Source/UnwrittenLands")
HEADER = "Horizon.h"
CREEK = "Creek.cpp"
HELPERS = ("Performance/Runoff/Pages.h", "Performance/Runoff/CreekIndex.h")
GUARD = "#if WITH_EDITOR && UE_BUILD_DEVELOPMENT"
PINS = {
    HEADER: "3bb4a11df5827d928b4cb38b93633ec227bc9f1ea0a0b07d778ae7855642a4bd",
    CREEK: "bd8a87246742360fcd3e8e675eb5ebaac8041d2dfe9507afd5e79ebfb29d69da",
    "Island.cpp": "ba152ae6c885929c2aa0bf13fdf4d8bf1ea355b5f467eead87805a6aa452a118",
    "Water.cpp": "95ac99059688aec440259a2dbf0a9aae92e37111642a4315d34ff9fbf27a8afc",
    "CoastRill.h": "c507c4574414bdffe6de198ec1bec0cba4032350165225ce337875305862bb2e",
    "Performance/Ground/BedLayout.h": "dbe4bdf65ae7892ee3f2d114aaa495bdd8e08a1ca5fa8008af4e88808abebdae",
}
SHELVES = {
    HEADER: "8cd0a7a9c540d9790444a26b76b86cfb909b5fe2c1902d9e98e9a1614172b8df",
    CREEK: "221f570abc54f9b226b72e3896f2652652abced4720ca957f8918e6f4788bd03",
    "Island.cpp": "38de527bbc8224ab784ba08d85f78fb2a9b46c62661780953a16a02168ffc7ac",
    "Water.cpp": "e86e6b1a4907dbde4524e0bcdc7fe787850f77f199dc9264086ea83736e779d8",
    "CoastRill.h": "ae2bdb9fe3eba2792b989b4f794f4f9c9ae6462412f2f9245146ddb70884bfae",
    "Performance/Ground/BedLayout.h": PINS["Performance/Ground/BedLayout.h"],
}
GRAVEL = {**SHELVES, "CoastRill.h": "1e2ba0a6108804fac960ce5f3129c69a2a3da18ff7024dd93321e4532a10c2ac"}
TERMS = "Performance/Reach/Terms.h"
TERMS_HASH = "3b10050e6419ab50a2f15a90a329bbfd551780be67b925ccec9f3cbef2dd2ee5"
PREPARED = {**GRAVEL, CREEK: "b249c6e24affc0f5c7dc0763bd3f4411d23a40341a6719663b5fc4166ca3d43b",
            "CoastRill.h": "108d4846d85aa9c098f114e0cb5227b141bea8dd4ce45f4812c786796d6ecfd3"}


def read(file):
    if file.stat().st_size > 128*1024:
        raise ValueError("Unreviewed source length")
    return file.read_text(encoding="utf-8")


def change(root):
    base = root / SOURCE
    originals = {name: read(base/name) for name in PINS}
    hashes = {k: sha256(v.encode()).hexdigest() for k, v in originals.items()}
    if hashes == PREPARED:
        if not (base/TERMS).is_file() or sha256(read(base/TERMS).encode()).hexdigest() != TERMS_HASH:
            raise ValueError("Review Core's segment table before staging the index")
    elif hashes not in (PINS, SHELVES, GRAVEL):
        raise ValueError("Review the new build, floor and water implementation")
    before = {name: originals[name] for name in (HEADER, CREEK)}
    after = before.copy()
    for name in HELPERS:
        desired = read(ROOT/SOURCE/name)
        if (base/name).exists():
            if read(base/name) != desired:
                raise ValueError("An existing helper differs")
        else:
            before[name] = ""
            after[name] = desired

    def install(name, marker, added, replace=False):
        if after[name].count(marker) != 1:
            raise ValueError("Ambiguous insertion")
        previous = "#else\n"+marker+"\n" if replace else ""
        suffix = "" if replace else "\n"+marker
        after[name] = after[name].replace(marker, GUARD+"\n"+added+"\n"+previous+"#endif"+suffix)

    install(HEADER, '#include "Horizon.generated.h"', '#include "Performance/Runoff/CreekIndex.h"')
    install(HEADER, "    TMap<FIntPoint,FVector4f> CreekNodes;",
            "    Unwritten::Runoff::FCreekIndex CreekNodes;", True)
    install(CREEK, "    int Reverse=0;", "    CreekNodes.Begin(Planned,D,Layout.Nodes,Region);")
    install(CREEK, "    CreekBounds=CreekBounds.ExpandBy(CreekPitch);", "    CreekNodes.Complete(P.Num());")
    install(CREEK, """    auto* A=CreekNodes.Find(FIntPoint(F.X,F.Y));
    if (!A) return false;
    auto* B=CreekNodes.Find(FIntPoint(F.X+F.Step,F.Y));
    auto* C=CreekNodes.Find(FIntPoint(F.X,F.Y+F.Step));
    if (!B || !C) return false;""", """    const FVector4f *A=nullptr,*B=nullptr,*C=nullptr;
    if (!CreekNodes.Face(F.X,F.Y,F.Step,A,B,C)) return false;""", True)
    return before, after


def generate(root):
    before, after = change(root)
    result = []
    for name in before:
        path = (SOURCE/name).as_posix()
        result.extend(unified_diff(before[name].splitlines(True), after[name].splitlines(True),
                                   "a/"+path if before[name] else "/dev/null", "b/"+path))
    return "".join(result)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("checkout", type=Path)
    try:
        sys.stdout.buffer.write(generate(parser.parse_args().checkout).encode())
    except (OSError, ValueError):
        parser.error("Unreviewed source or helper. No files changed.")
