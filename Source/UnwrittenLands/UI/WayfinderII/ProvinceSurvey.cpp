// Windows Development otherwise uses /fp:fast where the editor uses
// /fp:precise. Keep the terrain, vegetation and saved survey receipt in
// one arithmetic mode. This does not change the home world's simulation.
#if defined(_MSC_VER)
#pragma float_control(precise, on, push)
#endif
#include "ProvinceDelivery.h"
#include "SurveyWalk.h"
#include "../../FirstValleyEntry.h"
#include "../../Verdant/Biosphere/SurveyShelf.h"
#include "../../Verdant/Terra/ProvinceGround.h"
#include "Async/Async.h"
#include "Async/TaskGraphInterfaces.h"
#include "CoreGlobals.h"
#include <atomic>
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "../../Verdant/ProvincePilot.h"
#endif

namespace WayfinderII
{
namespace SurveyHost
{
// Only one retained or in-flight full grid, including across menu reopens.
// No UObjects cross onto the worker. A cancelled bake releases its grid
// before another can be scheduled.
// The queue belongs to the game thread. Only cancelled jobs can have
// a successor. Pending holds a callback and seed, never another grid.
static bool Occupied=false;
static bool Retiring=false;
static TFunction<void()> Pending;
static void ReleaseGrid()
{
    check(IsInGameThread());
    Occupied=Retiring=false;
    auto Start=MoveTemp(Pending);
    Pending=nullptr;
    if (Start && !IsEngineExitRequested()) Start();
}
constexpr uint32 Version=0x53540201u; // spur 2, tidal outlet 1, no bars

struct FDraft
{
    uint64 Ticket=0;
    // The landscape receipt includes any erosion of the parent grid.
    // The ecology rules keep their own version and sign the new digest.
    uint32 Edition=Version;
    std::atomic_bool Cancelled{false};
    Verdant::Province::Chart Layout;
    Terra::Province::Ground Terrain;
    // Layout and Terrain are immutable after publishing the map. Only
    // the worker can touch Relief until this release/acquire handoff.
    std::atomic_bool Finished{false};
    TUniquePtr<FSurveyRelief> Relief;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    TUniquePtr<Verdant::Province::Pilot::Window> Area;
#endif
};
struct FSlot
{
    uint64 Serial=0;
    bool Waiting=false;
    TUniquePtr<FSurveyWalk> Visit;
    TSharedPtr<FDraft,ESPMode::ThreadSafe> Active;
};
}

#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
static TWeakPtr<SurveyHost::FDraft,ESPMode::ThreadSafe> PilotDraft;
bool InspectSurvey(UWorld& World)
{
    const auto Job=PilotDraft.Pin();
    return Job && Job->Area && !Job->Cancelled.load() &&
        Verdant::Province::Pilot::Inspect(World,Job->Layout,Job->Terrain,*Job->Area,Job->Ticket,Job->Cancelled);
}
#endif

FWorldActions NewProvinceSurvey()
{
    using namespace SurveyHost;
    const auto Slot=MakeShared<FSlot,ESPMode::ThreadSafe>();
    FWorldActions Actions;
    Actions.Walk=[Slot](uint64 Ticket,ProvinceReceipt Receipt,APlayerController& Player,AIsland& Island,const TOptional<FSurveyPlace>& Place){
        const auto Job=Slot->Active;
        if (!Job || Slot->Visit || !Ticket || Ticket!=Job->Ticket || Job->Cancelled.load() ||
            !SameProvince(Receipt,Job->Layout,Job->Terrain,Job->Edition)) return false;
        auto Visit=MakeUnique<FSurveyWalk>();
        if (!Visit->Open(Player,Island)) return false;
        if (Place && (!Place->Valid() || Place->World!=Receipt)) return false;
        Visit->Requested=Place;
        Slot->Visit=MoveTemp(Visit);
        return true;
    };
    Actions.PrepareWalk=[Slot](FString& Info,bool& Ready){
        const auto Job=Slot->Active;
        const auto& Visit=Slot->Visit;
        if (!Job || Job->Cancelled.load() || !Visit || Visit->Ready) return false;
        if (!Job->Finished.load(std::memory_order_acquire))
        {
            Info=TEXT("Preparing terrain and trees…");
            Ready=false;
            return true;
        }
        if (!Job->Relief || !Visit->Prepare(Job->Layout,Job->Terrain,*Job->Relief,Job->Cancelled,Job->Ticket,Version,Info)) return false;
        Ready=Visit->Ready;
        if (Ready)
            UE_LOG(LogTemp,Display,TEXT("PROVINCE_WALK open=1 ground=%016llx x_cm=%.3f y_cm=%.3f z_cm=%.3f nodes=%d"),
                Job->Terrain.Digest(),Visit->Feet.X,Visit->Feet.Y,Visit->Feet.Z,Job->Relief->Points.Num());
        return true;
    };
    Actions.Advance=[Slot](FVector2D Travel,FVector2D Turn,FVector2D Drag,float Dt,bool High,bool Jump,bool Tree,FString& Info){
        const auto& Job=Slot->Active;
        return Job && !Job->Cancelled.load() && Slot->Visit && Slot->Visit->Ready && Job->Relief &&
            Slot->Visit->Move(Job->Terrain,*Job->Relief,Travel,Turn,Drag,Dt,High,Jump,Tree,Info);
    };
    if (FVisitBody::Available())
        Actions.Expedition=[Slot](bool Start){
            const auto Job=Slot->Active;
            return Job && !Job->Cancelled.load() && Slot->Visit && Slot->Visit->Ready && Job->Relief &&
                Slot->Visit->Expedition(Start);
        };
    Actions.Remember=[Slot](uint64 Ticket,ProvinceReceipt Receipt)->TOptional<FSurveyPlace>{
        const auto Job=Slot->Active;
        if (!Job || Job->Cancelled.load() || !Ticket || Job->Ticket!=Ticket || !Slot->Visit ||
            !Slot->Visit->Ready || !Job->Relief || !SameProvince(Receipt,Job->Layout,Job->Terrain,Job->Edition)) return {};
        return Slot->Visit->Remember(Receipt,Job->Terrain,*Job->Relief);
    };
    Actions.LeaveWalk=[Slot]{
        if (!Slot->Visit) return;
        auto Visit=MoveTemp(Slot->Visit);
        const auto PC=Visit->Player;
        const auto Previous=Visit->Previous;
        if (!Visit->Ready)
        {
            const int32 Pieces=Visit->Bed.Pieces.Num();
            const int32 Frames=Visit->Batches;
            const auto Camera=Visit->Eye;
            const auto TestBed=Visit->Bed.Pieces;
            Visit.Reset();
            const bool Clear=!Camera.IsValid() && !TestBed.ContainsByPredicate([](const auto& Body){
                return Body.IsValid() && (Body->IsRegistered() || Body->IsPhysicsStateCreated());
            });
            UE_LOG(LogTemp,Display,TEXT("PROVINCE_ABORT pieces=%d frames=%d restored=%d clear=%d"),
                Pieces,Frames,int(PC.IsValid() && PC->GetViewTarget()==Previous.Get()),int(Clear));
            return;
        }
        const auto Feet=Visit->Feet;
        const auto Distance=Visit->Distance;
        const int32 Steps=Visit->Steps;
        Visit.Reset();
        UE_LOG(LogTemp,Display,TEXT("PROVINCE_WALK exit=1 steps=%d distance_m=%.4f x_cm=%.3f y_cm=%.3f z_cm=%.3f restored=%d"),
            Steps,Distance,Feet.X,Feet.Y,Feet.Z,int(PC.IsValid() && PC->GetViewTarget()==Previous.Get()));
    };
    Actions.Cancel=[Slot](uint64 Ticket){
        check(IsInGameThread());
        if (Slot->Waiting && !Ticket)
        {
            Slot->Waiting=false;
            Pending=nullptr;
            return;
        }
        if (!Slot->Active || (Ticket && Ticket!=Slot->Active->Ticket)) return;
        Retiring=true;
        Slot->Visit.Reset();
        Slot->Active->Cancelled.store(true);
        Slot->Active.Reset();
    };
    const auto Start=[Slot](uint32 Value,uint32 Edition,bool UseTalus,bool UseBedding,bool UsePlunge,FPreviewReady Ready){
        check(IsInGameThread() && !Occupied && !Slot->Active);
        Slot->Waiting=false;
        Occupied=true;
        Slot->Active=MakeShareable(new FDraft(),[](FDraft* Old){
            // Last reference can drop on either thread. Never destroy
            // the 1,024 terrain allocations in a Slate input handler.
            if (IsEngineExitRequested() || !FTaskGraphInterface::IsRunning())
            {
                delete Old;
                return;
            }
            AsyncTask(ENamedThreads::AnyBackgroundThreadNormalTask,[Old]{
                delete Old;
                if (!IsEngineExitRequested() && FTaskGraphInterface::IsRunning())
                    AsyncTask(ENamedThreads::GameThread,[]{ReleaseGrid();});
            });
        });
        const auto Job=Slot->Active.ToSharedRef();
        Job->Ticket=++Slot->Serial;
        Job->Edition=Edition;
        Async(EAsyncExecution::ThreadPool,[Slot,Job,Value,UseTalus,UseBedding,UsePlunge,Ready=MoveTemp(Ready)]() mutable {
            const auto Keep=[&Job]{return !Job->Cancelled.load() && !IsEngineExitRequested();};
            if (Keep()) Job->Layout=Verdant::Province::Make(Value);
            if (Keep())
            {
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
                if (Job->Edition==Terra::Province::Plucking::Revision)
                {
                    Terra::Province::Plucking::Ledger Ledger{};
                    Job->Terrain=Terra::Province::Ground::SurveyPluck(Value,Job->Layout,Job->Cancelled,Ledger);
                    if (Job->Terrain.Valid() && Keep())
                        for (int32 R=0;R<3;++R)
                            UE_LOG(LogTemp,Display,TEXT("PROVINCE_PLUCK seed=%u ground=%016llx reach=%d cuts=%d removed_l=%llu retained_l=%llu deposits=%d"),
                                Value,Job->Terrain.Digest(),R,Ledger[R].Blocks,Ledger[R].CutL,Ledger[R].TalusL,Ledger[R].Deposits);
                }
                else
#endif
                    Job->Terrain=Terra::Province::Ground::SurveySpur(Value,Job->Layout,Job->Cancelled);
            }
            auto Image=Job->Terrain.Valid() ? MakePreview(Job->Layout,Job->Terrain,Job->Edition,Keep)
                                            : std::optional<ProvincePreview>{};
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
            if (Image && Value==232 && FParse::Param(FCommandLine::Get(),TEXT("ProvincePassage")))
            {
                Job->Area=MakeUnique<Verdant::Province::Pilot::Window>();
                if (!Job->Area->Prepare(Job->Layout,Job->Terrain,Keep)) Job->Area.Reset();
            }
#endif
            const bool Mapped=Image.has_value();
            if (IsEngineExitRequested() || !FTaskGraphInterface::IsRunning()) return;
            AsyncTask(ENamedThreads::GameThread,[Slot,Job,Ready=MoveTemp(Ready),Image=MoveTemp(Image)]() mutable {
                if (IsEngineExitRequested() || Job->Cancelled.load() || Slot->Active.Get()!=&Job.Get()) return;
                if (!Image)
                {
                    Retiring=true;
                    Slot->Active.Reset();
                    Ready({},TEXT("This landscape could not be surveyed. Try a different seed."));
                    return;
                }
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
                if (Job->Area) PilotDraft=Job;
#endif
                DeliverProvince(MoveTemp(Ready),Job->Ticket,*Image,Job->Layout,Job->Terrain,Job->Edition,{});
            });
            if (Mapped && Keep())
            {
                Job->Relief=MakeUnique<FSurveyRelief>();
                const double Began=FPlatformTime::Seconds();
                const bool Built=Job->Relief->Prepare(Job->Layout,Job->Terrain,UsePlunge,Keep);
                const double Sculpted=FPlatformTime::Seconds();
                const auto& Falls=Job->Relief->Grid.Fall;
                const bool Planted=Built && Job->Relief->Grove.Prepare(Job->Layout,Job->Terrain,Job->Cancelled,
                    Job->Ticket,Version,Falls,Job->Relief->Grid) && (!Falls || Job->Relief->UpperGrove.Prepare(Job->Layout,Job->Terrain,
                    Job->Cancelled,Job->Ticket,Version,Falls,Job->Relief->Grid,true)) &&
                    Job->Relief->Crags.Prepare(Job->Terrain,Job->Relief->Grid,Job->Relief->Grove,Job->Relief->UpperGrove,UseTalus,UseBedding,Keep);
                if (Keep())
                    UE_LOG(LogTemp,Display,TEXT("PROVINCE_RELIEF surface=%d forest=%d mesh_ms=%.3f trees_ms=%.3f"),
                        int(Built),int(Planted),(Sculpted-Began)*1000.,(FPlatformTime::Seconds()-Sculpted)*1000.);
                if (!Planted) Job->Relief.Reset();
                else if (Falls && Keep() && FParse::Param(FCommandLine::Get(),TEXT("ProvinceShelf")))
                {
                    auto& Shape=*Job->Relief;
                    auto& Grove=Shape.UpperGrove;
                    if (Grove.Owners && Grove.Lower && Grove.Meadow)
                    {
                        const auto Gate=FSurveyGrove::Access(Job->Layout,Job->Terrain,Job->Cancelled,Job->Ticket,Version,Falls);
                        const auto Report=Plants::Shelf::Extend(*Grove.Lower,*Grove.Owners,Gate,Shape.Grid,*Grove.Meadow,
                            [&](const auto& Row){
                                const auto& P=Row.Pose.Pivot;
                                for (const auto& Block:Shape.Crags.Blocks)
                                    if (Crag::Touches(Block,P.X,P.Y,Row.RadiusM+.06)) return false;
                                return true;
                            });
                        if (Report) UE_LOG(LogTemp,Display,TEXT("PROVINCE_SHELF seed=%u tested=%u fit=%u toe=%u lip=%u young=%u fern=%u"),
                            Value,Report->Tested,Report->Fitted,Report->Toe,Report->Lip,Report->Young,Report->Fern);
                    }
                }
            }
            Job->Finished.store(true,std::memory_order_release);
        });
    };
    Actions.Survey=[Slot,Start](TOptional<uint32> Seed,const TOptional<FSurveyPlace>& Reopen,FPreviewReady Ready){
        check(IsInGameThread());
        if (IsEngineExitRequested()) return;
        if (Slot->Active || Slot->Waiting || Pending || (Occupied && !Retiring))
        {
            Ready({},TEXT("Another survey is already open."));
            return;
        }
        const uint32 Value=Seed.IsSet() ? Seed.GetValue() : FGuid::NewGuid().A;
        // Pick the requested physical edition before the worker builds the
        // mesh. The UI and the walk still verify the full result afterwards.
        uint32 Edition=Version;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        if (FParse::Param(FCommandLine::Get(),TEXT("ProvincePluck")) &&
            (!Reopen || Reopen->World.Version==Terra::Province::Plucking::Revision))
            Edition=Terra::Province::Plucking::Revision;
#endif
        const bool UseTalus=Reopen ? (Reopen->Art & FSurveyWalk::WithTalus)!=0 :
            !FParse::Param(FCommandLine::Get(),TEXT("NoProvinceTalus"));
        bool UseBedding=Reopen && (Reopen->Art & FSurveyWalk::WithBedding)!=0;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        if (!Reopen && UseTalus) UseBedding=FParse::Param(FCommandLine::Get(),TEXT("ProvinceBedding"));
#endif
        const bool UsePlunge=Reopen ? (Reopen->Art & FSurveyWalk::WithPlunge)!=0 :
            !FParse::Param(FCommandLine::Get(),TEXT("NoProvincePlunge"));
        if (!Occupied) { Start(Value,Edition,UseTalus,UseBedding,UsePlunge,MoveTemp(Ready)); return; }
        Slot->Waiting=true;
        Pending=[Start,Value,Edition,UseTalus,UseBedding,UsePlunge,Ready=MoveTemp(Ready)]() mutable {
            Start(Value,Edition,UseTalus,UseBedding,UsePlunge,MoveTemp(Ready));
        };
    };
    return Actions;
}
}
#include "../../FirstValley.inl"
#if defined(_MSC_VER)
#pragma float_control(pop)
#endif
