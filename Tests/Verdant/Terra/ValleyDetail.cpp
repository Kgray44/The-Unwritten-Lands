#include "../../../Source/UnwrittenLands/CoastRill.h"
#include "../../../Source/UnwrittenLands/Verdant/Terra/ValleyDetail.h"
#include <cassert>
#include <chrono>
#include <cstdio>
#ifdef NDEBUG
#error The tile tests require assertions
#endif

namespace V=Terra::Valley;
using Clock=std::chrono::steady_clock;

static void Survey(unsigned seed)
{
    const auto world=V::GenerateCove({seed,512.,84.});
    assert(world.Valid());
    Coast::Rill river;
    river.Build(world.Field,world.Course,[&](int k){return world.HeightCm(k);},true,true,true);
    river.FocusRapids();
    assert(river.Count>1);
    auto read=[&](int x,int y)
    {
        const auto s=*world.At(x,y);
        // Actual fitted shoreward reach in this fixture. Remote course
        // distance is only a proxy where it cannot open the protected band.
        double channel=s.ChannelM;
        double floor=s.ElevationM;
        if (channel<=40.)
        {
            channel=1.e6;
            for (int k=1;k<river.Count;++k)
            {
                const auto& a=river.Path[k-1];
                const auto& b=river.Path[k];
                const double u=b.X-a.X,v=b.Y-a.Y;
                const double t=std::clamp(((x-a.X)*u+(y-a.Y)*v)/(u*u+v*v),0.,1.);
                const double i=x-a.X-t*u,j=y-a.Y-t*v;
                channel=std::min(channel,i*i+j*j);
            }
            channel=std::sqrt(channel);
            if (channel<Coast::Rill::Margin)
                floor=river.Vertex(world.Field,x,y,floor).Bed;
        }
        // An authored floor edit, a foundation across a patch edge, an
        // occupied disk and an unknown section of the survey.
        if (x>23 && x<=31 && y>=60 && y<=75) floor+=.17;
        const bool support=std::abs(x-48)<=4 && std::abs(y-80)<=7;
        const bool occupied=std::hypot(x+34.,y-123.)<=5.;
        Terra::Boundary b{floor,true,!support && !occupied,s.CoastM,channel,std::min(channel,s.CoastM)};
        // Independent inland water exclusion away from both the course
        // and the sea. The fallback at unknown sites remains protected.
        b.WaterM=std::min(*b.WaterM,std::hypot(x-27.,y-125.));
        if (x>=-75 && x< -60 && y>=82 && y<=94) b.WaterM.reset();
        if (x==19 && y==115) b.Valid=false;
        return b;
    };
    V::DetailKey key{{seed,world.Digest,world.Producer,V::Recipe,0,0,1},{1,2,3,seed},1,1,V::DetailRevision,.95};
    auto wrong=key;
    wrong.Patch.Producer=V::Revision;
    assert(!V::Refine(world,wrong,read).Valid());
    wrong=key; wrong.WalkGrade=NAN;
    assert(!V::Refine(world,wrong,read).Valid());
    wrong=key; wrong.Patch.SpacingM=4;
    assert(!V::Refine(world,wrong,read).Valid());
    wrong=key; wrong.Patch.Version=7;
    assert(!V::Refine(world,wrong,read).Valid());
    wrong=key; wrong.WorldId={};
    assert(!V::Refine(world,wrong,read).Valid());
    int inland=0;
    int moved=0,peak=0,positive=0,negative=0,carved=0,support=0,unknown=0,coast=0,anchors=0;
    double squared=0.,steepest=0.;
    size_t peakBytes=0;
    std::vector<double> ms;
    std::vector<V::Relief> chain(2*V::Limit);
    for (int ty=-V::Limit;ty<V::Limit;++ty)
    {
        V::Relief last;
        for (int tx=-V::Limit;tx<V::Limit;++tx)
        {
            key.Patch.X=tx; key.Patch.Y=ty;
            const auto start=Clock::now();
            auto r=V::Refine(world,key,read);
            ms.push_back(std::chrono::duration<double,std::milli>(Clock::now()-start).count());
            assert(r.Valid());
            peakBytes=std::max(peakBytes,r.Millimetres.capacity()*sizeof(std::int16_t));
            const auto& low=chain[tx+V::Limit];
            if (last.Valid()) for (int j=0;j<r.Rows;++j)
                assert(r.At(0,j)==0 && last.At(last.Columns-1,j)==0);
            if (low.Valid()) for (int i=0;i<r.Columns;++i)
                assert(r.At(i,0)==0 && low.At(i,low.Rows-1)==0);
            if (tx==0 && ty==1)
            {
                auto neighbour=key.Patch;
                ++neighbour.X;
                neighbour.SpacingM=4;
                const auto west=V::Section(world,key.Patch),east=V::Section(world,neighbour);
                assert(east.Valid() && west.Valid());
                int shared=0,changed=0;
                for (const auto& a:west.Vertices)
                {
                    const auto dz=r.OffsetM(key,a.Xcm/100.,a.Ycm/100.);
                    assert(dz);
                    changed+=*dz!=0.;
                    if (a.Xcm!=4800) continue;
                    for (const auto& b:east.Vertices)
                    {
                        if (a.Xcm!=b.Xcm || a.Ycm!=b.Ycm) continue;
                        assert(a==b && a.Zcm+100.*(*dz)==b.Zcm);
                        assert(read(48,a.Ycm/100).FloorM+*dz==read(48,b.Ycm/100).FloorM);
                        ++shared;
                    }
                }
                assert(shared==49 && changed>0);
                auto stale=key; ++stale.Overlay;
                assert(!r.OffsetM(stale,12.,84.));
                stale=key; ++stale.Exclusions;
                assert(!r.OffsetM(stale,12.,84.) && !r.OffsetM(key,NAN,71.));
                assert(V::Refine(world,key,read).Millimetres==r.Millimetres);
                auto blank=V::Refine(world,key,[](int,int){return Terra::Boundary{};});
                for (auto mm:blank.Millimetres) assert(!mm);
            }
            std::vector<double> z;
            for (int j=0;j<r.Rows;++j)
            for (int i=0;i<r.Columns;++i)
            {
                int x=r.X0+i,y=r.Y0+j,d=r.At(i,j);
                const auto b=read(x,y);
                z.push_back(b.FloorM);
                bool anchor=(x%4==0 && y%4==0);
                bool edge=std::min({i,j,r.Columns-1-i,r.Rows-1-j})<=1;
                bool changed=std::abs(b.FloorM-world.At(x,y)->ElevationM)>1.e-8;
                if (changed && *b.ChannelM<8.) ++carved;
                if (!b.Cleared) ++support;
                if (!b.Valid || !b.WaterM) ++unknown;
                if (*b.CoastM<=24.) ++coast;
                anchors+=anchor;
                if (anchor || edge || changed || !b.Valid || !b.Cleared || !b.WaterM ||
                    *b.ChannelM<=16. || *b.CoastM<=24. || b.FloorM<=5. ||
                    std::hypot(x,y)<=24. || (x>=0 && std::abs(y)<=12)) assert(!d);
                if (b.WaterM && *b.WaterM<=10. && *b.ChannelM>16. && *b.CoastM>24. && !edge)
                {
                    ++inland;
                    for (int u=-1;u<=1;++u)
                    for (int v=-1;v<=1;++v) assert(!r.At(i+u,j+v));
                }
                if (!d) continue;
                ++moved;
                positive+=d>0; negative+=d<0;
                squared+=double(d)*d;
                peak=std::max(peak,std::abs(d));
            }
            const int w=r.Columns;
            for (int y=1;y<r.Rows-1;++y)
            for (int x=1;x<w-1;++x)
            {
                const int k=x+w*y;
                int lo=k;
                for (int d:{-1,1,-w,w,1-w,w-1})
                    if (z[k+d]<z[lo]) lo=k+d;
                if (lo!=k) assert(z[k]+.001*r.Millimetres[k]>z[lo]+.001*r.Millimetres[lo]);
                const int here=r.At(x,y);
                for (int sign:{1,-1})
                {
                    double u=r.At(x+sign,y)-here,v=r.At(x,y+sign)-here;
                    const double east=z[k+sign]-z[k],north=z[k+sign*w]-z[k];
                    const bool walk=std::hypot(east,north)<=key.WalkGrade;
                    assert(walk==(std::hypot(east+.001*u,north+.001*v)<=key.WalkGrade));
                    if (walk) assert(std::hypot(u,v)<68.);
                    steepest=std::max(steepest,.001*std::hypot(u,v));
                    const auto h=r.OffsetM(key,r.X0+x+sign*.25,r.Y0+y+sign*.25);
                    assert(h && std::abs(*h-.001*(here+.25*(u+v)))<1.e-10);
                }
            }
            chain[tx+V::Limit]=r;
            last=std::move(r);
        }
    }
    std::sort(ms.begin(),ms.end());
    std::printf("%u changed=%d up=%d down=%d max_mm=%d rms_mm=%.2f grade_delta=%.4f "
        "carved=%d supports=%d unknown=%d shore=%d anchors=%d\n",
        seed,moved,positive,negative,peak,std::sqrt(squared/moved),steepest,carved,support,unknown,coast,anchors);
    std::printf("patches=%zu scratch_B=%zu delta_B=%zu p50/p95/worst_ms=%.4f/%.4f/%.4f\n",ms.size(),
        V::Detail::Stride*V::Detail::Stride*sizeof(V::Detail::Fine),peakBytes,ms[241],ms[459],ms.back());
    assert(inland>=300);
    assert(carved && support && unknown && coast && anchors && moved>100000 && positive && negative && peak<=165 && steepest<.467);
}
int main()
{
    for (unsigned seed:{1166u,31u,109u}) Survey(seed);
    std::puts("PASS nested relief, mixed borders, original descent, anchor and floor protection");
}
