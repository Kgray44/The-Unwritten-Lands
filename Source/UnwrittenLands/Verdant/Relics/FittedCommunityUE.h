#pragma once
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "NurseLog.h"
#include "WoodBodiesUE.h"
#include <algorithm>
#include <bit>
#include <vector>

namespace Verdant::Relics::NurseLog
{
// Core supplies this only after separately signing the complete channels
// and approving the pair for this physical generation and surface. Never
// populate Expected from the installed asset. It is a position diagnostic,
// independent of the source, material and current-rights checks.
struct FFittedCommunity
{
    TWeakObjectPtr<UStaticMesh> WoodMesh,LayerMesh;
    uint64 Event=0,Generation=0,Receipt=0,Surface=0;
    unsigned WoodRevision=0,LayerRevision=0;
    static constexpr std::array<uint64,4> Source4802={
        0x729fc7b6dfc3f2edull,0x6810dd2c5c764b96ull,
        0x781ef8035366ef29ull,0x4c3f31efd2b1bea1ull};
    std::array<uint64,4> Expected{};
    static constexpr const TCHAR* Name=TEXT("SM_Epiphytes_OverturnFit");

    static bool FacesMatch(UStaticMesh* Mesh,int32 L,uint64 ExpectedWord)
    {
        if (!IsInGameThread() || !ExpectedWord || L<0 || L>=4 || !IsValid(Mesh) ||
            Mesh->IsCompiling() || !Mesh->HasValidRenderData(true)) return false;
        const auto* Data=Mesh->GetRenderData();
        if (!Data || Data->LODResources.Num()!=4 || Data->GetCurrentFirstLODIdx(0)!=0) return false;
        const auto& Tier=Data->LODResources[L];
        const auto& Positions=Tier.VertexBuffers.PositionVertexBuffer;
        if (Tier.Sections.Num()!=1 || !Positions.GetAllowCPUAccess() ||
            !Positions.GetVertexData() || !Tier.IndexBuffer.GetAllowCPUAccess()) return false;
        const auto& Section=Tier.Sections[0];
        const auto Index=Tier.IndexBuffer.GetArrayView();
        if (Section.FirstIndex || Section.NumTriangles!=A48::AttachedTriangles[L] ||
            uint32(Index.Num())!=3u*Section.NumTriangles) return false;
        using Corner=std::array<uint32,3>;
        using Triangle=std::array<Corner,3>;
        std::vector<Triangle> All;
        All.reserve(Section.NumTriangles);
        const auto Word=[](float V){return V==0.f ? uint32(0) : std::bit_cast<uint32>(V);};
        for (uint32 I=0;I<Section.NumTriangles;++I)
        {
            Triangle T;
            for (uint32 J=0;J<3;++J)
            {
                const uint32 Slot=Index[int32(3*I+J)];
                if (Slot>=Positions.GetNumVertices()) return false;
                const auto& P=Positions.VertexPosition(Slot);
                if (!FMath::IsFinite(P.X) || !FMath::IsFinite(P.Y) || !FMath::IsFinite(P.Z)) return false;
                T[J]={Word(P.X),Word(P.Y),Word(P.Z)};
            }
            std::sort(T.begin(),T.end());
            All.push_back(T);
        }
        std::sort(All.begin(),All.end());
        uint64 Hash=14695981039346656037ull;
        for (const auto& T:All) for (const auto& P:T) for (const auto V:P)
            Hash=(Hash^V)*1099511628211ull;
        return Hash==ExpectedWord;
    }

    bool Matches(const Bodies::FHost& Host,uint64 Ticket,uint64 SurfaceToken,UStaticMesh* Layer) const
    {
        if (!IsInGameThread() || !Ticket || Generation!=Ticket || Event!=Treefall ||
            Receipt!=Wood || Receipt!=Host.Receipt || !Surface || Surface!=SurfaceToken ||
            WoodRevision!=Bodies::Trial3303::Revision || LayerRevision!=4802 || Expected!=Source4802 || !WoodMesh.IsValid() ||
            !IsValid(Layer) || LayerMesh.Get()!=Layer || Layer->GetPathName()!=
            FString::Printf(TEXT("/Game/UnwrittenLands/Verdant/Arbor/%s.%s"),Name,Name) ||
            !Host.Current(Ticket)) return false;
        int Found=0;
        for (const auto& Group:Host.Groups)
        for (const auto& Item:Group.Items)
        {
            if (Item.Event!=Event) continue;
            const auto* C=Group.Component.Get();
            if (++Found!=1 || Item.Form!=Uprooted || !C || C->GetStaticMesh()!=WoodMesh.Get()) return false;
        }
        if (Found!=1) return false;
        for (int32 L=0;L<4;++L) if (!FacesMatch(Layer,L,Expected[L])) return false;
        return true;
    }
};
}
#endif
