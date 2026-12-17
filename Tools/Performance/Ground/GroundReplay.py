"""Emit a detached C++ comparison, reusing the reviewed PR 13 fixtures from local Git."""
from hashlib import sha256
import subprocess
import sys

from .GroundPatch import MODULE, ROOT, between, creek, replace, reviewed

CHANNEL = "1f70082e6325f54dd55fb41ef66f0647dfe4b2b2"
SHINGLE = "296c7821e0bb7eb9d5ee9c59c7d96fb92b5be007d665fe1db15315b592ea8801"


def fixture(name):
    obj = f"{CHANNEL}:Tools/Performance/Channel/{name}"
    read = subprocess.run(["git", "--no-lazy-fetch", "cat-file", "blob", obj], cwd=ROOT,
                          capture_output=True, check=False)
    if read.returncode:
        raise ValueError("Need the local comparison fixtures from PR 13 at " + CHANNEL)
    return read.stdout.decode("utf-8").replace("\r\n", "\n")


def work(old, new):
    fit = between(old, "    if (CreekPitch<=0. ||", "    if (!Stream ||")
    code = """    static constexpr bool IsCore=true;
    int Probes=0,SecondBuffer=0,Deferred=0,Padding=0;
    bool Fit(const FVector& P,double CreekPitch,double& Height,FVector* FloorNormal)
    {
""" + fit + """    return true;
    }
"""
    for method, source in (("Control", old), ("Candidate", new)):
        body = between(source, "    Bed=Terrain;", "        auto* Flow=NewObject<UProceduralMeshComponent>")
        if method == "Candidate":
            # Poison a previously valid plan, leaving the real Region alone.
            # Only the third test condition exercises this synthetic branch.
            body = replace(body, "    const bool Planned=Layout.Finish(D);",
                           "    if (Options.Custom) Layout.Include(127,0);\n    const bool Planned=Layout.Finish(D);")
        body = replace(body, "BedIndices=MoveTemp(Stitched);",
                       "SecondBuffer=BedIndices.Num(); BedIndices=MoveTemp(Stitched);")
        code += """    void """ + method + """(const Coast::Field& Field,const Coast::Rill& Course,
                const TArray<FVector>& Terrain,bool Render,bool Tidal)
    {
    const double CreekPitch=Course.Pitch*100.;
    const auto Z=[&](int K){return Terrain[K].Z;};
""" + body + """    }
"""
        if method == "Candidate":
            code += """    Deferred=Seams.Num();
    Padding=Cells.Num()+Deferred*int(sizeof(Unwritten::Ground::FSeam));
    if (Planned)
    {
        assert(Index.Values.size()==size_t(Layout.Shared));
        assert(Bed.Num()==Layout.Nodes+Layout.Fans+Terrain.Num());
        assert(BedIndices.Num()==Layout.Indices);
    }
"""
        code += """    Probes=Region.Finds+Region.Queries;
    Finds=Index.Finds; Inserts=int(Index.Values.size());
    StitchLookups=Index.Checked; ReverseCount=Reverse;
    Positions=std::move(P); FlowNormals=std::move(N);
    UV0=std::move(WaterUV); Tint=std::move(Color); FlowTangents=std::move(Tangent);
    Faces=std::move(Tri);
    }
"""
    return code


def generate(root=ROOT):
    folder = root / MODULE
    old = (folder / "Creek.cpp").read_text(encoding="utf-8")
    reviewed((folder / "CoastRill.h").read_text(encoding="utf-8"), "CoastRill.h")
    if sha256((folder / "CoastShingle.h").read_text(encoding="utf-8").encode()).hexdigest() != SHINGLE:
        raise ValueError("Use the 042 shingle generator")
    emitted = work(old, creek(old))
    types = fixture("ReplayTypes.h")
    types = replace(types, "#pragma once", "")
    types = replace(types, between(types, "#define CHANNEL_DECLARATIONS", "using int32="),
                    "#define check(x) assert(x)\nusing uint8=std::uint8_t;\n")
    types = replace(types, "    T* GetData()", """    void AddUninitialized(int N) { this->resize(this->size()+N,-7777777); }
    T* GetData()""")
    types = replace(types, "    int Finds=0,Checked=0;", """    int Finds=0,Checked=0,Queries=0;
    void Reserve(int N) { Values.reserve(N); }""")
    types = replace(types, "bool Contains(K Key) const { return", "bool Contains(K Key) { ++Queries; return")
    types = replace(types, '        assert(Name=="ChannelNodes"', '''        if (Name=="GroundLayout") return C.Nodes;
        assert(Name=="ChannelNodes"''')
    types = replace(types, '#include "ChannelWork.inl"', emitted)
    test = fixture("ChannelReplay.cpp")
    test = replace(test, between(test, '#include "../../../Source/UnwrittenLands/CoastRill.h"', "#include <chrono>"),
                   '#include "CoastRill.h"\n#include "CoastShingle.h"\n#include "Performance/Ground/BedLayout.h"\n' + types)
    # Only measure the two integrated 042 paths. No water remap, even in the test.
    test = replace(test, between(test, "void Invalid()", "\n}\n\nint main("), "")
    test = replace(test, "    Invalid();\n", "")
    test = replace(test, 'Id==1 ? "core"', 'Id==1 ? "layout"')
    test = replace(test, "Options={Id==2 || Id==4,Id==3 || Id==4};", "Options={Id==1,false};")
    test = replace(test, between(test, "            if (Flags.Nodes)", "            ++Stats.Tests;"),
                   """            assert(A.Finds==B.Finds && A.Inserts==B.Inserts);
            if (Flags.Nodes && !Flags.Custom)
            {
                assert(B.SecondBuffer==0 && B.Probes<A.Probes && B.Deferred>0);
                if (Main) std::printf("layout seed=%u radius=%.1f probes=%d/%d fans=%d "
                    "removed_bytes=%d added_bytes=%d final_indices=%d\\n",
                    Field.Seed,Field.Radius,A.Probes,B.Probes,B.Deferred,
                    4*A.SecondBuffer,B.Padding,B.BedIndices.Num());
            }
            else assert(B.SecondBuffer==A.SecondBuffer && B.Probes==A.Probes);
""")
    test = replace(test, "        Compare({true,!Product::IsCore},Render && Tidal);",
                   "        Compare({false,false},false);\n        Compare({true,false,true,true},false);\n"
                   "        Compare({true,false},Render && Tidal);")
    test = replace(test, "assert(Stats.Stones==16917 && Stats.Considered==Stats.Stones);",
                   "assert(Stats.Stones>0 && Stats.Stones<=Stats.Considered);")
    test = replace(test, "assert(Stats.Tests==(Product::IsCore ? 52 : 21));", "assert(Stats.Tests==156);")
    test = replace(test, "assert(Count>0);", "assert(Count==1507);")
    return test


if __name__ == "__main__":
    try:
        sys.stdout.buffer.write(generate().encode("utf-8"))
    except (OSError, ValueError) as exc:
        sys.exit(str(exc))
