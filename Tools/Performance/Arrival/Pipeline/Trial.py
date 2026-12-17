"""Print an optional Core 049 Win64 Development game integration, without applying it."""
import argparse
from difflib import unified_diff
from hashlib import sha256
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[4]
SOURCE = Path("Source/UnwrittenLands")
MOD = SOURCE / "UnwrittenLands.cpp"
RULES = SOURCE / "UnwrittenLands.Build.cs"
HEADER = SOURCE / "Performance/Arrival/Pipeline/Sampler.h"
PINS = {MOD: "6b1017cd0ee1afc1ba0b80ffbdcbe1523e410fb3799daa7dede5bbdfe7c8f566",
        RULES: "1f44a61a2f5f4a3148f8a06797b83bb4b5ef347db346258bc361a4b7666df2d7"}
GUARD = "#if defined(UNWRITTEN_PIPELINE_AUDIT) && UNWRITTEN_PIPELINE_AUDIT"


def read(path):
    if path.stat().st_size > 32768:
        raise ValueError("Source size")
    return path.read_text(encoding="utf-8")


def changes(root):
    before = {file: read(root / file) for file in PINS}
    if any(sha256(before[file].encode()).hexdigest() != pin for file, pin in PINS.items()):
        raise ValueError("Unreviewed module or build rules")
    after = before.copy()
    header = read(ROOT / HEADER)
    if (root / HEADER).exists():
        if read(root / HEADER) != header:
            raise ValueError("Different sampler already present")
    else:
        before[HEADER] = ""
        after[HEADER] = header

    def insert(file, marker, addition):
        if after[file].count(marker) != 1:
            raise ValueError("Ambiguous insertion")
        after[file] = after[file].replace(marker, addition+"\n"+marker)

    insert(RULES, "        PublicDependencyModuleNames", """        if (Target.Platform == UnrealTargetPlatform.Win64 && Target.Type == TargetType.Game
            && Target.Configuration == UnrealTargetConfiguration.Development)
        {
            PrivateDependencyModuleNames.Add("RHI");
            PrivateDefinitions.Add("UNWRITTEN_PIPELINE_AUDIT=1");
        }""")
    insert(MOD, '#include "HAL/FileManager.h"', GUARD+"""
#include "Performance/Arrival/Pipeline/Sampler.h"
#endif""")
    insert(MOD, "    FDelegateHandle PreExit;", GUARD+"""
    TUniquePtr<Unwritten::Arrival::FPipelineSampler> Pipeline;
#endif""")
    insert(MOD, "        PreExit=FCoreDelegates", GUARD+"""
        if (Unwritten::Arrival::FPipelineSampler::Requested())
            Pipeline=MakeUnique<Unwritten::Arrival::FPipelineSampler>();
#endif""")
    insert(MOD, "        FTSTicker::RemoveTicker", GUARD+"""
        Pipeline.Reset();
#endif""")
    return before, after


def generate(root):
    before, after = changes(root)
    result = []
    for file in before:
        path = file.as_posix()
        result.extend(unified_diff(before[file].splitlines(True), after[file].splitlines(True),
                                   "a/"+path if before[file] else "/dev/null", "b/"+path))
    return "".join(result)


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("root", type=Path)
    try:
        sys.stdout.buffer.write(generate(cli.parse_args().root).encode())
    except (ValueError, OSError):
        cli.error("Review the module, rules and existing sampler before adapting the integration.")
