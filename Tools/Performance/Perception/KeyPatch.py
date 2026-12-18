"""Print the complete optional key census trial, including the O00/O11 base."""
import difflib
from hashlib import sha1

from . import ObserverPatch as base
from .MeadowReplay import FLOW_HORIZON, verify_sources
from Tools.Performance.Meadow.MeadowPatch import once

ISLAND = "Source/UnwrittenLands/Horizon.h"
OBSERVER = "Source/UnwrittenLands/Performance/Perception/MeadowObserver.h"
PINS = {ISLAND: ("5003ceceef6bea260e4eff75a7d3159ee1e06d1d", "de942c9c8048549ce4263051c6f8ebed07078bc6",
                 "35ddf5bb751e6ddbc63b58c88097a9d7e53bbc25", "64f633c4236211945d0ec58973bfaf50ff849e83",
                 "c403fa401b9993d7067743d7b9f86f8b10fad569", "f0384aeb78063453a8b8045da8aa872775be1b2a",
                 "28d0547a0f757ce2ebd88faf77b8497212f13f2d", "4a60acf77aae19290319fc0a4e6e9aae871701c0",
                 FLOW_HORIZON),
        OBSERVER: ("46a77087dc31c19e16ab87bed6806bedbc40b66f", "89bd065429fe7c4ca55f65b48d0081d92b8e5e7b",
                   "0174da45705d0e4d7192b8a1feb28829095290f9")}


def generate(path, source):
    raw = source.encode("utf8")
    if sha1(b"blob %d\0" % len(raw)+raw).hexdigest() not in PINS[path]:
        raise ValueError("Review changed key observer input")
    if path == ISLAND:
        line = "    bool AddMissingGroveCollision();\n#endif\n\n"
        # Use the existing public editor block and its trailing blank line.
        # Keep downstream GENERATED_BODY line numbers stable during /Zs checks.
        return once(source, line, """    bool AddMissingGroveCollision();
    const auto& AuditMeadowKeys() const { return MeadowTiles; }
#endif
""")
    source = once(source, '#include "MeadowTrace.h"', '''#include "MeadowTrace.h"
#include "KeyAudit.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"''')
    source = once(source, "    FMeadowTrace Trace;", """    FMeadowTrace Trace;
    TUniquePtr<FKeyAudit> Audit;""")
    source = once(source, ": FirstFrame(Start) {}", ''': FirstFrame(Start)
    {
        if (FParse::Param(FCommandLine::Get(),TEXT("PerceptionKeys")))
            Audit=MakeUnique<FKeyAudit>();
    }''')
    source = once(source, "        Trace.Append(Row);", """        if (Audit && !Audit->Observe(*Land,Row)) return Trace.Reject();
        Trace.Append(Row);""")
    guard = "        if (!Out) return false;"
    if "GENESIS_OBSERVER_WORLD" in source:
        marker = '        UE_LOG(LogTemp,Display,TEXT("GENESIS_PERCEPTION'
        return once(source, marker, '        if (Audit && !Audit->Emit(Label,FirstFrame,Raw,*Out)) '
                    'return false;\n'+marker)
    return once(source, guard, "        if (!Out || (Audit && !Audit->Emit(Label,FirstFrame,Raw,*Out))) return false;")


def patch(root=base.ViewTrial.ROOT):
    verify_sources(root)
    chunks = [base.patch(root)]
    for path in PINS:
        source = (root/path).read_text(encoding="utf8")
        result = generate(path, source)
        chunks.extend(difflib.unified_diff(source.splitlines(True), result.splitlines(True),
                                           "a/"+path, "b/"+path))
    return "".join(chunks)


if __name__ == "__main__":
    print(patch(), end="")
