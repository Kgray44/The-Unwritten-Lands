"""Print an unapplied, blob-checked Core editor experiment. Never start the engine."""
import difflib
from hashlib import sha1

from Tools.Performance.Observatory import ViewTrial

OBS = "Source/UnwrittenLands/Performance/Observatory/"
VIEWS, CAPTURE = OBS+"EngineViews.h", OBS+"ViewCapture.h"
PINS = {VIEWS: "c4cd860493499f6fff5b9f553c5b595678b05de3",
        CAPTURE: "940915d86d428b45f33827e65e47b10230c4bb82"}


def generate(path, source):
    raw = source.encode("utf8")
    if sha1(b"blob %d\0" % len(raw)+raw).hexdigest() != PINS[path]:
        raise ValueError("Review the changed O00 observer before testing perception")
    if path == CAPTURE:
        line = '        Emit(TEXT("host"), Report.Pair.Host, Report.Host);'
        return source.replace(line, '''        if (!Host->EmitMeadow(TEXT("host"), Report.RawFrames) ||
            !Peer->EmitMeadow(TEXT("peer"), Report.RawFrames)) return Fail();
'''+line)
    source = source.replace('#include "ViewJournal.h"',
                            '#include "ViewJournal.h"\n#include "../Perception/MeadowObserver.h"')
    source = source.replace('Journal(Role) {}', '''Journal(Role)
    {
        if (FParse::Param(FCommandLine::Get(), TEXT("PerceptionAudit")))
            Meadow=MakeUnique<Perception::FMeadowObserver>(GFrameCounter);
    }

    void BeginRenderViewFamily(FSceneViewFamily& Family) override
    {
        if (Meadow && IsInGameThread()) Meadow->Observe(GetWorld(),Family);
    }

    bool EmitMeadow(const TCHAR* Label,uint32 Raw) const
    {
        return !Meadow || Meadow->Emit(Label,Journal,Raw);
    }''')
    return source.replace("    FViewJournal Journal;",
                          "    FViewJournal Journal;\n    TUniquePtr<Perception::FMeadowObserver> Meadow;")


def patch(root=ViewTrial.ROOT):
    # Materialize all four changes before printing any partial patch.
    delta = list(ViewTrial.patch(root))
    for path in PINS:
        source = (root/path).read_text(encoding="utf8")
        result = generate(path, source)
        delta.extend(difflib.unified_diff(source.splitlines(True), result.splitlines(True),
                                          "a/"+path, "b/"+path))
    return "".join(delta)


if __name__ == "__main__":
    print(patch(), end="")
