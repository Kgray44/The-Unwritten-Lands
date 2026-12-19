// Run in scratch against e156c11d and WalkReplay.py --pilot.
// Same include order for every arm. These switches apply to this test
// translation unit only. No change to engine flags or shared headers.
#if !defined(_MSC_VER) || defined(NDEBUG)
#error This comparison requires MSVC and active assertions
#endif
#if defined(PRECISE_PLAN_INPUTS) || defined(PRECISE_STAND)
#pragma float_control(precise, on, push)
#endif
#include "Verdant/Biosphere/PilotWork.h"
#if defined(PRECISE_PLAN_INPUTS) && !defined(PRECISE_STAND)
#pragma float_control(pop)
#endif
#include "PrecisionStand.h"
#if defined(PRECISE_STAND)
#pragma float_control(pop)
#endif
#include "Verdant/Biosphere/PilotProof.h"
#include "BankDepth.h"
#include "Verdant/Terra/BoulderSupport.h"
#include <cstdio>
#include <memory>

namespace R=Verdant::Biosphere::Regional;
namespace V=Terra::Valley;
struct FixtureGrant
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
    const R::Ticket ticket{{9,7,3,1},w.Digest,1,1,1,R::Revision,w.Producer,R::Palette::Expanded,{w.Field,8,0,0,1,1}};
    FixtureGrant grant;
    const auto contact=[&](const R::Ticket&,const auto& p){
        return R::Check(p,[&](double x,double y)->std::optional<R::Contact>{
            const double z=scene.Ground(x,y);
            const double grade=std::hypot(scene.Ground(x+.00001,y)-z,scene.Ground(x,y+.00001)-z)*100000.;
            return R::Contact{z,grade,z>1. && !Submerged(scene,x,y,1.)};
        });
    };
    for (int i=0;i<12000 && pilot->State()!=R::Phase::Ready && pilot->State()!=R::Phase::Fallback;++i)
        pilot->Advance(ticket,w,scene,grant,contact);
    const auto* batch=pilot->Resolve(ticket,scene,grant);
    assert(batch && batch->Trees().size()==28 && batch->Physical==23 && batch->Plants().size()==872);

    const R::PilotProof proof(*batch);
    std::fprintf(stderr,"MSVC=%d terrain=%08x stock=%d trees=%zu proxies=%d herbs=%zu ids=%016llx trunks=%016llx full=%016llx\n",
        _MSC_FULL_VER,w.Digest,pilot->Indexed(),batch->Trees().size(),batch->Physical,batch->Plants().size(),proof.Ids,proof.Trunks,proof.Full);
    const auto row=[](char type,Key id,unsigned form,const auto& values){
        std::printf("%c,%016llx,%u",type,id,form);
        for (const double v:values) std::printf(",%016llx",std::bit_cast<Key>(v));
        std::puts("");
    };
    for (const auto& t:batch->Trees())
        row(t.Intent==R::Collision::ExistingProxy ? 'T' : 'D',t.Id,t.Form,
            std::array{t.X,t.Y,t.Z,t.Yaw,t.Scale,t.Root,t.Crown,t.Radius,t.Height,t.Maturity,t.Score});
    for (const auto& h:batch->Plants())
        row('H',h.Id,unsigned(h.Kind),
            std::array{h.X,h.Y,h.Z,h.East,h.North,h.YawDegrees,h.Scale,h.Height,h.Pad,h.Space,h.Suitability});
}
