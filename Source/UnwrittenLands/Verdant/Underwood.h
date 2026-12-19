#pragma once
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "Biosphere/Regeneration.h"
#include "../Hydrology/WaterQuery.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/StaticMesh.h"
#include "Misc/PackageName.h"

namespace Verdant::Underwood
{
namespace W=Biosphere::Woodland;
using Batch=UHierarchicalInstancedStaticMeshComponent;
inline constexpr int Slots=17;
inline unsigned Code(int K) {return K<14 ? unsigned(K+401) : K==16 ? 518u : unsigned(K+489);}
inline int Class(int K)
{
    if (K<10) return 0;
    if (K<14) return Arbor::Nursery::Forms[K-10].StemClass;
    return Biosphere::Vale::Find(Code(K))->StemClass;
}
inline FString Name(int K)
{
    if (K<10) return FString::Printf(TEXT("Litter_%s"),UTF8_TO_TCHAR(Arbor::Litter::Forms[K].Name));
    if (K<14) return FString::Printf(TEXT("Nursery_%s"),UTF8_TO_TCHAR(Arbor::Nursery::Forms[K-10].Name));
    return FString::Printf(TEXT("Young_%s"),UTF8_TO_TCHAR(Biosphere::Vale::Find(Code(K))->Name));
}

// Each job belongs to one unedited, standalone stand. Read the actual prior
// groups before DetailPass consumes them. Decorations never provide support.
struct FLayer
{
    TArray<FSoftObjectPath> Paths;
    TArray<FVector> Flowers,Large;
    W::Regeneration Work;
    TArray<FTransform> Poses[Slots];
    TWeakObjectPtr<Batch> Pending[Slots];
    TWeakObjectPtr<UMaterialInstanceDynamic> Rigid;
    uint64 Token=0,Hash=14695981039346656037ull;
    int PriorKind=0,PriorSlot=0,Check=0,Upload=0,Total=0,Waiting=0;
    double WorkMs=0.,PeakMs=0.;

    bool Request(TArray<FSoftObjectPath>& Assets)
    {
        const TCHAR* Cmd=FCommandLine::Get();
        if (!FApp::IsUnattended() || !FParse::Param(Cmd,TEXT("WildwoodRegrowth")) ||
            !FParse::Param(Cmd,TEXT("RenderOffscreen")) || !FParse::Param(Cmd,TEXT("WaymarkTest")) ||
            !FParse::Param(Cmd,TEXT("SaveToUserDir")) || FParse::Param(Cmd,TEXT("HomesteadTrial")) ||
            FParse::Param(Cmd,TEXT("IngenuityField")) || FParse::Param(Cmd,TEXT("LoadWaymark"))) return false;
        for (int I=0;I<14;++I)
        {
            const FString Leaf=TEXT("SM_")+Name(I);
            const FString Package=TEXT("/Game/UnwrittenLands/Verdant/Arbor/")+Leaf;
            if (!FPackageName::DoesPackageExist(Package)) return false;
            Paths.Emplace(Package+TEXT(".")+Leaf);
        }
        Assets.Append(Paths);
        return true;
    }

    void Retire()
    {
        for (auto& Ref:Pending)
            if (auto* B=Ref.Get()) B->DestroyComponent();
    }

    template<class Stand>
    bool Fit(const Stand& S,const W::World& Terrain,const W::Bud& B)
    {
        for (const auto& V:Large)
            if (FMath::Square(B.X-V.X)+FMath::Square(B.Y-V.Y)<=FMath::Square(B.RadiusM+V.Z)) return true;
        if (S.OnStone(B.X,B.Y,B.RadiusM)) return true;
        const double Z=S.Ground(B.X,B.Y);
        if (Z<=1.20+B.MaxGrade*B.SupportM*1.415+B.ReliefM || S.Floodplain(B.X,B.Y,Z)) return true;
        const FVector Local=FVector(B.X,B.Y,Z)*100.;
        // Reject refined cells and cuts using the live triangle index. The
        // clipped-face residual then bounds every buried point of the model.
        if (!S.Owner->SupportsRootCone(FTransform(Local-FVector(0.,0.,.1)),100.*B.RadiusM,1.)) return true;
        const auto Hit=W::DryContact(Terrain,B,Z,true);
        if (!Hit) return true;
        const auto Sample=Confluence::At(*S.Owner.Get(),S.Origin.TransformPosition(Local));
        if (Sample.World!=S.World || Sample.Body!=Confluence::EBody::Dry) return true;
        const int K=B.Code<501 ? int(B.Code)-401 : B.Code==518 ? 16 : int(B.Code)-489;
        if (K<0 || K>=Slots || Code(K)!=B.Code || Class(K)!=B.StemClass) return false;
        const auto Q=FRotationMatrix::MakeFromZX(FVector(-Hit->East,-Hit->North,1.).GetSafeNormal(),
            FRotator(0.,B.Yaw,0.).Vector()).ToQuat();
        Poses[K].Emplace(Q,Local,FVector(B.Size));
        Hash=((Hash^B.Id)*1099511628211ull^B.Code)*1099511628211ull;
        ++Total;
        return true;
    }

    template<class Stand>
    bool Send(Stand& S,int K,int Original)
    {
        if (Poses[K].IsEmpty()) return true;
        auto* Mesh=K<14 ? Cast<UStaticMesh>(Paths[K].ResolveObject()) : S.ArtFor(Original+int(Code(K))-501);
        if (!Mesh || Mesh->IsCompiling() || !Mesh->HasValidRenderData(true) || Mesh->GetNumLODs()!=4 ||
            Mesh->GetStaticMaterials().Num()!=1 || Mesh->GetMaterial(0)!=S.HerbBase.Get()) return false;
        for (int L=0;L<4;++L) if (Mesh->GetNumSections(L)!=1 || Mesh->GetNumTriangles(L)<=0) return false;
        const int Stem=Class(K);
        auto* Mat=Stem ? S.Stems[Stem-1].Get() : Rigid.Get();
        if (!Stem && !Mat)
        {
            Mat=UMaterialInstanceDynamic::Create(S.HerbBase.Get(),S.Owner.Get());
            if (!Mat) return false;
            Mat->SetScalarParameterValue(TEXT("StemClass"),0.f);
            Mat->SetScalarParameterValue(TEXT("Response"),0.f);
            Rigid=Mat;
            S.Weather(true);
        }
        if (!Mat) return false;
        auto* Group=NewObject<Batch>(S.Owner.Get(),NAME_None,RF_Transient|RF_DuplicateTransient);
        Pending[K]=Group;
        Group->SetupAttachment(S.Owner->GetRootComponent());
        Group->SetVisibility(false);
        Group->SetStaticMesh(Mesh);
        Group->SetMaterial(0,Mat);
        Group->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Group->SetCanEverAffectNavigation(false);
        Group->SetCastShadow(false);
        Group->SetEvaluateWorldPositionOffset(Stem!=0);
        Group->SetCullDistances(Stem ? 2600 : 1450,Stem ? 3700 : 2300);
        Group->InstancingRandomSeed=int32(Coast::Scramble(S.Field.Seed^Code(K))&0x7ffffffeu)+1;
        Group->AddInstances(Poses[K],false,false,false);
        Group->RegisterComponent();
        return Group->IsRegistered() && Group->GetInstanceCount()==Poses[K].Num();
    }

    enum class Result { Pending, Failed, Done };
    template<class Stand>
    Result Advance(Stand& S,int First,int Original,int End,double Start)
    {
        const auto* Trees=S.Owner->ReadyCanopy();
        const auto* Terrain=S.Owner->ReadyValley();
        if (!Trees || !Terrain || !S.ValeReady || !S.HerbBase.IsValid() || S.World!=S.Owner->WorldId ||
            S.Digest!=Terrain->Digest || S.Revision!=1 || S.Owner->AuthoredRevision!=1 ||
            S.Owner->GetNetMode()!=NM_Standalone || S.Spikes!=Flowers.Num() || Paths.Num()!=14)
            return Result::Failed;
        const auto TimeLeft=[&](){return FPlatformTime::Seconds()-Start<.00085;};
        const auto Group=[&](int K)->const TArray<FTransform>&
        {
            return K<Original ? S.Plants[K] : S.ValePlants[K-Original];
        };
        if (!Token)
        {
            static uint64 Serial=0;
            Token=++Serial;
            PriorKind=First;
            int Expected=Flowers.Num();
            for (int K=First;K<End;++K) Expected+=Group(K).Num();
            if (Expected<S.Flowers || !Work.Begin(*Trees,*Terrain,Token,Expected)) return Result::Failed;
        }
        if (!Work.Current(*Trees,*Terrain,Token)) return Result::Failed;
        while (PriorKind<=End && TimeLeft())
        {
            const int K=PriorKind;
            const int N=K==End ? Flowers.Num() : Group(K).Num();
            const int Stop=FMath::Min(N,PriorSlot+64);
            auto* Mesh=K<Original && N ? S.ArtFor(K) : nullptr;
            if (K<Original && N && !Mesh) return Result::Failed;
            const auto Bounds=Mesh ? Mesh->GetBoundingBox() : FBox(ForceInit);
            for (;PriorSlot<Stop;++PriorSlot)
            {
                FVector Disk;
                if (K==End) Disk=Flowers[PriorSlot];
                else
                {
                    const auto& Pose=Group(K)[PriorSlot];
                    const auto P=Pose.GetLocation()*.01;
                    const auto Scale=Pose.GetScale3D();
                    double R;
                    if (K>=Original)
                        R=Scale.X*Biosphere::Vale::Forms[K-Original].TiltedRadiusM;
                    else
                    {
                        const auto Box=Bounds.TransformBy(Pose);
                        R=.01*((Box.GetCenter()-Pose.GetLocation()).Size2D()+Box.GetExtent().Size2D());
                        if (S.Motion[K]) R+=.36;
                    }
                    Disk=FVector(P.X,P.Y,R);
                }
                if (Disk.Z>3.) Large.Add(Disk);
                if (!Work.Keep(Disk.X,Disk.Y,FMath::Min(Disk.Z,3.))) return Result::Failed;
            }
            if (PriorSlot==N) {++PriorKind;PriorSlot=0;}
        }
        if (PriorKind<=End) return Result::Pending;
        while (!Work.Ready() && TimeLeft())
            if (!Work.Step(*Trees,*Terrain,Token,16)) return Result::Failed;
        if (!Work.Ready()) return Result::Pending;
        const auto Rows=Work.Resolve(*Trees,*Terrain,Token);
        if (!Rows) return Result::Failed;
        while (Check<int(Rows->size()) && TimeLeft())
        {
            const int Stop=FMath::Min(Check+8,int(Rows->size()));
            for (;Check<Stop;++Check)
                if (!Fit(S,*Terrain,(*Rows)[Check])) return Result::Failed;
        }
        if (Check<int(Rows->size()) || !TimeLeft()) return Result::Pending;
        if (Upload<Slots)
        {
            const int K=Upload++;
            return Send(S,K,Original) ? Result::Pending : Result::Failed;
        }
        for (int K=0;K<Slots;++K)
        {
            if (Poses[K].IsEmpty()) continue;
            const auto* B=Pending[K].Get();
            if (!B || !B->IsRegistered() || B->GetInstanceCount()!=Poses[K].Num()) return Result::Failed;
            if (B->IsAsyncBuilding() || !B->IsTreeFullyBuilt() || B->IsPSOPrecaching())
                return ++Waiting<240 ? Result::Pending : Result::Failed;
        }
        return Total ? Result::Done : Result::Failed;
    }
};
}
#endif
