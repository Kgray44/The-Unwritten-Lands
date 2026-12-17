"""Print an editor-only Wayfinder meter proposal against three reviewed files."""
import difflib
import hashlib
import sys
from pathlib import Path


ROOT = Path(__file__).resolve().parents[4]
UI = "Source/UnwrittenLands/UI/"
HUD, DRAW, REVIEW = "WayfinderHUD.h", "WayfinderPerformance.cpp", "WayfinderReview.cpp"
PINS = {
    HUD: "2269c69939776b9eb9f9a497364a39000324743cb1ab8daf67538aa4aa89633e",
    DRAW: "783d26fb5041945c1fcc36839d3929e326da81370ce16211554cd7bb141ad3da",
    REVIEW: "c4a50df5307a252293bf1a42aa65e50c244203195276fd191d1b6950c60e12eb",
}
FINAL = "    DrawLine(X+14*Scale,Y+57*Scale,X+270*Scale,Y+57*Scale,Brass,Scale);"
START = '    if (FParse::Param(FCommandLine::Get(), TEXT("WayfinderProfile")))'
SAMPLE = """    if (MeterAudit.Enabled)
    {
        ReviewTimes.Add(MeterAudit.Step(GFrameCounter, ReviewTimes.Num(),
            Conditions[ReviewIndex] == 2, FPlatformTime::Seconds()));
        if (ReviewTimes.Num() == 225)
        {
            UE_LOG(LogTemp, Display, TEXT("GENESIS_METER window=%d condition=%d first=%llu last=%llu checked=%d submitted=%d faults=%d wall_us=%llu"),
                ReviewIndex, Conditions[ReviewIndex], MeterAudit.First, MeterAudit.Last,
                MeterAudit.Checked, MeterAudit.Submitted, MeterAudit.Faults, MeterAudit.Micros());
            if (MeterAudit.Faults || !MeterAudit.Micros())
            {
                UE_LOG(LogTemp, Error, TEXT("WAYFINDER FAIL chart sampling"));
                FPlatformMisc::RequestExit(false);
                return false;
            }
        }
    }
    else ReviewTimes.Add(Dt*1000.);"""
EDITS = {
    HUD: (('#include "WayfinderHUD.generated.h"', '''#if WITH_EDITOR
#include "../Performance/Experience/ChartWindow.h"
#endif
#include "WayfinderHUD.generated.h"'''),
          ("    bool ProfileStep(float Dt);", """    bool ProfileStep(float Dt);
    Unwritten::Experience::FChartWindow MeterAudit;""")),
    DRAW: ((FINAL, FINAL+"""
#if WITH_EDITOR
    if (MeterAudit.Enabled) MeterAudit.Stamp(GFrameCounter);
#endif"""),),
    REVIEW: ((START, START+"""
    {
        MeterAudit.Enabled = FParse::Param(FCommandLine::Get(), TEXT("WayfinderMeterCost")) &&
            FParse::Param(FCommandLine::Get(), TEXT("WayfinderMeterAudit"));"""),
             ("    else\n        FTSTicker::GetCoreTicker().AddTicker", "    }\n    else\n        FTSTicker::GetCoreTicker().AddTicker"),
             ("    ReviewTimes.Add(Dt*1000.);", SAMPLE)),
}


def transform(name, source):
    if hashlib.sha256(source.encode()).hexdigest() != PINS[name]:
        raise ValueError("Recheck Wayfinder drawing, tick order and review controls")
    for needle, replacement in EDITS[name]:
        if source.count(needle) != 1:
            raise ValueError("Ambiguous insertion point")
        source = source.replace(needle, replacement)
    return source


def proposal():
    result = []
    for name in PINS:
        raw = (ROOT/UI/name).read_bytes()
        ending = "\r\n" if b"\r\n" in raw else "\n"
        text = raw.decode("utf-8").replace("\r\n", "\n")
        if text.replace("\n", ending).encode() != raw:
            raise ValueError("Mixed source line endings")
        changed = transform(name, text)
        for line in difflib.unified_diff(text.splitlines(True), changed.splitlines(True),
                                         "a/"+UI+name, "b/"+UI+name):
            result.append(line if line.startswith(("--- ", "+++ ", "@@ ")) else line.replace("\n", ending))
    return "".join(result)


if __name__ == "__main__":
    sys.stdout.buffer.write(proposal().encode("utf-8"))
