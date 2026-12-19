// Exercise the display inputs against both borrowed Biosphere jobs.
#include "PrecisionStand.h"
#include "Verdant/Biosphere/WestStand.h"
#include "Verdant/Arbor/DisplayInputs.h"
#include "Verdant/Terra/BoulderSupport.h"
#include "BankDepth.h"
#include <cstdio>
#include <memory>

#ifdef NDEBUG
#error Keep assertions enabled
#endif

namespace D=Verdant::Arbor::Pilot;
namespace R=Verdant::Biosphere::Regional;
namespace V=Terra::Valley;
using Area=D::EStandArea;

struct OpeningGrant
{
    bool Current(const R::Ticket&) const {return true;}
    bool Covers(const R::Ticket&,int halo) const {return halo==R::RequiredHalo;}
    std::optional<bool> Clear(double,double,double) const {return true;}
    std::optional<bool> Removed(Key) const {return false;}
};

int main()
{
    const auto world=V::GenerateCove({1166,512.,84.});
    PrecisionStand scene(world,[](const auto& site,const auto& h){return V::BoulderSupported(8,site,h);},true);
    const R::Ticket ticket{{9,7,3,1},world.Digest,1,1,1,R::Revision,world.Producer,
        R::Palette::Expanded,{world.Field,8,0,0,1,1}};
    const auto validate=[&](const R::Ticket&,const auto& p){
        return R::Check(p,[&](double x,double y)->std::optional<R::Contact>{
            const double z=scene.Ground(x,y);
            const double slope=std::hypot(scene.Ground(x+.00001,y)-z,scene.Ground(x,y+.00001)-z)*100000.;
            return R::Contact{z,slope,z>1. && !Submerged(scene,x,y,1.)};
        });
    };
    const OpeningGrant grant;
    auto start=std::make_unique<R::Pilot>();
    for (int i=0;i<12000 && start->State()!=R::Phase::Ready && start->State()!=R::Phase::Fallback;++i)
        start->Advance(ticket,world,scene,grant,validate);
    const auto* opening=start->Resolve(ticket,scene,grant);
    assert(opening && D::ValidBatch(*opening,Area::Opening) && !D::ValidBatch(*opening,Area::Extension));
    const R::WestPermit permit{ticket,98,19,true,true};
    auto west=std::make_unique<R::WestStand>(false);
    for (int i=0;i<6000 && west->State()!=R::Phase::Ready && west->State()!=R::Phase::Fallback;++i)
        west->Advance(permit,opening,world,scene,validate);
    const auto* extra=west->Resolve(permit,opening,scene);
    assert(extra && D::CurrentGrant(extra->Input,world,ticket.World,ticket.Edits));
    assert(D::ValidBatch(*extra,Area::Extension) && !D::ValidBatch(*extra,Area::Opening));
    const auto rows=extra->Trees();
    const auto groups=extra->Groups();
    const int physical=extra->Physical;
    const R::PilotProof proof(*extra);
    assert(rows.size()==17 && groups.size()==4 && physical==15 && proof.Trunks==0x74d7b3b70f98e90dull);
    assert(!D::ValidRows(rows,groups,physical));
    assert(!D::ValidRows(rows,groups,physical-1,Area::Extension));
    auto stale=*extra;
    ++stale.Input.Edits;
    assert(!D::ValidBatch(stale,Area::Extension));
    stale.Input=ticket;
    stale.Input.TerrainRevision=V::Revision;
    assert(!D::ValidBatch(stale,Area::Extension));
    for (int n=0;n<7;++n)
    {
        std::vector<R::Tree> bad(rows.begin(),rows.end());
        if (n==0) bad.front().X=0.;
        if (n==1) bad.front().Y=48.;
        if (n==2) bad.front().X=-96.0001;
        if (n==3) bad.front().Id=bad.back().Id;
        if (n==4) bad.front().Intent=R::Collision::Decorative;
        if (n==5) bad.front().Radius+=.001;
        if (n==6) bad.front().Form=204;
        assert(!D::ValidRows(bad,groups,physical,Area::Extension));
    }
    std::printf("PASS opening %zu west %zu groups %zu physical %d trunks %016llx\n",
        opening->Trees().size(),rows.size(),groups.size(),physical,proof.Trunks);
}
