// Check the shipping adaptive topology, including transitions on alternate seeds.
#include "../Source/UnwrittenLands/OutletGrid.h"
#include "../Source/UnwrittenLands/CoastSwash.h"
#include "../Source/UnwrittenLands/CoastRill.h"
#include "../Source/UnwrittenLands/CoastSwell.h"
#include "../Source/UnwrittenLands/CoastLandform.h"
#include <cassert>
#include <cstdio>
#include <vector>
#include <map>

namespace
{
struct Point { double x,y,d; };
struct Face { int a,b,c; };
void Trial(unsigned seed, double radius, double relief, int version=2)
{
    const Coast::Field field{seed,radius,relief};
    constexpr int W=257;
    std::vector<int> base,cache(3*W*W,-1);
    std::vector<Point> v;
    std::vector<Face> faces;
    for(int j=0;j<W;++j)
    for(int i=0;i<W;++i)
    {
        const int k=j*W+i;
        if(i<256 && j<256) base.insert(base.end(),{k,k+W,k+1,k+1,k+W,k+W+1});
        const double x=(i-128)*radius/128., y=(j-128)*radius/128.;
        v.push_back({x,y,-Coast::TerrainHeight(field,version,x,y)});
    }
    auto insert=[&](int a,int b,double d){
            v.push_back({(v[a].x+v[b].x)*.5,(v[a].y+v[b].y)*.5,d});
            assert(d==(v[a].d+v[b].d)*.5);
            return int(v.size())-1;};
    auto emit=[&](int a,int b,int c){faces.push_back({a,b,c});};
    Coast::ShoreGrid<W>(base.data(),int(base.size()),5.,cache.data(),
        [&](int i){return v[i].d;},insert,emit);
    if (version==5)
    {
        auto height=[&](int k){return -v.at(k).d*100.;};
        Coast::Rill river;
        river.Build(field,Coast::TraceCreek(field,5,true,height),height,true,true);
        Coast::OutletGrid grid{0.,0.,.6,.8,radius/128.};
        if (river.Count>=4)
        {
            const auto& tip=river.Path[river.Count-1];
            const auto& up=river.Path[river.Count-4];
            double len=std::hypot(tip.X-up.X,tip.Y-up.Y);
            grid={tip.X,tip.Y,(tip.X-up.X)/len,(tip.Y-up.Y)/len,radius/128.};
        }
        else
        {
            for (const auto& p:v) if (std::abs(p.d)<.2) {grid.X=p.x; grid.Y=p.y; break;}
        }
        std::map<std::pair<int,int>,int> added;
        auto mid=[&](int a,int b,int level){
            const auto x=v[a],y=v[b];
            const double d=.5*(x.d+y.d);
            if (!grid.Split((x.x+y.x)*.5,(x.y+y.y)*.5,d,level)) return -1;
            auto& index=added[std::minmax(a,b)];
            if (!index) index=insert(a,b,d);
            return index;
        };
        auto prior=std::move(faces);
        faces.clear();
        for (auto [a,b,c]:prior)
            if (grid.Near(v[a].x,v[a].y)) grid.Refine(a,b,c,mid,emit);
            else emit(a,b,c);
        assert(!added.empty() && added.size()<10000);
        // Compare linear interpolation of the WPO runup to its analytic
        // value at identical horizontal locations in the mixing zone.
        const Coast::Plume jet{grid.X,grid.Y,grid.U,grid.V,.23207};
        auto error=[&](const std::vector<Face>& list){
            std::vector<double> values;
            bool sampled[41][21]={};
            for (auto [i,j,k]:list)
            {
                const Point a=v[i],b=v[j],c=v[k];
                if (!grid.Near(a.x,a.y)) continue;
                for (int ix=0;ix<41;++ix)
                for (int iy=-10;iy<=10;++iy)
                {
                    if (sampled[ix][iy+10]) continue;
                    const double x=grid.X+grid.U*(ix*.25-2.)-grid.V*iy*.25;
                    const double y=grid.Y+grid.V*(ix*.25-2.)+grid.U*iy*.25;
                    const double z=(b.x-a.x)*(c.y-a.y)-(b.y-a.y)*(c.x-a.x);
                    const double u=((x-a.x)*(c.y-a.y)-(y-a.y)*(c.x-a.x))/z;
                    const double w=((b.x-a.x)*(y-a.y)-(b.y-a.y)*(x-a.x))/z;
                    if(u<0. || w<0. || u+w>1.) continue;
                    Point p{x,y,a.d*(1.-u-w)+b.d*u+c.d*w};
                    if (p.d<-.65 || p.d>1.25) continue;
                    sampled[ix][iy+10]=true;
                    for(int frame=0;frame<24;++frame)
                    {
                        auto wave=[&](Point q){
                            return jet.Crest(q.x,q.y,frame,Coast::Runup(q.x,q.y,frame,q.d,1.88),1.88);};
                        values.push_back(100.*std::abs(wave(a)*(1.-u-w)+wave(b)*u+wave(c)*w-wave(p)));
                    }
                }
            }
            assert(values.size()>100);
            std::sort(values.begin(),values.end());
            return values[(95*values.size()-1)/100];
        };
        double before=error(prior),after=error(faces);
        std::printf("outlet added=%zu runup_p95_cm=%.3f -> %.3f\n",added.size(),before,after);
        assert(after<before);
    }
    std::vector<std::uint64_t> edges;
    auto edge=[&](int a,int b){
        edges.push_back((std::uint64_t(std::min(a,b))<<32)|std::max(a,b));};
    double area=0.;
    for(auto [i,j,k]:faces)
    {
        const auto a=v[i], b=v[j], c=v[k];
        const double cross=(b.y-a.y)*(c.x-a.x)-(b.x-a.x)*(c.y-a.y);
        assert(cross>0.);
        area+=cross*.5;
        edge(i,j); edge(j,k); edge(k,i);
    }
    assert(area==4.*radius*radius);
    std::sort(edges.begin(),edges.end());
    int boundary=0;
    for(size_t i=0;i<edges.size();)
    {
        const auto e=edges[i];
        size_t end=i+1;
        while(end<edges.size() && edges[end]==e) ++end;
        if(end-i==1)
        {
            const auto a=v[e>>32], b=v[int(e)];
            assert((a.x==b.x && std::abs(a.x)==radius)||(a.y==b.y && std::abs(a.y)==radius));
            ++boundary;
        }
        else assert(end-i==2);
        i=end;
    }
    assert(boundary==1024);
    std::printf("seed=%u radius=%.0f vertices=%zu faces=%zu perimeter=%d\n",seed,radius,v.size(),faces.size(),boundary);
}
}
int main()
{
    Trial(1166,512.,84.);
    Trial(361,256.,150.);
    Trial(87569,1024.,10.);
    Trial(87651,512.,84.);
    Trial(109,512.,84.,3);
    Trial(31,512.,84.,3);
    Trial(1166,512.,84.,5);
    Trial(109,256.,84.,5);
    Trial(31,1024.,84.,5);
}
