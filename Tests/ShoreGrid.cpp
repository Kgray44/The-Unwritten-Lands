// Check the shipping adaptive topology, including transitions on alternate seeds.
#include "../Source/UnwrittenLands/ShoreGrid.h"
#include "../Source/UnwrittenLands/CoastSwell.h"
#include "../Source/UnwrittenLands/CoastLandform.h"
#include <cassert>
#include <cstdio>
#include <vector>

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
    Coast::ShoreGrid<W>(base.data(),int(base.size()),5.,cache.data(),
        [&](int i){return v[i].d;},
        [&](int a,int b,double d){
            v.push_back({(v[a].x+v[b].x)*.5,(v[a].y+v[b].y)*.5,d});
            assert(d==(v[a].d+v[b].d)*.5);
            return int(v.size())-1;},
        [&](int a,int b,int c){faces.push_back({a,b,c});});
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
}
