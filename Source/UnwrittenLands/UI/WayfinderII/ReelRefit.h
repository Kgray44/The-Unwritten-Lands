#pragma once
#include <cstdint>

// Release must still address the exact part, draft and station that were
// painted. Moving off a target disarms it even if the pointer comes back.
namespace WayfinderII::Refit
{
using Id=std::uint64_t;
enum class Command { None, Cover, Driver, Driven, Drum, Cord, Previous, Next,
    Trial, Review, Install, Back, Readout, Load, Revert, Suggest };

constexpr Command MainAction(bool Reviewing,bool Proposed,bool Stalled)
{
    if (Reviewing) return Command::Install;
    if (Proposed) return Command::Review;
    return Stalled ? Command::Suggest : Command::Trial;
}
struct Intent
{
    Command Action=Command::None;
    Id Binding=0,Session=0,Revision=0,Token=0,Generation=0;
    bool operator==(const Intent&) const=default;
};
struct Press
{
    Intent Down{};
    constexpr void Cancel() { Down={}; }
    constexpr bool Start(Intent Hit)
    {
        if (Down.Action!=Command::None || Hit.Action==Command::None || !Hit.Binding ||
            !Hit.Session || !Hit.Generation) return false;
        if ((Hit.Action==Command::Trial || Hit.Action==Command::Load ||
            Hit.Action==Command::Review || Hit.Action==Command::Install ||
            Hit.Action==Command::Suggest) && !Hit.Token) return false;
        Down=Hit;
        return true;
    }
    constexpr void Track(Intent Hit) { if (Down!=Hit) Cancel(); }
    constexpr Command Release(Intent Hit)
    {
        const auto Result=Hit==Down ? Down.Action : Command::None;
        Cancel();
        return Result;
    }
};

struct Parts
{
    Id Driver,Driven,Spool,Line;
    bool operator==(const Parts&) const=default;
    constexpr bool Valid() const
    {
        return Driver && Driven && Spool && Line && Driver!=Driven && Driver!=Spool &&
            Driver!=Line && Driven!=Spool && Driven!=Line && Spool!=Line;
    }
    constexpr Parts Replace(int Group,Id First,Id Mate=0) const
    {
        auto Copy=*this;
        if (Group==0) { Copy.Driver=First; Copy.Driven=Mate; }
        else if (Group==1) Copy.Spool=First;
        else if (Group==2) Copy.Line=First;
        return Copy;
    }
    constexpr bool OneSwap(const Parts& Other) const
    {
        if (!Valid() || !Other.Valid() || (Driver!=Other.Driver)!=(Driven!=Other.Driven)) return false;
        return int(Driver!=Other.Driver)+int(Spool!=Other.Spool)+int(Line!=Other.Line)==1;
    }
};

// Clamp an authoritative trace to the accepted run. Never animate a stall.
constexpr double Remaining(double Start,double Travel,double Paid)
{
    if (!(Start>0. && Travel>0. && Travel<=Start && Paid>=0.)) return Start;
    return Start-(Paid>Travel ? Travel : Paid);
}
}

#if !defined(WII_REFIT_PORTABLE) && __has_include("../../Equipment/ReelHost.h") && __has_include("../../Tether/RefitTable.h")
#include "../../Equipment/ReelHost.h"
#include "../../Tether/RefitTable.h"
#include "InputCoreTypes.h"
class AWayfinderHUD;
class UCanvas;

namespace WayfinderII
{
struct FFieldInk;
class FReelRefit
{
    using Op=Refit::Command;
    using Set=Refit::Parts;
    TWeakObjectPtr<APlayerController> DriverPC;
    uint64 Binding=0,Generation=1;
    ReelHost::FView View{};
    ReelHost::FQuote Quote{};
    Ingenuity::Reel::Report Trial{};
    Set Proposal{};
    int32 Group=0,Choice=INDEX_NONE;
    bool Painted=false,Open=false,Reviewing=false,Readout=true,Measured=false,Pad=false;
    double Distance=0.,Duration=0.,Elapsed=0.,PreviousTime=0.;
    FString Notice;
    FKey Held;
    Refit::Press Latch;
    FVector2D Size=FVector2D::ZeroVector,Cursor=FVector2D::ZeroVector;
    Op Hot=Op::None;
    struct Region { Op Code; FVector2D A,B; };
    TArray<Region,TInlineAllocator<16>> Regions;
    Set Installed() const;
    bool Live() const;
    bool Playing() const { return Measured && Elapsed<Duration; }
    bool Swappable() const;
    void Refresh();
    void ResetDraft();
    void Select(int32 Step);
    void Send(bool Fit);
    void Act(Op Code);
    Op Hit(FVector2D Pixel) const;
    Op Resolve(FKey Key,FVector2D Pixel) const;
    Refit::Intent Stamp(Op Code) const;
    void Invalidate();
public:
    bool Active() const { return Binding!=0; }
    bool Begin(APlayerController& PC,uint64 InBinding,FString& Reason);
    void Close();
    void Press(FKey Key,FVector2D Pixel);
    void Release(FKey Key,FVector2D Pixel);
    void Moved(FVector2D Pixel);
    bool Draw(AWayfinderHUD& HUD,UCanvas& Canvas,const FFieldInk& Ink,FVector2D Pixel,bool Gamepad);
};
}
#endif
