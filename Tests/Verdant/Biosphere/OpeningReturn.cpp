// Isolated menu / cross-world / reconstructed opening checks on c2755d84.
// No saved game, native registration or actual travel is performed.
#include "UplandFixture.h"
#include "OpeningPermit.h"
#include <cstdio>
#include <memory>
#if !defined(_MSC_VER) || defined(NDEBUG)
#error Use x64 MSVC with assertions
#endif

namespace Review=R::OpeningReview;
struct Destination
{
    Coast::Field Field;
    unsigned Terrain;
    std::array<std::uint32_t,4> Id;
};

static void Rebuild(const Destination& mark,Key generation,bool returning)
{
    const auto* entry=Review::Lookup(mark.Field,8,mark.Terrain);
    assert(entry && !Review::Lookup(mark.Field,7,mark.Terrain) &&
        !Review::Lookup(mark.Field,8,mark.Terrain+(1ull<<32)) &&
        !Review::Lookup(mark.Field,8,0) && !Review::Lookup(mark.Field,8,0x2d098083u));
    for (const auto& other:R::UplandTrials) if (other.Seed!=mark.Field.Seed)
        assert(!Review::Lookup(mark.Field,8,other.Digest));
    auto w=V::Uplands::Generate(mark.Field);
    assert(w.Valid() && w.Digest==mark.Terrain);
    PassageStand s(w,[](const auto& world,const auto& flow,const auto& q){
        return V::Uplands::Inspect(world.Field,8,world,flow,q).has_value();
    });
    const R::Ticket input{mark.Id,mark.Terrain,1,1,1,R::Revision,w.Producer,
        R::Palette::Expanded,{mark.Field,8,0,0,1,1}};
    const Review::Permission frozen{input,generation,17,true,true,true};
    assert(frozen.Match(w,mark.Id)==entry);
    auto wrong=mark.Id;
    ++wrong[2];
    assert(!frozen.Match(w,wrong));
    ++w.Producer;
    assert(!frozen.Match(w,mark.Id));
    --w.Producer;

    const Owner owner{input};
    auto job=std::make_unique<R::Pilot>(returning);
    const auto verify=[&](const R::Ticket& t,const auto& p){
        assert(owner.Current(t));
        return R::Check(p,[&](double x,double y)->std::optional<R::Contact>{
            const auto site=s.Sample(x,y,returning ? 0. : 1.);
            if (site.Z<1.2) return {};
            return site;
        });
    };
    for (int n=0;n<6000 && job->State()!=R::Phase::Ready && job->State()!=R::Phase::Fallback;++n)
        job->Advance(input,w,s,owner,verify);
    const auto* b=job->Resolve(input,s,owner);
    assert(b && job->CompletedTiles()==96);
    const int count=job->Indexed(),firs=int(s.Trees.size()),a=s.Boulders,z=int(s.Stones.size())-a;
    const auto test=[&](const Review::Permission& now,const R::PilotBatch* batch,int n,int first,int second){
        return Review::Inspect(frozen,now,w,mark.Id,batch,n,s,firs,first,second);
    };
    const auto* accepted=test(frozen,b,count,a,z);
    assert(accepted==test(frozen,b,count,z,a));
    assert(!test(frozen,nullptr,count,a,z) && !test(frozen,b,count-1,a,z) && !test(frozen,b,count,a,a));
    for (int mode=0;mode<12;++mode)
    {
        auto live=frozen;
        if (mode==0) ++live.Build;
        if (mode==1) ++live.Footprints;
        if (mode==2) live.SoloAuthority=false;
        if (mode==3) live.OriginalWindward=false;
        if (mode==4) live.CompleteUnmodifiedStock=false;
        if (mode==5) ++live.Input.Edits;
        if (mode==6) live.Input.Rules=2;
        if (mode==7) ++live.Input.Serial;
        if (mode==8) ++live.Input.Epoch;
        if (mode==9) live.Input.World=wrong;
        if (mode==10) live.Input.TerrainRevision=V::CoveRevision;
        if (mode==11) ++live.Input.Tile.X;
        if (mode>=2) assert(!live.Match(w,mark.Id));
        assert(!test(live,b,count,a,z));
    }
    s.Plants[5].push_back(s.Plants[5].front());
    assert(!test(frozen,b,count,a,z) && !job->Resolve(input,s,owner));
    s.Plants[5].pop_back();
    const R::PilotProof proof(*b);
    assert(proof.Ids==entry->Stamp.Ids);
#ifdef EXPECT_DRIFT
    assert(!accepted && proof.Trunks!=entry->Stamp.Trunks && proof.Full!=entry->Stamp.Full);
#else
    assert(accepted==entry);
#endif
    // Same measured body shape as Arrival.h. The existing 1166-only
    // public helper must stay unavailable for these seeds at c2755d84.
    const R::ArrivalCapsule start{0.,0.,s.Ground(0.,0.)+1.12,.44,1.};
    assert(R::CheckArrival(b,input,start,entry->Stamp).State==R::ArrivalState::Unavailable);
    int bodies=0;
    double gap=1.e6;
    for (const auto& p:b->Trees()) if (p.Intent==R::Collision::ExistingProxy)
    {
        const auto body=R::ArrivalDetail::Body(p);
        assert(R::ArrivalDetail::Valid(body) && R::ArrivalDetail::Gap(body,body)<0.);
        gap=std::min(gap,R::ArrivalDetail::Gap(body,start));
        ++bodies;
    }
    assert(bodies==entry->Physical && gap>0.);
    std::printf("seed=%u generation=%llu return=%d accepted=%d bodies=%d origin_m=%.6f\n",
        mark.Field.Seed,generation,int(returning),int(accepted!=nullptr),bodies,gap);
}

int main()
{
    std::array<Destination,3> marks{};
    for (unsigned i=0;i<3;++i)
    {
        const auto& row=R::UplandTrials[i];
        marks[i]={{row.Seed,512.,84.},row.Digest,{1,73,i+1,109}};
        Rebuild(marks[i],i+1,false);
    }
    for (unsigned i=0;i<3;++i) Rebuild(marks[(i+1)%3],i+4,true);
}
