"""Print a standalone PIE admission experiment for Core on the 092 inputs.

No production writes. Keep the generated TurnSurvey and TurnReceipt together
on an isolated trial revision. Old receipts need their original survey source.
"""
import difflib
from pathlib import Path
import sys
from ..Meadow.Chance.Trial import checked
from .TurnResidency import BED, BED_WORK, GROUND

ROOT = Path(__file__).resolve().parents[3]
SRC = "Source/UnwrittenLands/"
PER = SRC+"Performance/Perception/"
TOOLS = "Tools/Performance/Perception/"
PINS = {
    SRC+"Meadow.cpp":BED[0], PER+"MeadowResidency.h":BED[1],
    PER+"TurnWork.h":BED_WORK[0], PER+"TurnWorkUE.h":BED_WORK[1],
    PER+"MeadowEdge.h":"9e3e5547689dc59ffd6313e7f99f5a11a3699c2f",
    SRC+"Island.cpp":"fc2e79f14cbe90ddab78860a3c391dc46c8d35b2",
    SRC+"Horizon.h":"8c898e4f1ba0b46d90bf4740b7eaaa9cb801f509",
    **{SRC+k:v for k,v in GROUND.items()},
    TOOLS+"TurnSurvey.py":"5d86f2b7ee366ee4b07de1e5f27612328e5ebf0f",
    TOOLS+"TurnReceipt.py":"74412659b8acae05d5238de96cf52a0a22cb1513",
    TOOLS+"TurnWork.py":"800e7022d4a458c01ff645ded2c54a69d89ac7b0",
    TOOLS+"TurnDemand.py":"d81a452e4ede65e5837b5ae302a450c3f98525d0",
    TOOLS+"TurnEdge.py":"3f774a6f2e41c907d5ce6edeecf4e6c087236bcf",
}

GATE = '''    if (MeadowSettled && FVector::DistSquared(Eye,LastMeadowEye)<10000. &&
        FVector::DistSquared(Look,LastMeadowLook)<.008)'''
PROBE = '''    bool Skip=MeadowSettled && FVector::DistSquared(Eye,LastMeadowEye)<10000. &&
        FVector::DistSquared(Look,LastMeadowLook)<.008;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    using Unwritten::Perception::FMeadowEdge;
    static const bool TryEdge=[]()
    {
        const TCHAR* Args=FCommandLine::Get();
        return FParse::Param(Args,TEXT("TurnEdge")) && FParse::Param(Args,TEXT("TurnDemand")) &&
            !FParse::Param(Args,TEXT("TurnProof")) && !FParse::Param(Args,TEXT("MeadowStock")) &&
            !FParse::Param(Args,TEXT("MeadowReuse"));
    }();
    FMeadowEdge* Edge=nullptr;
    if (Work && TryEdge && MeadowRange==48.f)
    {
        // Same one-world lifetime as the standalone work observer.
        // Rebuild invalidates MeadowSettled. A different actor forces a scan.
        static TWeakObjectPtr<AIsland> Observed;
        static FMeadowEdge Trial;
        if (Observed.Get()!=this) { Observed=this; Skip=false; }
        Edge=&Trial;
        if (Skip && Edge->Wake(4800.,[&](int32 X,int32 Y)
        {
            const FVector D=TileCenter(FIntPoint(X,Y))-Eye;
            const double Distance=D.Size();
            return Distance<=5700. && (Distance<=2750. || (D|Look)>=-.15*Distance);
        })) Skip=false;
    }
#endif
    if (Skip)'''
REJECT = '''        if (Distance>Range+900. || (Distance>2750. && Ahead<-.15*Distance)) continue;'''


def change(text,*pairs):
    for old,new in pairs:
        if text.count(old)!=1:
            raise ValueError("Review edge trial anchors")
        text = text.replace(old,new)
    return text


def meadow(text):
    header = '#include "Performance/Perception/TurnWorkUE.h"'
    pending = "    TArray<FCandidate,TInlineAllocator<160>> Pending;"
    return change(text,
        (header,header+'\n#include "Performance/Perception/MeadowEdge.h"'),
        (GATE,PROBE),
        (pending,pending+'''
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    if (Edge) Edge->Begin(Range);
#endif'''),
        (REJECT,REJECT.removesuffix(" continue;")+'''
        {
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
            if (Edge) Edge->Reject(Key.X,Key.Y,Distance,Ahead);
#endif
            continue;
        }'''))


def survey(text):
    # Keep the public settings tuple unchanged except for explicit requests
    # from the lease guard, the callback and this trial's receipt verifier.
    return change(text,
        ('"-meadowreuse"}\nFLAGS', '"-meadowreuse", "-turnedge"}\nFLAGS'),
        ("def settings(command, script=None):","def settings(command, script=None, *, trial=False):"),
        ('    return ((5 if "-turnlegacy5"', '''    edge = "-turnedge" in seen
    require(not edge or ("-turndemand" in seen and not switches), "edge-controls")
    normal = ((5 if "-turnlegacy5"'''),
        ('"-turndemand" in seen)\n\n\ndef profile',
         '"-turndemand" in seen)\n    return (*normal,edge) if trial else normal\n\n\ndef profile'),
        ("        profile(command)\n        lease_token",'''        if settings(command,trial=True)[-1] and record["owner"]!="core":
            return False
        lease_token'''),
        ("work, proof, demand = settings(command, __file__)",
         "work, proof, demand, edge = settings(command, __file__,trial=True)"),
        ('                    start["demand"] = True','''                    start["demand"] = True
                if edge:
                    start["edge"] = True'''))


def receipt(text):
    return change(text,
        ('    require(T.settings(lines[command].split("LogInit: Command Line: ", 1)[1]) == (version, lens, track, work, proof, demand))',
         '''    options = T.settings(lines[command].split("LogInit: Command Line: ", 1)[1],trial=True)
    edge = options[-1]
    require(options[:-1] == (version, lens, track, work, proof, demand) and (not edge or core))'''),
        ('    require(bool(native) == work)', '''    require(bool(native) == work)
    require(events[0][1].get("edge") is True if edge else "edge" not in events[0][1])'''),
        ('    start, *legs, result, release = events', '''    start, *legs, result, release = events
    edge = start.pop("edge",False)'''),
        ('release["ticks"], proof, demand, gaps)','release["ticks"], proof, demand, gaps, edge=edge)'))


def patch(root=ROOT):
    inputs = {name:checked(root/name,pin) for name,pin in PINS.items()}
    result = []
    for name,generate in ((SRC+"Meadow.cpp",meadow),(TOOLS+"TurnSurvey.py",survey),
                          (TOOLS+"TurnReceipt.py",receipt)):
        before = inputs[name]
        after = generate(before)
        result.extend(difflib.unified_diff(before.splitlines(True),after.splitlines(True),
                                           "a/"+name,"b/"+name))
    return "".join(result)


if __name__ == "__main__":
    sys.stdout.buffer.write(patch().encode("utf8"))
