// Stock-only comparison. Keep this producer outside the Uplands grant.
#include "UplandFixture.h"
#include "Verdant/Biosphere/UplandWork.h"
#include "Verdant/Terra/Ravines.h"
#include <cstdio>
#include <memory>
#ifdef NDEBUG
#error Keep assertions enabled
#endif

int main()
{
    const auto w=V::Ravines::Generate({205,512.,84.});
    assert(w.Valid() && V::Ravines::Matches(w.Field,8,w.Producer,w.Digest));
    assert(!R::UplandOpening(w.Field,w.Producer,w.Digest));
    const R::Ticket input{{1,2,3,4},w.Digest,1,1,1,R::Revision,w.Producer,
        R::Palette::Expanded,{w.Field,8,0,0,1,1}};
    const R::UplandPermit permit{input,1,1,true,true};
    assert(!input.Valid() && !permit.Valid() && !permit.Grant().Valid());
    const auto check=[](const V::World& terrain,const Coast::Rill& flow,const Coast::Discharge& q){
        return terrain.Course.Count==58 && flow.Count==162 && flow.Rocks.size()==1 &&
            q.AreaM2==81568 && q.Supply.size()==755 && std::abs(q.Rate-.387033095)<1.e-7;
    };
    PassageStand scene(w,check);
    auto stock=std::make_unique<R::RootIndex<true>>();
    Status state=Status::Pending;
    for (int i=0;i<128 && state==Status::Pending;++i) state=stock->Advance(scene);
    assert(state==Status::Ready && stock->Stable(scene));
    auto opening=std::make_unique<R::Occupancy>();
    state=Status::Pending;
    for (int i=0;i<128 && state==Status::Pending;++i) state=opening->Advance(scene);
    assert(state==Status::Ready && opening->Stable(scene));
    std::printf("producer=%08x digest=%08x fir=%zu boulders=%d shingle=%zu course=%d tail=%d retained=%d indexed=%d\n",
        w.Producer,w.Digest,scene.Trees.size(),scene.Boulders,scene.Stones.size()-scene.Boulders,
        scene.Course.Num(),scene.River.Count,stock->Count(),opening->Count());
    for (const auto& group:scene.Plants) std::printf("%d,",group.Num());
    std::puts("");
    assert(scene.Trees.size()==5959 && scene.Boulders==1287 && scene.Stones.size()==1287+1073 &&
        scene.Course.Num()==162 && scene.River.Count==170 && scene.Plants[24].Num()==1200);
    assert(stock->Count()==11946 && opening->Count()==1699 && !R::UplandStock(scene));
}
