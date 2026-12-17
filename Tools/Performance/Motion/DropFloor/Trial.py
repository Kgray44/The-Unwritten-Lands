"""Print an isolated rain trial or replay its extracted loop. Never edits Core."""
import argparse
import difflib
import hashlib
from pathlib import Path
import subprocess
import sys
import tempfile

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[3]
SRC = "Source/UnwrittenLands/"
RAIN = "Rainfall.cpp"
PINS = {
    RAIN: "0935ddc8a18d197e1a0d5296e1ea2ca79a914d82",
    "Water.cpp": "2ad1dc7f23abd9a9d1308a97b780df416b262cd0",
    "Creek.cpp": "412a411bfa5839527684955edd609ab38c7e28b7",
    "CoastRain.h": "84f46ca6a17c4c5c4ea4618a50d90cf2b23f3189",
    "CoastGust.h": "bb2b1cdaa1fd282e3666e00a77b551b5e4572df0",
    "CoastField.h": "cf2f2683e4d76e68421bdfd88f98582a8a005790",
    "Spindrift.h": "65a77f91e19fd7184dde92de24074207c4365608",
    "Spindrift.cpp": "b39cc43b1b792fbe14a1d6762490c7a547916085",
}
SPRAY = {**PINS,
         "Water.cpp": "53721d2a42c0e6bd24206cf8b5a2e70dc66b086b",
         "Spindrift.h": "437e600105ed858a0f433c09053134bf6c6d71d7",
         "Spindrift.cpp": "f79a101ff083b23bac2d6066ea655670fe97155c"}
ARMS = ("control", "below", "fade", "both")
FLOOR = "        double Z;\n        if (Coast->FloorAt(P,Z) && P.Z<=Base+Z)"
BELOW = """        // No visible streak. A ground strike requires Z>0 and the
        // previous drop altitude to be strictly greater than Base+Z.
        if (!InCone && P.Z-V.Z*Delta<=Base) continue;
"""
FIRST = "        const float ViewFade="
LAST = "        if (Alpha<.004f) continue;"


def sources(root):
    result = {}
    matching = [PINS, SPRAY]
    for name in PINS:
        with (root/SRC/name).open("rb") as stream:
            raw = stream.read(131073)
        data = raw.replace(b"\r\n", b"\n")
        key = hashlib.sha1(b"blob %d\0" % len(data)+data).hexdigest()
        matching = [pins for pins in matching if pins[name] == key]
        if len(raw) > 131072 or not matching:
            raise ValueError("Review changed rain or floor contract in "+name)
        result[name] = data.decode()
    return result


def once(text, before, after):
    if text.count(before) != 1:
        raise ValueError("Ambiguous rain edit")
    return text.replace(before, after)


def transform(text, arm):
    if arm not in ARMS or "if (!InCone && P.Z-V.Z*Delta<=Base)" in text or "FarAlpha" in text:
        raise ValueError("Use a separate clean graph for each trial")
    if arm in ("below", "both"):
        text = once(text, FLOOR, BELOW+FLOOR)
    if arm in ("fade", "both"):
        body = text[text.index(FIRST):text.index(LAST)]
        inside = once(body, "const float Alpha=", "return ")
        before = """        // Outside the impact radius an invisible drop cannot strike.
        // The earlier cone test guarantees that all distant survivors are in view.
        const auto StreakAlpha=[&]() -> float
        {
""" + "".join("    "+line for line in inside.splitlines(True)) + """        };
        const bool FarStreak=R2>=ImpactRadius*ImpactRadius;
        const float FarAlpha=FarStreak ? StreakAlpha() : 0.f;
        if (FarStreak && FarAlpha<.004f) continue;
"""
        text = once(text, body, "        const float Alpha=FarStreak ? FarAlpha : StreakAlpha();\n")
        text = once(text, FLOOR, before+FLOOR)
    return text


def count_roles(text, arm):
    # The extra workload is for a separate instrumented trial, also in its control.
    if arm not in ARMS or "GenesisRainTrial" in text:
        raise ValueError("Expected one independent trial")
    text = once(text, "    int32 Written=0;", "    int32 RainQueries=0;\n    int32 Written=0;")
    text = once(text, FLOOR, "        ++RainQueries;\n"+FLOOR)
    anchor = "        CSV_CUSTOM_STAT_GLOBAL(GenesisRainRebuilds,int32(Rebuild),ECsvCustomStatOp::Accumulate);"
    stats = [anchor, f"        CSV_CUSTOM_STAT_GLOBAL(GenesisRainTrial,{1+ARMS.index(arm)},ECsvCustomStatOp::Set);",
             "        switch (GetWorld()->GetNetMode())", "        {"]
    for mode, role in (("Standalone", "Solo"), ("ListenServer", "Host"), ("Client", "Peer")):
        stats.extend([f"        case NM_{mode}:", "        {"])
        for field, value in (("Updates", "1"), ("Floors", "RainQueries"), ("Quads", "Written/4"),
                             ("PrepareMs", "float(TotalMs-SubmitMs)"), ("SubmitMs", "float(SubmitMs)")):
            stats.append(f"            CSV_CUSTOM_STAT_GLOBAL(GenesisRain{role}{field},{value},ECsvCustomStatOp::Accumulate);")
        stats.extend(["            break;", "        }"])
    stats.extend(["        default: break;", "        }"])
    return once(text, anchor, "\n".join(stats))


def proposal(root, arm, counts=False):
    original = sources(root)[RAIN]
    trial = transform(original, arm)
    if counts:
        trial = count_roles(trial, arm)
    return "".join(difflib.unified_diff(original.splitlines(True), trial.splitlines(True),
                                        "a/"+SRC+RAIN, "b/"+SRC+RAIN))


def extract(text):
    # Keep the wrap, impact, streak, quad, bead and padding expressions from
    # Core. Synthetic actors replace the skeleton and terrain dependencies.
    start = text.index("    if (Density<.002f)")
    end = text.index("    const double Submit=Audit")
    block = text[start:end]
    body = block[block.index("        if (ACharacter* Walker="):block.index("    }\n    const AIsland* Coast=")]
    block = once(block, body, """        if (BodyDemo) Strike(Eye+Forward*150.,true);
""")
    block = once(block, "    const AIsland* Coast=CastChecked<AIsland>(GetOwner());",
                 "    const AIsland* Coast=&Terrain;")
    block = once(block, "    const double Start=Audit ? FPlatformTime::Seconds() : 0.;\n", "")
    block = once(block, "    const auto* Camera=UGameplayStatics::GetPlayerCameraManager(this,0);",
                 "    const auto* Camera=&View;")
    block = once(block, "    const FTransform& Local=GetComponentTransform();",
                 "    const FTransform Local{};")
    block = once(block, "        int32 InitialQuads=2048;", "        int32 InitialQuads=Initial;")
    block = once(block, "        SetMaterial(1,GetMaterial(0));", "")
    block = once(block, "        if (Raining) SetMeshSectionVisible(1,false);", "")
    block = once(block, "        if (Audit && Raining && RainStats.Samples) Report();", "")
    block = once(block, "        const int32 Count=Body ? 4 : 3;",
                 "        Hits.push_back({P,Body});\n        const int32 Count=Body ? 4 : 3;")
    return block+"""    Active=Written;
    Rebuilds+=PreviousVertices!=RainVertices.Num();
    Raining=true;
"""


def build(root, work, fp="precise"):
    src = sources(root)
    for name in ("CoastRain.h", "CoastGust.h", "CoastField.h"):
        (work/name).write_text(src[name], encoding="utf-8")
    for arm in ARMS:
        (work/(arm+".inl")).write_text(extract(transform(src[RAIN], arm)), encoding="utf-8")
    subprocess.run(["cl.exe", "/nologo", "/std:c++20", "/W4", "/WX", "/O2", "/EHsc", "/permissive-",
                    "/fp:"+fp, "/I.", "/FeReplay.exe", str(HERE/"Replay.cpp")], cwd=work,
                   timeout=30, check=True)
    return work/"Replay.exe"


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("mode", choices=(*ARMS, "verify", "pairs", "pairs-below", "pairs-fade"))
    parser.add_argument("--counts", action="store_true", help="Separate per-world CSV cost and demand observer")
    parser.add_argument("--root", type=Path, default=ROOT)
    parser.add_argument("--fp", choices=("precise", "fast"), default="precise")
    args = parser.parse_args()
    if args.mode in ARMS:
        sys.stdout.buffer.write(proposal(args.root, args.mode, args.counts).encode("utf-8"))
    else:
        if args.counts:
            parser.error("Use counts only on the engine trial diff")
        local = ROOT/"Local"
        local.mkdir(exist_ok=True)
        with tempfile.TemporaryDirectory(dir=local) as temp:
            exe = build(args.root, Path(temp), args.fp)
            subprocess.run([str(exe), args.mode], cwd=temp, timeout=45, check=True)
