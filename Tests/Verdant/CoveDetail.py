"""Compare the same walk from the opening book to the Cove meadow at 24 Hz.
Run with a control log followed by one or more candidate logs. Art-only arms
can stop after the K shot at 1220. The longer restart test remains Cove.py.
"""
import re
import sys
from pathlib import Path

from Cove import ROUTES

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "Tools"))
from FrameAudit import capture, summary, TIMES, GAUGES

MENU = ROUTES["menu"].split(",1450:")[0]
FLAGS = ("ArborForestCrowns", "ArborCoveCrowns", "ValleyFracture")


def route(data, defaults=False):
    assert "LogExit: Exiting." in data and "-VerdantGenesis" not in data
    assert not re.search(r": Error:|Fatal error|Ensure condition|end=fallback|Failed to compile Material", data)
    assert not any(f in data for f in ("-ArborForestShort", "-ArborForestClose"))
    flags = tuple(f for f in FLAGS if "-"+f in data)
    if defaults:
        assert not flags and "-CoveCrownControl" not in data and "-CoveSurfaceControl" not in data
        flags=FLAGS
    events = re.findall(r'CsvExecCommand : ([^"]+)" \[Frame (\d+)\]', data)
    assert ",".join(f"{i}:{cmd}" for cmd, i in events if int(i) <= 1220) == MENU
    assert re.findall(r"GENESIS_BOOK key=(\w+) handled=1", data) == [
        "Down", "Down", "Enter", "Down", "Enter", "Enter"]
    start = data.index("VALLEY_GENESIS recipe=8")
    end = data.index('CsvExecCommand : Shot" [Frame 1220]', start)
    s = data[start:end]
    for receipt in (
        "VALLEY_READY recipe=8 available=1 producer=54530103 digest=13780f7c",
        "VALLEY_MESH points=129673 faces=257700 fields=1 sampled=129673 stream=130 rate=0.515194",
        "GENESIS_REACH prepared=1 verify=1 mismatches=0 vertices=63505 ",
        "GENESIS_GROVE SM_BoulderFit count=1542 ",
        "VERDANT_PILOT_PROOF ids=2a6aa01eb9609e6a trunks=0f41108fc0a7ac08",
        "VALLEY_PILOT proxies=23 herbs=872 ", "ARBOR V02 selected=3896 ",
        "ARBOR V02 READY control=0 total=5395 digest=13780f7c wind=6.000,2.000 wet=0.000",
        "ARBOR V8 READY total=28 groups=5 skipped=0 digest=13780f7c",
        "WILDS_COVE digest=13780f7c recipe=8 fitted=130 ",
        "VERDANT_ARRIVAL placed=1 fallback=0 ", "GENESIS_DISCHARGE rate_m3_s=0.51519 sections=595 ",
        "VERDANT_SURFACES rock=MI_Gneiss soil=MI_" + ("Fracture" if FLAGS[2] in flags else "Escarpment"),
    ):
        assert s.count(receipt)==1 and s.index(receipt)<s.index("CsvExecCommand : Shot"), receipt
    crowns = re.findall(r"ARBOR forest crown slot=(\d+) .*?trial=M_RedSpruceCove shorter=0", s)
    assert crowns == (["0","1","2"] if FLAGS[0] in flags else [])
    pilot = FLAGS[1] in flags
    assert s.count("ARBOR V8 shoots=M_RedSpruceCove form=101") == int(pilot)
    maple = "SM_SugarMapleCove_Vault" if pilot else "SM_SugarMaple_Vault"
    assert f"ARBOR V8 group=202 mesh={maple} count=8 " in s
    mixed = re.findall(r"ARBOR V8 group=(\d+) mesh=\w+ count=(\d+) poses=(\w+)",s)
    stock = re.findall(r"ARBOR V02 split=([^\r\n]+)",s)
    animals = re.findall(r"WILDS_SITE kind=([^\r\n]+)",s)
    assert len(mixed)==5 and len(stock)==4 and len(animals)==33
    floor = re.findall(r"FindFloor: BP_ThirdPersonCharacter.*?location ([^\r\n]+)",s.split("CsvExecCommand : Shot",1)[1])
    assert len(floor)>380 and "X=4771.753 Y=346.336" in floor[-1]
    basin, = re.findall(r"GENESIS_BASIN ([^\r\n]+)",s)
    rock, = re.findall(r"GENESIS_CHANNEL_ROCK ([^\r\n]+)",s)
    full, = re.findall(r"VERDANT_PILOT_PROOF [^\r\n]* full=(\w+)",s)
    return flags,(mixed,stock,animals,floor,basin,rock,full)


def read(path, defaults=False):
    flags, proof = route(path.read_text(errors="replace"),defaults)
    saved = path.parents[1]/"Tests"/("BookRoute-"+path.stem)/"Saved"
    # A profile used for a restart also has a second, shorter capture.
    expected = {int(i) for i in re.findall(r"(\d+):Shot", MENU)}
    matches = []
    for csv in (saved/"Profiling/CSV").glob("*.csv"):
        with csv.open(encoding="utf-8-sig") as stream:
            header, frames, info = capture(stream)
        shots = {i for i,r in enumerate(frames, start=1) if "CsvExecCommand : Shot" in r[0]}
        if len(frames)>1220 and {i for i in shots if i<=1220}==expected:
            matches.append((header,frames,info,shots))
    assert len(matches)==1, (path, "ambiguous or missing menu capture", len(matches))
    (header,frames,info,shots), = matches
    for i in range(17):
        shot, = (saved/"Screenshots").glob(f"*/ScreenShot{i:05}.png")
        with shot.open("rb") as src:
            assert src.read(24)[16:24]==bytes.fromhex("00000500000002d0")
    print(path.stem, flags, len(proof[3]),"floor samples")
    for a,b in ((700,820),(831,1098)):
        rows=[frames[i-1] for i in range(a,b) if a==700 or all(abs(i-j)>4 for j in shots)]
        assert len(rows)==(120 if a==700 else 168)
        for k in TIMES + GAUGES + ("TextureStreaming/RequiredPool","TextureStreaming/VisibleMips"):
            if k in header:
                j=header.index(k)
                print(a,k,summary([float(row[j]) for row in rows]))
    return flags, (proof,info)


if __name__=="__main__":
    if not __debug__ or len(sys.argv)<2:
        raise SystemExit("Use assertions and supply a control log, then optional candidate logs")
    control, evidence = read(Path(sys.argv[1]))
    assert not control
    for arg in sys.argv[2:]:
        options, actual = read(Path(arg.removeprefix("--detail=")),arg.startswith("--detail="))
        assert options and actual==evidence, arg
        print("Matched input, floor, terrain, stream, placements, wildlife and capture context", arg)
