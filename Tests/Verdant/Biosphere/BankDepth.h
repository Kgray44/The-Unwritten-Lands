#pragma once
#include "WalkStand.h"

// Inland branch of Creek.cpp::BedAt, using the real triangular v7 bed.
// This replay covers dry and saturated limits. Only UE can qualify the
// live surface, section supply, world GUID and actual loaded exclusions.
inline bool Submerged(const WalkStand& s,double x,double y,double wetness)
{
    const auto f=Coast::RillFace(x*100./(s.River.Pitch*100.),y*100./(s.River.Pitch*100.));
    const auto depth=[&](int i,int j){
        const double a=i*s.River.Pitch,b=j*s.River.Pitch;
        const auto v=s.River.Vertex(s.Field,a,b,s.Base(a,b));
        assert(v.Bed+v.Depth>=.69);
        const float cm=float(v.Depth*100.);
        return cm+wetness*3.*std::round(std::clamp(cm/11.f,0.f,1.f)*255.f)/255.;
    };
    return f.At(depth(f.X,f.Y),depth(f.X+f.Step,f.Y),depth(f.X,f.Y+f.Step))>0.;
}
