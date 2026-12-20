#include "ProvinceDelivery.h"
#include "../../Verdant/Terra/ProvinceGround.h"
#include "Async/Async.h"
#include <atomic>

namespace WayfinderII
{
namespace SurveyHost
{
// Only one retained or in-flight full grid, including across menu reopens.
// No UObjects cross onto the worker. A cancelled bake releases its grid
// before another can be scheduled.
static std::atomic_bool Occupied{false};
constexpr uint32 Version=0x53540201u; // spur 2, tidal outlet 1, no bars

struct FDraft
{
    uint64 Ticket=0;
    std::atomic_bool Cancelled{false};
    Verdant::Province::Chart Layout;
    Terra::Province::Ground Terrain;
};
struct FSlot
{
    uint64 Serial=0;
    TSharedPtr<FDraft,ESPMode::ThreadSafe> Active;
};
}

FWorldActions NewProvinceSurvey()
{
    using namespace SurveyHost;
    const auto Slot=MakeShared<FSlot,ESPMode::ThreadSafe>();
    FWorldActions Actions;
    Actions.Cancel=[Slot](uint64 Ticket){
        check(IsInGameThread());
        if (!Slot->Active || (Ticket && Ticket!=Slot->Active->Ticket)) return;
        Slot->Active->Cancelled.store(true);
        Slot->Active.Reset();
    };
    Actions.Survey=[Slot](TOptional<uint32> Seed,FPreviewReady Ready){
        check(IsInGameThread());
        if (Slot->Active || Occupied.exchange(true))
        {
            Ready({},TEXT("The previous survey is finishing. Try again in a moment."));
            return;
        }
        const uint32 Value=Seed.IsSet() ? Seed.GetValue() : FGuid::NewGuid().A;
        Slot->Active=MakeShareable(new FDraft(),[](FDraft* Old){
            delete Old;
            Occupied.store(false);
        });
        const auto Job=Slot->Active.ToSharedRef();
        Job->Ticket=++Slot->Serial;
        Async(EAsyncExecution::ThreadPool,[Slot,Job,Value,Ready=MoveTemp(Ready)]() mutable {
            const auto Keep=[&Job]{return !Job->Cancelled.load();};
            if (Keep()) Job->Layout=Verdant::Province::Make(Value);
            if (Keep()) Job->Terrain=Terra::Province::Ground::SurveySpur(Value,Job->Layout,Job->Cancelled);
            auto Image=Job->Terrain.Valid() ? MakePreview(Job->Layout,Job->Terrain,Version,Keep)
                                            : std::optional<ProvincePreview>{};
            if (!Keep()) Job->Terrain=Terra::Province::Ground{};
            AsyncTask(ENamedThreads::GameThread,[Slot,Job,Ready=MoveTemp(Ready),Image=MoveTemp(Image)]() mutable {
                if (Job->Cancelled.load() || Slot->Active.Get()!=&Job.Get()) return;
                if (!Image)
                {
                    Slot->Active.Reset();
                    Ready({},TEXT("This landscape could not be surveyed. Try a different seed."));
                    return;
                }
                DeliverProvince(MoveTemp(Ready),Job->Ticket,*Image,Job->Layout,Job->Terrain,Version,{});
            });
        });
    };
    return Actions;
}
}
