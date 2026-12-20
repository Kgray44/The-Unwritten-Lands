#pragma once
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "Rib3303.h"
#include "StaticMeshResources.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/PackageName.h"
#include "UObject/Package.h"
#include "UObject/UObjectGlobals.h"
#include "PhysicsEngine/BodyInstance.h"
#include "PhysicsEngine/BodySetup.h"
#include "PhysicsEngine/SphylElem.h"

namespace Verdant::Relics::Bodies
{
inline FVector Vector(Point P){return FVector(P.X,P.Y,P.Z);}
inline FTransform Local(const Frame& F)
{
    return FTransform(FRotationMatrix::MakeFromXZ(Vector(F.Forward),Vector(F.Up)).ToQuat(),100.*Vector(F.Origin));
}
// Only an isolated commandlet or the unattended 3303 trial can use
// the separate 7901 surface. Its package never replaces a 3303 mesh.
inline bool RootBark()
{
    static const bool Enabled=Trial3303::Selected && FApp::IsUnattended() &&
        FParse::Param(FCommandLine::Get(),TEXT("WoodlandRootBark")) &&
        FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")) &&
        !FPlatformMisc::GetEnvironmentVariable(TEXT("UNWRITTEN_REVIEW_YIELD")).IsEmpty() &&
        (IsRunningCommandlet() || (FParse::Param(FCommandLine::Get(),TEXT("WaymarkTest")) &&
                                  FParse::Param(FCommandLine::Get(),TEXT("SaveToUserDir"))));
    return Enabled;
}
inline FString Path(unsigned Code,bool Prepared=true)
{
    const auto* Profile=Art::Find(Code);
    if (!Profile || !For(Code)) return {};
    const char* Stem=Code==Undercut && RootBark() ? "SM_Blowdown_UndercutBark" :
        Trial3303::Source(Code,Profile->Mesh);
    const FString Name=FString(UTF8_TO_TCHAR(Stem))+(Prepared ? TEXT("_Physical") : TEXT(""));
    return FString::Printf(TEXT("/Game/UnwrittenLands/Verdant/%s/%s.%s"),
        Prepared ? TEXT("Relics") : TEXT("Arbor"),*Name,*Name);
}
inline bool Geometry(UStaticMesh* Mesh,unsigned Code,bool Prepared)
{
    if (!IsValid(Mesh) || !For(Code) || Mesh->GetPathName()!=Path(Code,Prepared) ||
        Mesh->IsCompiling() || !Mesh->HasValidRenderData(true) || Mesh->GetNumLODs()!=4 ||
        Mesh->GetStaticMaterials().Num()!=1 || !Mesh->GetMaterial(0)) return false;
    const auto& Spec=*Art::Find(Code);
    const FString Name=UTF8_TO_TCHAR(Spec.Material);
    if (Mesh->GetMaterial(0)->GetPathName()!=
        FString::Printf(TEXT("/Game/UnwrittenLands/Verdant/Arbor/%s.%s"),*Name,*Name)) return false;
    for (int32 L=0;L<4;++L)
        if (Mesh->GetNumSections(L)!=1 || Mesh->GetNumTriangles(L)!=int32(Spec.Triangles[L])) return false;
    return true;
}

// Editor-only preflight. Check each resident position before any copy,
// body mutation or activation. Do not put a mesh scan in Current/Ready.
// No LOD forcing. A missing tier or discarded CPU data prevents staging.
struct FBarkMiss
{
    int32 Tier=INDEX_NONE;
    uint32 Index=0;
    Point LocalM{};
    int32 Face=INDEX_NONE;
    unsigned FoundTips=0;
    double RibCm=0.;
};
inline bool BarkFits(UStaticMesh* Mesh,unsigned Code,bool Prepared,FBarkMiss& Miss)
{
    Miss={};
    if (!IsInGameThread() || !Geometry(Mesh,Code,Prepared) || !Covered(Code)) return false;
    const auto* Data=Mesh->GetRenderData();
    if (!Data || Data->LODResources.Num()!=4 || Data->GetCurrentFirstLODIdx(0)!=0) return false;
    const auto& Body=*For(Code);
    for (int32 L=0;L<4;++L)
    {
        Miss.Tier=L;
        const auto& Tier=Data->LODResources[L];
        const auto& Positions=Tier.VertexBuffers.PositionVertexBuffer;
        const uint32 Count=Positions.GetNumVertices();
        if (!Positions.GetAllowCPUAccess() || !Positions.GetVertexData() ||
            !Count || Count>3u*Art::Find(Code)->Triangles[L]) return false;
        if (Trial3303::Selected && (Code==Uprooted || Code==Undercut))
        {
            if (!Tier.IndexBuffer.GetAllowCPUAccess() || Tier.Sections.Num()!=1) return false;
            const auto Index=Tier.IndexBuffer.GetArrayView();
            const auto& Section=Tier.Sections[0];
            if (Section.FirstIndex || Section.NumTriangles!=Art::Find(Code)->Triangles[L] ||
                uint32(Index.Num())!=3u*Section.NumTriangles) return false;
            const auto Lip=Art::Find(Code)->Mouth;
            Trial3303::Sight Eye;
            for (uint32 F=0;F<Section.NumTriangles;++F)
            {
                Point P[3];
                for (uint32 J=0;J<3;++J)
                {
                    const uint32 I=Index[int32(F*3+J)];
                    if (I>=Count) return false;
                    const auto& V=Positions.VertexPosition(I);
                    P[J]={V.X-100.*Lip.X,V.Y-100.*Lip.Y,V.Z};
                }
                Eye.Add(P[0],P[1],P[2]);
            }
            Miss.RibCm=Eye.FirstCm;
            if (!Eye.Matches(unsigned(L))) return false;
        }
        if (Code==Uprooted)
        {
            if (!Tier.IndexBuffer.GetAllowCPUAccess() || Tier.Sections.Num()!=1) return false;
            const auto Indices=Tier.IndexBuffer.GetArrayView();
            const auto& S=Tier.Sections[0];
            if (S.FirstIndex!=0 || S.NumTriangles!=Art::Find(Code)->Triangles[L] ||
                uint32(Indices.Num())!=3u*S.NumTriangles) return false;
            TArray<uint64> Masks;
            Masks.SetNumUninitialized(int32(Count));
            const auto ToMetres=[&](uint32 I){
                const auto& V=Positions.VertexPosition(I);
                return Point{.01*V.X,.01*V.Y,.01*V.Z};
            };
            for (uint32 I=0;I<Count;++I)
            {
                const auto P=ToMetres(I);
                const auto Bits=Trial3302::Cover(P);
                if (!Bits) {Miss.Index=I;Miss.LocalM=P;return false;}
                Masks[int32(I)]=Bits;
            }
            for (int32 I=0;I<Indices.Num();I+=3)
            {
                Miss.Face=I/3;
                const uint32 A=Indices[I],B=Indices[I+1],C=Indices[I+2];
                if (A>=Count || B>=Count || C>=Count || A==B || B==C || C==A) return false;
                if (!L && Miss.FoundTips!=255u)
                    for (uint32 J:{A,B,C})
                    {
                        const auto& V=Positions.VertexPosition(J);
                        Miss.FoundTips|=Trial3302::Tip({V.X,V.Y,V.Z});
                    }
                const auto X=Masks[int32(A)],Y=Masks[int32(B)],Z=Masks[int32(C)];
                if (!(X&Y&Z) && !Trial3302::Split(ToMetres(A),ToMetres(B),ToMetres(C),X,Y,Z))
                    return false;
            }
            if (Miss.FoundTips!=255u) return false;
            Miss.Face=INDEX_NONE;
            continue;
        }
        for (uint32 I=0;I<Count;++I)
        {
            const auto& V=Positions.VertexPosition(I);
            const Point P{.01*V.X,.01*V.Y,.01*V.Z};
            if (!WithinReach(Body,P)) {Miss.Index=I;Miss.LocalM=P;return false;}
        }
    }
    Miss={};
    return true;
}

inline FKSphylElem Shape(const Capsule& C)
{
    const FVector A=100.*Vector(C.A),B=100.*Vector(C.B);
    FKSphylElem E;
    E.Center=(A+B)*.5;
    E.Rotation=FRotationMatrix::MakeFromZ(B-A).Rotator();
    E.Length=float((B-A).Size());
    E.Radius=float(C.Radius*100.);
    return E;
}
inline bool Matches(UStaticMesh* Mesh,unsigned Code)
{
    if (!Geometry(Mesh,Code,true)) return false;
    const auto* Setup=Mesh->GetBodySetup();
    if (!Setup || Setup->GetOuter()!=Mesh || Setup->CollisionTraceFlag!=CTF_UseSimpleAsComplex) return false;
    const auto& G=Setup->AggGeom;
    const auto& Body=*For(Code);
    if (G.GetElementCount()!=int32(Body.Count) || G.SphylElems.Num()!=int32(Body.Count)) return false;
    int32 I=0;
    for (const auto& C:Body.All())
    {
        const auto& E=G.SphylElems[I++];
        const FVector Axis=E.Rotation.Quaternion().GetAxisZ()*(.5*E.Length);
        if (E.GetCollisionEnabled()!=ECollisionEnabled::QueryAndPhysics || !(FMath::Abs(E.Radius-C.Radius*100.)<.001) ||
            !(E.Center-Axis).Equals(100.*Vector(C.A),.001) ||
            !(E.Center+Axis).Equals(100.*Vector(C.B),.001)) return false;
    }
    return true;
}

// Native authoring step 1. One unsaved package per approved form.
// Complete any asynchronous mesh compilation before step 2. The caller
// owns the editor transaction, asset registry and explicit save policy.
inline UStaticMesh* StageCopy(UStaticMesh* Source,unsigned Code)
{
    FBarkMiss Miss;
    if (!IsInGameThread() || FApp::IsGame() || !BarkFits(Source,Code,false,Miss)) return nullptr;
    const FString Target=Path(Code);
    const FString PackageName=FPackageName::ObjectPathToPackageName(Target);
    if (FindPackage(nullptr,*PackageName) || FPackageName::DoesPackageExist(PackageName)) return nullptr;
    auto* Package=CreatePackage(*PackageName);
    if (!Package) return nullptr;
    const FName Name(*FPackageName::GetLongPackageAssetName(PackageName));
    auto* Copy=Cast<UStaticMesh>(StaticDuplicateObject(Source,Package,Name,
        EObjectFlags(RF_AllFlags & ~RF_WasLoaded)));
    if (!Copy || Copy==Source || Copy->GetPathName()!=Target) return nullptr;
    Copy->SetFlags(RF_Public|RF_Standalone|RF_Transactional);
    return Copy;
}

// Authoring operation only. Core supplies an unsaved, newly duplicated
// native derivative in the private leaf, after checking the destination
// is unoccupied. Never mutate the original mesh, cook at runtime or save.
inline bool AuthorNew(UStaticMesh* Source,UStaticMesh* Copy,unsigned Code)
{
    FBarkMiss Miss;
    if (!IsInGameThread() || FApp::IsGame() || !BarkFits(Source,Code,false,Miss) ||
        !BarkFits(Copy,Code,true,Miss) || Copy->HasAnyFlags(RF_WasLoaded) ||
        Copy->GetMaterial(0)!=Source->GetMaterial(0)) return false;
    if (!Copy->GetBodySetup()) Copy->CreateBodySetup();
    auto* Setup=Copy->GetBodySetup();
    if (!Setup || Setup==Source->GetBodySetup() || Setup->GetOuter()!=Copy ||
        Setup->AggGeom.GetElementCount()!=0) return false;
    Copy->Modify();
    Setup->Modify();
    for (const auto& C:For(Code)->All()) Setup->AggGeom.SphylElems.Add(Shape(C));
    Setup->CollisionTraceFlag=CTF_UseSimpleAsComplex;
    Setup->InvalidatePhysicsData();
    Copy->PostEditChange();
    Copy->MarkPackageDirty();
    return true; // require Matches after compilation and again after reload
}

using Carrier=UInstancedStaticMeshComponent;
namespace Live
{
// Repeat once per component per read. Never carry a result across frames.
inline bool Component(Carrier* C,unsigned Code)
{
    if (!IsInGameThread() || !IsValid(C) || !C->IsRegistered() || !C->IsVisible() ||
        !C->GetOwner() ||
        C->GetAttachParent()!=C->GetOwner()->GetRootComponent() ||
        !C->GetRelativeTransform().Equals(FTransform::Identity,.0001) ||
        !C->GetComponentScale().Equals(FVector::OneVector,.0001) ||
        !Matches(C->GetStaticMesh(),Code) || C->GetCollisionObjectType()!=ECC_WorldStatic ||
        C->GetCollisionEnabled()!=ECollisionEnabled::QueryAndPhysics ||
        C->GetCollisionResponseToChannel(ECC_Pawn)!=ECR_Block ||
        C->GetCollisionResponseToChannel(ECC_Visibility)!=ECR_Block ||
        C->GetCollisionResponseToChannel(ECC_Camera)!=ECR_Block) return false;
    return true;
}
inline bool Instance(Carrier* C,int32 Index,const Frame& Pose)
{
    if (Index<0 || Index>=C->GetInstanceCount()) return false;
    const FTransform Expected=Local(Pose);
    FTransform Actual;
    if (!C->GetInstanceTransform(Index,Actual) || !Actual.Equals(Expected,.01)) return false;
    const auto* Body=C->GetBodyInstance(NAME_None,false,Index);
    if (!Body || !Body->IsValidBodyInstance()) return false;
    const FTransform Wanted=Expected*C->GetComponentTransform();
    const FTransform WorldPose=Body->GetUnrealWorldTransform();
    return WorldPose.GetLocation().Equals(Wanted.GetLocation(),.1) &&
           WorldPose.GetRotation().Equals(Wanted.GetRotation(),.0001);
}
}
inline bool Installed(Carrier* C,int32 Index,unsigned Code,const Frame& Pose)
{
    return Live::Component(C,Code) && Live::Instance(C,Index,Pose);
}
inline bool Known(const Den& D)
{
    if (D.Receipt==RidgeReceipt)
        return D.Event==4594939381946090542ull && D.Tree==876186173464ull && D.Key==2388174875u;
    if (D.Receipt!=0x935b84b7db428fe9ull) return false;
    return (D.Event==10167019767438754ull && D.Tree==876188467258ull && D.Key==2712963596u) ||
           (D.Event==4775490795692595488ull && D.Tree==876185714713ull && D.Key==1941026589u) ||
           (D.Event==10174350292858682885ull && D.Tree==876181848152ull && D.Key==1394687182u);
}
inline bool Ready(const Den& D,Carrier* C,int32 Instance)
{
    return Known(D) &&
           D.Token>D.SourceToken && D.SourceToken && D.Receipt &&
           D.WidthM==.42 && D.HeightM==.44 && D.DepthM==.82 && D.TurnRadiusM==.23 &&
           Installed(C,Instance,Undercut,D.Pose);
}

struct FGroup
{
    TWeakObjectPtr<Carrier> Component;
    TWeakObjectPtr<UMaterialInstanceDynamic> Material;
    std::vector<Item> Items;
};
struct FHost
{
    FHost()=default;
    FHost(const FHost&)=delete;
    FHost& operator=(const FHost&)=delete;
    std::vector<FGroup> Groups;
    TWeakObjectPtr<AActor> HostIsland;
    uint64 Receipt=0;
    uint64 Generation=0;

    // WithdrawWarrens must run before any instance or ticket disappears.
    template<class Withdraw>
    void Clear(const Withdraw& Revoke)
    {
        check(IsInGameThread());
        if (Generation) Revoke(Generation);
        for (auto& G:Groups) if (auto* C=G.Component.Get()) C->DestroyComponent();
        Groups.clear();
        HostIsland.Reset();
        Receipt=0;
        Generation=0;
    }
    bool Wetness(float Value)
    {
        if (!(Value>=0.f && Value<=1.f)) return false;
        for (const auto& G:Groups)
        {
            auto* M=G.Material.Get();
            if (!M) return false;
            M->SetScalarParameterValue(TEXT("Wetness"),Value);
        }
        return true;
    }
    // Read only on the game thread. Check the complete stage before
    // handing any den references to Wilds. No separate proxy actors.
    bool Current(uint64 Ticket) const
    {
        if (!IsInGameThread() || !HostIsland.IsValid() || !Receipt || !Ticket || Ticket!=Generation || Groups.empty()) return false;
        for (const auto& G:Groups)
        {
            auto* C=G.Component.Get();
            if (!C || C->GetOwner()!=HostIsland.Get() || !G.Material.IsValid() || C->GetMaterial(0)!=G.Material.Get() ||
                C->GetInstanceCount()!=int32(G.Items.size())) return false;
            if (G.Items.empty()) return false;
            const unsigned Code=G.Items.front().Form;
            if (!Live::Component(C,Code)) return false;
            int32 Index=0;
            for (const auto& I:G.Items)
                if (I.Form!=Code || !Live::Instance(C,Index++,I.Pose)) return false;
        }
        return true;
    }

    // Supply exactly the value returned by Prepare on this generation.
    // Rights also rechecks the final post-plant floor, Large, host edits,
    // live dry route, nearby players and every independent body veto.
    // Use preloaded derivatives only. No yielding between stage and Admit.
    template<class Assets,class Rights,class Admit,class Withdraw>
    bool Install(AActor& Island,unsigned ForestVersion,const FirstGrowth::Candidates& Sites,const std::vector<Item>& Prepared,
                 uint64 Ticket,float Wet,const Assets& Loaded,const Rights& Permit,
                 const Admit& Confirm,const Withdraw& Revoke)
    {
        if (!IsInGameThread() || ForestVersion!=2 || Generation || !Groups.empty() || !Island.GetWorld() ||
            !Island.GetWorld()->IsGameWorld() || Island.GetNetMode()!=NM_Standalone ||
            !Island.HasAuthority() || !Island.GetRootComponent() || Ticket<=Sites.Token ||
            !FParse::Param(FCommandLine::Get(),TEXT("WoodlandFirst")) ||
            !FParse::Param(FCommandLine::Get(),TEXT("WoodlandEarly")) ||
            !FParse::Param(FCommandLine::Get(),TEXT("WoodlandFreshSurvey")) ||
            !Exact(Sites) || Prepared.size()!=Sites.Frame.Groups || !(Wet>=0.f && Wet<=1.f)) return false;
        std::size_t K=0;
        for (const auto& A:Sites.Arches)
        {
            const auto& I=Prepared[K++];
            const Den Expected{A.Id,A.TreeId,Ticket,Sites.Frame.Expected,Sites.Token,A.Key,A.Bed.Pose,.42,.44,.82,.23};
            if (I.Event!=A.Id || I.Form!=Undercut || I.Pose!=A.Bed.Pose || I.Shelter!=Expected ||
                A.Id==Removed || A.Key==1103724533) return false;
        }
        for (const auto& E:Sites.Logs)
        {
            const auto& I=Prepared[K++];
            if (I.Event!=E.Id || I.Form!=E.Code || I.Pose!=E.Bed.Pose || I.Shelter || !For(I.Form)) return false;
        }
        for (const auto& I:Prepared) if (Permit(I,Ticket)!=true) return false;

        Generation=Ticket;
        HostIsland=&Island;
        Receipt=Sites.Frame.Expected;
        const auto Fail=[&](){Clear(Revoke);return false;};
        for (const unsigned Code:{Uprooted,Hollow,Undercut})
        {
            FGroup Group;
            TArray<FTransform> Poses;
            for (const auto& I:Prepared)
                if (I.Form==Code)
                {
                    Group.Items.push_back(I);
                    Poses.Add(Local(I.Pose));
                }
            if (Poses.IsEmpty()) continue;
            auto* Mesh=Loaded(Code);
            FBarkMiss Miss;
            if (!Matches(Mesh,Code) || !BarkFits(Mesh,Code,true,Miss)) return Fail();
            auto* C=NewObject<Carrier>(&Island,NAME_None,RF_Transient|RF_DuplicateTransient);
            if (!C) return Fail();
            Group.Component=C;
            auto& G=Groups.emplace_back(std::move(Group));
            C->SetupAttachment(Island.GetRootComponent());
            C->SetMobility(Island.GetRootComponent()->Mobility);
            if (!C->SetStaticMesh(Mesh)) return Fail();
            auto* M=UMaterialInstanceDynamic::Create(Mesh->GetMaterial(0),C);
            if (!M) return Fail();
            G.Material=M;
            M->SetScalarParameterValue(TEXT("Response"),0.f);
            M->SetScalarParameterValue(TEXT("Wetness"),Wet);
            C->SetMaterial(0,M);
            C->SetEvaluateWorldPositionOffset(false);
            C->SetEvaluateWorldPositionOffsetInRayTracing(false);
            C->SetCanEverAffectNavigation(false);
            C->SetCollisionProfileName(TEXT("BlockAll"));
            C->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
            C->SetGenerateOverlapEvents(false);
            C->CanCharacterStepUpOn=ECB_Yes;
            C->AddInstances(Poses,false,false,false);
            C->RegisterComponent();
        }
        if (!Current(Ticket) || (!Sites.Arches.empty() && Confirm(*this,Ticket)!=true)) return Fail();
        return true;
    }
};

template<class Visit>
bool VisitDens(const FHost& Host,uint64 Ticket,const Visit& Emit)
{
    if (!Host.Current(Ticket)) return false;
    for (const auto& G:Host.Groups)
        for (std::size_t I=0;I<G.Items.size();++I)
            if (const auto& D=G.Items[I].Shelter)
            {
                if (D->Token!=Ticket || !Ready(*D,G.Component.Get(),int32(I))) return false;
                Emit(*D,G.Component.Get(),int32(I));
            }
    return true;
}
}
#endif
