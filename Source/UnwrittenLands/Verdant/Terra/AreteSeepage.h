#pragma once
#include "Aretes.h"
#include "Seepage.h"

namespace Terra::Valley::AreteSeepage
{
// Standalone ecological comparison on the signed 4 m Arêtes watershed.
// Its height digest is shared with the control. Never resolve a stored
// destination, a save or a placement grant from this field.
inline constexpr Coast::U32 Producer=0x54530118u;
inline constexpr Coast::U32 Stamp=0x75c5a57cu;
inline constexpr bool Matches(const Coast::Field& f,int version,Coast::U32 producer,Coast::U32 digest)
{
    return producer==Producer && Aretes::Matches(f,version,Aretes::Producer,digest);
}

inline bool Current(const Coast::Field& f,int version,const World& w)
{
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    if (w.TrialFloor) return false;
#endif
    if (!w.Valid() || !Matches(f,version,w.Producer,w.Digest) || f.Seed!=w.Field.Seed ||
        f.Radius!=w.Field.Radius || f.Relief!=w.Field.Relief || Seepage::FieldStamp(w)!=Stamp) return false;
    // The material stamp cannot detect an edited or stale support plane.
    auto digest=Coast::Scramble(f.Seed^Recipe);
    for (const auto& n:w.Nodes) digest=Coast::Scramble(digest^Coast::U32(n.Cm));
    return digest==w.Digest;
}

inline World Generate(const Coast::Field& f)
{
    auto w=Aretes::Generate(f);
    if (!w.Valid() || !Aretes::Matches(f,Recipe,w.Producer,w.Digest) ||
        !Seepage::Soil::Spread(w)) return {};
    w.Producer=Producer;
    if (!Current(f,Recipe,w)) return {};
    return w;
}

inline std::optional<Uplands::Survey> Inspect(const Coast::Field& f,int version,const World& w,
                                             const Coast::Rill& r,const Coast::Discharge& q)
{
    const auto& control=Uplands::Woodland.Terrain;
    if (!Current(f,version,w) || w.Course.Count!=control.CoursePoints ||
        r.Count!=control.FittedPoints || !(std::abs(q.Rate-control.OutletM3s)<.00002)) return {};
    for (int i=0;i<w.Course.Count;++i)
        if (w.Course.Points[i].Index<0 || w.Course.Points[i].Index>=Count) return {};
    for (double supply:q.Supply) if (!(supply>0. && supply<=q.Rate)) return {};
    return Crags::Check::Aligned(Aretes::Signature,f,version,w,r,q);
}
}
