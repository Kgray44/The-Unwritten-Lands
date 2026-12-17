"""Print an isolated Core 076 wetness trial with python -B -m Tools.Performance.Ocean.FoamWetness.

This prints only after git apply --check. No engine invocation or source edits.
Repeat the ford with the stock clock and RNG. Compare the full ordered fleck
state before measuring separate shot-free runs. No timing result is implied.
"""
import difflib
from hashlib import sha1
from pathlib import Path
import subprocess
import sys


ROOT = Path(__file__).resolve().parents[3]
SOURCE = "Source/UnwrittenLands/"
# Exact Git blobs from 1bd75f92eb6310d196c6be4f3a6a702220529883. Include
# the tick, climate inputs and callers retaining the ordinary default path.
PINS = {
    "Horizon.h": "64f633c4236211945d0ec58973bfaf50ff849e83",
    "Creek.cpp": "4e9fdad5190a86534ecdf38ebe16e21d4d8cc10b",
    "StreamFoam.cpp": "82604a6f36c58115330720f898a52ba8ebd2cd0b",
    "Spindrift.h": "20d468138ddd8b23261167e6e7c0627d1bb7a18b",
    "Spindrift.cpp": "7b5f57f960796f8eefb4210b8187e346e171f5ec",
    "CoastClimate.cpp": "c100e312c68710a67b6b0547af13b09e62572fd8",
    "CoastClimate.h": "73f2d5bc5041abe2cae29ef08517839503dc7890",
    "CoastRain.h": "0327badc35bdcb1e3f4e62a5c6e501ebfb35ddb3",
    "CoastFleck.h": "564f58bf49066358ee5b33244e63026192768ad3",
    "CoastPlume.h": "99c3fe4395476e51e8d0f7ddd441f89084158c2c",
    "CoastRunoff.h": "72b6cc29d0f2ca5ee99285f847636b5b3a9205ae",
    "CoastRill.h": "2dddd953f4511908e358226bc0423be4d3966a40",
    "Water.cpp": "53721d2a42c0e6bd24206cf8b5a2e70dc66b086b",
    "Island.cpp": "2e3b1a90781f9203c2b299f2b28539d2346c9fb1",
    "Shore.cpp": "25ef42e847de9f4ae584bc7cb50b8d52cf0bbb7d",
    "Meadow.cpp": "46df23f7aa2dd8be979d90793ce39babba798cf8",
}


def checked(name, data):
    if sha1(b"blob %d\0" % len(data) + data).hexdigest() != PINS.get(name):
        raise ValueError(f"Require exact Core 076 bytes for {name}")
    return data.decode("utf-8")


def candidate(name, data):
    text = checked(name, data)

    def replace(old, new):
        nonlocal text
        if text.count(old) != 1:
            raise ValueError(f"Ambiguous 076 wetness edit in {name}")
        text = text.replace(old, new)

    if name == "Horizon.h":
        # Use a blank line in the existing private block to keep UHT offsets.
        replace("    TObjectPtr<UGenesisTerrain> Surface;\n\n",
                "    TObjectPtr<UGenesisTerrain> Surface;\n"
                "    struct FFoamWetness { const AIsland* Source; double At; TOptional<float> Value; };\n")
        replace("FVector* FloorNormal=nullptr) const;",
                "FVector* FloorNormal=nullptr,FFoamWetness* Foam=nullptr) const;")
        replace("CreekAt(const FVector& WorldPosition,double ServerSeconds) const;",
                "CreekAt(const FVector& WorldPosition,double ServerSeconds,FFoamWetness* Foam=nullptr) const;")
    elif name == "Creek.cpp":
        replace("AIsland::CreekAt(const FVector& WorldPosition,double ServerSeconds) const",
                "AIsland::CreekAt(const FVector& WorldPosition,double ServerSeconds,FFoamWetness* Foam) const")
        replace("InverseTransformPosition(WorldPosition),Bed,ServerSeconds,&Sample);",
                "InverseTransformPosition(WorldPosition),Bed,ServerSeconds,&Sample,nullptr,Foam);")
        replace("FVector* FloorNormal) const", "FVector* FloorNormal,FFoamWetness* Foam) const")
        replace("    const double Wet=GroundWetness(ServerSeconds);", """    // One synchronous CarryFoam pass shares only this island's rain integral.
    if (Foam && (Foam->Source!=this || Foam->At!=ServerSeconds || !FMath::IsFinite(ServerSeconds)))
        Foam=nullptr;
    const float WetSample=Foam && Foam->Value.IsSet() ? Foam->Value.GetValue() : GroundWetness(ServerSeconds);
    if (Foam && !Foam->Value.IsSet() && FMath::IsFinite(WetSample)) Foam->Value=WetSample;
    const double Wet=WetSample;""")
    elif name == "StreamFoam.cpp":
        replace("    auto Sample=[&](FVector& P,FVector& V,FVector& N)",
                "    AIsland::FFoamWetness PassWetness{&Island,Now,{}};\n"
                "    auto Sample=[&](FVector& P,FVector& V,FVector& N)")
        replace("Island.CreekAt(P,Now);", "Island.CreekAt(P,Now,&PassWetness);")
    return text


def patch(root=ROOT):
    chunks = []
    for name in PINS:
        path = SOURCE + name
        with (root / path).open("rb") as handle:
            data = handle.read(262145)
        after = candidate(name, data)
        chunks.extend(difflib.unified_diff(data.decode("utf-8").splitlines(True),
                                           after.splitlines(True), "a/" + path, "b/" + path))
    delta = "".join(chunks)
    if delta.count("--- a/") != 3:
        raise ValueError("Incomplete 076 wetness diff")
    subprocess.run(["git", "--no-optional-locks", "apply", "--check", "--whitespace=error", "-"],
                   cwd=root, input=delta.encode("utf-8"), check=True, timeout=10)
    return delta


if __name__ == "__main__":
    sys.stdout.buffer.write(patch().encode("utf-8"))
