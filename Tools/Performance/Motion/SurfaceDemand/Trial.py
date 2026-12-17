"""Print the isolated 066–068 fixed-camera bead observer. Never edit Core or launch Unreal."""
import argparse
import difflib
import hashlib
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[4]
SRC = "Source/UnwrittenLands/"
RAIN = "Rainfall.cpp"
PINS = {
    RAIN: "596d0837a8b47d0d7701c946316c6de396f18011",
    "CoastRain.h": "3ca65677f96ab5da1c9184be642215b0e6c6b404",
    "Spindrift.h": "7533d11b2f90cdcd8fd3f53c241f3e5dba87f899",
    "Horizon.h": "6fc61f4c427c773221d2ac9ef4fee9265de0419e",
}
WREN = "458ee3e5bc8341d82efaf0025694a9855e0370df"
BOOTS = "d9bae97df00a6778d268c984c30077cde1effeef"
GATE = "#if WITH_EDITOR && UE_BUILD_DEVELOPMENT && CSV_PROFILER"
TICKET = "    const int32 Tickets=Coast::WaterTickets(WaterCredit,Density,Delta,Coast->RainImpactRate);"
ROOM = "    const int32 Available=Coast::WaterSlots((RainVertices.Num()-Written)/4,Splashes.Num());"
EXPIRE = "        if (B.Age>=B.Life || I>=Available) { WaterBeads.RemoveAtSwap(I,1,EAllowShrinking::No); continue; }"
HIDE_LINE = "            if (HideWaterBeads) { B.Age+=Delta; continue; }"
ANCHOR = "    const FVector Anchor=Local.InverseTransformPosition(Eye);"
EMIT = "        CSV_CUSTOM_STAT_GLOBAL(GenesisRainRebuilds,int32(Rebuild),ECsvCustomStatOp::Accumulate);"
START = '''    static const int32 DemandArm=[]() -> int32
    {
        const TCHAR* Cmd=FCommandLine::Get();
        if (!FParse::Param(Cmd,TEXT("unattended")) || !FParse::Param(Cmd,TEXT("CreekReview")) ||
            !FParse::Param(Cmd,TEXT("RainAudit")) || !FParse::Param(Cmd,TEXT("OutletCost")) ||
            FParse::Param(Cmd,TEXT("HideWaterBeads")) || FParse::Param(Cmd,TEXT("WaterBeadAudit"))) return 0;
        FString Arm;
        if (!FParse::Value(Cmd,TEXT("-SurfaceDemand="),Arm)) return 0;
        return Arm==TEXT("zero") ? 1 : Arm==TEXT("hidden") ? 2 : Arm==TEXT("visible") ? 3 : 0;
    }();
    const int32 Demand=DemandArm && Coast->RainImpactRate==108.f && GetWorld()->GetNetMode()==NM_Standalone ? DemandArm : 0;
    const double BeadStart=Demand ? FPlatformTime::Seconds() : 0.;
    const int32 BeforeBeads=WaterBeads.Num();
    const int32 BeforeWritten=Written;
    int32 Probes=0, Births=0, Expired=0, Evicted=0, Eligible=0;'''
FINISH = '''    const float BeadMs=Demand ? float(1000.*(FPlatformTime::Seconds()-BeadStart)) : 0.f;'''
# Exit reasons are exclusive. An expired entry outside the available prefix
# contributes to Expired only. Births counts impacts, not their two fragments.
FIELDS = {
    "Arm": "Demand", "Due": "DueTickets", "Issued": "Tickets", "Probes": "Probes", "Hits": "Births",
    "Slots": "Available", "Before": "BeforeBeads", "Expired": "Expired", "Evicted": "Evicted",
    "After": "WaterBeads.Num()", "Eligible": "Eligible", "Submitted": "(Written-BeforeWritten)/4",
    "Rate": "TrialRate", "LoopMs": "BeadMs",
}


def load(root):
    result = {}
    keys = {}
    for name, pin in PINS.items():
        with (root/SRC/name).open("rb") as stream:
            raw = stream.read(131073)
        data = raw.replace(b"\r\n", b"\n")
        key = hashlib.sha1(b"blob %d\0" % len(data)+data).hexdigest()
        accepted = (pin,)+{"Horizon.h": (WREN,), "Spindrift.h": (BOOTS,)}.get(name, ())
        if len(raw) > 131072 or key not in accepted:
            raise ValueError("Review the new source before instrumenting "+name)
        keys[name] = key
        result[name] = data.decode()
    # Only 068 pairs a separate boot random stream with Wren. Refuse the
    # unreviewed combination of the new stream and pre-Wren contact fields.
    if keys["Spindrift.h"] == BOOTS and keys["Horizon.h"] != WREN:
        raise ValueError("Unreviewed combination of contact and spray headers")
    return result


def replace(text, old, new):
    if text.count(old) != 1:
        raise ValueError("Missing or ambiguous observer site")
    return text.replace(old, new)


def guarded(added, original=None):
    fallback = "" if original is None else "\n#else\n"+original
    return GATE+"\n"+added+fallback+"\n#endif"


def instrument(files):
    original = files[RAIN]
    if "GenesisSurface" in original or "-SurfaceDemand=" in original:
        raise ValueError("Use a clean 066 or 067 source")
    # Derive the requested whole count independently from the exact pinned
    # expression before consuming credit. Only the stock helper changes credit.
    line, = [v for v in files["CoastRain.h"].splitlines() if v.startswith("    const float due=")]
    expression = line.split("=", 1)[1]
    observer = """    const float TrialRate=Demand==1 ? 0.f : Coast->RainImpactRate;
    const int32 DueTickets=Demand ? [](float remainder,float density,float delta,float rate)
    {
        const float due="""+expression+"""
        return int(due);
    }(WaterCredit,Density,Delta,TrialRate) : 0;
    const int32 Tickets=Coast::WaterTickets(WaterCredit,Density,Delta,TrialRate);"""
    text = replace(original, ROOM, guarded(START)+"\n"+ROOM)
    text = replace(text, TICKET, guarded(observer, TICKET))
    for marker, statement in (
        ("        const auto Water=Coast->WaterAt(Hit,Now);", "        if (Demand) ++Probes;"),
        ("        const float Azimuth=Range(0.f,6.2832f);", "        if (Demand) ++Births;"),
        (HIDE_LINE, "            if (Demand) ++Eligible;"),
    ):
        text = replace(text, marker, guarded(statement)+"\n"+marker)
    text = replace(text, EXPIRE, guarded("""        if (Demand)
        {
            if (B.Age>=B.Life) ++Expired;
            else if (I>=Available) ++Evicted;
        }""")+"\n"+EXPIRE)
    # The stock diagnostic is independent. Count after near-plane rejection.
    # A hidden fragment must age once even without a Quad.
    text = replace(text, HIDE_LINE, guarded("            if (Demand==2) { B.Age+=Delta; continue; }")+"\n"+HIDE_LINE)
    text = replace(text, ANCHOR, guarded(FINISH)+"\n"+ANCHOR)
    fields = "\n".join(f"            CSV_CUSTOM_STAT_GLOBAL(GenesisSurface{k},{v},ECsvCustomStatOp::Set);"
                       for k, v in FIELDS.items())
    return replace(text, EMIT, EMIT+"\n"+guarded("        if (Demand)\n        {\n"+fields+"\n        }"))


def proposal(root):
    files = load(root)
    path = SRC+RAIN
    return "".join(difflib.unified_diff(files[RAIN].splitlines(True), instrument(files).splitlines(True),
                                        "a/"+path, "b/"+path))


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--root", default=ROOT, type=Path)
    sys.stdout.buffer.write(proposal(cli.parse_args().root).encode("utf-8"))
