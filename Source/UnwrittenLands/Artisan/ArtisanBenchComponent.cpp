#include "ArtisanBenchComponent.h"
#include "GameFramework/Actor.h"
UArtisanBenchComponent::UArtisanBenchComponent()
{
    PrimaryComponentTick.bCanEverTick=false;
}
bool UArtisanBenchComponent::HostReady()const
{
    return IsInGameThread()&&IsValid(GetOwner())&&GetOwner()->HasAuthority()&&GetWorld()!=nullptr;
}
Artisan::BenchOffer UArtisanBenchComponent::Paint(const Artisan::Billet& Source,const Artisan::BenchFocus& Focus,uint64 Frame)
{
    Painted=HostReady()?Artisan::PaintBench(Source,Focus,Frame):Artisan::BenchOffer{};
    return Painted;
}
Artisan::PaddlePlan UArtisanBenchComponent::Confirm(const Artisan::Billet& Source,const Artisan::BenchFocus& Focus,uint64 Frame,
    const Quartermaster::MaterialClaims& Claims,const Artisan::PaddleOrder& Order,
    std::span<const Quartermaster::StockPiece> Stock,std::span<const std::uint64_t> LiveIds)
{
    const auto Seen=Painted;ClearOffer();
    if(HostReady())return Artisan::SubmitBench(Seen,Source,Focus,Frame,Claims,Order,Stock,LiveIds);
    Artisan::PaddlePlan Result;Result.Status=Quartermaster::CutStatus::Denied;Result.Claims=Claims;return Result;
}
