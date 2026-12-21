// First Valley 01. Compiled with the same precise arithmetic as Province.
// The pilot owns its world from level load. Never transfer a survey pawn.
#include "Odyssey/Forest.h"

namespace FirstValley
{
using namespace WayfinderII::SurveyHost;
constexpr uint64 Pilot=0x4f44590100000001ull;
struct FPlan
{
    TSharedRef<FDraft,ESPMode::ThreadSafe> Job=MakeShared<FDraft,ESPMode::ThreadSafe>();
    Odyssey::Route Walk;
    Odyssey::Forest Trees;
    bool Prepared=false;

    bool Generate()
    {
        const auto Keep=[this]{return !Job->Cancelled.load() && !IsEngineExitRequested();};
        auto& Map=Job->Layout;
        auto& Ground=Job->Terrain;
        if (!Keep()) return false;
        Map=Verdant::Province::Make(204);
        Ground=Terra::Province::Ground::SurveySpur(204,Map,Job->Cancelled);
        if (!Ground.Valid() || Ground.Digest()!=0x0a58ac216a7ca09full ||
            Map.Signature()!=0x0d00d8c533d6926bull || !Keep()) return false;
        Job->Relief=MakeUnique<FSurveyRelief>();
        auto& Shape=*Job->Relief;
        const auto Base=MakeUnique<Odyssey::Grid>();
        Base->Select(Ground,Map);
        if (!Base->Fall) return false;
        const auto Gate=FSurveyGrove::Access(Map,Ground,Job->Cancelled,Job->Ticket,Version,Base->Fall);
        // The same two full, disjoint competitions are reconstructed at mesh
        // authoring. Compare their complete signatures before registration.
        for (const bool Upper:{false,true})
        {
            const auto Focus=Upper ? Verdant::Province::Point{Base->Fall->Look.X,Base->Fall->Look.Y} : Map.Start;
            auto Window=MakeUnique<Forest::Window>();
            if (!Window->PrepareAt(Gate,Focus) || !Trees.Add(*Window,Gate)) return false;
        }
        const Odyssey::Snapshot Id{{Map.Signature(),Ground.Digest(),Pilot,Forest::StaticWater},
            Job->Ticket,Pilot,Trees.Signature(),Trees.Prior(),Pilot,Job->Ticket};
        Walk=Odyssey::Prepare(Ground,Map,*Base,Shape.Grid,Id,Job->Cancelled,
            [this](auto A,auto B){return Trees.Clear(A,B);},[&](auto K){return K==Id && Keep();});
        if (!Walk.Ready() || Walk.Feet.size()<2 || Walk.LengthM<1000. || Walk.LengthM>2000.) return false;

        // Fill a continuous shoulder on each side of the walk before the one
        // immutable collision cook. Never exchange the ground under a player.
        for (const auto& P:Walk.Feet)
        {
            const int X=int(std::floor((P.X+1024.)/16.)),Y=int(std::floor((P.Y+1024.)/16.));
            for (int J=Y-1;J<=Y+1;++J) for (int I=X-1;I<=X+1;++I)
            {
                if (I<0 || J<0 || I>=Odyssey::Grid::N || J>=Odyssey::Grid::N) return false;
                if (!Shape.Grid.Dense(I,J))
                {
                    Shape.Grid.Base[J*Odyssey::Grid::N+I]=0;
                    ++Shape.Grid.Fine;
                }
            }
        }
        if (!Shape.BuildSelected(Ground,true,Keep) || !Shape.Jet.Active || !Keep()) return false;
        const auto& Falls=Shape.Grid.Fall;
        if (!Shape.Grove.Prepare(Map,Ground,Job->Cancelled,Job->Ticket,Version,Falls,Shape.Grid) ||
            !Shape.UpperGrove.Prepare(Map,Ground,Job->Cancelled,Job->Ticket,Version,Falls,Shape.Grid,true) ||
            !Shape.Grove.Owners || !Shape.UpperGrove.Owners ||
            !Shape.Crags.Prepare(Ground,Shape.Grid,Shape.Grove,Shape.UpperGrove,true,false,Keep)) return false;
        Odyssey::Forest Actual;
        return Actual.Add(*Shape.Grove.Owners,Gate) && Actual.Add(*Shape.UpperGrove.Owners,Gate) &&
            Actual.Signature()==Id.Forest && Actual.Stems==Trees.Stems && Keep();
    }
};
}

struct FFirstValleyRun
{
    TSharedRef<FirstValley::FPlan,ESPMode::ThreadSafe> Plan=MakeShared<FirstValley::FPlan,ESPMode::ThreadSafe>();
    WayfinderII::SurveyHost::FSurveyWalk Scene;
    FFirstValleyFalls Falls;
    FGuid Identity;
    bool Started=false,Failed=false,Arrived=false;
    double AnnounceUntil=0.;
    float WindClock=0.f;

    void Refuse(AIsland& Site,const TCHAR* Step)
    {
        Failed=true;
        Falls.Close();
        Site.ValleyStatus=TEXT("Unable to open the walk. Press F10 to return to Windward.");
        UE_LOG(LogTemp,Warning,TEXT("FIRST_VALLEY refused=%s"),Step);
    }

    bool Land(AIsland& Site,AHorizonController& PC)
    {
        auto& Job=Plan->Job.Get();
        const auto& Shape=*Job.Relief;
        const auto& Path=Plan->Walk;
        const auto Anchor=Scene.Bed.WorldOrigin;
        const FirstValley::FSurface Contact{Shape,Scene.Floor,Job.Terrain,Scene.Contact,Scene.Bed};
        auto* World=Site.GetWorld();
        auto* Mode=World->GetAuthGameMode<AHorizonMode>();
        if (!Mode || PC.GetPawn() || !Scene.HasFalls || !Scene.Bed.Complete() ||
            !Scene.StartTrees.Done || !Scene.BankTrees.Done ||
            Scene.StartTrees.Tree+Scene.BankTrees.Tree!=int(Plan->Trees.Stems)) return false;
        const auto* ClassToSpawn=Mode->GetDefaultPawnClassForController(&PC);
        const auto* Walker=ClassToSpawn ? Cast<ACharacter>(ClassToSpawn->GetDefaultObject()) : nullptr;
        if (!Walker || !Walker->GetCharacterMovement() || !Walker->GetCapsuleComponent()) return false;
        const auto* Capsule=Walker->GetCapsuleComponent();
        const float Radius=Capsule->GetScaledCapsuleRadius(),Half=Capsule->GetScaledCapsuleHalfHeight();
        if (!(Radius>0.f && Radius<=44.f && Half>=Radius)) return false;
        const auto Body=FCollisionShape::MakeCapsule(Radius,Half);
        const auto Current=[&](const auto& Id,auto K){
            return Site.WorldId==Identity && !Job.Cancelled.load() && Id==Path.Id &&
                Contact.Current(K) && Scene.Bed.OwnerActor.Get()==&Site && PC.GetWorld()==World;
        };
        FVector Spawn=FVector::ZeroVector;
        const auto Clear=[&](auto K,auto A,auto B){
            if (!Current(Path.Id,K) || A!=B || !Plan->Trees.Clear(A,B)) return false;
            const auto Face=Job.Terrain.Face(A.X,A.Y);
            if (!Face) return false;
            const FVector Foot=Anchor+100.*FVector(A.X,A.Y,Face->Height(A.X,A.Y));
            FHitResult Hit;
            if (!World->SweepSingleByChannel(Hit,Foot+FVector::UpVector*(Half+50.f),
                Foot+FVector::UpVector*(Half-3.f),FQuat::Identity,ECC_Pawn,Body) ||
                Hit.bStartPenetrating || !Scene.Bed.Contains(Hit.GetComponent()) ||
                !Walker->GetCharacterMovement()->IsWalkable(Hit)) return false;
            Spawn=Hit.Location+FVector::UpVector*2.2;
            return !World->OverlapBlockingTestByChannel(Spawn,FQuat::Identity,ECC_Pawn,Body);
        };
        // Only the two installed groves, static registered water including
        // plume protection, and immutable crags belong to this pilot edition.
        const Odyssey::Admission Entry{Path.Id,Scene.Contact,true,true,true,true,true};
        const auto Start=Odyssey::Offer(Job.Layout,Job.Terrain,Path,Entry,Contact,Clear,Current);
        if (!Start || !Falls.Install(Site,PC,Anchor,Entry,Path,Job.Terrain,Shape,Scene.Floor,Scene.Pool.Get())) return false;
        const auto P=Path.Feet[std::min<size_t>(10,Path.Feet.size()-1)];
        const auto Heading=FVector(P.X-Start->Feet.X,P.Y-Start->Feet.Y,0.).Rotation();
        Mode->RestartPlayerAtTransform(&PC,FTransform(Heading,Spawn));
        auto* Pawn=PC.GetCharacter();
        if (!Pawn || !Pawn->GetActorLocation().Equals(Spawn,1.) || !Current(Path.Id,Scene.Contact)) return false;
        AnnounceUntil=World->GetTimeSeconds()+8.;
        Site.ValleyStatus=TEXT("Walk uphill through the trees. V changes view. F10 returns to the menu.");
        UE_LOG(LogTemp,Display,TEXT("FIRST_VALLEY spawn=1 distance_m=%.3f stems=%u blocks=%d feet=%.3f,%.3f,%.3f yaw=%.2f"),
            Path.LengthM,Plan->Trees.Stems,Shape.Grid.Fine,Start->Feet.X,Start->Feet.Y,Start->FloorM,Heading.Yaw);
        return true;
    }
};

void AIsland::BeginFirstValley()
{
    FirstValley=MakeShared<FFirstValleyRun>();
    auto& Run=*FirstValley;
    Run.Identity=WorldId;
    const auto Work=Run.Plan;
    Work->Job->Ticket=(uint64(WorldId.A)<<32)|WorldId.B;
    if (!Work->Job->Ticket) Work->Job->Ticket=1;
    ValleyStatus=TEXT("Finding a way through the forest…     F10 to leave");
    Async(EAsyncExecution::ThreadPool,[Work]{
        Work->Prepared=Work->Generate();
        Work->Job->Finished.store(true,std::memory_order_release);
    });
}

void AIsland::EndFirstValley()
{
    if (!FirstValley) return;
    FirstValley->Plan->Job->Cancelled.store(true);
    FirstValley.Reset();
}

void AIsland::AdvanceFirstValley(float Delta)
{
    auto& Run=*FirstValley;
    if (Run.Failed) return;
    auto& Job=Run.Plan->Job.Get();
    if (!Job.Finished.load(std::memory_order_acquire)) return;
    if (!Run.Plan->Prepared) { Run.Refuse(*this,TEXT("generation")); return; }
    auto* PC=Cast<AHorizonController>(GetWorld()->GetFirstPlayerController());
    if (!PC || !PC->PlayerCameraManager) return;
    if (!PC->IsLocalController() || PC->GetNetMode()!=NM_Standalone || Run.Identity!=WorldId)
    { Run.Refuse(*this,TEXT("session")); return; }
    auto& Scene=Run.Scene;
    if (!Scene.Ready)
    {
        Scene.Player=PC;
        Scene.Source=this;
        if (!Scene.Prepare(Job.Layout,Job.Terrain,*Job.Relief,Job.Cancelled,Job.Ticket,
            WayfinderII::SurveyHost::Version,ValleyStatus,this)) Run.Refuse(*this,TEXT("installation"));
        return;
    }
    if (!Run.Started)
    {
        Run.Started=true;
        if (!Run.Land(*this,*PC)) Run.Refuse(*this,TEXT("landing"));
        return;
    }
    const auto* Walker=PC->GetCharacter();
    if (!Walker || PC!=Scene.Player.Get()) { Run.Refuse(*this,TEXT("possession")); return; }
    const double Now=GetWorld()->GetTimeSeconds();
    const FVector2D Air(WindAt(Now));
    Run.WindClock-=Delta;
    if (Run.WindClock<=0.f)
    {
        Run.WindClock=.125f;
        const auto Gust=Air*Verdant::Wildwood::CrownGain(Air.Size(),CrownFlex);
        for (auto* ForestRun:{&Scene.StartTrees,&Scene.BankTrees})
        {
            for (auto& Ref:ForestRun->Wind) if (auto* Material=Ref.Get())
            {
                Material->SetVectorParameterValue(TEXT("Wind"),FLinearColor(Gust.X,Gust.Y,1.f));
                Material->SetScalarParameterValue(TEXT("Wetness"),GroundWetness(Now));
            }
            if (auto* GrassMesh=ForestRun->GrassHost.Get())
                if (auto* MID=Cast<UMaterialInstanceDynamic>(GrassMesh->GetMaterial(0)))
                    MID->SetVectorParameterValue(TEXT("WindVelocity"),FLinearColor(Air.X,Air.Y,0.f));
        }
    }
    const auto Current=[&](const auto& Id,auto Key){
        return FirstValley && Id==Run.Plan->Walk.Id && Key==Scene.Contact && !Job.Cancelled.load() &&
            Scene.Bed.Complete() && Scene.Bed.OwnerActor.Get()==this && Scene.Floor.Num()==Job.Relief->Patches.Num();
    };
    if (!Run.Falls.Present(Run.Plan->Walk.Id,Current,Delta,Air))
    { Run.Refuse(*this,TEXT("water")); return; }
    if (Now>Run.AnnounceUntil) ValleyStatus.Reset();
    if (!Run.Arrived && FVector::DistSquared2D(Walker->GetActorLocation(),GetActorLocation()+Job.Relief->Jet.Lip)<FMath::Square(2500.))
    {
        Run.Arrived=true;
        UE_LOG(LogTemp,Display,TEXT("FIRST_VALLEY near_falls=1 position=%s"),*Walker->GetActorLocation().ToString());
    }
}
