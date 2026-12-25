#pragma once
#include <cstdint>
#include <cmath>
namespace Radiance::TemporalVelocity
{
// CPU collection readback paired at game-thread view-family submission;
// not GPU constant capture or an inferred previous owner sample.
// UE5.9 main engine tick submits the view before the late core ticker.
// The previous ticker observation belongs to the next submitted view family,
// never relabel it as a simultaneous material or GPU owner sample.
constexpr bool OwnerTickForFamily(std::uint64_t Tick,std::uint64_t Family)
{return Family>Tick&&Family-Tick==1;}
struct FWindSample {std::uint64_t Frame=0,Serial=0;double X=0.,Y=0.;bool Valid=false;};
struct FWindPair {FWindSample Current,Previous;};
struct FWindHistory
{
    FWindSample Last,Earlier;
    FWindPair Observe(std::uint64_t Frame,std::uint64_t Serial,bool Read,double X,double Y)
    {
        FWindSample Current{Frame,Serial,X,Y,Read&&Serial!=0&&std::isfinite(X)&&std::isfinite(Y)};
        if(!Current.Valid){Current.X=Current.Y=0.;Last={};Earlier={};return {Current,{}};}
        if(Last.Valid&&Last.Frame==Frame&&Last.Serial==Serial){Last=Current;return {Current,Earlier};}
        Earlier=Last.Valid&&Last.Serial==Serial&&Last.Frame<Frame&&Frame-Last.Frame==1?Last:FWindSample{};
        Last=Current;return {Current,Earlier};
    }
};
}
