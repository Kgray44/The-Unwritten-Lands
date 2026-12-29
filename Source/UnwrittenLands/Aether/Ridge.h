#pragma once
#include "../CoastRill.h"
#include <array>

namespace Aether {
inline int ridgeGround(double eastM,double northM,double extent=1.7){
    if(!(extent>=1.7&&extent<=2.5))return -1;
    if(!(std::abs(eastM)<=28&&std::abs(northM)<=28))return -1;
    // Same 4 m lattice and triangle split as the Coast v7 owner.
    // Immutable geometry only. 28 m travel plus up to 2.5 m footprint and
    // enclosing lattice vertices fit within eight grid steps per side.
    static const auto patch=[]{
        const Coast::Field field{1166,512.,84.};
        std::array<double,17*17> cells{};
        for(int j=0;j<17;++j)for(int i=0;i<17;++i)
            cells[j*17+i]=Coast::TerrainHeight(field,7,(i-70)*4.,(j-68)*4.);
        return cells;
    }();
    const auto vertex=[](int i,int j){return patch[(j+68)*17+i+70];};
    int high=0,low=100000;
    for(double u:{-extent,0.,extent})for(double v:{-extent,0.,extent}){
        const auto f=Coast::RillFace((-248.+eastM+u)*.25,(-240.+northM+v)*.25);
        const double h=f.At(vertex(f.X,f.Y),vertex(f.X+f.Step,f.Y),vertex(f.X,f.Y+f.Step));
        if(!(h>=2.&&h<=100.))return -1;
        high=std::max(high,int(std::ceil(100*h)));
        low=std::min(low,int(std::floor(100*h)));
    }
    return high-low<=85?high:-1;
}
}
