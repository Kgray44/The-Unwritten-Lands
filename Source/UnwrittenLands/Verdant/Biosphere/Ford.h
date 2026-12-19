#pragma once
#include "Landscape.h"

namespace Verdant::Biosphere
{
// West of the first walk, two more columns. The original 4.5 m open
// crossing, low bar and V03 upstream sightline remain exclusions.
inline constexpr int FordTiles=4;
inline Request FordTile(const Coast::Field& field,int n)
{
    if (n<0 || n>=FordTiles) return {};
    return {field,7,-1-n/2,-1-n%2,1,1};
}

inline double ShelfMargin(double x,double y,double outer)
{
    // Retain the full original buffer for competitors on the east seam.
    // A narrower shelf is allowed only beyond the maximum competition
    // diameter. Floodplain, bed and live contact checks still apply.
    return outer+2.55*Ramp(2.5,8.,-x)*Ramp(4.5,8.,std::hypot(x+5.84,y+16.98));
}

template<class Test>
bool Rim(const Plant& p,const Test& test)
{
    constexpr double d=.7071067811865475244;
    const double r=p.Space;
    for (int side:{-1,1})
    {
        if (!test(p.X+side*r,p.Y) || !test(p.X,p.Y+side*r) ||
            !test(p.X+side*d*r,p.Y+d*r) || !test(p.X+side*d*r,p.Y-d*r)) return false;
    }
    return true;
}

template<class Stand>
bool BankOpening(const Stand& s,const Plant& p,double outer)
{
    if (outer>1.85 || !TrialClear(ShelfMargin(p.X,p.Y,outer),p.X,p.Y,p.Space)) return false;
    const double crossing=std::hypot(p.X+5.84,p.Y+16.98)-p.Space;
    const bool tall=p.Kind==Herb::Reed || p.Kind==Herb::Fireweed || p.Kind==Herb::Sapling ||
        p.Kind==Herb::Yarrow || p.Kind==Herb::Oat || p.Kind==Herb::Bilberry || p.Kind==Herb::Lyme || p.Kind==Herb::Deadfall;
    // Break taller growth into drifts on the upper bank. Leave the lower
    // fan and the line over the ford to sedges and low rosettes.
    if (tall && (crossing<7. || outer<p.Space ||
        s.Field.Noise(p.X,p.Y,6.5,4819)<-.14)) return false;
    return Rim(p,[&](double x,double y){
        const double z=s.Ground(x,y);
        return std::isfinite(z) && z>.69 && !s.Floodplain(x,y,z);
    });
}

// The stock plant check owns the dry centre. Verify the remainder of the
// pad and one actual channel contact across the bank. The fitted centreline
// proposes where to sample. Only the caller's authoritative query may say wet.
template<class Stand,class Contact>
bool CheckBankContacts(const Stand& s,const Plant& p,const Contact& contact)
{
    if (s.Course.Num()<2 || s.Course.Num()>2048) return false;
    double best=100.,cx=0.,cy=0.;
    auto a=s.Origin.InverseTransformPosition(s.Course[0])*.01;
    for (int k=1;k<s.Course.Num();++k)
    {
        const auto b=s.Origin.InverseTransformPosition(s.Course[k])*.01;
        const double dx=b.X-a.X,dy=b.Y-a.Y;
        const double t=Sat(((p.X-a.X)*dx+(p.Y-a.Y)*dy)/std::max(1.e-9,dx*dx+dy*dy));
        const double x=a.X+t*dx,y=a.Y+t*dy;
        const double d2=(p.X-x)*(p.X-x)+(p.Y-y)*(p.Y-y);
        if (d2<best) {best=d2;cx=x;cy=y;}
        a=b;
    }
    return best<100. && contact(cx,cy,true) &&
        Rim(p,[&](double x,double y){return contact(x,y,false);});
}
}
