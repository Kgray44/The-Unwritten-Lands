#pragma once
#include "FirstPaddle.h"
namespace Artisan
{
struct SoundSection
{
    std::int32_t AtMm=0,SoundWidthMm=0,SoundDepthMm=0;
    // Host guarantees the shown rectangular envelope remains sound across
    // the following interval, not merely at a rendered sample point.
    bool Known=false;
    bool operator==(const SoundSection&)const=default;
};
struct TimberStock
{
    std::uint64_t World=0,Id=0,Revision=0;
    std::int32_t LengthMm=0;
    std::int64_t TotalMm3=0,DryGrams=0,WaterGrams=0;
    std::size_t Count=0;
    std::array<SoundSection,32> Stations{};
};
struct SawRequest
{
    std::uint64_t World=0,Source=0,Revision=0,BlankId=0,RemnantId=0;
    std::int32_t LengthMm=0,WidthMm=0,DepthMm=0,MarginMm=0;
};
struct SawProposal
{
    bool Valid=false;
    Billet Blank{};
    std::int64_t RemnantDry=0,RemnantWater=0,KerfDry=0,KerfWater=0;
};
// Geometry/material proposal only; Core/QM retires the exact log with
// its durable claim in one transaction. Remnants remain aggregate
// recoverable stock until measured and classified, never a free board.
inline SawProposal PlanSawStock(const TimberStock& B,const SawRequest& R,bool LocalAllowed,bool OutputReady)
{
    if(!LocalAllowed||!OutputReady||!B.World||!B.Id||!B.Revision||B.World!=R.World||B.Id!=R.Source||B.Revision!=R.Revision||
       !R.BlankId||!R.RemnantId||R.BlankId==B.Id||R.RemnantId==B.Id||R.BlankId==R.RemnantId||
       B.LengthMm<500||B.LengthMm>5000||B.TotalMm3<=0||B.TotalMm3>10000000000LL||B.DryGrams<=0||B.DryGrams>10000000||
       B.WaterGrams<0||B.WaterGrams>B.DryGrams*2||B.Count<2||B.Count>B.Stations.size()||R.LengthMm!=B.LengthMm||
       R.WidthMm<40||R.WidthMm>1000||R.DepthMm<10||R.DepthMm>1000||R.MarginMm<2||R.MarginMm>20)return {};
    const auto Density=1.e6*B.DryGrams/B.TotalMm3;
    if(Density<100||Density>1500)return {};
    for(std::size_t I=0;I<B.Count;++I){
        const auto S=B.Stations[I];
        if(!S.Known||S.AtMm<0||S.AtMm>B.LengthMm||(I?S.AtMm<=B.Stations[I-1].AtMm:S.AtMm!=0)||
           S.SoundWidthMm<R.WidthMm+2*R.MarginMm||S.SoundDepthMm<R.DepthMm+2*R.MarginMm)return {};
    }
    if(B.Stations[B.Count-1].AtMm!=B.LengthMm)return {};
    for(std::size_t I=B.Count;I<B.Stations.size();++I)if(B.Stations[I]!=SoundSection{})return {};
    const auto V=std::int64_t(R.LengthMm)*R.WidthMm*R.DepthMm;
    const auto Cut=std::int64_t(R.LengthMm)*(R.WidthMm+2*R.MarginMm)*(R.DepthMm+2*R.MarginMm);
    if(Cut>B.TotalMm3)return {};
    const auto Allocate=[&](std::int64_t Total,std::int64_t Volume){return Total*Volume/B.TotalMm3;};
    const auto Dry=Allocate(B.DryGrams,V),Water=Allocate(B.WaterGrams,V);
    if(!Dry)return {};
    SawProposal P;P.KerfDry=Allocate(B.DryGrams,Cut)-Dry;P.KerfWater=Allocate(B.WaterGrams,Cut)-Water;
    P.RemnantDry=B.DryGrams-Dry-P.KerfDry;P.RemnantWater=B.WaterGrams-Water-P.KerfWater;
    if(P.RemnantDry<=0)return {};
    const auto Ppm=(B.WaterGrams*1000000+B.DryGrams/2)/B.DryGrams;
    P.Blank={B.World,R.BlankId,1,R.LengthMm,R.WidthMm,R.DepthMm,Dry,Ppm,true,{},Water};
    if(!ValidBillet(P.Blank))return {};
    P.Valid=true;return P;
}
}
