#pragma once
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "WindfallScene.h"
#include "FittedCommunityUE.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"

namespace Verdant::Relics::NurseLog
{
// Capture at the successful V3 Fit append, never at the proposal loop.
// Empty slots, duplicate entries or a changed generation suppress 455.
struct FPlants
{
    struct FEntry
    {
        Woods::Bud Bud{};
        FTransform Pose=FTransform::Identity;
        int32 Slot=INDEX_NONE,Index=INDEX_NONE;
        uint64 Token=0;
    };
    std::array<FEntry,3> Rows{};
    bool Failed=false;

    void Capture(const Woods::Bud& B,uint64 Token,int32 Slot,int32 Index,const FTransform& Pose)
    {
        for (std::size_t I=0;I<Rows.size();++I)
        {
            if (B.Id!=Regrowth[I].Id) continue;
            auto& R=Rows[I];
            if (!Token || R.Token || Index<0 || Slot!=(B.Code==412 ? 11 : 14) ||
                Growth{B.Id,B.Code,B.X,B.Y,B.RadiusM}!=Regrowth[I]) Failed=true;
            else R={B,Pose,Slot,Index,Token};
            return;
        }
    }

    // Lookup returns the original complete HISM from Pending[Slot] for
    // this generation. The accepted floor may contain other 503 groups.
    template<class Lookup>
    bool Registered(const AActor& Owner,const Woods::Bud& B,uint64 Token,const Lookup& Batch) const
    {
        if (Failed || !Token || !IsInGameThread()) return false;
        for (const auto& R:Rows)
        {
            if (R.Token!=Token || R.Bud!=B) continue;
            const auto* C=Batch(R.Slot);
            FTransform Actual;
            return IsValid(C) && C->GetOwner()==&Owner && C->GetAttachParent()==Owner.GetRootComponent() &&
                C->GetRelativeTransform().Equals(FTransform::Identity,.0001) && C->IsRegistered() &&
                C->IsVisible() && C->IsTreeFullyBuilt() && !C->IsAsyncBuilding() &&
                C->GetStaticMesh() && R.Index<C->GetInstanceCount() &&
                C->GetInstanceTransform(R.Index,Actual) && Actual.Equals(R.Pose,.01);
        }
        return false;
    }
};

inline std::optional<Bodies::Item> InstalledLog(const Bodies::FHost& Host,uint64 Token)
{
    if (Host.Receipt!=Wood || !Host.Current(Token)) return {};
    std::optional<Bodies::Item> Result;
    for (const auto& G:Host.Groups)
        for (const auto& I:G.Items)
            if (I.Event==Treefall)
            {
                if (Result || I.Form!=Uprooted || I.Shelter) return {};
                Result=I;
            }
    return Result;
}

// One rigid shell and grouped debris follow the original signed
// pose and share the host lifetime. Never write terrain or V3 plants.
struct FBark
{
    std::optional<Scene> Bound;
    std::optional<FFittedCommunity> Pair;
    TArray<TWeakObjectPtr<Bodies::Carrier>> Layers;
    FBark()=default;
    FBark(const FBark&)=delete;
    FBark& operator=(const FBark&)=delete;

    void Clear()
    {
        check(IsInGameThread());
        for (const auto& Layer:Layers) if (auto* C=Layer.Get()) C->DestroyComponent();
        Layers.Reset();
        Pair.reset();
        Bound.reset();
    }

    // Asset checks exact authoring pin, tier counts and current material.
    // Permit includes final independent obstacle vetoes and clearance
    // at the scar. It grants no terrain change. Install after Wilds.
    template<class Asset,class Ground,class Permit,class Lookup,class Masks,class Assets,class Support>
    bool Install(const Bodies::FHost& Host,const Woods::Rights& Rights,const FirstGrowth::Candidates& Sites,
                 const FPlants& Plants,const Lookup& Batch,const Ground& Free,const Permit& Allow,
                 const Assets& Loaded,UMaterialInstanceDynamic* Rigid,const Asset& Verified,
                 uint64 Surface,const Masks& CheckVolume,const Support& FinalSupport,
                 const FFittedCommunity* Approved=nullptr)
    {
        const auto Token=Rights.Token;
        const auto Log=InstalledLog(Host,Token);
        if (!Log || Bound || Pair || !Approved || !Layers.IsEmpty() || !IsValid(Rigid)) return false;
        const FFittedCommunity Grant=*Approved;
        auto* Owner=Host.HostIsland.Get();
        if (!Owner || Owner->GetNetMode()!=NM_Standalone || !Owner->HasAuthority()) return false;
        const auto Visible=[&](const Woods::Bud& B,uint64 Ticket){
            return Plants.Registered(*Owner,B,Ticket,Batch);
        };
        const auto Live=[&](const Bodies::Item& I,uint64 Ticket,uint64 Stamp){
            const auto Current=InstalledLog(Host,Ticket);
            return Current && I.Event==Current->Event && Current->Pose==I.Pose &&
                   Stamp==Host.Receipt && Owner==Host.HostIsland.Get();
        };
        const auto Proposal=Resolve(Rights,Sites,*Log,Free,Allow,Visible,Live);
        if (!Proposal) return false;
        const auto Full=Assemble(Rights.Land,Rights.Trees,Sites,*Proposal,Surface,CheckVolume,Purpose::Deadwood);
        if (!Full || Full->Cavity || FinalSupport(*Full)!=true) return false;
        const auto Fail=[&](){Clear();return false;};
        unsigned Count=0;
        for (const unsigned Code:{Epiphytes,Spall,405u,406u,408u})
        {
            TArray<FTransform> Poses;
            if (Code==Epiphytes) Poses.Add(Bodies::Local(Log->Pose));
            for (const auto& F:Full->Drift)
                if (F.Code==Code)
                {
                    auto T=Bodies::Local(F.Pose);
                    T.SetScale3D(FVector(F.Scale));
                    Poses.Add(T);
                }
            if (Poses.IsEmpty()) return Fail();
            auto* Mesh=Loaded(Code);
            const FString Name=Code==Epiphytes ? FString(FFittedCommunity::Name) :
                Code==Spall ? FString(UTF8_TO_TCHAR(A48::GroundMesh)) :
                FString(TEXT("SM_Litter_"))+UTF8_TO_TCHAR(Piece(Code)->Name);
            if (!IsValid(Mesh) || Mesh->IsCompiling() || !Mesh->HasValidRenderData(true) ||
                Mesh->GetNumLODs()!=4 || Mesh->GetStaticMaterials().Num()!=1 || Mesh->GetPathName()!=
                FString::Printf(TEXT("/Game/UnwrittenLands/Verdant/Arbor/%s.%s"),*Name,*Name) ||
                !IsValid(Mesh->GetMaterial(0)) || Mesh->GetMaterial(0)->GetPathName()!=
                TEXT("/Game/UnwrittenLands/Landscape/M_HerbWind.M_HerbWind") ||
                Verified(Mesh,Rigid,Code)!=true) return Fail();
            if (Code==Epiphytes && !Grant.Matches(Host,Token,Surface,Mesh)) return Fail();
            for (int32 L=0;L<4;++L)
            {
                const int32 Triangles=Mesh->GetNumTriangles(L);
                if (Mesh->GetNumSections(L)!=1 || Triangles<=0 ||
                    (Code==Epiphytes && Triangles!=int32(A48::AttachedTriangles[L])) ||
                    (Code==Spall && Triangles!=int32(A48::GroundTriangles[L]))) return Fail();
            }
            auto* C=NewObject<Bodies::Carrier>(Owner,NAME_None,RF_Transient|RF_DuplicateTransient);
            if (!C) return Fail();
            Layers.Add(C);
            C->SetupAttachment(Owner->GetRootComponent());
            C->SetMobility(Owner->GetRootComponent()->Mobility);
            if (!C->SetStaticMesh(Mesh)) return Fail();
            C->SetMaterial(0,Rigid);
            C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            C->SetCanEverAffectNavigation(false);
            C->SetGenerateOverlapEvents(false);
            C->SetEvaluateWorldPositionOffset(false);
            C->SetEvaluateWorldPositionOffsetInRayTracing(false);
            C->AddInstances(Poses,false,false,false);
            C->RegisterComponent();
            if (!C->IsRegistered() || C->IsQueryCollisionEnabled() || C->GetInstanceCount()!=Poses.Num()) return Fail();
            for (int32 I=0;I<Poses.Num();++I)
            {
                FTransform Actual;
                if (!C->GetInstanceTransform(I,Actual) || !Actual.Equals(Poses[I],.01)) return Fail();
                ++Count;
            }
        }
        if (Count!=Full->Drift.size()+1 || !Rights.Current() || !Live(*Log,Token,Wood) ||
            FinalSupport(*Full)!=true) return Fail();
        auto* Layer=Layers[0].Get();
        if (!IsValid(Layer) || !Grant.Matches(Host,Token,Full->SoilMesh.Stamp.Surface,Layer->GetStaticMesh()))
            return Fail();
        Pair=Grant;
        Bound=Full;
        return true;
    }
};
}
#endif
