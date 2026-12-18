"""Print the complete editor-game P16 trial instead of GameReadoutPatch.

Use the same Wayfinder meter profile and add -WorldPerceptionCost.
Keep the O00 engine collector and original chart running in every arm.
"""
from difflib import unified_diff
from hashlib import sha1
import sys

from . import GameReadoutPatch as G

HUD, REVIEW = G.UI+"WayfinderHUD.h", G.UI+"WayfinderReview.cpp"
CHART = G.SRC+"Performance/Experience/ChartWindow.h"
PINS = {HUD: "7a9f59925a298bbad976b5946dcb967b7f3b24ff",
        CHART: "ab57bd7f45b506db9157dacab471bf1da9008f91"}

SAMPLE = """#if UE_BUILD_DEVELOPMENT
    if (LensChart.Enabled)
    {
        const int32 Arm=Conditions[ReviewIndex];
        const int32 Index=ReviewTimes.Num();
        const double Stamp=FPlatformTime::Seconds();
        const double Elapsed=LensChart.Step(GFrameCounter,Index,true,Stamp);
        LensScan.Step(GFrameCounter,Index,Arm!=0,Stamp);
        LensText.Step(GFrameCounter,Index,Arm==2,Stamp);
        ReviewTimes.Add(Elapsed);
        if (ReviewTimes.Num()==225)
        {
            const int32 Errors=LensChart.Faults+LensScan.Faults+LensText.Faults;
            UE_LOG(LogTemp,Display,TEXT("WAYFINDER perception=%d arm=%d first=%llu last=%llu checked=%d graph=%d scans=%d labels=%d faults=%d wall_us=%llu"),
                ReviewIndex,Arm,LensChart.First,LensChart.Last,LensChart.Checked,LensChart.Submitted,
                LensScan.Submitted,LensText.Submitted,Errors,LensChart.Micros());
            if (Errors || !LensChart.Micros())
            {
                UE_LOG(LogTemp,Error,TEXT("WAYFINDER FAIL perception sampling"));
                FPlatformMisc::RequestExit(false);
                return false;
            }
        }
    }
    else
#endif
    ReviewTimes.Add(Dt*1000.);"""


def once(source, a, b):
    if source.count(a) != 1:
        raise ValueError("Changed review, panel or timing source")
    return source.replace(a, b)


def transform(path, source):
    if path == HUD:
        # Keep generated-body line numbers intact for an isolated syntax check.
        source = once(source, '#pragma once\n\n#include "../Horizon.h"',
                      '#pragma once\n#include "../Performance/Experience/ChartWindow.h"\n#include "../Horizon.h"')
        return once(source, "    bool ProfileStep(float Dt);", """    bool ProfileStep(float Dt);
#if UE_BUILD_DEVELOPMENT
    Unwritten::Experience::FChartWindow LensChart, LensScan, LensText;
#endif""")
    if path == REVIEW:
        start = '    if (FParse::Param(FCommandLine::Get(), TEXT("WayfinderProfile")))'
        source = once(source, start, '''#if UE_BUILD_DEVELOPMENT
    LensChart.Enabled=FParse::Param(FCommandLine::Get(),TEXT("WorldPerceptionCost")) &&
        FParse::Param(FCommandLine::Get(),TEXT("WayfinderMeterCost"));
#endif
'''+start)
        return once(source, "    ReviewTimes.Add(Dt*1000.);", SAMPLE)
    if path != G.PAGE:
        raise ValueError("Unexpected patch target")
    source = G.generate(source)
    source = once(source, "    if (!Condition) return true;", '''#if UE_BUILD_DEVELOPMENT
    const bool LensTrial=FParse::Param(FCommandLine::Get(),TEXT("WorldPerceptionCost")) &&
        FParse::Param(FCommandLine::Get(),TEXT("WayfinderMeterCost"));
    if (!Condition && !LensTrial) return true;
#else
    if (!Condition) return true;
#endif''')
    anchor = "    Performance->Chart = Condition==2;"
    source = once(source, anchor, anchor+'''
#if UE_BUILD_DEVELOPMENT
    if (LensTrial)
    {
        Performance->Chart=true;
        Performance->LensMode=WFLens::EReadout(Condition);
        Performance->Meter.Start(Performance->LensMode);
    }
#endif''')
    for anchor, stamp in (
        ("                CleanView || CaptureFrame==GFrameCounter || GuideOpen || IsFieldMenuOpen());",
         "        if (LensChart.Enabled && Reading.Sample.Complete) LensScan.Stamp(GFrameCounter);"),
        ("    DrawLine(X+14*Scale,Y+57*Scale,X+270*Scale,Y+57*Scale,Brass,Scale);",
         "    if (LensChart.Enabled) LensChart.Stamp(GFrameCounter);"),
        ("            State.Meter.Drawn(GFrameCounter,Data.Reference->ViewKey,(FPlatformTime::Seconds()-BeginText)*1.e6);",
         "            if (LensChart.Enabled) LensText.Stamp(GFrameCounter);")):
        source = once(source, anchor, anchor+"\n#if WITH_EDITOR && UE_BUILD_DEVELOPMENT\n"+stamp+"\n#endif")
    return source


def patch(root=G.ROOT):
    pins, _ = G.verified(root)  # check camera suppression and UI as one coherent revision
    changes = []
    for name in (CHART, HUD, REVIEW, G.PAGE):
        with (root/name).open("rb") as stream:
            raw = stream.read(131073).replace(b"\r\n", b"\n")
        if len(raw) > 131072 or sha1(b"blob %d\0" % len(raw)+raw).hexdigest() != (pins | PINS)[name]:
            raise ValueError("Check the reviewed Wayfinder and O07 inputs")
        if name != CHART:
            source = raw.decode("utf8")
            target = transform(name, source)
            changes.extend(unified_diff(source.splitlines(True), target.splitlines(True), "a/"+name, "b/"+name))
    return "".join(changes)


if __name__ == "__main__":
    sys.stdout.buffer.write(patch().encode("utf8"))
