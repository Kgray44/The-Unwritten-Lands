#include "../../Source/UnwrittenLands/WildwoodStudio/StudioGroundLife.h"
#include <cassert>
#include <set>
#include <iostream>
using namespace WildwoodStudio;
int main(){
    const auto sample=[](double x,double y){TerrainSample h;h.Valid=true;h.HeightM=.08*x+.03*y;h.NormalZ=1./std::sqrt(1.0073);h.NormalX=-.08*h.NormalZ;h.NormalY=-.03*h.NormalZ;h.Slope=std::sqrt(.0073);h.CanopyPotential=.70;h.Moisture=.60;h.Exposure=.30;h.RockPotential=.10;return h;};
    const auto clear=[](double,double,double){return true;};
    unsigned total=0;std::set<std::uint64_t> ids;std::set<unsigned> forms;
    for(int tx=-2;tx<=2;++tx){
        const auto ordinary=GroundLife::Plan(583,tx,-1,sample,clear);auto trial=ordinary,repeat=ordinary;
        const unsigned added=GroundLife::AppendDuffBeds(583,tx,-1,sample,clear,trial);
        assert(added==GroundLife::AppendDuffBeds(583,tx,-1,sample,clear,repeat));assert(trial==repeat);
        assert(added<=GroundLife::DuffTileCap&&trial.size()==ordinary.size()+added);
        assert(std::equal(ordinary.begin(),ordinary.end(),trial.begin()));total+=added;
        for(const auto& item:trial){assert(ids.insert(item.Id).second);if(!item.DuffBedId)continue;
            forms.insert(item.Code);assert(item.Code==401||item.Code==402||item.Code==403||item.Code==406||item.Code==410);
            assert(item.X>=tx*16.&&item.X<(tx+1)*16.&&item.Y>=-16.&&item.Y<0.);assert(std::abs(item.Z-sample(item.X,item.Y).HeightM)<1e-10);}
    }
    assert(total>30&&forms.size()==5);
    std::vector<GroundLife::Litter> none;
    const auto wet=[&](double x,double y){auto h=sample(x,y);h.Wet=true;h.WaterDepthM=.02;return h;};
    const auto open=[&](double x,double y){auto h=sample(x,y);h.CanopyPotential=.05;return h;};
    assert(GroundLife::AppendDuffBeds(583,0,0,wet,clear,none)==0);
    assert(GroundLife::AppendDuffBeds(583,0,0,open,clear,none)==0);
    assert(GroundLife::AppendDuffBeds(583,0,0,sample,[](double,double,double){return false;},none)==0);
    std::cout<<"DUFF authored relief placements "<<total<<" forms "<<forms.size()<<" ordinary unchanged\n";
}
