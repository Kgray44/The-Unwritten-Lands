#pragma once
#include "BermudaMicroPatch.h"
#include <cstring>
#include <limits>
namespace WildwoodStudio::Ecology::BermudaPlanFingerprint
{
// Stable byte-order FNV-1a diagnostic fingerprint; no decimal rounding and no
// dependence on allocator/insertion order. Never used to choose a placement.
inline void Word(std::uint64_t& H,std::uint64_t V)
{
    for(unsigned B=0;B<8;++B){H^=(V>>(8*B))&255ull;H*=1099511628211ull;}
}
inline void Real(std::uint64_t& H,double V)
{
    static_assert(sizeof(double)==sizeof(std::uint64_t)&&std::numeric_limits<double>::is_iec559);
    std::uint64_t Bits=0;std::memcpy(&Bits,&V,sizeof(Bits));Word(H,Bits);
}
inline std::uint64_t Seats(const std::vector<BermudaMicroPatch::Seat>& Input)
{
    std::vector<const BermudaMicroPatch::Seat*> Sorted;Sorted.reserve(Input.size());
    for(const auto& S:Input)Sorted.push_back(&S);
    std::sort(Sorted.begin(),Sorted.end(),[](const auto* A,const auto* B){return A->Pose.Id<B->Pose.Id;});
    std::uint64_t H=14695981039346656037ull;Word(H,Sorted.size());
    for(const auto* S:Sorted){const auto& P=S->Pose;Word(H,P.Id);Word(H,S->Variant);Word(H,S->Roots);Word(H,S->Triangles);
        for(double V:{P.X,P.Y,P.Z,P.NX,P.NY,P.NZ,P.Yaw,P.MaxResidualM,P.Habitat,S->RadiusM})Real(H,V);}
    return H;
}
inline std::uint64_t Ids(std::vector<std::uint64_t> Input)
{
    std::sort(Input.begin(),Input.end());std::uint64_t H=14695981039346656037ull;Word(H,Input.size());for(auto I:Input)Word(H,I);return H;
}
}
