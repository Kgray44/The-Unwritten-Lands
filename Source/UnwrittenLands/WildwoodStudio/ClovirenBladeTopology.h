#pragma once
#include "ClovirenBladeConform.h"
#include <map>
#include <numeric>

namespace WildwoodStudio::Ecology::ClovirenBladeTopology
{
// Actual source positions in centimetres; same welded tolerance used by
// independent original native source readback. No geometry is reconstructed.
using P=ClovirenBladeConform::Point;
using Triangle=std::array<P,3>;
using Key=std::array<std::int64_t,3>;
inline constexpr double WeldCM=.0001;
inline Key PositionKey(P V)
{return {std::int64_t(std::nearbyint(V.X/WeldCM)),std::int64_t(std::nearbyint(V.Y/WeldCM)),std::int64_t(std::nearbyint(V.Z/WeldCM))};}
inline bool ValidPosition(P V)
{return ClovirenBladeConform::Finite(V)&&std::abs(V.X)<1000.&&std::abs(V.Y)<1000.&&std::abs(V.Z)<1000.;}
inline std::vector<unsigned> Assign(const std::vector<Triangle>& Actual,const std::vector<P>& Roots)
{
    if(Actual.empty()||Actual.size()>15000||(Roots.size()!=47&&Roots.size()!=48))return {};
    std::vector<std::size_t> Parent(Actual.size());std::iota(Parent.begin(),Parent.end(),std::size_t(0));
    const auto Find=[&](std::size_t I){while(Parent[I]!=I){Parent[I]=Parent[Parent[I]];I=Parent[I];}return I;};
    std::map<Key,std::size_t> Owner;
    for(std::size_t I=0;I<Actual.size();++I)for(const auto& V:Actual[I]){
        if(!ValidPosition(V))return {};const auto K=PositionKey(V);const auto [It,Inserted]=Owner.emplace(K,I);
        if(!Inserted){const auto A=Find(I),B=Find(It->second);if(A!=B)Parent[std::max(A,B)]=std::min(A,B);}
    }
    std::map<Key,unsigned> Roster;
    for(unsigned I=0;I<Roots.size();++I){if(!ValidPosition(Roots[I])||!Roster.emplace(PositionKey(Roots[I]),I).second)return {};}
    std::vector<unsigned> ComponentRoot(Actual.size(),ClovirenBladeConform::Slots),RootSeen(Roots.size(),0);
    std::vector<double> Lowest(Actual.size(),std::numeric_limits<double>::infinity());
    for(std::size_t I=0;I<Actual.size();++I){const auto C=Find(I);for(const auto& V:Actual[I]){
        Lowest[C]=std::min(Lowest[C],V.Z);const auto R=Roster.find(PositionKey(V));if(R==Roster.end())continue;
        if(ComponentRoot[C]!=ClovirenBladeConform::Slots&&ComponentRoot[C]!=R->second)return {};ComponentRoot[C]=R->second;
    }}
    for(std::size_t I=0;I<Actual.size();++I)if(Find(I)==I){
        const auto Id=ComponentRoot[I];if(Id>=Roots.size()||RootSeen[Id]++||std::abs(Roots[Id].Z-Lowest[I])>WeldCM)return {};
    }
    for(auto N:RootSeen)if(N!=1)return {};
    std::vector<unsigned> Result;Result.reserve(Actual.size());
    for(std::size_t I=0;I<Actual.size();++I)Result.push_back(ComponentRoot[Find(I)]);
    return Result;
}
}
