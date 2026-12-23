// Compile against the Biosphere pilot fixture at b36420d6 after WalkReplay.py.
// Exports only offline exclusions, never a grant to replace live terrain.
#include "PrecisionStand.h"
#include "Verdant/Biosphere/PilotWork.h"
#include "BankDepth.h"
#include "Verdant/Terra/BoulderSupport.h"
#include <cstdio>
#include <memory>

namespace R=Verdant::Biosphere::Regional;
namespace V=Terra::Valley;
struct Survey
{
    bool Current(const R::Ticket&) const {return true;}
    bool Covers(const R::Ticket&,int halo) const {return halo==17;}
    std::optional<bool> Clear(double,double,double) const {return true;}
    std::optional<bool> Removed(Key) const {return false;}
};

int main()
{
    const auto w=V::GenerateCove({1166,512.,84.});
    assert(w.Valid() && w.Digest==0x13780f7c);
    PrecisionStand scene(w,[](const auto& site,const auto& height){
        return V::BoulderSupported(8,site,height);
    });
    auto pilot=std::make_unique<R::Pilot>();
    R::Ticket ticket{{9,7,3,1},w.Digest,1,1,1,R::Revision,w.Producer,R::Palette::Expanded,{w.Field,8,0,0,1,1}};
    Survey survey;
    const auto contact=[&](const R::Ticket&,const auto& p){
        return R::Check(p,[&](double x,double y)->std::optional<R::Contact>{
            const double z=scene.Ground(x,y);
            const double grade=std::hypot(scene.Ground(x+.00001,y)-z,scene.Ground(x,y+.00001)-z)*100000.;
            return R::Contact{z,grade,z>1. && !Submerged(scene,x,y,1.)};
        });
    };
    for (int i=0;i<12000 && pilot->State()!=R::Phase::Ready && pilot->State()!=R::Phase::Fallback;++i)
        pilot->Advance(ticket,w,scene,survey,contact);
    const auto* ready=pilot->Resolve(ticket,scene,survey);
    assert(ready && ready->Trees().size()==28 && ready->Plants().size()==872);
    int counts[5]={};
    auto add=[&](int type,double x,double y,double radius){
        if (x+radius<31. || x-radius>113. || y+radius< -17. || y-radius>65.) return;
        assert(radius>0.);
        ++counts[type];
        std::printf("%d %.17g %.17g %.17g\n",type,x,y,radius);
    };
    for (const auto& p:scene.Stones) add(0,p.X,p.Y,p.R+.20);
    for (const auto& p:scene.Trees) add(1,p.X,p.Y,2.26);
    for (int k=5;k<31;++k)
    for (const auto& p:scene.Plants[k])
    {
        const double radius=RetainedRadius(k,p.Scale.GetAbs());
        if (radius>0.) add(2,.01*p.Location.X,.01*p.Location.Y,radius);
    }
    for (const auto& p:ready->Trees()) add(3,p.X,p.Y,p.Root);
    for (const auto& p:ready->Plants()) add(4,p.X,p.Y,p.Space);
    std::fprintf(stderr,"retained=%d, halo stones/trunks/retained/trees/herbs %d %d %d %d %d\n",
        pilot->Indexed(),counts[0],counts[1],counts[2],counts[3],counts[4]);
}
