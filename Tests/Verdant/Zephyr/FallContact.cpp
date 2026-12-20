// Run once per admitted seed, e.g. 204, 232, 17437. No runtime water claim.
#include "Verdant/Zephyr/FallContact.h"
#include "CascadeFixture.h"
#include "Verdant/Terra/ProvinceTransfer.h"
#include <cassert>
#include <cstdio>
#include <cstdlib>
#ifdef NDEBUG
#error Keep assertions in the contact test
#endif

int main(int argc,char** argv)
{
    namespace T=Terra::Province;
    namespace P=Verdant::Zephyr::Plunge;
    const unsigned seed=argc>1 ? unsigned(std::strtoul(argv[1],nullptr,10)) : 204;
    const auto map=Verdant::Province::Make(seed);
    const auto g=T::Ground::BuildFalls(seed,map);
    assert(g.Valid());
    const auto fixture=T::Transfer::Route(g,[](int,int i,std::uint32_t area)->std::optional<double>
    {
        return .000012*area+(i==0 ? .35 : 0.);
    });
    assert(fixture && fixture->Terrain==g.Digest());
    for (int r=0;r<3;++r)
    {
        const auto line=g.Course(r);
        const auto f=g.Drop(r);
        assert(f);
        const auto& lip=line[f->Upper];
        const auto& foot=line[f->Lower];
        const double q=fixture->Line[r][f->Upper].OutM3s;
        // A deliberate fixture for binding and rejection controls. The stage
        // values and assumed impact vector do not authorize a native emitter.
        const P::Strike s{g.Digest(),9,r,f->Upper,f->Lower,
            {lip.X,lip.Y,lip.StageM},{foot.X,foot.Y,foot.StageM},
            {foot.X-lip.X,foot.Y-lip.Y,-8.5},q,.72,foot.StageM,{0.,0.,1.},{},true,true,true};
        const auto m=P::FromFall(g,9,s);
        CascadeFixture::Check(g,s);
        assert(m && m->RateM3s==q && m->IncomingCmS.Z==-850.);
        assert(!P::FromFall(g,10,s));
        const auto reject=[&](auto mutate){auto wrong=s;mutate(wrong);assert(!P::FromFall(g,9,wrong));};
        reject([](auto& x){++x.Terrain;});
        reject([](auto& x){x.Reach=3;});
        reject([](auto& x){x.WetLip=false;});
        reject([](auto& x){x.WetImpact=false;});
        reject([](auto& x){x.Inland=false;});
        reject([](auto& x){x.RateM3s=0.;});
        reject([](auto& x){x.IncomingMps.Z=0.;});
        reject([](auto& x){x.IncomingMps.X*=-1.;x.IncomingMps.Y*=-1.;});
        reject([](auto& x){x.SurfaceM+=.1;});
        reject([](auto& x){x.LipM.X+=20.;});
        reject([&](auto& x){x.Lower=f->Pool;});
        reject([&](auto& x){x.HitM={line[f->Pool].X,line[f->Pool].Y,x.SurfaceM};});
        for (double distance:{6.5,17.,30.,36.})
        {
            P::Source source;
            unsigned count=0,mist=0,peak=0;
            for (unsigned i=0;i<1440;++i)
            {
                const auto n=source.Emit(i/24.,*m,m->ImpactCm+P::Point{100.*distance,0.,0.},1.,640,
                    [&](const P::Launch& d)
                    {
                        ++count;
                        mist+=d.Mist;
                        assert((d.Start-m->ImpactCm).Length2()<45.*45. && d.Velocity.Z>0.);
                    });
                peak=std::max(peak,n);
            }
            assert(peak<=(distance<12.?4u:distance<24.?2u:distance<36.?1u:0u));
            assert(distance==36. ? !count : count>0);
            std::printf("FIXTURE %u reach=%d lower=%d rate=%.5f radius=%.1f launched=%u mist=%u peak=%u\n",
                seed,r,f->Lower,q,distance,count,mist,peak);
        }
    }
}
