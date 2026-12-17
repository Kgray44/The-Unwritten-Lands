"""Print the two reviewed Core integration edits. No editor launch or file writes."""
import difflib
from hashlib import sha1
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
MODULE = "Source/UnwrittenLands/UnwrittenLands.cpp"
RULES = "Source/UnwrittenLands/UnwrittenLands.Build.cs"
BLOBS = {MODULE: "d199238ea844dfd00b07b211595415afaa235ef3",
         RULES: "6c06653803176d97bc300873f44395ebaec48543"}


def generate(name, source):
    raw = source.encode("utf8")
    if sha1(b"blob %d\0" % len(raw)+raw).hexdigest() != BLOBS[name]:
        raise ValueError("Review the changed Core module before testing views")
    if name == RULES:
        base = '        PrivateDependencyModuleNames.AddRange(new[] { "Slate", "SlateCore" });'
        return source.replace(base, base+'''
        if (target.Type == TargetType.Editor && target.Configuration == UnrealTargetConfiguration.Development)
            PrivateDependencyModuleNames.AddRange(new[] { "Renderer", "RenderCore", "RHI" });''')
    result = source
    for key, addition in (
        ('#include "ObservatoryAccess.h"', '#include "Performance/Observatory/ViewCapture.h"'),
        ('    FTSTicker::FDelegateHandle PlayerCheck;', '    Unwritten::Observatory::FViewCapture ViewAudit;'),
        ('    void ReleaseCapture()\n    {', '        ViewAudit.Unregister();'),
        ('        FDefaultGameModuleImpl::StartupModule();', '        ViewAudit.Register();'),
    ):
        if result.count(key) != 1:
            raise ValueError("Review the view integration point")
        result = result.replace(key, key+"\n"+addition)
    return result


def patch(root):
    for name in (MODULE, RULES):
        source = (root/name).read_text(encoding="utf8")
        yield from difflib.unified_diff(source.splitlines(True), generate(name, source).splitlines(True),
                                        "a/"+name, "b/"+name)


if __name__ == "__main__":
    print("".join(patch(ROOT)), end="")
