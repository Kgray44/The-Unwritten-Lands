#pragma once
#include "CoreMinimal.h"
#include "../Engineering/ReelAssembly.h"

class APlayerController;
namespace Tether {class FRefitTable;}

namespace ReelHost
{
struct FOption
{
    Ingenuity::Reel::Part Item{};
    uint8 Roles=0;
    FString Label,Block;
    uint64 Mate=0;
};
struct FView
{
    uint64 Session=0,Revision=0;
    Ingenuity::Reel::Build Installed{};
    TArray<FOption> Parts;
    double LoadN=0.,TravelM=0.,MinLoadN=0.,MaxLoadN=0.,StepN=0.;
    FString Reason;
};
struct FDraft
{
    uint64 Session=0,Revision=0,Driver=0,Driven=0,Spool=0,Line=0;
    double LoadN=0.,TravelM=0.;
};
struct FQuote
{
    uint64 Token=0;
    Ingenuity::Reel::Report Before{},After{};
    bool CanTry=false,CanFit=false;
    FString Reason;
};
struct FReply
{
    bool Accepted=false;
    FString Reason;
    FView View;
    FQuote Quote;
    double Seconds=0.,TravelM=0.;
};

// Local workshop adapter. An offer is single-use and bound to a specific
// host session. The view never grants ownership or authorizes a transfer.
struct FAccess
{
    static bool Open(APlayerController&,uint64 Binding,FView& Out);
    static bool Current(APlayerController&,uint64 Binding,uint64 Session,uint64 Revision);
    static void Close(APlayerController&,uint64 Binding,uint64 Session);
    static Tether::FRefitTable* Table(APlayerController&,uint64 Binding,uint64 Session);
    static FQuote Quote(APlayerController&,uint64 Binding,const FDraft&);
    static FReply TryLoad(APlayerController&,uint64 Binding,uint64 Session,uint64 Token);
    static FReply Commit(APlayerController&,uint64 Binding,uint64 Session,uint64 Token);
};
}
