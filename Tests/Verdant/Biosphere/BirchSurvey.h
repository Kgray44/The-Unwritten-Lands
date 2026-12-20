#pragma once
#include "ForestSurvey.h"
#include "Verdant/Biosphere/ProvinceBirch.h"

namespace ForestSurvey::Birch
{
namespace B=T::BirchCohort;
namespace V=Verdant::Arbor::BirchModel;

// A gentle pivot becomes a deep-root 101 or is simply lost. The next
// accepted stem reuses its output index, never the old birch description.
inline void Alternate()
{
    const auto tree=V::Resolve({T::Id(232,0,0),302,1.,0.,.25,.5,.31,.64,.82,.46,0.,0.,0.,0.,.31,0.});
    assert(tree && V::Valid(*tree));
    auto work=std::make_unique<B::Preflight::Storage>(0,0);
    work->Birches[0]=*tree;
    T::Row p{};
    p.Tree={tree->Id,101,1.,1.,15.,1.,0.};
    p.Mount=T::Seat::Escarpment;
    p.Grade=.61;p.Solid=true;
    assert(work->Keep(p,0,0) && work->Birches[0]==V::Plan{} && B::FullDisc(p));
    p.Tree.Form=302;
    p.Mount=T::Seat::Bankwood;
    p.Grade=.32;p.Growth={.25,.5};p.RootM=1.15;p.CrownM=4.25;p.HeightM=14.11;
    assert(!work->Keep(p,1,0));
    work->Birches[1]=*tree;
    assert(work->Keep(p,1,0) && work->Birches[0]==*tree);
    assert(B::Compatible(p,*tree) && B::FullDisc(p));
    p.Grade=.30;assert(!B::Compatible(p,*tree));
    p.Grade=.32;p.Solid=false;assert(!B::Compatible(p,*tree));
    p.Solid=true;p.Grade=.521;assert(!B::Compatible(p,*tree));
    p.Grade=.32;p.RootM=1.;assert(!B::Compatible(p,*tree));
    p.RootM=1.15;
    assert(!work->Keep(p,T::MaxRows,0) && !work->Keep(p,0,1));

    // Every length-five combination of loss, birch, steep replacement
    // and other seats at the beginning and end of the owner.
    for (unsigned start:{0u,T::MaxRows-5})
    for (unsigned code=0;code<1024;++code)
    {
        std::array<V::Plan,5> expected{};
        for (unsigned i=0;i<5;++i)
        {
            const auto cell=start+i;
            const auto id=T::Id(232,int(cell%T::Cells),int(cell/T::Cells));
            const auto entry=V::Resolve({id,302,1.,0.,.25,.5,.31,.64,.82,.46,0.,0.,0.,0.,.31,0.});
            assert(entry);
            work->Birches[cell]=*entry;
        }
        unsigned count=0;
        for (unsigned i=0;i<5;++i)
        {
            const auto mode=(code>>(2*i))&3u;
            if (!mode) continue;
            const auto cell=start+i;
            auto row=p;
            row.Tree.Id=T::Id(232,int(cell%T::Cells),int(cell/T::Cells));
            if (mode==1) expected[count]=work->Birches[cell];
            if (mode==2) {row.Tree.Form=101;row.Mount=T::Seat::Escarpment;row.Grade=.61;}
            if (mode==3) {row.Tree.Form=102;row.Mount=T::Seat::Bankwood;}
            assert(work->Keep(row,cell,count));
            ++count;
        }
        for (unsigned i=0;i<count;++i) assert(work->Birches[i]==expected[i]);
    }
}

template<class Source>
bool Inspect(const T::Ticket& k,const Source& src,const Atlas& control)
{
    Alternate();
    auto stale=k;
    ++stale.Water;
    std::array<bool,Width*Width> visited{};
    unsigned rows=0,owners=0,birch=0,sloping=0;
    std::uint64_t digest=14695981039346656037ull;
    for (auto type:{Verdant::Ecoregions::Family::Young,Verdant::Ecoregions::Family::Hardwood})
    {
        const auto p=src.Chart.Districts[unsigned(type)].Centre;
        const int cx=std::clamp(int(std::round(p.X/T::TileM)),-14,14);
        const int cy=std::clamp(int(std::round(p.Y/T::TileM)),-14,14);
        for (int y=cy-1;y<=cy;++y)
        for (int x=cx-1;x<=cx;++x)
        {
            if (visited[K(x,y)]) continue;
            visited[K(x,y)]=true;
            const auto before=control(control.Key,x,y);
            assert(before);
            auto plan=std::make_unique<B::Plan>();
            assert(!plan->Begin(k,k,x,y));
            plan=std::make_unique<B::Plan>();
            assert(!plan->Begin(stale,control.Key,x,y));
            plan=std::make_unique<B::Plan>();
            assert(plan->Begin(k,control.Key,x,y) && !plan->Resolve(k));
            while (!plan->Ready()) assert(plan->Step(k,src,29));
            const auto copy=plan->Resolve(k);
            assert(copy && !plan->Resolve(stale) && B::Matches(k,src,*copy,control));
            assert(copy->Rows.size()==before->size() && Hash(*before)==Hash(copy->Rows));
            assert(!B::Matches(stale,src,*copy,control));
            ++owners;
            if (!copy->Rows.empty())
            {
                auto partial=*copy;
                partial.Birches=partial.Birches.subspan(1);
                assert(!B::Matches(k,src,partial,control));
                partial.Rows=partial.Rows.subspan(1);
                partial.Earlier=partial.Earlier.subspan(1);
                assert(!B::Matches(k,src,partial,control));
                auto moved=copy->Rows.front();
                moved.Tree.X+=.0005;
                assert(!B::SameSeat(copy->Rows.front(),moved));
            }
            for (std::size_t n=0;n<copy->Rows.size();++n)
            {
                const auto& r=copy->Rows[n];
                const auto& model=copy->Birches[n];
                ++rows;
                if (r.Tree.Form!=302) {assert(model==V::Plan{});continue;}
                assert(B::FullDisc(r) && B::Compatible(r,model) && !B::M::Serial(copy->Earlier[n]));
                ++birch;
                sloping+=unsigned(r.Grade>.22);
                Fold(digest,r.Tree.Id);Fold(digest,model.Key);
                auto bad=model;bad.Traits[8]^=1;
                assert(!B::Compatible(r,bad));
                auto changed=r;
                changed.Mount=T::Seat::Ordinary;
                assert(!B::Compatible(changed,model));
            }
            plan->Cancel();assert(!plan->Resolve(k));
        }
    }
    std::printf("A63 potential seed=%u owners=%u rows=%u birch=%u sloping=%u identity=%016llx\n",
        k.Seed,owners,rows,birch,sloping,digest);
    return birch>0 && src.Current(k);
}
}
