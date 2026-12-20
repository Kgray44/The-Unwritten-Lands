#include "WildShelter.h"
#include "LivingWilds.h"
#include "WildRabbit.h"
#include "WildCoveUE.h"
#include "../Horizon.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include <span>

#if WITH_EDITOR && UE_BUILD_DEVELOPMENT && __has_include("../Verdant/Relics/WoodBodiesUE.h")
#include "../Verdant/Relics/FirstGrowth.h"
#include "../Verdant/Relics/WoodBodiesUE.h"
#include "../Verdant/WoodlandDisplay.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "WildSight.h"
#include "WildSupport.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Character.h"
#include "Camera/PlayerCameraManager.h"
#include "WildEcology.h"

namespace Wilds::Warren
{
namespace Growth=Verdant::Relics::FirstGrowth;
namespace Physical=Verdant::Relics::Bodies;

struct Installed
{
    Physical::Den Proof;
    TWeakObjectPtr<UInstancedStaticMeshComponent> Mesh;
    int32 Instance,Resident;
    bool Current(const AIsland& Land) const
    {
        auto* Component=Mesh.Get();
        if (!IsValid(Component) || Component->GetOwner()!=&Land || Component->GetWorld()!=Land.GetWorld() ||
            !Component->IsVisible() || !Physical::Ready(Proof,Component,Instance)) return false;
        FTransform Pose;
        const auto Expected=Physical::Local(Proof.Pose)*Land.GetActorTransform();
        return Component->GetInstanceTransform(Instance,Pose,true) && Pose.IsValid() &&
            Pose.GetLocation().Equals(Expected.GetLocation(),.1) &&
            Pose.GetRotation().Equals(Expected.GetRotation(),.0001) &&
            Pose.GetScale3D().Equals(Expected.GetScale3D(),.0001);
    }
};

// Recheck installed physics, including the turn and closed end which
// a successful centreline sweep alone cannot demonstrate. The regular
// octagon swept with 10.5 cm spheres covers a disk of radius 23.43 cm.
static bool Chamber(const Installed& Site,const AIsland& Land,FVector End)
{
    UWorld* World=Land.GetWorld();
    double Floor;
    if (!World || !Land.FloorAt(End,Floor)) return false;
    const auto& Map=Land.GetActorTransform();
    auto Local=Map.InverseTransformPosition(End);
    Local.Z=Floor;
    const auto Pivot=Map.TransformPosition(Local)+FVector(0.,0.,20.);
    const FCollisionObjectQueryParams Static(ECC_WorldStatic);
    const auto Shape=FCollisionShape::MakeSphere(10.5f);
    FVector Previous=Pivot+FVector(14.,0.,0.);
    for (int32 I=1;I<=8;++I)
    {
        const double A=UE_DOUBLE_PI*I*.25;
        const FVector Next=Pivot+14.*FVector(FMath::Cos(A),FMath::Sin(A),0.);
        if (World->SweepTestByObjectType(Previous,Next,FQuat::Identity,Static,Shape)) return false;
        Previous=Next;
    }
    // The passage must terminate on this instance's rear wood, not the
    // terrain, another arch in the same ISM, a root, or an invisible plane.
    const auto Pose=Physical::Local(Site.Proof.Pose)*Map;
    const auto Rear=Pose.TransformPosition(FVector(130.,0.,19.));
    FHitResult Hit;
    if (!World->LineTraceSingleByObjectType(Hit,Pose.TransformPosition(FVector(52.,0.,19.)),Rear,Static) ||
        Hit.GetComponent()!=Site.Mesh.Get() || Hit.Item!=Site.Instance) return false;
    const double Back=Pose.InverseTransformPosition(Hit.ImpactPoint).X;
    if (!(Back>=90. && Back<=118.)) return false;
    UE_LOG(LogTemp,Display,TEXT("WILDS_CHAMBER key=%u event=%llu generation=%llu instance=%d turn_cm=23 rear_cm=%.3f"),
        Site.Proof.Key,uint64(Site.Proof.Event),uint64(Site.Proof.Token),Site.Instance,Back);
    return true;
}

static bool Trial()
{
    using Verdant::Wildwood::ReviewLayer;
    return ReviewLayer(TEXT("WoodlandFirst")) && ReviewLayer(TEXT("WoodlandFreshSurvey")) &&
           ReviewLayer(TEXT("WoodlandEarly"));
}
}
#endif

struct FWildShelterSet
{
    TWeakObjectPtr<const AIsland> Owner;
    FGuid World;
    uint64 Generation=0;
    uint64 Frames=0,Checks=0;
    double Seconds=0.,Peak=0.,LastPose=0.;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT && __has_include("../Verdant/Relics/WoodBodiesUE.h")
    const Wilds::Warren::Edition* Recipe=nullptr;
    TArray<Wilds::Warren::Installed,TInlineAllocator<3>> Live;
#endif
};

bool UWildlifeWorld::ConfirmWarrens(const AIsland& Land,
    const Verdant::Relics::FirstGrowth::Candidates& Sites,
    const Verdant::Relics::Bodies::FHost& Stage,uint64 Ticket)
{
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT && __has_include("../Verdant/Relics/WoodBodiesUE.h")
    using namespace Verdant::Relics::Bodies;
    if (!IsInGameThread() || Stage.HostIsland.Get()!=&Land || Stage.Receipt!=Sites.Frame.Expected ||
        Sites.Arches.empty() || Sites.Arches.size()>3) return false;
    TArray<FWildShelterBody,TInlineAllocator<3>> Dens;
    if (!VisitDens(Stage,Ticket,[&](const Den& D,UInstancedStaticMeshComponent* Component,int32 Index)
        {Dens.Add(FWildShelterBody{&D,Component,Index});})) return false;
    return AdmitWarrens(Land,Sites,Ticket,MakeArrayView(Dens.GetData(),Dens.Num()));
#else
    return false;
#endif
}

bool UWildlifeWorld::AdmitWarrens(const AIsland& Land,const Verdant::Relics::FirstGrowth::Candidates& Sites,
                                  uint64 Generation,TConstArrayView<FWildShelterBody> Bodies)
{
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT && __has_include("../Verdant/Relics/WoodBodiesUE.h")
    namespace W=Wilds::Warren;
    namespace R=Verdant::Relics;
    if (!IsInGameThread() || !W::Trial() || GetWorld()!=Land.GetWorld() ||
        Land.GetNetMode()!=NM_Standalone || !Host.IsValid() || Host->Shelters ||
        !ShelterLease.Fresh(Sites.Token,Generation)) return false;
    TArray<W::Mouth> Offers;
    const auto* Terrain=Land.ReadyValley();
    const auto* Stand=Land.ReadyCanopy();
    const auto* Clock=GetWorld()->GetGameState();
    if (!Clock || !Terrain || !Stand || !Stand->Current(*Terrain) ||
        !ReadWarrens(Land,Offers) || Land.Recipe.Version!=8 ||
        Sites.Frame.Producer!=Terrain->Producer) return false;
    const auto* Recipe=W::Eligible(Sites.Frame,Land.Digest,Stand->Snapshot());
    if (!Recipe || Bodies.Num()!=int32(Recipe->Count) || Sites.Arches.size()!=Recipe->Count ||
        Sites.Logs.size()+Sites.Arches.size()!=Recipe->Groups || Sites.Parts.size()!=Recipe->Parts ||
        !R::Bodies::Exact(Sites)) return false;

    const auto Now=Clock->GetServerWorldTimeSeconds();
    const auto Survey=std::span<const W::Mouth>(Offers.GetData(),size_t(Offers.Num()));
    auto Set=MakeShared<FWildShelterSet>();
    Set->Owner=&Land;
    Set->World=Land.WorldId;
    Set->Generation=Generation;
    Set->Recipe=Recipe;
    Set->LastPose=Now;
    unsigned Seen=0;
    for (const auto& Body:Bodies)
    {
        if (!Body.Proof || !IsValid(Body.Component) || Body.Instance<0) return false;
        const auto& Den=*Body.Proof;
        const W::Mouth* Lip=nullptr;
        for (const auto& Batch:R::FirstGrowth::Detail::Recipes)
            if (Batch.Frame.Digest==Land.Digest)
                for (const auto& Site:Batch.Sites)
                    if (Site.Survey && Site.Id==Den.Event)
                        Lip=R::FirstGrowth::Detail::Find(*Terrain,Site,Survey);
        if (!Lip || !W::FitsBody(*Recipe,*Lip,Den,Sites.Token,Generation,Seen)) return false;

        // Use the live accepted parent. A matching number on another
        // component, frame or previous stand is not a body certificate.
        const auto Parent=R::ParentIndex(*Stand,Lip->TreeId);
        if (!Parent) return false;
        const auto Arch=R::Entrance(*Terrain,*Stand,*Parent,*Lip,[](double,double,double){return true;});
        if (!Arch || Arch->Code!=R::Undercut || !(Arch->Bed.Pose==Den.Pose) ||
            std::count(Sites.Arches.begin(),Sites.Arches.end(),*Arch)!=1) return false;
        const auto Index=Host->Census.Sites.IndexOfByPredicate([&](const FWildSite& S)
        {
            return S.Kind==Wilds::Rabbit && S.Key==Lip->Key && S.Den.Home.Id==Lip->Id;
        });
        if (Index==INDEX_NONE) return false;
        const auto& Resident=Host->Census.Sites[Index];
        if (Resident.ShelterGeneration || Resident.Den.Phase!=W::Step::Free) return false;
        for (const auto& Other:Set->Live)
            if (Other.Mesh.Get()==Body.Component && Other.Instance==Body.Instance) return false;
        W::Installed InstalledBody{Den,Body.Component,Body.Instance,Index};
        if (!InstalledBody.Current(Land)) return false;

        // Full three metres were checked before installation. The actual
        // rear wall at .90 m inward must block. Re-sweep the used corridor,
        // including the installed wood, through the .52 m turning pocket.
        const auto& Map=Land.GetActorTransform();
        const FVector Out(Lip->OutX,Lip->OutY,0.);
        const FVector LipM(Lip->X,Lip->Y,Lip->Z);
        const FVector Feed=Map.TransformPosition(100.*(LipM+W::Reach*Out));
        const FVector End=Map.TransformPosition(100.*(LipM-W::Pocket*Out));
        const FVector Here=Resident.RabbitPoint(Now);
        const FVector Goal=Resident.RabbitLeg.IsEmpty() ? Here : Resident.RabbitLeg[0].To;
        const auto Relative=[&](const FVector& P)
        {
            const auto Delta=.01*Map.InverseTransformPosition(P)-LipM;
            return W::XY{Delta.X,Delta.Y};
        };
        // A busy rebuild can finish after the first feeding hop. The
        // physical owner rolls back on rejection. Never relocate a rabbit.
        if (!W::ClearInstallation(Relative(Here),Relative(Goal),{Out.X,Out.Y}) ||
            !Wilds::RefugeFit(*GetWorld(),Land,Here,Goal,Now))
        {
            UE_LOG(LogTemp,Display,TEXT("WILDS_COVER occupied=%u generation=%llu"),Resident.Key,Generation);
            return false;
        }
        if (FVector::DistSquared2D(Feed,Resident.Origin)>.01 ||
            (Resident.Forward|Map.TransformVectorNoScale(-Out))<.99999 ||
            !Wilds::RefugeFit(*GetWorld(),Land,Resident.Origin,End,Now) ||
            !W::Chamber(InstalledBody,Land,End)) return false;
        Set->Live.Add(InstalledBody);
    }
    if (Seen!=(1u<<Recipe->Count)-1u || !ShelterLease.Begin(Sites.Token,Generation)) return false;
    // No partial binding on a missing instance or failed final sweep.
    Host->Shelters=Set;
    for (const auto& Body:Set->Live)
        Host->Census.Sites[Body.Resident].ShelterGeneration=Generation;
    UE_LOG(LogTemp,Display,TEXT("WILDS_COVER begin=%llu source=%llu digest=%08x receipt=%016llx residents=%d"),
        Generation,uint64(Sites.Token),Land.Digest,uint64(Recipe->Receipt),Set->Live.Num());
    return true;
#else
    return false;
#endif
}

bool ALivingWilds::SheltersCurrent() const
{
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT && __has_include("../Verdant/Relics/WoodBodiesUE.h")
    const auto* Registry=GetWorld()->GetSubsystem<UWildlifeWorld>();
    if (!Shelters || !HasAuthority() || !Registry || Registry->Host.Get()!=this ||
        Registry->ShelterLease.Active!=Shelters->Generation || !IsValid(Island) ||
        Shelters->Owner.Get()!=Island.Get() || !Island->Ready || Island->WorldId!=Shelters->World ||
        Census.World!=Shelters->World || Island->Digest!=Census.Terrain ||
        Island->Recipe.Version!=Census.Recipe || Island->AuthoredRevision!=Census.Revision ||
        Island->Recipe.ForestVersion!=2 || SurveyForestVersion!=2 || !bUnderstory) return false;
    const auto* Stand=Island->ReadyCanopy();
    const auto* Terrain=Island->ReadyValley();
    if (!Stand || !Terrain || !Stand->Current(*Terrain) ||
        Stand->Snapshot()!=Shelters->Recipe->Snapshot ||
        Shelters->Live.Num()!=int32(Shelters->Recipe->Count)) return false;
    for (const auto& Body:Shelters->Live)
    {
        if (!Census.Sites.IsValidIndex(Body.Resident) || !Body.Current(*Island)) return false;
        const auto& Site=Census.Sites[Body.Resident];
        if (Site.ShelterGeneration!=Shelters->Generation || Site.Kind!=Wilds::Rabbit ||
            Site.Key!=Body.Proof.Key || Site.Den.Home.Id!=Body.Proof.Event) return false;
    }
    return true;
#else
    return false;
#endif
}

void ALivingWilds::ValidateShelters(double Now)
{
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT && __has_include("../Verdant/Relics/WoodBodiesUE.h")
    // Never defer an occupied shelter. With every resident outside, do
    // the full proof before each authoritative decision, independent
    // of the local eye and frame rate. Structural teardown still calls
    // WithdrawWarrens synchronously before losing the first instance.
    static const bool Audit=FParse::Param(FCommandLine::Get(),TEXT("WildsAudit"));
    ++Shelters->Frames;
    const double Before=Shelters->LastPose;
    Shelters->LastPose=Now;
    const bool Due=Now>=NextSense || Shelters->Live.ContainsByPredicate([&](const auto& Body)
    {
        return !Census.Sites.IsValidIndex(Body.Resident) ||
            Census.Sites[Body.Resident].Den.Phase!=Wilds::Warren::Step::Free;
    });
    if (!Due) return;
    const double Start=Audit ? FPlatformTime::Seconds() : 0.;
    const bool Accepted=SheltersCurrent();
    // Only installed residents, before Sense and before drawing. At most
    // three moving legs and four short tests per leg, no idle traces.
    if (Accepted)
    {
        // One fresh sample shared by all emerging residents. Possession
        // can change after Sense. No render views, actor scans or traces.
        TArray<FVector,TInlineAllocator<4>> Feet;
        bool Sampled=false;
        for (const auto& Body:Shelters->Live)
        {
            auto& Site=Census.Sites[Body.Resident];
            if (!Sampled && Site.Den.Phase==Wilds::Warren::Step::Leave && Now>Before)
            {
                for (auto It=GetWorld()->GetPlayerControllerIterator();It;++It)
                {
                    const auto* PC=It->Get();
                    const APawn* Visitor=PC ? PC->GetPawn() : nullptr;
                    if (IsValid(Visitor)) Feet.Add(Visitor->GetNavAgentLocation());
                }
                Sampled=true;
            }
            if (Wilds::CheckRabbitStep(*GetWorld(),*Island,Site,Before,Now,Feet,Audit))
                ForceNetUpdate();
        }
    }
    if (Audit)
    {
        const double Elapsed=FPlatformTime::Seconds()-Start;
        ++Shelters->Checks;
        Shelters->Seconds+=Elapsed;
        Shelters->Peak=FMath::Max(Shelters->Peak,Elapsed);
    }
    if (!Accepted) DropShelters();
#endif
}

void ALivingWilds::DropShelters()
{
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    RemoveWalkBlock();
#endif
    if (!Shelters) return;
    const auto Generation=Shelters->Generation;
    if (Shelters->Checks)
        UE_LOG(LogTemp,Display,TEXT("WILDS_SHELTER_COST generation=%llu frames=%llu checks=%llu total_ms=%.4f peak_ms=%.4f"),
            Generation,Shelters->Frames,Shelters->Checks,1000.*Shelters->Seconds,1000.*Shelters->Peak);
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    // Travel can withdraw the physical sites without another presentation tick.
    ClearFeeding(Generation);
#endif
    Shelters.Reset();
    auto* World=GetWorld();
    if (World)
        if (auto* Registry=World->GetSubsystem<UWildlifeWorld>())
            Registry->ShelterLease.End(Generation);
    const auto* Clock=World ? World->GetGameState() : nullptr;
    const double Now=Clock ? Clock->GetServerWorldTimeSeconds() : World ? World->GetTimeSeconds() : 0.;
    int32 Released=0;
    for (auto& Site:Census.Sites)
        if (Site.ShelterGeneration==Generation)
        {
            Wilds::ReleaseRabbit(Site,Now);
            ++Released;
        }
    UE_LOG(LogTemp,Display,TEXT("WILDS_COVER end=%llu residents=%d clock=%.3f"),Generation,Released,Now);
    if (World && Released) ForceNetUpdate();
}

void UWildlifeWorld::WithdrawWarrens(const AIsland& Land,uint64 Generation)
{
    if (IsInGameThread() && Host.IsValid() && Host->Shelters &&
        Host->Shelters->Owner.Get()==&Land && Host->Shelters->Generation==Generation)
        Host->DropShelters();
}

#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
// Audit only. WalkShelter marked a real eye on this tick. Wait for Draw
// to replace last frame's subjects before using the Journal's public query.
// No camera or observation state is written, even on a failed sample.
void ALivingWilds::InspectWalkSubject(double Now,int32 SiteIndex,const TCHAR* Label) const
{
#if __has_include("../Verdant/Relics/WoodBodiesUE.h")
    const auto* PC=GetWorld()->GetFirstPlayerController();
    const auto* Registry=GetWorld()->GetSubsystem<UWildlifeWorld>();
    if (!PC || !PC->PlayerCameraManager || !PC->GetCharacter() || PC->GetViewTarget()!=PC->GetCharacter() ||
        !Registry || !SheltersCurrent() || !Census.Sites.IsValidIndex(SiteIndex) ||
        Census.World!=Island->WorldId || !Registry->PresentationFor(Census.World)) return;
    const auto& S=Census.Sites[SiteIndex];
    if (S.Key!=2712963596u || S.ShelterGeneration!=Shelters->Generation ||
        S.Den.Phase!=Wilds::Warren::Step::Wait) return;
    const auto* Seat=Shelters->Live.FindByPredicate([SiteIndex](const auto& Den)
        {return Den.Resident==SiteIndex;});
    if (!Seat || Seat->Proof.Event!=10167019767438754ull || Seat->Instance!=0) return;
    const auto Id=Wilds::Member(S.Key,0);
    const FWildSubject* Current=nullptr;
    for (const auto& Subject:Registry->Subjects())
    {
        if (Subject.World!=Census.World) return;
        if (Subject.Id!=Id) continue;
        if (Current || Subject.Species!=TEXT("Brush rabbit")) return;
        Current=&Subject;
    }
    if (!Current || Current->Center.ContainsNaN()) return;
    const auto& View=PC->PlayerCameraManager->GetCameraCacheView();
    const auto Direction=View.Rotation.Vector();
    const FVector Delta=Current->Center-View.Location;
    if (Delta.ContainsNaN() || Delta.IsNearlyZero() || Direction.ContainsNaN()) return;
    const auto Identify=[&](const FVector& Ray)
    {
        FWildSubject Hit{};
        if (!Registry->Observe(View.Location,Ray,Hit)) return 0;
        if (Hit.World!=Census.World || Hit.Id!=Id) return 2;
        return Hit.Species==Current->Species && Hit.Center.Equals(Current->Center,.001) &&
               Hit.RadiusCm==Current->RadiusCm ? 1 : 3;
    };
    const int32 Actual=Identify(Direction);
    // A separate diagnostic direction isolates cover from player aim.
    const int32 Centred=Identify(Delta);
    FHitResult Block;
    const bool Obstructed=GetWorld()->LineTraceSingleByChannel(Block,View.Location,
        Current->Center,ECC_Visibility,FCollisionQueryParams::DefaultQueryParam);
    const int32 Gate=!Obstructed ? 0 :
        (Block.GetComponent()==Seat->Mesh.Get() && Block.Item==Seat->Instance ? 1 : 2);
    const auto Pose=Wilds::Warren::Physical::Local(Seat->Proof.Pose)*Island->GetActorTransform();
    const FVector Expected=S.RabbitPoint(Now)+FVector(0.,0.,11.82*(.94+.12*Wilds::Unit(Id))+.12);
    UE_LOG(LogTemp,Display,TEXT("WILDS_WITNESS view=%s key=%u generation=%llu world=%s serial=%llu id=%u t=%.6f eye=%s radius=%.4f error=%.5f range=%.4f dot=%.6f miss=%.4f gate=%d centre=%d actual=%d"),
        Label,S.Key,Shelters->Generation,*Census.World.ToString(EGuidFormats::Digits),
        Registry->PresentationFor(Census.World),Id,Now,*Pose.InverseTransformPosition(View.Location).ToString(),
        Current->RadiusCm,FVector::Distance(Current->Center,Expected),Delta.Size(),(Direction|Delta.GetSafeNormal()),
        (Delta-Direction*(Direction|Delta)).Size(),Gate,Centred,Actual);
#endif
}

bool ALivingWilds::BrushFloor(int32 Index) const
{
#if __has_include("../Verdant/Relics/WoodBodiesUE.h") && __has_include("../Verdant/Relics/Rib3303.h")
    namespace W=Wilds::Warren;
    if (!W::Physical::Trial3303::Selected || !SheltersCurrent() || !Census.Sites.IsValidIndex(Index))
        return false;
    for (const auto& Body:Shelters->Live)
    {
        if (Body.Resident!=Index) continue;
        const auto& P=Body.Proof;
        const auto Pose=W::Physical::Local(P.Pose)*Island->GetActorTransform();
        int32 Face=INDEX_NONE;
        return Body.Instance==0 && P.Receipt==0x935b84b7db428fe9ull &&
            W::InspectSupport(*Island,Pose,*Body.Mesh.Get(),Body.Instance,P.Key,P.Event,P.Tree,
                Shelters->Generation,TEXT("Fit"),&Face) && Face==219108;
    }
#endif
    return false;
}

bool ALivingWilds::InspectShelter(int32 SiteIndex,double Now,FVector Eye,const TCHAR* Label) const
{
#if __has_include("../Verdant/Relics/WoodBodiesUE.h")
    if (!SheltersCurrent() || Eye.ContainsNaN() || !Census.Sites.IsValidIndex(SiteIndex)) return false;
    const auto& Resident=Census.Sites[SiteIndex];
    if (Resident.Den.Phase!=Wilds::Warren::Step::Wait || Resident.RabbitLeg.Num()!=1 ||
        !Resident.RabbitLeg[0].bLow || Resident.RabbitLeg[0].Crouch(Now)<.99) return false;
    for (const auto& Site:Shelters->Live)
    {
        if (Site.Resident!=SiteIndex) continue;
        const auto Pose=Wilds::Warren::Physical::Local(Site.Proof.Pose)*Island->GetActorTransform();
        if (FParse::Param(FCommandLine::Get(),TEXT("WarrenSupport")) &&
            !Wilds::Warren::InspectSupport(*Island,Pose,*Site.Mesh.Get(),Site.Instance,
                Resident.Key,Site.Proof.Event,Site.Proof.Tree,Shelters->Generation,Label)) return false;
        const auto Rabbit=Resident.RabbitPoint(Now);
        const auto At=Pose.InverseTransformPosition(Rabbit);
        if (FMath::Abs(At.X-52.)>3. || FMath::Abs(At.Y)>3. || FMath::Abs(At.Z)>6.) return false;
        // Same 18-point bounds as the Relics comparison, anchored on the
        // live feet. A ray blocked by a bush, ground or another body cannot
        // be credited to this roof. This is a collision check, not pixels.
        int Wood=0,Clear=0,Middle=0;
        std::array<FVector,18> Targets;
        uint32 Physical=0,FreeSight=0;
        unsigned Ray=0;
        for (int X:{-21,0,21})
            for (int Y:{-11,0,11})
                for (double Z:{11.82,27.})
                {
                    const FVector Target=Rabbit+Pose.TransformVectorNoScale(FVector(X,Y,Z));
                    Targets[Ray]=Target;
                    const uint32 Bit=1u<<Ray++;
                    FHitResult Hit;
                    if (!GetWorld()->LineTraceSingleByObjectType(Hit,Eye,Target,
                        FCollisionObjectQueryParams(ECC_WorldStatic)))
                    {
                        FreeSight|=Bit;
                        ++Clear;
                    }
                    else if (Hit.GetComponent()==Site.Mesh.Get() && Hit.Item==Site.Instance)
                    {
                        Physical|=Bit;
                        ++Wood;
                        if (!X && !Y) ++Middle;
                    }
                }
        UE_LOG(LogTemp,Display,TEXT("WILDS_SCREEN view=%s key=%u generation=%llu event=%llu wood=%d centre=%d clear=%d other=%d eye=%s feet=%s"),
            Label,Resident.Key,Shelters->Generation,uint64(Site.Proof.Event),Wood,Middle,Clear,
            18-Wood-Clear,*Pose.InverseTransformPosition(Eye).ToString(),*At.ToString());
        if (FParse::Param(FCommandLine::Get(),TEXT("WarrenSight")))
            return Wilds::Warren::InspectOptics(*GetWorld(),*Site.Mesh.Get(),Site.Instance,
                Label,Resident.Key,Shelters->Generation,uint64(Site.Proof.Event),Eye,Targets,Physical,FreeSight);
        return true;
    }
#endif
    return false;
}
#endif
