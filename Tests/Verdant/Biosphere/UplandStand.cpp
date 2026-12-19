// Compile with the Uplands replay headers and assertions enabled.
#include "UplandFixture.h"
#include "Verdant/Biosphere/UplandWork.h"
#include "Verdant/Arbor/DisplayInputs.h"
#include <chrono>
#include <cstdio>
#include <memory>
#ifdef NDEBUG
#error Keep assertions enabled
#endif

int main()
{
    using namespace Verdant::Arbor::Pilot;
    const auto world=V::Uplands::Generate({205,512.,84.});
    PassageStand s(world,TerrainCheck{});
    const R::Ticket t{{42,15,1,205},world.Digest,1,1,1,R::Revision,world.Producer,
        R::Palette::Expanded,{world.Field,8,0,0,1,1}};
    const R::UplandPermit live{t,77,51,true,true};
    assert(live.Valid() && R::UplandStock(s));
    const auto test=[&](const auto& p,double wetness){
        return R::Check(p,[&](double x,double y)->std::optional<R::Contact>{
            const auto sample=s.Sample(x,y,wetness);
            if (sample.Z<1.2) return {};
            return sample;
        });
    };
    const Owner owner{t};
    auto base=std::make_unique<R::Pilot>();
    const auto validate=[&](const R::Ticket& input,const auto& p){
        assert(owner.Current(input));
        return test(p,1.);
    };
    for (int n=0;n<6000 && base->State()!=R::Phase::Ready && base->State()!=R::Phase::Fallback;++n)
        base->Advance(t,world,s,owner,validate);
    const auto* first=base->Resolve(t,s,owner);
    assert(first && R::UplandOpeningReady(*first) && ValidBatch(*first,EStandArea::Opening));
    assert(!R::Upland205(t) && !live.Current(t) && !live.Clear(-66.,-48.,.2).has_value());
    assert(!live.Covers(live.Grant().Base,16) && live.Covers(live.Grant().Base,17));
    for (int op=0;op<9;++op)
    {
        auto bad=live;
        if (op==0) bad.Input.Rules=R::ConnectedRevision;
        if (op==1) bad.Input.TerrainRevision=0x54530105;
        if (op==2) ++bad.Input.Terrain;
        if (op==3) ++bad.Input.Epoch;
        if (op==4) bad.CompleteStock=false;
        if (op==5) bad.Unmodified=false;
        if (op==6) bad.FootprintRevision=0;
        if (op==7) bad.BuildToken=0;
        if (op==8) bad.Input.Tile.Field.Seed=207;
        assert(!bad.Valid());
    }
    auto run=[&](bool reverse){
        auto job=std::make_unique<R::UplandWork>(reverse);
        int total=0,visits=0,calls=0,bodies=0;
        double sum=0.,peak=0.;
        const auto check=[&](const R::Ticket& input,const auto& p){
            assert(input.Rules==2 && live.Current(input) && live.Covers(input,17));
            assert(input.Tile.X<0 && input.Tile.Y<0);
            auto wrong=input;
            ++wrong.Serial;
            assert(!live.Current(wrong));
            ++calls;
            if constexpr (std::is_same_v<std::remove_cvref_t<decltype(p)>,R::Tree>)
                bodies+=int(p.Intent==R::Collision::ExistingProxy);
            return test(p,reverse ? 0. : 1.);
        };
        using Timer=std::chrono::steady_clock;
        while (job->State()!=R::Phase::Ready && job->State()!=R::Phase::Fallback && total<1500)
        {
            ++visits;
            const auto* opening=base->Resolve(t,s,owner);
            assert(opening==first && !job->Resolve(live,opening,s) && !job->Receipt());
            const auto start=Timer::now();
            for (int i=0;i<64 && std::chrono::duration<double>(Timer::now()-start).count()<.00085;++i)
            {
                ++total;
                const auto phase=job->Advance(live,opening,world,s,check);
                if (phase==R::Phase::Ready || phase==R::Phase::Fallback) break;
            }
            const double ms=std::chrono::duration<double,std::milli>(Timer::now()-start).count();
            sum+=ms;
            peak=std::max(peak,ms);
        }
        const auto* b=job->Resolve(live,first,s);
        std::printf("ready=%d hold=%d contact=%d tiles=%d stock=%d calls=%d visits=%d steps=%d ms=%.4f peak=%.4f bytes=%zu\n",
            int(b!=nullptr),int(job->Failure()),int(job->ContactFailure()),job->CompletedTiles(),
            job->Indexed(),calls,visits,total,sum,peak,job->Bytes());
        assert(b && R::UplandBatch(*b) && b->Input==live.Grant().Base && calls==288 && bodies==12);
        assert(job->Indexed()==11948 && job->CompletedTiles()==16 && total==672);
        assert(ValidRows(b->Trees(),b->Groups(),b->Physical,EStandArea::Extension));
        assert(!ValidRows(b->Trees(),b->Groups(),b->Physical,EStandArea::Opening));
        assert(CurrentGrant(t,world,t.World,t.Edits) && !CurrentGrant(b->Input,world,t.World,t.Edits));
        const R::PilotProof proof(*b);
        const auto* report=job->Receipt();
        assert(report && report->Trees==17 && report->Physical==12 && report->Herbs==271 &&
            report->Groups==5 && report->Proof.Ids==proof.Ids && report->Proof.Trunks==proof.Trunks &&
            report->Proof.Full==proof.Full);
        std::printf("ids=%016llx trunks=%016llx full=%016llx\n",proof.Ids,proof.Trunks,proof.Full);
        for (const auto& p:b->Trees())
        {
            for (const auto& q:first->Trees()) assert(p.Id!=q.Id && !R::Compete(p,q));
            for (const auto& h:first->Plants()) assert(std::hypot(p.X-h.X,p.Y-h.Y)>=p.Root+h.Space);
        }
        for (const auto& h:b->Plants())
        {
            for (const auto& q:first->Trees()) assert(std::hypot(h.X-q.X,h.Y-q.Y)>=h.Space+q.Root);
            for (const auto& p:first->Plants()) assert(h.Id!=p.Id && !Overlap(h,p));
        }
        auto stale=live;
        ++stale.BuildToken;
        assert(!job->Resolve(stale,first,s) && !job->Resolve(live,nullptr,s));
        auto other=*first;
        ++other.Input.World[0];
        assert(!job->Resolve(live,&other,s));
        for (int mode=0;mode<9;++mode)
        {
            auto copy=*b;
            if (mode==0) ++copy.Input.Terrain;
            if (mode==1) copy.Input.Rules=1;
            if (mode==2) copy.Patch.X=0;
            if (mode==3) copy.Stems[0].X=0.;
            if (mode==4) copy.Herbs[0].Z+=.001;
            if (mode==5) ++copy.Families[1].Count;
            if (mode==6) --copy.Physical;
            if (mode==7) ++copy.HabitatMix[0].Counts[0];
            if (mode==8) ++copy.Stems[1].I;
            assert(!R::UplandBatch(copy));
        }
        return job;
    };
    const auto f=run(false),r=run(true);
    const auto* a=f->Resolve(live,first,s);
    const auto* b=r->Resolve(live,first,s);
    assert(a && b && a->Stems==b->Stems && a->Herbs==b->Herbs);
    for (int mode=0;mode<6;++mode)
    {
        auto job=std::make_unique<R::UplandWork>();
        auto permit=live;
        int calls=0;
        const auto veto=[&](const R::Ticket&,const auto& p){
            if (++calls==287 && mode==0) return R::Admission::Wet;
            if (calls==287 && mode==1) return R::Admission::Missing;
            return test(p,1.);
        };
        for (int n=0;n<1000 && job->State()!=R::Phase::Fallback && job->State()!=R::Phase::Ready;++n)
        {
            if (n==2 && mode==2) ++permit.BuildToken;
            if (n==2 && mode==3) ++permit.FootprintRevision;
            if (n==2 && mode==4) s.Plants[5].push_back(s.Plants[5].front());
            job->Advance(permit,mode==5 && n==2 ? nullptr : first,world,s,veto);
        }
        if (mode==4) s.Plants[5].pop_back();
        assert(job->State()==R::Phase::Fallback && !job->Resolve(live,first,s) && !job->Receipt());
        if (mode<2) assert(calls==287 && job->Failure()==R::Hold::Live);
        assert(first==base->Resolve(t,s,owner) && R::UplandOpeningReady(*first));
    }
}
