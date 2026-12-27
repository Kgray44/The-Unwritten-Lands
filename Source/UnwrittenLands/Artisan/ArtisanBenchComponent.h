#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "BeamStudy.h"
#include "ArtisanBenchComponent.generated.h"

// Opt-in authorable bench seam. Core supplies actual authority, local stock,
// focus and output supports, then commits returned Quartermaster proposal
// atomically. No Level Tick, player grant, RPC, input or inventory owner.
UCLASS(ClassGroup=(UnwrittenLands), meta=(BlueprintSpawnableComponent))
class UArtisanBenchComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    UArtisanBenchComponent();
    Artisan::BenchOffer Paint(const Artisan::Billet& Source,const Artisan::BenchFocus& Focus,uint64 Frame);
    Artisan::PaddlePlan Confirm(const Artisan::Billet& Source,const Artisan::BenchFocus& Focus,uint64 Frame,
        const Quartermaster::MaterialClaims& Claims,const Artisan::PaddleOrder& Order,
        std::span<const Quartermaster::StockPiece> Stock,std::span<const std::uint64_t> LiveIds);
    // Supply the live authority snapshot, never a client-supplied claim or
    // allocation. The same operation can be retried after losing the reply.
    Artisan::BeamResult ConfirmCut(const Artisan::BeamStudy& Page,const Artisan::BeamAuthority& Fresh,
        const Quartermaster::MaterialClaims& Claims,const Quartermaster::PackGraph& Graph,
        std::span<const Quartermaster::StockPiece> Stock,std::span<const std::uint64_t> LiveIds,
        const Artisan::BeamReceipt* Accepted,TFunctionRef<bool(const Artisan::PreparedBeam&)> Publish,
        Artisan::BeamReceipt& Out) const;
    void ClearOffer(){Painted={};}
private:
    bool HostReady()const;
    Artisan::BenchOffer Painted{};
};
