// c2755d84, revision 1 only. Keep the entire opening and original masks.
// This replay writes raw binary64 fields as hex. Never round a receipt.
#if !defined(_MSC_VER) || defined(NDEBUG)
#error Use x64 MSVC with assertions
#endif
#if defined(PRECISE_INPUTS)
#pragma float_control(precise,on,push)
#endif
#include "UplandFixture.h"
#include "PassageAudit.h"
#include "Verdant/Terra/UplandsStudy.h"
#include "Verdant/Arbor/DisplayInputs.h"
#include <cstdio>
#include <memory>

static void Emit(char kind,Key key,int form,std::initializer_list<double> fields)
{
    std::printf("%c,%016llx,%d",kind,key,form);
    for (double v:fields) std::printf(",%016llx",std::bit_cast<Key>(v));
    std::puts("");
}

static void Masks(const PassageStand& s,int indexed)
{
    int held=0;
    std::fprintf(stderr,"plants=");
    for (int k=0;k<31;++k)
    {
        std::fprintf(stderr,"%d,",s.Plants[k].Num());
        if (k<5 || k==21 || k==22) {assert(!s.Plants[k].Num());continue;}
        unsigned n=0;
        for (const auto& t:s.Plants[k])
        {
            const auto v=t.GetLocation()*.01;
            const auto r=RetainedRadius(k,t.GetScale3D().GetAbs());
            const bool inside=v.X>=-24. && v.X<168. && v.Y>=-72. && v.Y<72.;
            held+=int(inside);
            Emit(inside ? 'M' : 'O',++n,k,{v.X,v.Y,r});
        }
    }
    assert(held==indexed);
    std::fprintf(stderr,"\n");
    Key n=0;
    for (const auto& t:s.Trees)
        Emit('F',++n,0,{double(t.I),double(t.J),t.X,t.Y,t.Z,t.Roll,t.SX,t.SY,t.SZ});
    int i=0;
    for (const auto& p:s.Stones)
    {
        Emit(i<s.Boulders ? 'B' : 'S',Key(i),0,{p.X,p.Y,p.R});
        ++i;
    }
    for (int k=0;k<s.Course.Num();++k)
    {
        const auto p=s.Course[k];
        Emit('C',Key(k),0,{p.X,p.Y,p.Z});
    }
}
int main()
{
    for (const auto& expected:R::UplandTrials)
    {
        const auto w=V::Uplands::Generate({expected.Seed,512.,84.});
        std::fprintf(stderr,"MSVC=%d seed=%u producer=%08x digest=%08x\n",
            _MSC_FULL_VER,w.Field.Seed,w.Producer,w.Digest);
        assert(w.Valid() && R::UplandOpening(w.Field,w.Producer,w.Digest)==&expected);
        PassageStand s(w,[](const auto& terrain,const auto& river,const auto& q){
            return V::Uplands::Inspect(terrain.Field,8,terrain,river,q).has_value();
        });
        std::fprintf(stderr,"firs=%zu boulders=%d shingle=%zu course=%d/%d obstacles=%zu\n",
            s.Trees.size(),s.Boulders,s.Stones.size()-s.Boulders,s.Course.Num(),s.River.Count,s.Obstacles.size());
        assert(expected.Matches(int(s.Trees.size()),s.Boulders,int(s.Stones.size())-s.Boulders,s.Course.Num()));
        const R::Ticket input{{7,1,5,w.Field.Seed},w.Digest,1,1,1,R::Revision,w.Producer,
            R::Palette::Expanded,{w.Field,8,0,0,1,1}};
        Owner owner{input};
        auto run=[&](bool reverse){
            auto job=std::make_unique<R::Pilot>(reverse);
            const auto verify=[&](const R::Ticket& t,const auto& p){
                assert(owner.Current(t));
                return R::Check(p,[&](double x,double y)->std::optional<R::Contact>{
                    const auto site=s.Sample(x,y,reverse ? 0. : 1.);
                    if (site.Z<1.2) return {};
                    return site;
                });
            };
            for (int n=0;n<6000 && job->State()!=R::Phase::Ready && job->State()!=R::Phase::Fallback;++n)
                job->Advance(input,w,s,owner,verify);
            const auto* b=job->Resolve(input,s,owner);
            assert(b && job->CompletedTiles()==96 && !b->IsExtension());
            assert(Verdant::Arbor::Pilot::ValidBatch(*b,Verdant::Arbor::Pilot::EStandArea::Opening));
            return job;
        };
        const auto first=run(false),back=run(true);
        const auto* a=first->Resolve(input,s,owner);
        const auto* b=back->Resolve(input,s,owner);
        assert(std::ranges::equal(a->Trees(),b->Trees()) && std::ranges::equal(a->Plants(),b->Plants()));
        const R::PilotProof proof(*a);
        std::fprintf(stderr,"retained=%d groups=%zu trees=%zu bodies=%d herbs=%zu ids=%016llx trunks=%016llx full=%016llx\n",
            first->Indexed(),a->Groups().size(),a->Trees().size(),a->Physical,a->Plants().size(),
            proof.Ids,proof.Trunks,proof.Full);
        AuditMasks(s,*a,first->Indexed());
        std::printf("W,%u,%08x\n",w.Field.Seed,w.Digest);
        Masks(s,first->Indexed());
        for (const auto& p:a->Trees())
            Emit(p.Intent==R::Collision::ExistingProxy ? 'T' : 'D',p.Id,int(p.Form),
                {p.X,p.Y,p.Z,p.Yaw,p.Scale,p.Root,p.Crown,p.Radius,p.Height,p.Maturity,p.Score});
        for (const auto& h:a->Plants())
            Emit('H',h.Id,int(h.Kind),{h.X,h.Y,h.Z,h.East,h.North,h.YawDegrees,h.Scale,h.Height,h.Pad,h.Space,h.Suitability});
    }
}
#if defined(PRECISE_INPUTS)
#pragma float_control(pop)
#endif
