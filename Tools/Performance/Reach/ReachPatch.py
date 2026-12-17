"""Print a pinned, editor-only river projection trial. Never edit Core's checkout."""
import argparse
import difflib
import hashlib
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[3]
SOURCE = Path("Source/UnwrittenLands")
PINS = {"CoastRill.h": "722add73274f59943e226968d59f4be30aeccad3",
        "Creek.cpp": "7848e73a50504612a1c0937c1e4c38695818cee5"}

POINT = "    RillVertex Vertex(const Field& field,double x,double y,double floor,int first=1,int last=BendCapacity-1) const"
ENTRY = POINT + """
    {
        return Sample<false>(field,x,y,floor,first,last,nullptr);
    }

    RillVertex PreparedVertex(const Field& field,double x,double y,double floor,int first,int last,
                              std::span<const Unwritten::Reach::FTerms> terms) const
    {
        if (Count<2 || terms.size()!=std::size_t(Count-1)) return Vertex(field,x,y,floor,first,last);
        return Sample<true>(field,x,y,floor,first,last,terms.data());
    }

private:
    template<bool Prepared>
    RillVertex Sample(const Field& field,double x,double y,double floor,int first,int last,
                      const Unwritten::Reach::FTerms* terms) const"""

PROJECTION = """            const auto& a=Path[i-1];
            const auto& b=Path[i];
            const double length=b.Along-a.Along;
            const double tx=(b.X-a.X)/length,ty=(b.Y-a.Y)/length;
            const double t=std::clamp((x-a.X)*tx+(y-a.Y)*ty,0.,length);
            const double u=x-a.X-t*tx,w=y-a.Y-t*ty;"""

PREPARED = """            double px,py,length,tx,ty;
            if constexpr (Prepared)
            {
                const auto& r=terms[i-1];
                px=r.X; py=r.Y; length=r.Length; tx=r.TX; ty=r.TY;
            }
            else
            {
                const auto& a=Path[i-1];
                const auto& b=Path[i];
                px=a.X; py=a.Y; length=b.Along-a.Along;
                tx=(b.X-a.X)/length; ty=(b.Y-a.Y)/length;
            }
            const double t=std::clamp((x-px)*tx+(y-py)*ty,0.,length);
            const double u=x-px-t*tx,w=y-py-t*ty;"""

SETUP = """    TArray<Unwritten::Reach::FTerms> ReachTerms;
    bool VerifyReach=false;
#if WITH_EDITOR
    const auto* Args=FCommandLine::Get();
    if (FParse::Param(Args,TEXT("unattended")) &&
        (FParse::Param(Args,TEXT("CreekReview")) || FParse::Param(Args,TEXT("PairAudit"))))
    {
        VerifyReach=FParse::Param(Args,TEXT("ReachVerify"));
        if (VerifyReach || FParse::Param(Args,TEXT("ReachTerms")))
        {
            ReachTerms.Reserve(Course.Count-1);
            for (int I=1;I<Course.Count;++I)
                ReachTerms.Add(Unwritten::Reach::FTerms::Read(Course,I));
        }
    }
#endif
    int ReachMismatch=0;
"""

CALL = """        auto V=ReachTerms.IsEmpty() ? Course.Vertex(Field,X,Y,H*.01,Range.X,Range.Y) :
            Course.PreparedVertex(Field,X,Y,H*.01,Range.X,Range.Y,
                {ReachTerms.GetData(),size_t(ReachTerms.Num())});
        if (VerifyReach)
        {
            const auto Original=Course.Vertex(Field,X,Y,H*.01,Range.X,Range.Y);
            if (!Unwritten::Reach::Same(V,Original)) ++ReachMismatch;
            V=Original;
        }"""

RECEIPT = """    if (!ReachTerms.IsEmpty())
    {
        UE_LOG(LogTemp,Display,TEXT("GENESIS_REACH count=%d nodes=%d verify=%d mismatches=%d bytes=%llu"),
            ReachTerms.Num(),P.Num(),int(VerifyReach),ReachMismatch,
            static_cast<unsigned long long>(ReachTerms.GetAllocatedSize()));
        if (ReachMismatch) UE_LOG(LogTemp,Error,TEXT("GENESIS_REACH FAIL vertex disagreement"));
    }
"""


def replace(text, before, after):
    if text.count(before) != 1:
        raise ValueError("Missing or ambiguous reach insertion")
    return text.replace(before, after)


def change(name, text):
    raw = text.encode("utf8")
    if hashlib.sha1(b"blob %d\0" % len(raw)+raw).hexdigest() != PINS[name]:
        raise ValueError("Review changed source before applying a projection trial")
    if name == "Creek.cpp":
        text = replace(text, "    int Reverse=0;", SETUP+"    int Reverse=0;")
        text = replace(text, "        auto V=Course.Vertex(Field,X,Y,H*.01,Range.X,Range.Y);", CALL)
        marker = "    CreekBounds=CreekBounds.ExpandBy(CreekPitch);"
        return replace(text, marker, RECEIPT+marker)
    text = replace(text, '#include "CoastCurrent.h"',
                   '#include "CoastCurrent.h"\n#include "Performance/Reach/Terms.h"\n#include <span>')
    text = replace(text, POINT, ENTRY)
    text = replace(text, PROJECTION, PREPARED)
    text = replace(text, "v.Along=a.Along+t;", "v.Along=Path[i-1].Along+t;")
    for expr, index, field in (("(a.Z-b.Z)/length", "i", "Fall"),
                               ("(Width[i]-Width[i-1])/length", "i", "Expansion"),
                               ("(to.X-from.X)/span", "other", "TX"),
                               ("(to.Y-from.Y)/span", "other", "TY"),
                               ("(from.Z-to.Z)/span", "other", "Fall"),
                               ("(Width[other]-Width[other-1])/span", "other", "Expansion")):
        text = replace(text, expr, f"Prepared ? terms[{index}-1].{field} : {expr}")
    return text


def generate(root=ROOT, *, replay=False):
    blocks = []
    for name in PINS:
        path = SOURCE/name
        original = (root/path).read_text(encoding="utf8")
        updated = change(name, original)
        if name == "CoastRill.h" and replay:
            # Keep the entire original method verbatim except its name.
            body = original[original.index(POINT):original.index("\n};", original.index(POINT))]
            header = replace(updated, ENTRY, body.replace(" Vertex(", " Reference(")+"\n\n"+ENTRY)
        blocks.extend(difflib.unified_diff(original.splitlines(True), updated.splitlines(True),
                                           "a/"+path.as_posix(), "b/"+path.as_posix()))
    return header if replay else "".join(blocks)


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--root", type=Path, default=ROOT)
    cli.add_argument("--replay", action="store_true", help="Emit a private comparison header instead of the diff")
    try:
        sys.stdout.buffer.write(generate(**vars(cli.parse_args())).encode())
    except (ValueError, OSError) as error:
        cli.error(str(error))
