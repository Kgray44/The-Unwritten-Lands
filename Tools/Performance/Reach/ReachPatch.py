"""Print an editor-only trial for a reviewed 047 river implementation."""
import argparse
import difflib
import hashlib
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[3]
SOURCE = Path("Source/UnwrittenLands")
TERMS = SOURCE/"Performance/Reach/Terms.h"
PINS = {"CoastRill.h": "722add73274f59943e226968d59f4be30aeccad3",
        "Creek.cpp": "7848e73a50504612a1c0937c1e4c38695818cee5"}

START = "    RillVertex Vertex("
PROJECTION = """            const auto& a=Path[i-1];
            const auto& b=Path[i];
            const double length=b.Along-a.Along;
            const double tx=(b.X-a.X)/length,ty=(b.Y-a.Y)/length;
            const double t=std::clamp((x-a.X)*tx+(y-a.Y)*ty,0.,length);
            const double u=x-a.X-t*tx,w=y-a.Y-t*ty;"""
PREPARED = """            const auto& r=Terms[i-1];
            const double tx=r.TX,ty=r.TY;
            const double t=std::clamp((x-r.X)*tx+(y-r.Y)*ty,0.,r.Length);
            const double u=x-r.X-t*tx,w=y-r.Y-t*ty;"""

CLASS = """#include "Performance/Reach/Terms.h"
#include <vector>

namespace Unwritten::Reach
{
// One local table per finished course. No external term buffer or lookup
// by seed. Destroy before the course leaves scope or is rebuilt.
class FProjection
{
    const Coast::Rill& Course;
    std::vector<FTerms> Terms;

public:
    explicit FProjection(const Coast::Rill& InCourse,bool Enabled=true) : Course(InCourse)
    {
        if (!Enabled || Course.Count<2) return;
        Terms.reserve(Course.Count-1);
        for (int I=1;I<Course.Count;++I) Terms.push_back(FTerms::Read(Course,I));
    }
    FProjection(const FProjection&)=delete;
    FProjection(Coast::Rill&&,bool=true)=delete;
    bool Active() const { return !Terms.empty(); }
    std::size_t Size() const { return Terms.size(); }
    std::size_t CapacityBytes() const { return Terms.capacity()*sizeof(FTerms); }

    Coast::RillVertex Vertex(const Coast::Field& field,double x,double y,double floor,int first,int last) const
    {
        using namespace Coast;
        if (!Active()) return Course.Vertex(field,x,y,floor,first,last);
        const auto& Path=Course.Path;
        const auto& Width=Course.Width;
        const auto& Turn=Course.Turn;
        const auto& Stone=Course.Stone;
        const auto& Apron=Course.Apron;
        const auto& HalfTurnTangent=Course.HalfTurnTangent;
        const int Count=Course.Count;
        constexpr double Margin=Rill::Margin, MaxDepth=Rill::MaxDepth;
"""

SETUP = """#if WITH_EDITOR
    const auto* ReachArgs=FCommandLine::Get();
    const bool ReachAudit=FParse::Param(ReachArgs,TEXT("unattended")) &&
        (FParse::Param(ReachArgs,TEXT("CreekReview")) || FParse::Param(ReachArgs,TEXT("PairAudit")));
    const bool VerifyReach=ReachAudit && FParse::Param(ReachArgs,TEXT("ReachVerify"));
    const Unwritten::Reach::FProjection Projection(Course,
        VerifyReach || (ReachAudit && FParse::Param(ReachArgs,TEXT("ReachTerms"))));
    int ReachMismatch=0;
#endif
"""

ORIGINAL = "        auto V=Course.Vertex(Field,X,Y,H*.01,Range.X,Range.Y);"
CALL = """#if WITH_EDITOR
        auto V=Projection.Vertex(Field,X,Y,H*.01,Range.X,Range.Y);
        if (VerifyReach)
        {
            const auto Original=Course.Vertex(Field,X,Y,H*.01,Range.X,Range.Y);
            if (!Unwritten::Reach::Same(V,Original)) ++ReachMismatch;
            V=Original;
        }
#else
""" + ORIGINAL + """
#endif"""

RECEIPT = """#if WITH_EDITOR
    if (Projection.Active())
    {
        UE_LOG(LogTemp,Display,TEXT("GENESIS_REACH count=%d nodes=%d verify=%d mismatches=%d capacity_bytes=%llu"),
            int(Projection.Size()),P.Num(),int(VerifyReach),ReachMismatch,
            static_cast<unsigned long long>(Projection.CapacityBytes()));
        if (ReachMismatch) { UE_LOG(LogTemp,Error,TEXT("GENESIS_REACH FAIL vertex disagreement")); }
    }
#endif
"""


def replace(text, before, after):
    if text.count(before) != 1:
        raise ValueError("Missing or ambiguous reach insertion")
    return text.replace(before, after)


def reviewed(name, text):
    raw = text.encode("utf8")
    if hashlib.sha1(b"blob %d\0" % len(raw)+raw).hexdigest() != PINS[name]:
        raise ValueError("Review changed source before applying a projection trial")
    return text


def projection(source):
    # Derive the trial body from Core. Keep the original method untouched.
    start = source.index("        RillVertex v;", source.index(START))
    body = source[start:source.index("\n};", start)]
    body = replace(body, PROJECTION, PREPARED)
    body = replace(body, "v.Along=a.Along+t;", "v.Along=Path[i-1].Along+t;")
    body = replace(body, """                const auto& from=Path[other-1];
                const auto& to=Path[other];
                const double span=to.Along-from.Along;
""", "")
    for expr, index, field in (("(a.Z-b.Z)/length", "i", "Fall"),
                               ("(Width[i]-Width[i-1])/length", "i", "Expansion"),
                               ("(to.X-from.X)/span", "other", "TX"),
                               ("(to.Y-from.Y)/span", "other", "TY"),
                               ("(from.Z-to.Z)/span", "other", "Fall"),
                               ("(Width[other]-Width[other-1])/span", "other", "Expansion")):
        body = replace(body, expr, f"Terms[{index}-1].{field}")
    return CLASS+body+"\n};\n}\n"


def change(text, trial):
    marker = "void AIsland::BuildCreek("
    text = replace(text, marker, "#if WITH_EDITOR\n"+trial+"#endif\n\n"+marker)
    text = replace(text, "    int Reverse=0;", SETUP+"    int Reverse=0;")
    text = replace(text, ORIGINAL, CALL)
    # Do not charge the candidate for printing the receipt. Keep the
    # original native timing line and read the receipt immediately after.
    marker = "Course.Path[Course.Count-1].Along,P.Num(),Tri.Num()/3,Reverse,(FPlatformTime::Seconds()-Start)*1000.);\n"
    return replace(text, marker, marker+RECEIPT)


def generate(root=ROOT, *, replay=False):
    def read(name):
        return reviewed(name, (root/SOURCE/name).read_text(encoding="utf8"))
    trial = projection(read("CoastRill.h"))
    src = read("Creek.cpp")
    updated = change(src, trial)
    if replay:
        return '#include "CoastRill.h"\n'+trial
    file = (SOURCE/"Creek.cpp").as_posix()
    diff = "".join(difflib.unified_diff(src.splitlines(True), updated.splitlines(True), "a/"+file, "b/"+file))
    header = (ROOT/TERMS).read_text(encoding="utf8")
    if (root/TERMS).exists():
        if (root/TERMS).read_text(encoding="utf8") != header:
            raise ValueError("Preserve edited reach terms")
    else:
        diff += "".join(difflib.unified_diff([], header.splitlines(True), "/dev/null", "b/"+TERMS.as_posix()))
    return diff


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--root", type=Path, default=ROOT)
    cli.add_argument("--replay", action="store_true", help="Emit a private comparison header instead of the diff")
    try:
        sys.stdout.buffer.write(generate(**vars(cli.parse_args())).encode())
    except (ValueError, OSError) as error:
        cli.error(str(error))
