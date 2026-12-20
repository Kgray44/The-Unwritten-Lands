#pragma once
#include "SurveyFloor.h"
#include "../Verdant/Biosphere/ForestSurface.h"
#include "../Verdant/Biosphere/SurveyPatches.h"
#include "../Verdant/Terra/ProvincePassage.h"
#include "../Horizon.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Misc/PackageName.h"
#include "UObject/SoftObjectPath.h"
#include "Materials/MaterialInstanceDynamic.h"
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "CanopyReadback.h"
#endif

namespace Living::SurveyFloor
{
namespace P=Verdant::Biosphere::ForestTiles::SurveyPatches;
namespace R=Verdant::Biosphere::ForestTiles::Registered;
namespace Passage=Terra::Province::Passage;

// Survey Origin is an absolute translation, not the moving camera transform.
// Pivot is in island metres. All three axes already include the signed size.
inline FVector Vector(R::Vector v) { return FVector(v.X,v.Y,v.Z); }
inline FTransform Place(const R::Frame& p)
{
    return FTransform(FMatrix(Vector(p.X),Vector(p.Y),Vector(p.Z),Vector(p.Pivot)*100.));
}
inline std::optional<R::Frame> Measure(const FMatrix& m,const FVector& origin)
{
    if (m.ContainsNaN()) return {};
    const auto axis=[](FVector v)->R::Vector{return {v.X,v.Y,v.Z};};
    return R::Frame{axis((m.GetOrigin()-origin)*.01),axis(m.GetScaledAxis(EAxis::X)),
                    axis(m.GetScaledAxis(EAxis::Y)),axis(m.GetScaledAxis(EAxis::Z))};
}

inline FString Path(unsigned k)
{
    const FString Tail=UTF8_TO_TCHAR(Palette[k].Package);
    FString Folder,Leaf;
    if (!Tail.Split(TEXT("/"),&Folder,&Leaf)) return {};
    return TEXT("/Game/UnwrittenLands/Verdant/")+Tail+TEXT(".")+Leaf;
}
inline bool Approved(UStaticMesh* mesh,unsigned k)
{
    if (!IsValid(mesh) || mesh->IsCompiling() || !mesh->HasValidRenderData(true) ||
        mesh->GetPathName()!=Path(k) || mesh->GetNumLODs()!=4 ||
        mesh->GetStaticMaterials().Num()!=1 || !IsValid(mesh->GetMaterial(0)) ||
        mesh->GetMaterial(0)->GetPathName()!=TEXT("/Game/UnwrittenLands/Landscape/M_HerbWind.M_HerbWind"))
        return false;
    const auto& f=Palette[k];
    for (int32 l=0;l<4;++l)
    {
        const int32 n=mesh->GetNumTriangles(l);
        if (mesh->GetNumSections(l)!=1 || n<=0 ||
            (f.StemClass==1 && unsigned(n)!=Verdant::Arbor::Brushwood::Find(f.Code)->Triangles[l]) ||
            (f.StemClass==3 && unsigned(n)!=Verdant::Biosphere::Vale::Find(f.Code)->Triangles[l])) return false;
    }
    return true;
}

// Called after both existing grove installs and the normal bed registration.
// Read is the same map + collision lookup used by the walker. Never accept a
// coarser fan or a missing water bound. No extra collision body or trace.
template<class Contact>
bool Dry(const Contact& c,const P::Plant& p,const R::Frame& frame)
{
    const auto& q=frame.Pivot;
    const auto radius=std::max(p.SupportM,p.RadiusM)+.002;
    const auto dry=Passage::Check(c.Ground,c.Key,q.X,q.Y,q.X,q.Y,radius,
        [&](auto k,const auto& a){return c.Read(k,a);},
        [&](auto k,const auto& t){return c.Bound(k,t);},
        [&](auto k){return c.Current(k);});
    return dry && dry->Dry(c.Key,.01);
}

class FDisplay final
{
    using ISM=UInstancedStaticMeshComponent;
    TWeakObjectPtr<AActor> Owner;
    TWeakObjectPtr<ISM> Groups[Kinds];
    TWeakObjectPtr<UStaticMesh> Models[Kinds];
    TWeakObjectPtr<UMaterialInstanceDynamic> Materials[4];
    FVector Origin=FVector::ZeroVector;
    List Order{};
    P::Key Stamp{};
    Terra::Province::Upper::Key Map{};
    bool Visible=false;

    ISM* Get(unsigned k) const
    {
        auto* g=Groups[k].Get();
        if (!g || !Owner.IsValid() || g->GetOwner()!=Owner.Get() || !g->IsRegistered() ||
            g->GetInstanceCount()!=int32(Order.Counts[k]) ||
            !g->GetComponentTransform().Equals(FTransform(Origin),.001) ||
            g->GetCollisionEnabled()!=ECollisionEnabled::NoCollision ||
            !Models[k].IsValid() || g->GetStaticMesh()!=Models[k].Get() ||
            !Materials[Palette[k].StemClass].IsValid() ||
            g->GetMaterial(0)!=Materials[Palette[k].StemClass].Get() ||
            g->IsVisible()!=Visible || g->bHiddenInGame) return nullptr;
        return g;
    }

    std::optional<R::Frame> Native(const Slot& s) const
    {
        FTransform actual;
        auto* g=Get(s.Group);
        if (!g || !g->GetInstanceTransform(int32(s.Item),actual,true) || !actual.IsValid()) return {};
        return Measure(actual.ToMatrixWithScale(),Origin);
    }

    template<class Contact>
    bool Current(const P::Plan& plan,const Contact& c) const
    {
        const auto& a=Stamp.Adults;
        return Owner.IsValid() && c.Key==Map && c.Current(Map) && Map.Matches(c.Ground) &&
            a.Population.Layout==Map.Layout && a.Population.Terrain==Map.Terrain &&
            a.Population.Water==Map.Water && a.Population.Seed==c.Ground.Seed() &&
            (a.Revision==Verdant::Arbor::SpurGrove::Art::Full ||
             a.Revision==Verdant::Arbor::SpurGrove::Art::River) && plan.Current(Stamp);
    }

#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    struct FReceipt
    {
        TArray<CanopyReview::FSlot> Slots;
        TArray<FMatrix> Frames;
        bool Done=false;
    };
    TSharedPtr<FReceipt> Pending;
    bool Submitted=false;

    bool Locate(unsigned i,CanopyReview::FSlot& out) const
    {
        const auto& s=Order.Ordinal[i];
        auto* g=Get(s.Group);
        if (!g || g->IsPSOPrecaching()) return false;
        out={g->GetPrimitiveSceneId(),g->GetRenderIndex(int32(s.Item)),g->GetInstanceCount()};
        return out.Component.IsValid() && out.Row>=0 && out.Row<out.Count;
    }
#endif

public:
    template<class Contact>
    bool Registered(const P::Plan& plan,const Contact& c) const
    {
        return Visible && Current(plan,c) &&
            Check(plan,Stamp,Order,[&](unsigned,const Slot& s){return Native(s);},
                [&](const auto& p,const auto& frame){return Dry(c,p,frame);});
    }
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    template<class Visit>
    bool ForEachWind(AActor& Host,Visit&& Update) const
    {
        if (!Visible) return true;
        if (Owner.Get()!=&Host) return false;
        for (unsigned k=0;k<Kinds;++k)
            if (Order.Counts[k] && !Get(k)) return false;
        for (const auto& Ref:Materials)
            if (auto* M=Ref.Get())
            {
                if (M->GetOuter()!=&Host) return false;
                Update(*M);
            }
        return true;
    }
#endif
    FDisplay()=default;
    FDisplay(const FDisplay&)=delete;
    FDisplay& operator=(const FDisplay&)=delete;

    // The transient survey actor owns successful groups. Drop before actor
    // destruction, on a failed handoff or if the host revokes its approval.
    void Clear()
    {
        check(IsInGameThread());
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        Pending.Reset();
        Submitted=false;
#endif
        for (auto& ref:Groups)
        {
            if (auto* g=ref.Get()) g->DestroyComponent();
            ref.Reset();
        }
        for (auto& m:Models) m.Reset();
        for (auto& m:Materials) m.Reset();
        Owner.Reset();
        Visible=false;
    }

    // Recheck is the host's gate for this exact adult window, current prior
    // rights and registered meadow. No camera, grid or row reference escapes.
    template<class Contact,class Recheck>
    bool Install(AActor& host,AIsland& island,FVector origin,const Contact& c,
                 const P::Plan& plan,uint64 adultStamp,const Recheck& recheck)
    {
        check(IsInGameThread());
        if (Visible || Owner.IsValid() || !IsValid(&host) || !IsValid(&island) ||
            !host.GetWorld() || host.GetWorld()!=island.GetWorld() || origin.ContainsNaN()) return false;
        Stamp=plan.Stamp();
        Map=c.Key;
        Origin=origin;
        Owner=&host;
        int32 FormIndex=-1;
        const auto reject=[&](int32 Line){
            UE_LOG(LogTemp,Warning,TEXT("PROVINCE_FLOOR_REFUSAL line=%d form=%d"),Line,FormIndex);
            Clear();
            return false;
        };
        if (!Current(plan,c) || !adultStamp || Stamp.Adults.Signature!=adultStamp) return reject(__LINE__);
        const auto rows=plan.Read();
        const auto grouped=Group(rows);
        if (!grouped) return reject(__LINE__);
        Order=*grouped;
        TArray<FTransform> poses[Kinds];
        for (unsigned i=0;i<Order.Size;++i)
        {
            const auto& s=Order.Ordinal[i];
            const auto x=Place(rows[i].Pose);
            if (!x.IsValid() || poses[s.Group].Add(x)!=int32(s.Item)) return reject(__LINE__);
        }

        const double now=host.GetWorld()->GetTimeSeconds();
        const auto wind=island.WindAt(now);
        const float wet=island.GroundWetness(now);
        unsigned batches=0;
        for (unsigned k=0;k<Kinds;++k)
        {
            if (!Order.Counts[k]) continue;
            FormIndex=int32(Palette[k].Code);
            const FSoftObjectPath asset(Path(k));
            if (!FPackageName::DoesPackageExist(asset.GetLongPackageName())) return reject(__LINE__);
            auto* mesh=Cast<UStaticMesh>(asset.ResolveObject());
            if (!Approved(mesh,k))
            {
                const bool Ready=IsValid(mesh) && !mesh->IsCompiling() && mesh->HasValidRenderData(true);
                UE_LOG(LogTemp,Warning,TEXT("PROVINCE_MESH mesh=%s ready=%d levels=%d materials=%d first=%s"),
                    *GetNameSafe(mesh),int(Ready),Ready ? mesh->GetNumLODs() : 0,
                    Ready ? mesh->GetStaticMaterials().Num() : 0,Ready ? *GetPathNameSafe(mesh->GetMaterial(0)) : TEXT("pending"));
                if (Ready) for (int32 L=0;L<mesh->GetNumLODs();++L)
                    UE_LOG(LogTemp,Warning,TEXT("PROVINCE_MESH level=%d sections=%d tris=%d"),L,mesh->GetNumSections(L),mesh->GetNumTriangles(L));
                return reject(__LINE__);
            }
            Models[k]=mesh;
            const auto& f=Palette[k];
            auto* mid=Materials[f.StemClass].Get();
            if (!mid)
            {
                mid=UMaterialInstanceDynamic::Create(mesh->GetMaterial(0),&host);
                if (!mid) return reject(__LINE__);
                mid->SetScalarParameterValue(TEXT("StemClass"),float(f.StemClass));
                mid->SetScalarParameterValue(TEXT("Response"),f.StemClass ? 1.f : 0.f);
                mid->SetVectorParameterValue(TEXT("Wind"),FLinearColor(wind.X,wind.Y,1.f,1.f));
                mid->SetScalarParameterValue(TEXT("Epoch"),0.f);
                mid->SetScalarParameterValue(TEXT("Wetness"),wet);
                Materials[f.StemClass]=mid;
            }
            if (mid->Parent!=mesh->GetMaterial(0)) return reject(__LINE__);
            auto* g=NewObject<ISM>(&host,NAME_None,RF_Transient);
            if (!g) return reject(__LINE__);
            Groups[k]=g;
            g->SetAbsolute(true,true,true);
            g->SetWorldLocation(origin);
            g->SetVisibility(false);
            g->SetCanEverAffectNavigation(false);
            g->SetGenerateOverlapEvents(false);
            g->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            g->SetCastShadow(false);
            g->SetStaticMesh(mesh);
            g->bOverrideMinLOD=true;
            g->MinLOD=1;
            g->SetMaterial(0,mid);
            g->SetEvaluateWorldPositionOffset(f.StemClass!=0);
            g->SetCullDistances(f.NearCm,f.EndCm);
            g->InstancingRandomSeed=1+int32((adultStamp^f.Code)&0x7ffffffeu);
            const auto indices=g->AddInstances(poses[k],true,false,false);
            if (indices.Num()!=poses[k].Num()) return reject(__LINE__);
            for (int32 i=0;i<indices.Num();++i) if (indices[i]!=i) return reject(__LINE__);
            g->RegisterComponent();
            if (!Get(k)) return reject(__LINE__);
            ++batches;
        }
        if (!Check(plan,Stamp,Order,[&](unsigned,const Slot& s){return Native(s);},
                [&](const auto& p,const auto& frame){return Dry(c,p,frame);}) ||
            !Current(plan,c)) return reject(__LINE__);
        if (!recheck() || !Current(plan,c)) return reject(__LINE__);
        for (auto& ref:Groups) if (auto* g=ref.Get()) g->SetVisibility(true);
        Visible=true;
        for (unsigned k=0;k<Kinds;++k) if (Order.Counts[k] && !Get(k)) return reject(__LINE__);
        UE_LOG(LogTemp,Display,TEXT("PROVINCE_UNDERSTORY adults=%016llx patch=%016llx rows=%u groups=%u pine=%u birch=%u curl=%u fan=%u maple=%u gold=%u cast=%u native=1"),
            adultStamp,uint64(Stamp.Signature),Order.Size,batches,Order.Counts[0],Order.Counts[1],
            Order.Counts[2],Order.Counts[3],Order.Counts[4],Order.Counts[5],Order.Counts[6]);
        return true;
    }

#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    // One optional GPUScene request per window, never a fence wait. Call
    // from the existing visit after at least 24 rendered frames, then
    // consume on a later move. Closing the visit abandons the weak receipt.
    template<class Contact>
    void Audit(const P::Plan& plan,const Contact& c)
    {
        check(IsInGameThread());
        if (!Visible || !Order.Size || (Submitted && !Pending)) return;
        const auto fail=[&](){
            UE_LOG(LogTemp,Warning,TEXT("PROVINCE_FLOOR_GPU adults=%016llx patch=%016llx verified=0"),uint64(Stamp.Adults.Signature),uint64(Stamp.Signature));
            Clear();
        };
        if (!Current(plan,c)) { fail(); return; }
        if (!Submitted)
        {
            Pending=MakeShared<FReceipt>();
            auto& slots=Pending->Slots;
            for (unsigned i=0;i<Order.Size;++i)
            {
                CanopyReview::FSlot s{};
                if (!Locate(i,s) || slots.ContainsByPredicate([&](const auto& other){
                    return s.Component==other.Component && s.Row==other.Row;
                })) { fail(); return; }
                slots.Add(s);
            }
            Submitted=true;
            CanopyReview::Read(Owner->GetWorld()->Scene,slots,
                [weak=TWeakPtr<FReceipt>(Pending)](TArray<FMatrix> frames){
                    if (auto receipt=weak.Pin())
                    {
                        receipt->Frames=MoveTemp(frames);
                        receipt->Done=true;
                    }
                });
            return;
        }
        if (!Pending->Done) return;
        const auto record=MoveTemp(Pending);
        const auto packed=[&](unsigned i,const Slot&)->std::optional<R::Frame>{
            CanopyReview::FSlot now{};
            const auto& old=record->Slots[int32(i)];
            if (!Locate(i,now) || now.Component!=old.Component || now.Row!=old.Row ||
                now.Count!=old.Count) return {};
            return Measure(record->Frames[int32(i)],Origin);
        };
        if (record->Frames.Num()!=int32(Order.Size) ||
            !Check(plan,Stamp,Order,[&](unsigned,const Slot& s){return Native(s);},
                [&](const auto& p,const auto& frame){return Dry(c,p,frame);},packed) ||
            !Current(plan,c)) { fail(); return; }
        for (unsigned i=0;i<Order.Size;++i)
        {
            const auto& s=Order.Ordinal[i];
            const auto xyz=(record->Frames[int32(i)].GetOrigin()-Origin)*.01;
            UE_LOG(LogTemp,Display,TEXT("PROVINCE_FLOOR_ROW adults=%016llx id=%llu parent=%llu code=%u item=%u render=%d x=%.5f y=%.5f z=%.5f"),
                uint64(Stamp.Adults.Signature),uint64(s.Id),uint64(s.Parent),Palette[s.Group].Code,
                s.Item,record->Slots[int32(i)].Row,xyz.X,xyz.Y,xyz.Z);
        }
        UE_LOG(LogTemp,Display,TEXT("PROVINCE_FLOOR_GPU adults=%016llx patch=%016llx verified=%u"),
            uint64(Stamp.Adults.Signature),uint64(Stamp.Signature),Order.Size);
    }
#endif
};
}
