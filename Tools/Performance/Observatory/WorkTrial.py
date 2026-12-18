"""Print a two-source Development Editor trial for quiet, settled paired PIE."""
import difflib
from hashlib import sha1

from . import ViewTrial
from Tools.Performance.Meadow.MeadowPatch import once

MODULE = ViewTrial.MODULE
WARDROBE = "Source/UnwrittenLands/Character/ExplorerWardrobe.cpp"
TUNIC = "254fafd0b890169b85f8daac4aa6aae25676c574"  # Embodiment ae26c44
BOOTS = "931bedff40839e1d37603ac9ce2d99deb95bd671"  # Embodiment e72e036
SEATED = "b7b7dbb91ca1f3a9870e8b1efbe71795220f306a"  # 080 preserves the optional floor
STRIDE = "bc91e26ab32ff1d923aa47baf90120a028c3cb3b"  # #49 also redraws when the cape twists
SHADOW = "2837639bbc44ade7a68808d67fdedadad93da635"  # #56 keeps the local cloak shadow current
PINS = {MODULE: "d199238ea844dfd00b07b211595415afaa235ef3",
        WARDROBE: "c4ba4ae02f11f157e0e7034edf14d5daff8b9646"}


def generate(name, source):
    raw = source.encode("utf8")
    digest = sha1(b"blob %d\0" % len(raw)+raw).hexdigest()
    # Both Layer variants can display between solves. Count Display entries
    # directly, including boot-only contact when the shirt fit is unavailable.
    tunic = name == WARDROBE and digest in (TUNIC, BOOTS, SEATED, STRIDE, SHADOW)
    if not tunic and digest != PINS[name]:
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
    line = '        CSV_SCOPED_TIMING_STAT_GLOBAL(WandererDisplay);'
    source = once(source, line, line+'''
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT && PLATFORM_WINDOWS
        Unwritten::Observatory::FClothWindow::Displayed();
#endif''')
    layer = "Layer," if tunic else ""
    seat = ",SeatZ" if digest in (SEATED, STRIDE, SHADOW) else ""
    shadow = "ShadowHere || " if digest == SHADOW else ""
    call = f'M.Move(*Body.Get(),*Cloak,{layer}Delta,{shadow}!(bLocal && bHidden){seat});'
    move = '    ClothSteps+='+call
    return once(source, move, '''#if WITH_EDITOR && UE_BUILD_DEVELOPMENT && PLATFORM_WINDOWS
    check(IsInGameThread());
    const int32 MovedSteps='''+call+'''
    ClothSteps+=MovedSteps;
    Unwritten::Observatory::FClothWindow::Add(MovedSteps);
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
