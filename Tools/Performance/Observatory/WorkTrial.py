"""Print a two-source Development Editor trial for quiet, settled paired PIE."""
import difflib
from hashlib import sha1

from . import ViewTrial
from Tools.Performance.Meadow.MeadowPatch import once

MODULE = ViewTrial.MODULE
WARDROBE = "Source/UnwrittenLands/Character/ExplorerWardrobe.cpp"
PINS = {MODULE: "d199238ea844dfd00b07b211595415afaa235ef3",
        WARDROBE: "c4ba4ae02f11f157e0e7034edf14d5daff8b9646"}


def generate(name, source):
    raw = source.encode("utf8")
    if sha1(b"blob %d\0" % len(raw)+raw).hexdigest() != PINS[name]:
        raise ValueError("Review changed work observer inputs")
    if name == MODULE:
        for line, extra in (
            ('#include "ObservatoryAccess.h"', '#include "Performance/Observatory/WorkCapture.h"'),
            ('    FTSTicker::FDelegateHandle PlayerCheck;', '    Unwritten::Observatory::FWorkCapture WorkAudit;'),
            ('    void ReleaseCapture()\n    {', '        WorkAudit.Unregister();'),
            ('        FDefaultGameModuleImpl::StartupModule();', '        WorkAudit.Register();'),
        ):
            source = once(source, line, line+"\n"+extra)
        return source
    line = '#include "ExplorerDrape.h"'
    source = once(source, line, line+'\n#include "../Performance/Observatory/WorkSample.h"')
    move = '    ClothSteps+=M.Move(*Body.Get(),*Cloak,Delta,!(bLocal && bHidden));'
    return once(source, move, '''#if WITH_EDITOR && UE_BUILD_DEVELOPMENT && PLATFORM_WINDOWS
    check(IsInGameThread());
    const bool bSubmitCloth=!(bLocal && bHidden);
    const int32 MovedSteps=M.Move(*Body.Get(),*Cloak,Delta,bSubmitCloth);
    ClothSteps+=MovedSteps;
    Unwritten::Observatory::FClothWindow::Add(MovedSteps,bSubmitCloth);
#else
'''+move+'''
#endif''')


def patch(root=ViewTrial.ROOT):
    chunks = []
    for name in PINS:
        source = (root/name).read_text(encoding="utf8")
        result = generate(name, source)
        chunks.extend(difflib.unified_diff(source.splitlines(True), result.splitlines(True),
                                           "a/"+name, "b/"+name))
    return "".join(chunks)


if __name__ == "__main__":
    print(patch(), end="")
