"""Review-only 034 integration. Print a patch or isolated session for syntax checks."""
import argparse
import difflib
from pathlib import Path
import sys


def once(text, old, new):
    if text.count(old) != 1:
        raise ValueError("Unexpected Core source. Review the integration points.")
    return text.replace(old, new)


def session(text):
    text = once(text, '#include "FrameWindow.h"', '''#include "FrameWindow.h"
#include "UnitObserver.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"''')
    text = once(text, "        NextMemorySeconds = 0;", '''        NextMemorySeconds = 0;
        bUnits = FParse::Param(FCommandLine::Get(), TEXT("ObservatoryUnits"));''')
    text = once(text, "        Window.Stop();", '''        Units.Detach();
        Window.Stop();''')
    text = once(text, "            Frame.Markers = Markers;", '''            Frame.Markers = Markers;
            if (bUnits) Units.Collect(Frame);''')
    return once(text, "    FFrameWindow Window;", '''    FFrameWindow Window;
    FUnitObserver Units;
    bool bUnits = false;''')


def build(text):
    return once(text, 'new[] { "Slate", "SlateCore" }', 'new[] { "Slate", "SlateCore", "RHI" }')


def review(text):
    after = "                   int32(Result.Count),Result.MeanMs);"
    return once(text, after, after + '''
            if (FParse::Param(FCommandLine::Get(),TEXT("ObservatoryUnits")))
                UE_LOG(LogTemp,Display,TEXT("GENESIS_UNITS samples game=%d render=%d rhi=%d gpu=%d"),
                       int32(Result.Game.Samples),int32(Result.Render.Samples),
                       int32(Result.Rhi.Samples),int32(Result.Gpu.Samples));''')


def generate(root, probe=False):
    changes = []
    for relative, edit in (("Performance/Observatory/EngineSession.h", session),
                           ("UnwrittenLands.Build.cs", build), ("UnwrittenLands.cpp", review)):
        file = "Source/UnwrittenLands/" + relative
        old = (root / file).read_text(encoding="utf-8")
        new = edit(old)
        if probe and edit is session:
            return new
        changes.extend(difflib.unified_diff(old.splitlines(True), new.splitlines(True),
                                             "a/" + file, "b/" + file))
    return "".join(changes)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--probe", action="store_true")
    args = parser.parse_args()
    sys.stdout.buffer.write(generate(Path(__file__).resolve().parents[3], args.probe).encode("utf-8"))
