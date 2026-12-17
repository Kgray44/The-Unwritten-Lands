#pragma once

// Development-only support for the optional Core review patch. Only used
// directly after section creation on the game thread. No stored UE references.
#if UE_BUILD_DEVELOPMENT
#include "HAL/PlatformTime.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/SecureHash.h"
#include "ProceduralMeshComponent.h"

namespace Unwritten::Channel
{
class FChannelProbe
{
    const bool bVerify=FParse::Param(FCommandLine::Get(),TEXT("ChannelVerify"));
    const bool bMeasure=!bVerify && FParse::Param(FCommandLine::Get(),TEXT("ChannelAudit"));
    double Last=0.;
    double Stamp()
    {
        if (!bMeasure) return 0.;
        const double Now=FPlatformTime::Seconds();
        const double Elapsed=(Now-Last)*1000.;
        Last=Now;
        return Elapsed;
    }
    static FString Finish(FSHA1& Digest)
    {
        Digest.Final();
        uint8 Bytes[20];
        Digest.GetHash(Bytes);
        return BytesToHex(Bytes,20);
    }
    static FString SectionKey(const FProcMeshSection* Section,int32 Vertices,int32 Corners)
    {
        if (!Section || Section->bEnableCollision || !Section->bSectionVisible ||
            !Section->SectionLocalBox.IsValid || Section->ProcIndexBuffer.Num()!=Corners ||
            Section->ProcVertexBuffer.Num()!=Vertices) return TEXT("invalid");

        // Compare ordered triangle corners after PMC conversion. Do not hash
        // remapped numeric indices, unused vertices or padding in structs.
        FSHA1 Digest;
        auto Add=[&](const auto& Item)
        {
            Digest.Update(reinterpret_cast<const uint8*>(&Item),uint32(sizeof(Item)));
        };
        Add(Section->SectionLocalBox.Min);
        Add(Section->SectionLocalBox.Max);
        for (uint32 Id : Section->ProcIndexBuffer)
        {
            if (Id>=uint32(Vertices)) return TEXT("invalid");
            const auto& V=Section->ProcVertexBuffer[int32(Id)];
            Add(V.Position); Add(V.Normal); Add(V.Tangent.TangentX);
            Add(uint8(V.Tangent.bFlipTangentY)); Add(V.Color);
            Add(V.UV0); Add(V.UV1); Add(V.UV2); Add(V.UV3);
        }
        return Finish(Digest);
    }

public:
    double Walk=0.,Stitch=0.,Ground=0.,Remap=0.,Tangents=0.,Register=0.,Create=0.;
    void Begin() { if (bMeasure) Last=FPlatformTime::Seconds(); }
    void Mark(double& Value) { Value=Stamp(); }

    void Stones(const TArray<FTransform>& Pebbles) const
    {
        if (!bVerify) return;
        FSHA1 Digest;
        auto Add=[&](double Value)
        {
            Digest.Update(reinterpret_cast<const uint8*>(&Value),sizeof(Value));
        };
        for (const FTransform& Item : Pebbles)
        {
            if (!Item.IsValid())
            {
                UE_LOG(LogTemp,Display,TEXT("GENESIS_CHANNEL_STONES count=%d transforms=invalid"),Pebbles.Num());
                return;
            }
            const auto P=Item.GetTranslation();
            const auto Q=Item.GetRotation();
            const auto S=Item.GetScale3D();
            Add(P.X); Add(P.Y); Add(P.Z);
            Add(Q.X); Add(Q.Y); Add(Q.Z); Add(Q.W);
            Add(S.X); Add(S.Y); Add(S.Z);
        }
        UE_LOG(LogTemp,Display,TEXT("GENESIS_CHANNEL_STONES count=%d transforms=%s"),Pebbles.Num(),*Finish(Digest));
    }

    void Report(UProceduralMeshComponent& Flow,const TArray<FVector>& Bed,
                const TArray<int32>& BedIndices,int32 Nodes,int32 Submitted,
                int32 Corners,int32 Entries,int32 Scratch)
    {
        if (bVerify)
        {
            // Match the ground geometry key in AIsland::Build.
            FSHA1 Digest;
            Digest.Update(reinterpret_cast<const uint8*>(Bed.GetData()),Bed.Num()*sizeof(FVector));
            Digest.Update(reinterpret_cast<const uint8*>(BedIndices.GetData()),BedIndices.Num()*sizeof(int32));
            const FString Water=SectionKey(Flow.GetProcMeshSection(0),Submitted,Corners);
            UE_LOG(LogTemp,Display,TEXT("GENESIS_CHANNEL_CHECK ground=%s water=%s nodes=%d submitted=%d indices=%d entries=%d scratch=%d"),
                   *Finish(Digest),*Water,Nodes,Submitted,Corners,Entries,Scratch);
        }
        else if (bMeasure)
        {
            UE_LOG(LogTemp,Display,TEXT("GENESIS_CHANNEL_COST nodes=%d submitted=%d indices=%d entries=%d scratch=%d walk_ms=%.4f stitch_ms=%.4f ground_ms=%.4f remap_ms=%.4f tangent_ms=%.4f register_ms=%.4f create_ms=%.4f"),
                   Nodes,Submitted,Corners,Entries,Scratch,Walk,Stitch,Ground,Remap,Tangents,Register,Create);
        }
    }
};
}
#endif
