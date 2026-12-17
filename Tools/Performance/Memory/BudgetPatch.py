"""Print a review diff against 045. No workspace writes, asset loads or running editor."""
import argparse
import difflib
import hashlib
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[3]
MODULE = "Source/UnwrittenLands/UnwrittenLands.cpp"
RULES = "Source/UnwrittenLands/UnwrittenLands.Build.cs"
SESSION = "Source/UnwrittenLands/Performance/Observatory/EngineSession.h"
REVIEWED = {MODULE: "d199238ea844dfd00b07b211595415afaa235ef3",
            RULES: "6c06653803176d97bc300873f44395ebaec48543",
            SESSION: "e521260552f2a05d17a2b91611450194f964975e"}

INCLUDES = '''#if defined(UNWRITTEN_BUDGET_PROBE) && UNWRITTEN_BUDGET_PROBE
#include "Performance/Memory/BudgetAccess.h"
#include "Performance/Memory/EngineBudget.h"
#endif
'''
STATE = '''#if defined(UNWRITTEN_BUDGET_PROBE) && UNWRITTEN_BUDGET_PROBE
    TUniquePtr<Unwritten::Memory::FEngineBudget> GpuBudget;
    FDelegateHandle BudgetEndFrame;
    uint64 ActiveCaptureId() const { return Capture ? Capture->BudgetCaptureId() : 0; }
    void TickBudget() { GpuBudget->Tick(ActiveCaptureId()); }
public:
    TOptional<Unwritten::Memory::FObservation> ReadBudget() const
    {
        if (GpuBudget) return GpuBudget->Current(ActiveCaptureId());
        return {};
    }
private:
#endif
'''
START = '''#if defined(UNWRITTEN_BUDGET_PROBE) && UNWRITTEN_BUDGET_PROBE
        if (FParse::Param(FCommandLine::Get(), TEXT("BudgetProbe")))
        {
            auto Candidate=MakeUnique<Unwritten::Memory::FEngineBudget>();
            if (Candidate->Configure())
            {
                GpuBudget=MoveTemp(Candidate);
                BudgetEndFrame=FCoreDelegates::OnEndFrame.AddRaw(this,&FUnwrittenReviewModule::TickBudget);
            }
        }
#endif
'''
STOP = '''#if defined(UNWRITTEN_BUDGET_PROBE) && UNWRITTEN_BUDGET_PROBE
        if (GpuBudget)
        {
            FCoreDelegates::OnEndFrame.Remove(BudgetEndFrame);
            BudgetEndFrame.Reset();
            GpuBudget->Shutdown();
            GpuBudget.Reset();
        }
#endif
'''
ACCESS = '''#if defined(UNWRITTEN_BUDGET_PROBE) && UNWRITTEN_BUDGET_PROBE
TOptional<Unwritten::Memory::FObservation> Unwritten::Memory::CurrentBudget()
{
    check(IsInGameThread());
    auto* Module=FModuleManager::GetModulePtr<FUnwrittenReviewModule>(TEXT("UnwrittenLands"));
    if (Module) return Module->ReadBudget();
    return {};
}
#endif
'''
DEPENDENCIES = '''        bool IncludeBudget = Target.Platform == UnrealTargetPlatform.Win64 &&
                             Target.Configuration == UnrealTargetConfiguration.Development;
        PublicDefinitions.Add("UNWRITTEN_BUDGET_PROBE=" + (IncludeBudget ? "1" : "0"));
        if (IncludeBudget)
        {
            PrivateDependencyModuleNames.AddRange(new[] { "RHI", "RenderCore", "D3D12RHI" });
            AddEngineThirdPartyPrivateStaticDependencies(Target, "DX12");
        }
'''
EPOCH = '''#if defined(UNWRITTEN_BUDGET_PROBE) && UNWRITTEN_BUDGET_PROBE
    uint64 BudgetCaptureId() const
    {
        check(IsInGameThread());
        return Window.Active() && Window.At(0) ? BudgetEpoch : 0;
    }
#endif

'''


def changed(path, text):
    raw = text.encode()
    if REVIEWED.get(path) != hashlib.sha1(b"blob %d\0" % len(raw) + raw).hexdigest():
        raise ValueError("Review the updated source and capture lifecycle")

    def insert(token, code, after=False):
        nonlocal text
        if text.count(token) != 1:
            raise ValueError("Ambiguous budget hook")
        text = text.replace(token, token+code if after else code+token)

    if path == MODULE:
        insert('#include "HAL/FileManager.h"\n', INCLUDES, True)
        insert("    bool Review=false;\n", STATE)
        insert("    void ReleaseCapture()\n    {\n", STOP, True)
        insert("        PreExit=FCoreDelegates::OnPreExit.AddRaw(this,&FUnwrittenReviewModule::ReleaseCapture);\n",
               START, True)
        insert("IMPLEMENT_PRIMARY_GAME_MODULE(FUnwrittenReviewModule,", ACCESS)
    elif path == RULES:
        insert("        PublicDependencyModuleNames.AddRange(new[] {\n", DEPENDENCIES)
    else:
        insert("        LastSeconds.Reset();\n", "#if defined(UNWRITTEN_BUDGET_PROBE) && UNWRITTEN_BUDGET_PROBE\n"
               "        ++BudgetEpoch;\n#endif\n")
        insert("    void Stop()\n", EPOCH)
        insert("    FDelegateHandle Handle;\n", "#if defined(UNWRITTEN_BUDGET_PROBE) && UNWRITTEN_BUDGET_PROBE\n"
               "    uint64 BudgetEpoch{};\n#endif\n")
    return text


def generate(root=ROOT):
    for name in REVIEWED:
        source = (root / name).read_text(encoding="utf8")
        yield name, source, changed(name, source)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--root", type=Path, default=ROOT)
    args = parser.parse_args()
    try:
        diff = "".join("".join(difflib.unified_diff(a.splitlines(True), b.splitlines(True),
                                                     "a/"+name, "b/"+name))
                       for name, a, b in generate(args.root))
        sys.stdout.buffer.write(diff.encode())
    except (ValueError, OSError):
        parser.error("Expected reviewed 045 module and session files")
