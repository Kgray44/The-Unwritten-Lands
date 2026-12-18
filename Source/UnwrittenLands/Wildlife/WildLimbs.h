#pragma once
#include "WildQuadrupeds.h"

namespace Wilds
{
// Local sagittal plane, metres, +X forward, +Z up. A digitigrade foot
// finishes below and forward of its hock. The elbow flexes the opposite
// way from the stifle. Solve each side against its own support height.
struct Landmark
{
    double X,Z;
    Landmark operator+(Landmark b) const { return {X+b.X,Z+b.Z}; }
    Landmark operator-(Landmark b) const { return {X-b.X,Z-b.Z}; }
    Landmark operator*(double f) const { return {X*f,Z*f}; }
    double Length() const { return std::hypot(X,Z); }
};
struct Limb
{
    double Upper,Lower,Distal,RestAngle;
};
struct Articulation
{
    Landmark Root,Middle,Ankle,Toe;
};

inline Limb Bones(Species type,bool hind)
{
    // First-pass working proportions. RestAngle is in radians to the vertical.
    switch (type)
    {
    case Squirrel: return hind ? Limb{.047,.049,.043,1.17} : Limb{.04,.036,.018,.42};
    case Rabbit: return hind ? Limb{.078,.090,.081,1.31} : Limb{.064,.060,.029,.79};
    case Raccoon: return hind ? Limb{.120,.105,.077,1.02} : Limb{.099,.088,.05,.57};
    case Deer: return hind ? Limb{.27,.29,.232,.33} : Limb{.218,.276,.213,.12};
    case Horse: return hind ? Limb{.422,.456,.381,.41} : Limb{.345,.421,.394,.11};
    default: return {};
    }
}

// Do not stretch a bone or silently drag a planted toe. A missing solution
// means the caller needs a lower/higher root, a shorter reach or a new step.
inline bool Plant(Species type,bool hind,Landmark root,Landmark toe,
                  double angle,Articulation& out)
{
    const auto bones=Bones(type,hind);
    if (bones.Upper<=0. || !std::isfinite(angle) || std::abs(angle)>1.57) return false;
    const auto ankle=toe+Landmark{-std::sin(angle),std::cos(angle)}*bones.Distal;
    const auto axis=ankle-root;
    const double distance=axis.Length();
    if (!(distance>std::abs(bones.Upper-bones.Lower)+1.e-5 &&
          distance<bones.Upper+bones.Lower-1.e-5)) return false;
    const double along=(bones.Upper*bones.Upper-bones.Lower*bones.Lower+distance*distance)/(2.*distance);
    const double offset=std::sqrt(std::max(0.,bones.Upper*bones.Upper-along*along));
    const auto u=axis*(1./distance);
    const auto middle=root+u*along+Landmark{-u.Z,u.X}*(hind?offset:-offset);
    if (middle.Z<=toe.Z) return false;
    out={root,middle,ankle,toe};
    return true;
}

inline bool Stance(const Body& b,Species type,const std::array<double,4>& reach,
                   std::array<Articulation,4>& result)
{
    if (type<Rabbit || type>=Count || b.Mode==State::Climb || b.Mode==State::Swim ||
        !std::isfinite(b.Pitch) || !std::isfinite(b.Roll) ||
        std::abs(b.Pitch)>.65 || std::abs(b.Roll)>.65) return false;
    const auto shape=Skeleton(type);
    const auto length=Catalogue[type].Length;
    std::array<Articulation,4> next{};
    for (int i=0;i<4;++i)
    {
        const bool hind=i>=2;
        const double x=(hind?-.5:.5)*length*shape.StanceLength;
        const double y=(i%2?.5:-.5)*length*shape.Track;
        const Landmark root{x,b.Height+x*std::tan(b.Pitch)-y*std::tan(b.Roll)};
        const auto segment=Bones(type,hind);
        // Resting paws project forward of the hock, especially on the long
        // rabbit metatarsus. Reach is displacement from this neutral plant.
        const double offset=hind?.82*segment.Distal*std::sin(segment.RestAngle):0.;
        const Landmark toe{x+offset+reach[i],b.Feet[i]};
        if (!Plant(type,hind,root,toe,segment.RestAngle,next[i])) return false;
    }
    result=next;
    return true;
}
}
