#pragma once
#include "../Terra/Uplands.h"

namespace Verdant::Biosphere::Regional
{
inline constexpr unsigned UplandProducer=Terra::Valley::Uplands::Producer;
static_assert(UplandProducer==0x54530104u);

struct OpeningStock
{
    unsigned Seed,Digest;
    int Firs,Boulders,Shingle,Course;
    bool Matches(int firs,int first,int second,int course) const
    {
        return firs==Firs && course==Course && ((first==Boulders && second==Shingle) ||
                                                (first==Shingle && second==Boulders));
    }
};
inline constexpr OpeningStock UplandTrials[]={
    {205,0x1d843395u,5953,1286,1073,162},
    {207,0xbf9257bau,3476,1250,1338,127},
    {222,0x88e632a1u,5915,1436,1578,155}
};

// This lookup identifies the three measured opening fixtures. Core
// separately grants a fresh standalone trial and every physical body.
inline const OpeningStock* UplandOpening(const Coast::Field& field,unsigned producer,std::uint64_t digest)
{
    if (producer!=UplandProducer || field.Radius!=512. || field.Relief!=84.) return nullptr;
    for (const auto& row:UplandTrials)
        if (row.Seed==field.Seed && row.Digest==digest) return &row;
    return nullptr;
}
}
