#include "../../Source/UnwrittenLands/WildwoodStudio/StudioGroundLife.h"
#include <cassert>
#include <set>
#include <limits>
using namespace WildwoodStudio;
int main(){
    const auto plane=[](double x,double y){
        TerrainSample s;s.Valid=true;s.HeightM=.12*x+.05*y;s.NormalX=-.12/std::sqrt(1.0169);s.NormalY=-.05/std::sqrt(1.0169);s.NormalZ=1./std::sqrt(1.0169);s.Slope=std::sqrt(.0169);s.CanopyPotential=.9;s.Moisture=.30;s.Exposure=.3;return s;
    };
    const auto clear=[](double,double,double){return true;};
    const auto a=GroundLife::Plan(583,0,0,plane,clear);
    const auto b=GroundLife::Plan(583,-1,0,plane,clear);
    assert(!a.empty()&&!b.empty()&&a.size()<=GroundLife::TileCap&&b.size()<=GroundLife::TileCap);
    assert(a==GroundLife::Plan(583,0,0,plane,clear));assert(b==GroundLife::Plan(583,-1,0,plane,clear));
    std::set<std::uint64_t> ids;unsigned twigs=0;
    for(const auto* items:{&a,&b})for(const auto& v:*items){
        assert(ids.insert(v.Id).second);assert(std::abs(v.Z-plane(v.X,v.Y).HeightM)<1.e-9);
        const auto* form=Verdant::Arbor::Litter::Find(v.Code);assert(form&&v.Scale>=form->MinScale&&v.Scale<=form->MaxScale);
        twigs+=unsigned(v.Code==407||v.Code==408);
    }
    assert(twigs>0);
    assert(GroundLife::Plan(583,0,0,plane,[](double,double,double){return false;}).empty());
    const auto wet=[&](double x,double y){auto s=plane(x,y);s.Wet=true;s.WaterDepthM=.02;return s;};
    assert(GroundLife::Plan(583,0,0,wet,clear).empty());
    const auto steep=[&](double x,double y){auto s=plane(x,y);s.Slope=.7;s.NormalZ=.81;return s;};
    assert(GroundLife::Plan(583,0,0,steep,clear).empty());
    const double walk=GroundLife::Dust(280,0,.18,.03,0,0,.5);
    const double run=GroundLife::Dust(650,0,.18,.03,0,0,.5);
    assert(walk>0&&run>walk&&run<=.45);
    for(double depth:{.1,1.})assert(GroundLife::Dust(650,0,.18,.03,0,depth,.5)==0);
    assert(GroundLife::Dust(650,0,.18,.16,0,0,.5)==0);
    assert(GroundLife::Dust(650,0,.18,.03,.025,0,.5)==0);
    assert(GroundLife::Dust(0,0,.18,.03,0,0,.5)==0);
    assert(GroundLife::Dust(std::numeric_limits<double>::infinity(),0,.18,.03,0,0,.5)==0);
    const double DrySurfaceOnMoistSoil=GroundLife::LitterDamp(.9,0.,0.);
    assert(DrySurfaceOnMoistSoil<.22&&DrySurfaceOnMoistSoil>0.);
    assert(GroundLife::LitterDamp(.9,.30,0.)>=.30&&GroundLife::LitterDamp(.9,0.,.35)>=.35);
    assert(GroundLife::LitterDamp(std::numeric_limits<double>::infinity(),0.,0.)==1.);
    // The actual a5fbb native stride observed a genuine loose StormStick at
    // 430cm/s, but old soil coupling marked it wet. Do not synthesize a sole;
    // this only verifies eligibility and retains real fracture geometry gate.
    assert(Verdant::Zephyr::GroundContact::Plan(408,430,0,DrySurfaceOnMoistSoil,0,0,.4).Brittle);
    assert(!Verdant::Zephyr::GroundContact::Plan(408,430,0,GroundLife::LitterDamp(.9,.30,0.),0,0,.4).Brittle);
    assert(!Verdant::Zephyr::GroundContact::Plan(408,430,0,GroundLife::LitterDamp(.9,0.,.35),.35,0,.4).Brittle);
    assert(!Verdant::Zephyr::GroundContact::Plan(408,110,0,DrySurfaceOnMoistSoil,0,0,.4).Brittle);
    assert(GroundLife::Dust(430,0,.9,0.,0.,0.,.6)==0.); // moist soil still no dust
    const auto twig=Verdant::Zephyr::GroundContact::Plan(407,650,0,.03,0,0,.4);
    assert(twig.Brittle&&twig.Distance>0&&twig.Height>0);
    assert(!Verdant::Zephyr::GroundContact::Plan(407,650,0,.6,0,0,.4).Brittle);
}
