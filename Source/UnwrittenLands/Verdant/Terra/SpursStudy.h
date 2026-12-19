#pragma once
#include "Spurs.h"
#include "CragsStudy.h"

namespace Terra::Valley::Spurs
{
inline constexpr Coast::U32 Signature=0xe5254341u;
inline constexpr bool Matches(const Coast::Field& field,int version,Coast::U32 producer,Coast::U32 digest)
{
    return field.Seed==204 && field.Radius==Half && field.Relief==84. && version==Recipe &&
        producer==Producer && digest==Signature;
}
inline std::optional<Uplands::Survey> Inspect(const Coast::Field& f,int version,const World& w,
                                            const Coast::Rill& r,const Coast::Discharge& q)
{
    if (!Matches(f,version,w.Producer,w.Digest)) return {};
    return Crags::Check::Aligned(Signature,f,version,w,r,q);
}
}
