#pragma once

#include "HAL/PlatformTime.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/SecureHash.h"
#include "ProceduralMeshComponent.h"
#include "ProfilingDebugging/CpuProfilerTrace.h"

namespace Unwritten::Ground
{
// Local to one AIsland::Build. No retained object, file writer or asynchronous work.
struct FGroundProbe
{
#if UE_BUILD_DEVELOPMENT
    // The previous allocation order is retained for paired Development runs.
    const bool Stage=!FParse::Param(FCommandLine::Get(),TEXT("GroundImmediate"));
    const bool Verify=FParse::Param(FCommandLine::Get(),TEXT("GroundVerify"));
    const bool Audit=!Verify && FParse::Param(FCommandLine::Get(),TEXT("GroundAudit"));
#else
    static constexpr bool Stage=true, Verify=false, Audit=false;
#endif
    double HashMs=0.,RegisterMs=0.,SectionMs=0.,SoilMs=0.;
    uint64 AtSection=0,AtOcean=0,AtPopulate=0;
    int AfterRegistration=-1,AfterSection=-1;
    const double Begin=Audit ? FPlatformTime::Seconds() : 0.;
    bool Finished=false;

    ~FGroundProbe()
    {
        if (!Audit || !Finished) return;
        const double Milliseconds=(FPlatformTime::Seconds()-Begin)*1000.;
        UE_LOG(LogTemp,Display,TEXT("GENESIS_GROUND_COST stage=%d hash_ms=%.4f register_ms=%.4f section_ms=%.4f soil_ms=%.4f body_registered=%d body_section=%d bytes_section=%llu bytes_ocean=%llu bytes_populate=%llu scope_ms=%.4f"),
            int(Stage),HashMs,RegisterMs,SectionMs,SoilMs,AfterRegistration,AfterSection,
            AtSection,AtOcean,AtPopulate,Milliseconds);
    }

    // These states are lifecycle observations. Neither a valid body nor a
    // completed method establishes that a character can land or walk here.
    static int State(const UProceduralMeshComponent& Component)
    {
        return int(Component.IsPhysicsStateCreated())+2*int(Component.HasValidPhysicsState());
    }
    double Now() const { return Audit ? FPlatformTime::Seconds() : 0.; }

    static FString SectionKey(UProceduralMeshComponent& Component,bool Collision)
    {
        const auto* Part=Component.GetProcMeshSection(0);
        if (!Part || Part->bEnableCollision!=Collision || !Part->bSectionVisible ||
            !Part->SectionLocalBox.IsValid || Part->ProcIndexBuffer.IsEmpty() ||
            Part->ProcIndexBuffer.Num()%3 || Part->ProcVertexBuffer.IsEmpty()) return TEXT("invalid");
        FSHA1 Hash;
        auto Add=[&](const auto& Value)
        {
            Hash.Update(reinterpret_cast<const uint8*>(&Value),uint32(sizeof(Value)));
        };
        Add(Part->SectionLocalBox.Min); Add(Part->SectionLocalBox.Max);
        Add(Part->ProcVertexBuffer.Num()); Add(Part->ProcIndexBuffer.Num());
        for (const FProcMeshVertex& V : Part->ProcVertexBuffer)
        {
            Add(V.Position); Add(V.Normal); Add(V.Tangent.TangentX);
            Add(uint8(V.Tangent.bFlipTangentY)); Add(V.Color);
            Add(V.UV0); Add(V.UV1); Add(V.UV2); Add(V.UV3);
        }
        for (uint32 Index : Part->ProcIndexBuffer)
        {
            if (Index>=uint32(Part->ProcVertexBuffer.Num())) return TEXT("invalid");
            Add(Index);
        }
        Hash.Final();
        uint8 Bytes[20];
        Hash.GetHash(Bytes);
        return BytesToHex(Bytes,20);
    }

    void Report(UProceduralMeshComponent& Ground,UProceduralMeshComponent& Sea,bool GameWorld)
    {
        if (Verify)
        {
            const FString GroundKey=SectionKey(Ground,GameWorld);
            const FString WaterKey=SectionKey(Sea,false);
            UE_LOG(LogTemp,Display,TEXT("GENESIS_GROUND_CHECK stage=%d ground=%s sea=%s body=%d"),
                int(Stage),*GroundKey,*WaterKey,GameWorld ? State(Ground) : -1);
        }
        Finished=true;
    }
};
}
