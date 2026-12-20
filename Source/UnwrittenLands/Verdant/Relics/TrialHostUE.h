#pragma once
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "WoodBodiesUE.h"
#include "Survivor.h"
#include "../Biosphere/YokeMount.h"
#if __has_include("FootingUE.h")
#include "FootingUE.h"
#endif
#include "../WoodlandDisplay.h"
#include "../Biosphere/WoodlandRights.h"
#include "../../Wildlife/LivingWilds.h"
#include "../../Horizon.h"
#include "../../Hydrology/WaterQuery.h"
#include "CollisionQueryParams.h"
#include "CollisionShape.h"

namespace Verdant::Relics::Bodies
{
// Sole owner is the existing FWindwardStand. All calls game thread only.
// This adapter is for one disposable Wildwood run. No save/export path.
struct FTrial
{
    FHost Host;
    TWeakObjectPtr<UGenesisTerrain> Bed;
    FString BedKey;
    std::optional<Survivor::Pair> Storm;
    std::optional<Woods::Yoke::Observation> Neighbour;

    // A squirrel's home tree is an observed carrier only. It cannot
    // substitute for an eligible timber attachment or grant a shelter.
    static bool PineStudy()
    {
        static const bool bPine=Wildwood::ReviewLayer(TEXT("PineGlade"));
        return bPine;
    }
    TWeakObjectPtr<UHierarchicalInstancedStaticMeshComponent> PineTrees;
    int32 PineItem=INDEX_NONE;
    FTransform PinePose;

    bool StandingCurrent(AIsland& Island) const
    {
        if (!Storm || Ticket!=Storm->Generation || OwnerId!=Island.WorldId) return false;
        if (!PineStudy()) return Storm->Fallen.Id==Survivor::StormLog && Neighbour &&
            Woods::Yoke::Current(Island,*Neighbour);
        auto* Trees=PineTrees.Get();
        FTransform Actual;
        if (!Trees || Trees!=Island.WildwoodCarrier() || Trees->GetOwner()!=&Island ||
            !Trees->IsRegistered() || !Trees->IsQueryCollisionEnabled() ||
            Trees->GetStaticMesh()!=Island.Spruce || !Trees->GetInstanceTransform(PineItem,Actual,true) ||
            !Actual.Equals(PinePose,.001) || Storm->Fallen.Id!=Survivor::SpruceLog ||
            Storm->Standing.Id!=876185976927ull || Storm->Standing.Form!=101 ||
            Storm->Fallen.Neighbour!=Storm->Standing.Id) return false;
        const auto* Body=Trees->GetBodyInstance(NAME_None,false,PineItem);
        return Body && Body->IsValidBodyInstance();
    }

    bool CurrentBed(const AIsland& Island) const
    {
        auto* Surface=Bed.Get();
        if (!Surface || Surface->GetOwner()!=&Island || !Surface->IsRegistered() ||
            !Surface->IsQueryCollisionEnabled() || !Surface->IsPhysicsStateCreated() ||
            BedKey.IsEmpty() || Surface->GeometryKey!=BedKey ||
            !Surface->GetComponentTransform().Equals(Island.GetActorTransform(),.0001)) return false;
        const auto* Section=Surface->GetProcMeshSection(0);
        return Section && Section->bEnableCollision && !Section->ProcIndexBuffer.IsEmpty();
    }
    std::optional<FirstGrowth::Candidates> Sites;
    std::vector<Item> Stage;
    uint64 Ticket=0;
    FGuid OwnerId;
    bool Requested=false;

    void Request(TArray<FSoftObjectPath>& Assets)
    {
        for (const TCHAR* Key:{TEXT("WoodlandBodies"),TEXT("WoodlandRefuges"),TEXT("WoodlandFirst"),
                              TEXT("WoodlandEarly"),TEXT("WoodlandFreshSurvey")})
            if (!Wildwood::ReviewLayer(Key)) return;
        for (unsigned Code:{Uprooted,Hollow,Undercut})
            if (!FPackageName::DoesPackageExist(FPackageName::ObjectPathToPackageName(Path(Code))))
            {
                UE_LOG(LogTemp,Warning,TEXT("WOODLAND_BODY missing=%u"),Code);
                return;
            }
        Requested=true;
        for (unsigned Code:{Uprooted,Hollow,Undercut}) Assets.Emplace(Path(Code));
    }
    void Clear()
    {
        auto* Island=Cast<AIsland>(Host.HostIsland.Get());
        const uint64 Previous=Host.Generation;
        bool Withdrew=false;
        Host.Clear([&](uint64 Generation){
            if (Island && Island->GetWorld())
                if (auto* Wildlife=Island->GetWorld()->GetSubsystem<UWildlifeWorld>())
                    {
                        Wildlife->WithdrawWarrens(*Island,Generation);
                        Withdrew=true;
                    }
        });
        if (Previous) UE_LOG(LogTemp,Display,TEXT("WOODLAND_RETIRE generation=%llu requested=%d empty=%d"),
            Previous,int(Withdrew),int(!Host.Generation && Host.Groups.empty()));
        Bed.Reset();
        BedKey.Reset();
        PineTrees.Reset();
        PineItem=INDEX_NONE;
        Storm.reset();
        Neighbour.reset();
        Stage.clear();
        Sites.reset();
        Ticket=0;
        OwnerId.Invalidate();
        Requested=false;
    }

    // Recheck all blockers before creating ANY of the three components.
    // Only the identified terrain mesh may overlap the buried feet and
    // keel. No actor-wide ignore, not even for the island itself.
    static bool Room(const Item& I,AIsland& Island,UPrimitiveComponent& Ground)
    {
        const auto* Body=For(I.Form);
        auto* Scene=Island.GetWorld();
        if (!Body || !Scene || Ground.GetOwner()!=&Island || !Ground.IsRegistered() ||
            !Ground.IsQueryCollisionEnabled() || !Island.GetActorScale3D().Equals(FVector::OneVector,.00001) ||
            !Island.GetActorUpVector().Equals(FVector::UpVector,.00001)) return false;
        FCollisionQueryParams Params;
        Params.AddIgnoredComponent(&Ground);
        const FCollisionObjectQueryParams All(FCollisionObjectQueryParams::AllObjects);
        const FTransform Transform=Local(I.Pose)*Island.GetActorTransform();
        int32 Part=0;
        for (const auto& C:Body->All())
        {
            const auto A=Transform.TransformPosition(100.*Vector(C.A));
            const auto B=Transform.TransformPosition(100.*Vector(C.B));
            const auto Q=FRotationMatrix::MakeFromZ(B-A).ToQuat();
            const float Radius=float(100.*C.Radius);
            const auto Shape=FCollisionShape::MakeCapsule(Radius,Radius+float(.5*(B-A).Size()));
            if (Scene->OverlapAnyTestByObjectType((A+B)*.5,Q,All,Shape,Params))
            {
                UE_LOG(LogTemp,Warning,TEXT("WOODLAND_REJECT stage=room event=%llu form=%u part=%d"),
                    uint64(I.Event),I.Form,Part);
                return false;
            }
            ++Part;
        }
        return true;
    }

    template<class State>
    bool Publish(State& S,const Woods::Rights& Rights,UGenesisTerrain* Ground,
                 const TArray<FVector>& Large)
    {
        if (!Requested || !Sites || !IsInGameThread() || Host.Generation || !IsValid(Ground) ||
            Ticket!=Rights.Token || !Rights.Current() || !OwnerId.IsValid() || !Survivor::Detail::Exact(*Sites)) return false;
        auto* Island=S.Owner.Get();
        if (!Island || !Island->GetWorld() || Island->WorldId!=OwnerId || S.World!=OwnerId ||
            Island->ReadyValley()!=&Rights.Land || Island->ReadyCanopy()!=&Rights.Trees ||
            !S.Origin.Equals(Island->GetActorTransform(),.00001) ||
            Island->Digest!=S.Digest || S.Digest!=Sites->Frame.Digest || Island->Recipe.ForestVersion!=2) return false;
        // Land is only the Headland root. This must be the registered
        // component that owns the cooked game-world terrain triangles.
        const auto* Section=Ground->GetProcMeshSection(0);
        if (!Section || !Section->bEnableCollision || Section->ProcIndexBuffer.IsEmpty() ||
            Ground->GetOwner()!=Island || !Ground->IsRegistered() || !Ground->IsQueryCollisionEnabled() ||
            Ground->GeometryKey.IsEmpty() || !Ground->IsPhysicsStateCreated()) return false;
        auto* Wildlife=Island->GetWorld()->template GetSubsystem<UWildlifeWorld>();
        TArray<Wilds::Warren::Mouth> Offers;
        const auto Climate=Island->SampleEnvironment(S.Origin.GetLocation());
        if (!Wildlife || !Wildlife->ReadWarrens(*Island,Offers) || !Climate.bValid) return false;
        const auto ClearSite=[&](double X,double Y,double R){
            if (S.OnStone(X,Y,R)) return false;
            for (const auto& D:Large)
                if (std::hypot(X-D.X,Y-D.Y)<=R+D.Z) return false;
            const double Z=S.Ground(X,Y);
            if (!std::isfinite(Z) || Z<=1.20 || S.Floodplain(X,Y,Z)) return false;
            const auto Water=Confluence::At(*Island,S.Origin.TransformPosition(100.*FVector(X,Y,Z)));
            return Water.World==OwnerId && Water.Body==Confluence::EBody::Dry;
        };
        for (const auto& P:Sites->Parts)
            if (!ClearSite(P.X,P.Y,P.RadiusM))
            {
                UE_LOG(LogTemp,Warning,TEXT("WOODLAND_REJECT stage=site event=%llu part=%u x=%.6f y=%.6f radius=%.6f"),
                    uint64(P.Event),P.Ordinal,P.X,P.Y,P.RadiusM);
                return false;
            }
        const std::span<const Wilds::Warren::Mouth> Survey(Offers.GetData(),size_t(Offers.Num()));
        for (const auto& A:Sites->Arches)
        {
            const Wilds::Warren::Mouth* M=nullptr;
            for (const auto& Key:FirstGrowth::Detail::Wildwood)
                if (Key.Id==A.Id && Key.Survey) M=FirstGrowth::Detail::Find(Rights.Land,Key,Survey);
            if (!M || M->Key!=A.Key || M->TreeId!=A.TreeId) return false;
            for (int N=0;N<=24;++N)
            {
                const double D=Wilds::Warren::Reach-3.*N/24.;
                if (!ClearSite(M->X+M->OutX*D,M->Y+M->OutY*D,.15))
                {
                    UE_LOG(LogTemp,Warning,TEXT("WOODLAND_REJECT stage=lane event=%llu sample=%d"),uint64(A.Id),N);
                    return false;
                }
            }
        }
        const auto permit=[&](const Item& I,uint64 T){
            return T==Ticket && Rights.Current() && Room(I,*Island,*Ground);
        };
        const auto load=[](unsigned Code){return Cast<UStaticMesh>(FSoftObjectPath(Path(Code)).ResolveObject());};
        const auto confirm=[&](const FHost& Group,uint64 T){
            if (T!=Ticket || !Rights.Current() || Island->WorldId!=OwnerId) return false;
            if (Wildwood::ReviewLayer(TEXT("WoodlandFooting")))
            {
#if __has_include("FootingUE.h")
                NurseLog::Installed::FFooting Test;
                const bool Passed=Test.Check(Group,*Sites,T,*Ground);
                const auto& D=Test.Detail;
                UE_LOG(LogTemp,Display,TEXT("WOODLAND_FOOTING ok=%d generation=%llu event=%llu tier=%d part=%d logs=%d arches=%d sheets=%d rails=%d datums=%d pads=%d air=%d stops=%d walls=%d min=%.6f max=%.6f"),
                    int(Passed),T,Test.EventId,D.WoodTier,D.Part,Test.Logs,Test.Arches,D.Sheets,D.RailHits,
                    Test.KeelDatums,D.Pads,Test.Air,Test.Stops,D.Walls,D.MinRailCm,D.MaxRailCm);
                if (!Passed) return false;
#else
                UE_LOG(LogTemp,Warning,TEXT("WOODLAND_FOOTING missing=1"));
                return false;
#endif
            }
            return Rights.Current() && Island->WorldId==OwnerId && Wildlife->ConfirmWarrens(*Island,*Sites,Group,T);
        };
        const auto revoke=[&](uint64 T){Wildlife->WithdrawWarrens(*Island,T);};
        if (!Host.Install(*Island,Island->Recipe.ForestVersion,*Sites,Stage,Ticket,
            float(Climate.Wetness*S.RainDarkening),load,permit,confirm,revoke)) return false;
        Bed=Ground;
        BedKey=Ground->GeometryKey;
        if (!CurrentBed(*Island)) return false;
        // Survey the living 101 and its own fallen neighbour only after
        // installation. A blocked path cannot evict an accepted warren.
        if (Trial3303::Selected && Wildwood::ReviewLayer(TEXT("PineWindfall")) &&
            Wildwood::ReviewLayer(TEXT("WildsAudit")))
        {
            const uint64 Observed=Ticket;
            const auto StillCurrent=[&]{
                return Ticket==Observed && Rights.Current() && Island->WorldId==OwnerId &&
                    CurrentBed(*Island);
            };
            const auto Measured=[&](const Survivor::Pair& Pair,int32 Index,const FTransform& Pose)
            {
                if (!PineStudy() || !StillCurrent() || !Host.Current(Observed)) return;
                PineTrees=Island->WildwoodCarrier();
                PineItem=Index;
                PinePose=Pose;
                Storm=Pair;
                if (!StandingCurrent(*Island)) {Storm.reset(); return;}
                UE_LOG(LogTemp,Display,TEXT("WOODLAND_STORM linked=1 generation=%llu event=%llu standing=%llu"),
                    Ticket,uint64(Pair.Fallen.Id),uint64(Pair.Standing.Id));
            };
            Wildlife->InspectWindfall(*Island,*Sites,Host,Observed,ClearSite,StillCurrent,Measured);
            if (!StillCurrent() || !Host.Current(Observed)) return false;
        }
        if (RootBark())
        {
            UE_LOG(LogTemp,Display,TEXT("WOODLAND_ARCH surface=7901 generation=%llu asset=%s"),
                Ticket,*Path(Undercut));
        }
        // Optional observation. One registration pass for the surviving spruce,
        // independent of any tether, mechanics or shelter assignment.
        if (!PineStudy() && Wildwood::ReviewLayer(TEXT("ZephyrTrunkAir")) &&
            Wildwood::ReviewLayer(TEXT("ZephyrBoleOnly")) && Island->MidstoryStand)
        {
            const auto Linked=[&](const Survivor::Pair& Pair,const FirstGrowth::Candidates& Source)
            {
                if (&Source!=&*Sites || !Rights.Current() || !Host.Current(Ticket) ||
                    !CurrentBed(*Island) || Pair.Generation!=Ticket) return false;
                int32 Physical=0;
                for (const auto& Row:Island->MidstoryStand->Rows())
                {
                    const auto* Definition=Woods::TreeArt::Find(Row.Tree.Form);
                    if (!Definition) return false;
                    if (Definition->Intent!=Woods::TreeArt::Collision::ExistingProxy) continue;
                    if (Row.Tree.Id==Pair.Standing.Id)
                    {
                        Neighbour=Woods::Yoke::Inspect(*Island,Row.Tree.Id,Source.Frame.Snapshot,Physical);
                        return Neighbour && Woods::Yoke::Identical(Neighbour->Site.Tree,Pair.Standing) &&
                            Woods::Yoke::Current(*Island,*Neighbour);
                    }
                    ++Physical;
                }
                return false;
            };
            Storm=Survivor::Resolve(Rights.Land,Rights.Trees,*Sites,Survivor::StormLog,Ticket,ClearSite,Linked);
            if (!Storm) Neighbour.reset();
            UE_LOG(LogTemp,Display,TEXT("WOODLAND_STORM linked=%d generation=%llu event=%llu standing=%llu"),
                int(bool(Storm)),Ticket,uint64(Survivor::StormLog),Storm ? uint64(Storm->Standing.Id) : uint64(0));
        }
        return true;
    }
};
}
#endif
