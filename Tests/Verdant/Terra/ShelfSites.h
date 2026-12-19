#pragma once
#include "Survey.h"
#include "../../../Source/UnwrittenLands/CoastObstacle.h"
#include "../../../Source/UnwrittenLands/Habitat.h"
#include "../../../Source/UnwrittenLands/Verdant/Terra/Outcrop.h"
#include <numbers>

namespace TerraTest
{
// Reconstruct the original upland batches only. Island.cpp Scatter and
// LivingLandscape.cpp IndexRocks at 7b30ca9c. Runtime uses loaded masks.
template<class Near>
std::vector<Terra::Outcrop::Disk> ShelfSites(const Survey& s,const Near& nearSite,int& trees)
{
    assert(s.Digest==Terra::Outcrop::Windward);
    std::vector<Terra::Outcrop::Disk> disks;
    const auto& f=s.Field;
    auto z=[&](int k){return s.Grid.at(k);};
    for (int j=-140;j<140;++j)
    for (int i=-140;i<140;++i)
    {
        auto r=[&](int n){return Coast::Unit(f.Seed,i,j,16+n);};
        double x=(i+.12+.76*r(0))*3.65,y=(j+.12+.76*r(1))*3.65;
        if (!nearSite(x,y,1.)) continue;
        const int k=int(x/4.+128.)+257*int(y/4.+128.);
        const double slope=std::max(std::abs(z(k+1)-z(k)),std::abs(z(k+257)-z(k)))/400.;
        const double h=s.Ground(x,y);
        if (h<4.2 || x*x+y*y>.9*f.Radius*f.Radius) continue;
        assert(s.ToCourse(x,y)>20.);
        const auto patch=Coast::HabitatAt(f,x,y,h,slope);
        if (slope<=.58 && r(2)<=.64f*(.014+.16*(1.-patch.Meadow)+1.26*patch.Woods))
            disks.push_back({x,y,1.});
    }
    trees=int(disks.size());
    // SM_BoulderFit LFS 11f09451. Serialized ExtendedBounds centre and
    // extent in cm, cross-checked against the original GroveArt mesh.
    const double radius=.01*std::hypot(110.20941162109375,83.4791030883789,87.63725280761719);
    int accepted=0;
    for (int j=-93;j<93;++j)
    for (int i=-93;i<93;++i)
    {
        Coast::StoneSite p;
        if (!Coast::BoulderAt(f,i,j,true,z,p)) continue;
        ++accepted;
        const double r=p.Roll*std::numbers::pi/180.,a=p.Yaw*std::numbers::pi/180.;
        const double u=-.022149391174316406*p.Scale;
        const double v=-.07550971984863281*p.ScaleY*std::cos(r)+.09458621978759766*p.ScaleZ*std::sin(r);
        const double x=p.X+u*std::cos(a)-v*std::sin(a),y=p.Y+u*std::sin(a)+v*std::cos(a);
        const double mask=.20+radius*std::max({p.Scale,p.ScaleY,p.ScaleZ});
        if (nearSite(x,y,mask)) disks.push_back({x,y,mask});
    }
    assert(accepted==3000);
    return disks;
}
}
