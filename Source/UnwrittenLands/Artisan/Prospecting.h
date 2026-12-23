#pragma once
#include <array>
#include <algorithm>
#include <span>
#include <cstdint>
#include <cmath>
#include <limits>
namespace Artisan
{
// The Odyssey/Confluence owner supplies the actual reach graph and sampled
// local erosion mass. Never derive a deposit location from a client sample.
struct ReachSample{
    std::uint64_t Id=0,Downstream=0;
    std::int64_t LocalSedimentGrams=0,LocalTargetPpm=0,DeliveryPpm=0;
};
struct Sediment{
    std::int64_t SedimentGrams=0,TargetUg=0;
    Sediment operator+(Sediment B)const{return {SedimentGrams+B.SedimentGrams,TargetUg+B.TargetUg};}
};
constexpr std::size_t MaxReaches=64;
struct Catchment{
    bool Valid=false;
    std::array<Sediment,MaxReaches> Available{},Deposited{};
    std::array<std::uint64_t,MaxReaches> Ids{};
    std::size_t Count=0;
};
inline Catchment MixCatchment(std::span<const ReachSample> R)
{
    if(R.empty()||R.size()>MaxReaches)return {};
    Catchment C;C.Count=R.size();
    std::array<std::size_t,MaxReaches> Next{},Degree{};
    std::array<bool,MaxReaches> Done{};
    for(std::size_t I=0;I<R.size();++I){
        const auto& S=R[I];
        if(!S.Id||S.Id==S.Downstream||S.LocalSedimentGrams<0||S.LocalSedimentGrams>1000000||
           S.LocalTargetPpm<0||S.LocalTargetPpm>1000000||S.DeliveryPpm<0||S.DeliveryPpm>1000000)return {};
        for(std::size_t J=0;J<I;++J)if(R[J].Id==S.Id)return {};
        C.Ids[I]=S.Id;C.Available[I]={S.LocalSedimentGrams,S.LocalSedimentGrams*S.LocalTargetPpm};
        Next[I]=R.size();
        if(S.Downstream){
            for(std::size_t J=0;J<R.size();++J)if(R[J].Id==S.Downstream){Next[I]=J;break;}
            if(Next[I]==R.size())return {};
            ++Degree[Next[I]];
        }
    }
    for(std::size_t K=0;K<R.size();++K){
        std::size_t I=R.size();
        for(std::size_t J=0;J<R.size();++J)if(!Done[J]&&!Degree[J]&&(I==R.size()||R[J].Id<R[I].Id))I=J;
        if(I==R.size())return {}; // cycle or invalid topology
        Done[I]=true;
        const auto A=C.Available[I];
        const auto G=A.SedimentGrams*R[I].DeliveryPpm/1000000;
        const auto T=A.SedimentGrams?(A.TargetUg/A.SedimentGrams)*G+
            (A.TargetUg%A.SedimentGrams)*G/A.SedimentGrams:0;
        C.Deposited[I]={A.SedimentGrams-G,A.TargetUg-T};
        if(Next[I]<R.size()){
            C.Available[Next[I]]=C.Available[Next[I]]+Sediment{G,T};
            --Degree[Next[I]];
        }
    }
    C.Valid=true;return C;
}
struct Observation {bool Valid=false;double Ppm=0;std::int64_t SampleGrams=0;};
inline Observation Observe(const Catchment& C,std::span<const ReachSample> R,std::uint64_t Reach,bool Visited,bool Allowed)
{
    if(!Visited||!Allowed||!C.Valid||R.size()!=C.Count||C.Count>MaxReaches)return {};
    for(std::size_t I=0;I<R.size();++I)if(C.Ids[I]!=R[I].Id)return {};
    for(std::size_t I=0;I<R.size();++I)if(R[I].Id==Reach&&C.Available[I].SedimentGrams>0)
        return {true,double(C.Available[I].TargetUg)/C.Available[I].SedimentGrams,C.Available[I].SedimentGrams};
    return {};
}
// A prospective extraction change for the existing canonical world delta;
// host verifies actual access, disposal support, and installs one new lot.
struct Pocket{std::uint64_t World=0,Id=0,Revision=0;std::int64_t DryGrams=0,TargetUg=0;};
struct PocketOrder{std::uint64_t World=0,Id=0,Revision=0;std::int64_t Grams=0;};
struct Extraction{bool Valid=false;Pocket Remaining{};std::int64_t DryGrams=0,TargetUg=0;};
inline Extraction Extract(const Pocket& P,const PocketOrder& R,bool Allowed,bool SupportReady)
{
    if(!Allowed||!SupportReady||!P.World||!P.Id||!P.Revision||P.Revision==std::numeric_limits<std::uint64_t>::max()||
        P.World!=R.World||P.Id!=R.Id||P.Revision!=R.Revision||P.DryGrams<=0||P.DryGrams>100000000||
        P.TargetUg<0||P.TargetUg>P.DryGrams*1000000||R.Grams<=0||R.Grams>P.DryGrams)return {};
    const auto T=P.TargetUg/P.DryGrams*R.Grams+(P.TargetUg%P.DryGrams)*R.Grams/P.DryGrams;
    return {true,{P.World,P.Id,P.Revision+1,P.DryGrams-R.Grams,P.TargetUg-T},R.Grams,T};
}
struct Separation{bool Valid=false;std::int64_t RecoveredTargetUg=0,ResidueTargetUg=0,OtherSolidsUg=0;};
inline Separation Separate(std::int64_t DryGrams,std::int64_t TargetUg,std::int64_t RecoveryPpm)
{
    if(DryGrams<=0||DryGrams>100000000||TargetUg<0||TargetUg>DryGrams*1000000||
       RecoveryPpm<0||RecoveryPpm>1000000)return {};
    const auto Out=TargetUg/1000000*RecoveryPpm+(TargetUg%1000000)*RecoveryPpm/1000000;
    return {true,Out,TargetUg-Out,DryGrams*1000000-TargetUg};
}
// Center-loaded simply supported elastic rectangular coupon; no failure
// strength prediction. Reject significant deflection and poor slenderness.
struct Coupon{double SpanM=0,WidthM=0,DepthM=0,EffectivePa=0,LoadN=0;};
struct BendResult{bool Valid=false;double DeflectionM=0,StiffnessNm=0,SecondMomentM4=0;};
inline BendResult Bend(Coupon C)
{
    const auto Between=[](double v,double a,double b){return std::isfinite(v)&&v>=a&&v<=b;};
    if(!Between(C.SpanM,.1,5)||!Between(C.WidthM,.002,.5)||!Between(C.DepthM,.002,.2)||
       !Between(C.EffectivePa,1e7,3e11)||!Between(C.LoadN,0,50000)||C.SpanM/C.DepthM<10)return {};
    const auto I=C.WidthM*std::pow(C.DepthM,3)/12.;
    const auto K=48*C.EffectivePa*I/std::pow(C.SpanM,3);
    const auto D=C.LoadN/K;
    if(D>C.SpanM*.02)return {};
    return {true,D,K,I};
}
}
