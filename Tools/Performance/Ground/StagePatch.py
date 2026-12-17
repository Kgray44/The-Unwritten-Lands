"""Generate only the Island.cpp review diff for ground timings and staging."""
import argparse
import difflib
from pathlib import Path
import sys

from .GroundPatch import MODULE, ROOT, between, replace, reviewed


def island(text):
    reviewed(text, "Island.cpp")
    text = replace(text, '#include "Horizon.h"', '#include "Horizon.h"\n#include "Performance/Ground/GroundProbe.h"')
    # Reuse the original expressions for both branches. Read exact stored
    # doubles, never reconstruct H from the centimetre position or a float.
    water = between(text, "        // Extend the outer submerged ring", "        if (i<N && j<N)")
    text = replace(text, water, "        if (!Probe.Stage) AddOffshore(i,j,P.Last(),H);\n")
    water = replace(water, "X*100.", "Site.X")
    water = replace(water, "Y*100.", "Site.Y")
    text = replace(text, "    P.Reserve(Count); WaterP.Reserve(Count); Depth.Reserve(Count);",
                   """    Unwritten::Ground::FGroundProbe Probe;
    auto OwnedBytes=[&]() -> uint64
    {
        return uint64(P.GetAllocatedSize())+Normals.GetAllocatedSize()+WaterP.GetAllocatedSize()+
            Color.GetAllocatedSize()+Depth.GetAllocatedSize()+UV.GetAllocatedSize()+
            SignedUV.GetAllocatedSize()+Triangles.GetAllocatedSize()+Tangents.GetAllocatedSize();
    };
    auto AddOffshore=[&](int32 i,int32 j,const FVector& Site,double H)
    {
""" + water + """    };
    P.Reserve(Count);
    if (!Probe.Stage) { WaterP.Reserve(Count); Depth.Reserve(Count); }""")
    text = replace(text, "        FSHA1 Hash;", """        const double HashStart=Probe.Now();
        FSHA1 Hash;""")
    text = replace(text, "        Surface->RegisterComponent();", """        const double RegisterStart=Probe.Now();
        {
            TRACE_CPUPROFILER_EVENT_SCOPE_CONDITIONAL(GenesisGroundRegister,Probe.Audit);
            Surface->RegisterComponent();
        }
        if (Probe.Audit)
        {
            Probe.HashMs=(RegisterStart-HashStart)*1000.;
            Probe.RegisterMs=(Probe.Now()-RegisterStart)*1000.;
            Probe.AfterRegistration=Probe.State(*GroundMesh);
        }""")
    section = between(text, "    double MeshStart =", "    auto* SoilMaterial=")
    text = replace(text, section, """    auto GroundBytes=[&]() -> uint64
    {
        return OwnedBytes()+Bed.GetAllocatedSize()+BedFaces.GetAllocatedSize()+
            BedUV.GetAllocatedSize()+Banks.GetAllocatedSize();
    };
    if (Probe.Audit) Probe.AtSection=GroundBytes();
    double MeshStart = FPlatformTime::Seconds();
    {
        TRACE_CPUPROFILER_EVENT_SCOPE_CONDITIONAL(GenesisGroundSection,Probe.Audit);
""" + "".join("    " + line for line in section.splitlines(True)[1:]) + """    }
    if (Probe.Audit)
    {
        Probe.SectionMs=(Probe.Now()-MeshStart)*1000.;
        if (GetWorld()->IsGameWorld()) Probe.AfterSection=Probe.State(*GroundMesh);
    }
    const double SoilStart=Probe.Now();
""")
    text = replace(text, "    double CollisionEnd = FPlatformTime::Seconds();",
                   """    double CollisionEnd = FPlatformTime::Seconds();
    if (Probe.Audit) Probe.SoilMs=(CollisionEnd-SoilStart)*1000.;
    if (Probe.Stage)
    {
        // The section has copied its streams. The material decision above
        // still needed Bed. Leave P, UV and Triangles intact on all routes.
        Bed.Empty(); BedFaces.Empty(); BedUV.Empty(); Banks.Empty();
        Color.Empty(); Tangents.Empty(); Normals.Empty();
        WaterP.Reserve(Count); Depth.Reserve(Count);
        for (int32 k=0;k<Count;++k)
            AddOffshore(k%Width,k/Width,P[k],-SignedUV[k].X);
    }""")
    start = "    OceanMesh->CreateMeshSection_LinearColor("
    text = replace(text, start, "    if (Probe.Audit) Probe.AtOcean=GroundBytes();\n" + start)
    anchor = "    if (OceanMaterial)\n    {\n        float Gain=0.f;"
    text = replace(text, anchor, """    if (Probe.Stage)
    {
        WaterP.Empty(); Triangles.Empty(); Normals.Empty();
        UV.Empty(); SignedUV.Empty(); Depth.Empty();
    }
""" + anchor)
    text = replace(text, "    Populate(P);", """    if (Probe.Audit) Probe.AtPopulate=GroundBytes();
    Populate(P);""")
    end = "        Digest,Count,(MeshStart-Start)*1000.,(CollisionEnd-MeshStart)*1000.,(FPlatformTime::Seconds()-Start)*1000.);"
    return replace(text, end, end + """
    if (Probe.Audit || Probe.Verify)
        Probe.Report(*GroundMesh,*OceanMesh,GetWorld()->IsGameWorld());""")


def generate(root=ROOT, probe=False):
    name = MODULE / "Island.cpp"
    old = (root / name).read_text(encoding="utf-8")
    new = island(old)
    if probe:
        return new
    return "".join(difflib.unified_diff(old.splitlines(True), new.splitlines(True),
                                       "a/"+name.as_posix(), "b/"+name.as_posix()))


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--root", type=Path, default=ROOT)
    cli.add_argument("--probe", action="store_true")
    try:
        sys.stdout.buffer.write(generate(**vars(cli.parse_args())).encode("utf-8"))
    except (ValueError, OSError) as exc:
        cli.error(str(exc))
