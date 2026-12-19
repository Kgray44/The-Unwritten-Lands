// Offline opening receipt, Core b3c02b41. No activation.
#include "UplandFixture.h"
#include "Verdant/Biosphere/PilotProof.h"
#include "Verdant/Arbor/DisplayInputs.h"
#include <cstdio>
#include <memory>
#ifdef NDEBUG
#error Keep assertions enabled
#endif

int main()
{
    for (const auto& expected:R::UplandTrials)
    {
        const auto w=V::Uplands::Generate({expected.Seed,512.,84.});
        assert(w.Valid() && R::UplandOpening(w.Field,w.Producer,w.Digest)==&expected);
        assert(!R::UplandOpening(w.Field,V::CoveRevision,w.Digest));
        assert(!R::UplandOpening({expected.Seed,256.,84.},w.Producer,w.Digest));
        assert(!R::UplandOpening(w.Field,w.Producer,w.Digest+(1ull<<32)));
        for (auto row:R::UplandTrials) if (row.Seed!=expected.Seed)
            assert(!R::UplandOpening(w.Field,w.Producer,row.Digest));
        PassageStand scene(w,TerrainCheck{});
        const int shingle=int(scene.Stones.size())-scene.Boulders;
        assert(expected.Matches(int(scene.Trees.size()),scene.Boulders,shingle,scene.Course.Num()));
        assert(expected.Matches(int(scene.Trees.size()),shingle,scene.Boulders,scene.Course.Num()));
        assert(!expected.Matches(int(scene.Trees.size()),scene.Boulders,0,scene.Course.Num()));
        const R::Ticket input{{7,1,5,w.Field.Seed},w.Digest,1,1,1,R::Revision,w.Producer,
            R::Palette::Expanded,{w.Field,8,0,0,1,1}};
        Owner owner{input};
        assert(Verdant::Arbor::Pilot::CurrentGrant(input,w,input.World,1));
        auto run=[&](bool reverse){
            auto job=std::make_unique<R::Pilot>(reverse);
            const auto verify=[&](const R::Ticket& t,const auto& p){
                assert(owner.Current(t));
                return R::Check(p,[&](double x,double y)->std::optional<R::Contact>{
                    const auto site=scene.Sample(x,y,reverse ? 0. : 1.);
                    if (site.Z<1.2) return {};
                    return site;
                });
            };
            for (int n=0;n<6000 && job->State()!=R::Phase::Ready && job->State()!=R::Phase::Fallback;++n)
                job->Advance(input,w,scene,owner,verify);
            const auto* b=job->Resolve(input,scene,owner);
            assert(b && job->CompletedTiles()==96);
            assert(Verdant::Arbor::Pilot::ValidBatch(*b,Verdant::Arbor::Pilot::EStandArea::Opening));
            return job;
        };
        const auto forward=run(false),reverse=run(true);
        const auto* a=forward->Resolve(input,scene,owner);
        const auto* b=reverse->Resolve(input,scene,owner);
        assert(std::ranges::equal(a->Trees(),b->Trees()) && std::ranges::equal(a->Plants(),b->Plants()));
        const R::PilotProof proof(*a);
        struct Receipt
        {
            unsigned Seed;
            int Indexed,Physical;
            std::size_t Trees,Plants,Groups;
            Key Ids,Trunks,Full;
        };
        constexpr Receipt receipts[]={
            {205,1715,48,55,1010,5,0xa9003f56c38e9b49ull,0xa013381e8894b023ull,0x01d4c212a12331f8ull},
            {207,1376,31,45,700,6,0xdc5f0f852d7265f8ull,0x867af61d24268f53ull,0xa8b6ce1995114ac7ull},
            {222,2034,62,70,934,6,0x3769caf02939f0a5ull,0x531aeebca7c613aaull,0xd47448c031f37e0eull}
        };
        const auto* r=std::ranges::find(receipts,expected.Seed,&Receipt::Seed);
        assert(r!=std::end(receipts) && scene.Plants[24].Num()==1200 && forward->Indexed()==r->Indexed &&
            a->Physical==r->Physical && a->Trees().size()==r->Trees && a->Plants().size()==r->Plants &&
            a->Groups().size()==r->Groups && proof.Ids==r->Ids && proof.Trunks==r->Trunks && proof.Full==r->Full);
        std::printf("%u digest=%08x retained=%d scarp=%d trees=%zu physical=%d herbs=%zu groups=%zu ids=%016llx trunks=%016llx full=%016llx\n",
            expected.Seed,w.Digest,forward->Indexed(),scene.Plants[24].Num(),a->Trees().size(),a->Physical,
            a->Plants().size(),a->Groups().size(),proof.Ids,proof.Trunks,proof.Full);
    }
}
