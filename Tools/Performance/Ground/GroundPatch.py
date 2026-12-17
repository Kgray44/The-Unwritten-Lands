"""Generate a review diff for Genesis Core. No checkout changes."""
import argparse
import difflib
from hashlib import sha256
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[3]
MODULE = Path("Source/UnwrittenLands")
REVIEWED = {
    "Creek.cpp": "10f214b2c46f6de3dd1620f521191b3741a3120d7cfa72863916fd049ff9e687",
    "CoastRill.h": "b7d5cc618b08aafa4dc05ac61be6f2611e8dbef0a190c3f737acd4ad56845f42",
    "Island.cpp": "5b21bc174398396e9bda2d171bdcfa34ad24c42e9e0c6d7fbcfe8a617fd2cef8",
}


def reviewed(text, name):
    if sha256(text.encode()).hexdigest() != REVIEWED[name]:
        raise ValueError(f"Review {name} before generating")


def replace(text, anchor, value):
    if text.count(anchor) != 1:
        raise ValueError("Missing or repeated source boundary")
    return text.replace(anchor, value)


def between(text, start, end):
    if text.count(start) != 1 or text.count(end) != 1 or text.index(start) >= text.index(end):
        raise ValueError("Ambiguous code block")
    return text[text.index(start):text.index(end)]


def creek(text):
    reviewed(text, "Creek.cpp")
    text = replace(text, '#include "Horizon.h"', '''#include "Horizon.h"
#include "Performance/Ground/BedLayout.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"''')
    start = "    TMap<int32,FIntPoint> Region;"
    text = replace(text, start, start + '''
    TArray<uint8> Cells;
#if UE_BUILD_DEVELOPMENT
    if (FParse::Param(FCommandLine::Get(),TEXT("GroundLayout")))
        Cells.Init(0,Unwritten::Ground::FBedLayout::Size);
#endif
    Unwritten::Ground::FBedLayout Layout({Cells.GetData(),size_t(Cells.Num())});''')
    text = replace(text, "            Range.Y=I;", """            Range.Y=I;
            Layout.Include(X,Y);""")
    text = replace(text, "    int Reverse=0;", """    // All payloads stay in original vertex order. Only uncut triangles
    // touching a refined edge need deferred slots in the final output.
    const bool Planned=Layout.Finish(D);
    TArray<Unwritten::Ground::FSeam> Seams;
    if (Planned)
    {
        const int Total=Offset+Layout.Nodes+Layout.Fans;
        Bed.Reserve(Total); Banks.Reserve(Total); UV.Reserve(Total);
        Normals.Reserve(Total); Colours.Reserve(Total); Tangents.Reserve(Total);
        P.Reserve(Layout.Nodes); Index.Reserve(Layout.Shared);
        BedIndices.Reserve(Layout.Indices); Seams.Reserve(Layout.Fans);
        if (Render)
        {
            WaterUV.Reserve(Layout.Nodes); Color.Reserve(Layout.Nodes); N.Reserve(Layout.Nodes);
        }
    }
    int Reverse=0;""")
    text = replace(text, "        if (const auto* Range=Region.Find(K))",
                   "        if (const auto* Range=Planned && !Layout.IsPatch(K) ? nullptr : Region.Find(K))")
    anchor = "        else BedIndices.Append({K,K+257,K+1,K+1,K+257,K+258});"
    text = replace(text, anchor,
                   "        else if (Planned && Layout.NeedsFan(K)) Layout.Defer(K,D,BedIndices,Seams);\n" + anchor)
    old = between(text, "    TArray<int32> Stitched;", "    for (int I=Offset;I<Offset+P.Num();++I)")
    fan = between(old, "        const int Mid=Bed.Add", "    }\n    BedIndices=MoveTemp")
    fan = replace(fan, "Stitched.Append({Mid,Prev,Next});", "Emit(Mid,Prev,Next);")
    fan = replace(fan, "Stitched.Append({Mid,Prev,To});", "Emit(Mid,Prev,To);")
    prefix = old[:old.index("        const int Mid=Bed.Add")]
    fallback = "\n".join("    " + s for s in prefix.splitlines())
    end = "Course.Path[Course.Count-1].Along,P.Num(),Tri.Num()/3,Reverse,(FPlatformTime::Seconds()-Start)*1000.);"
    text = replace(text, end, end + """
#if UE_BUILD_DEVELOPMENT
    if (Cells.Num() && (FParse::Param(FCommandLine::Get(),TEXT("GroundAudit")) ||
                       FParse::Param(FCommandLine::Get(),TEXT("GroundVerify"))))
    {
        UE_LOG(LogTemp,Display,TEXT("GENESIS_GROUND_LAYOUT active=%d patches=%d nodes=%d fans=%d indices=%d"),
            int(Planned),Region.Num(),P.Num(),Seams.Num(),BedIndices.Num());
    }
#endif""")
    return replace(text, old, """    auto Fan=[&](int A,int B,int C,bool Vertical,bool Horizontal,const auto& Emit)
    {
        const bool Lower=B-A==257;
""" + fan + """    };
    if (Planned)
    {
        check(Seams.Num()==Layout.Fans && P.Num()==Layout.Nodes && BedIndices.Num()==Layout.Indices);
        for (const auto& Work : Seams)
        {
            int Write=Work.Slot;
            Fan(Work.A,Work.B,Work.C,Work.Vertical,Work.Horizontal,[&](int A,int B,int C)
            {
                BedIndices[Write++]=A; BedIndices[Write++]=B; BedIndices[Write++]=C;
            });
            check(Write==Work.Slot+Work.Count(D));
        }
        check(Bed.Num()==Offset+Layout.Nodes+Layout.Fans);
    }
    else
    {
""" + fallback + """
            Fan(A,B,C,Vertical,Horizontal,[&](int X,int Y,int Z){ Stitched.Append({X,Y,Z}); });
        }
        BedIndices=MoveTemp(Stitched);
    }
""")


def generate(root=ROOT, probe=False):
    folder = root / MODULE
    reviewed((folder / "CoastRill.h").read_text(encoding="utf-8"), "CoastRill.h")
    name = "Creek.cpp"
    old = (folder / name).read_text(encoding="utf-8")
    new = creek(old)
    if probe:
        return new
    path = (MODULE / name).as_posix()
    return "".join(difflib.unified_diff(old.splitlines(True), new.splitlines(True), "a/"+path, "b/"+path))


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--root", type=Path, default=ROOT)
    cli.add_argument("--probe", action="store_true", help="Print the complete proposed translation unit")
    try:
        sys.stdout.buffer.write(generate(**vars(cli.parse_args())).encode("utf-8"))
    except (OSError, ValueError) as exc:
        cli.error(str(exc))
