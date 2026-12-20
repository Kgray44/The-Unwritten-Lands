#include "Verdant/Terra/ProvinceCrag.h"
#include <cstdio>
#include <cstdlib>
#include <map>
#include <set>
#include <tuple>
#include "Verdant/Aesthetica/FallFacet.h"

namespace P=Terra::Province;
void Test(unsigned seed)
{
    std::atomic_bool cancelled=false;
    const auto map=Verdant::Province::Make(seed);
    const auto g=P::Ground::SurveySpur(seed,map,cancelled);
    P::Survey::Grid grid;
    grid.Select(g,map);
    if (!grid.Fall) std::abort();
    const auto& a=*grid.Fall;
    const auto c=g.Course(a.Reach);
    const auto& p=c[a.Drop.Upper];
    const auto& q=c[a.Drop.Lower];
    const double d=std::hypot(q.X-p.X,q.Y-p.Y),u=(q.X-p.X)/d,v=(q.Y-p.Y)/d;
    std::printf("seed %u lip %.2f %.2f %.2f toe %.2f %.2f %.2f run %.2f widths %.2f %.2f hand %d look %.2f %.2f\n",
         seed,p.X,p.Y,p.StageM,q.X,q.Y,q.StageM,d,p.HalfWidthM,q.HalfWidthM,a.Hand,a.Look.X,a.Look.Y);
    using namespace Terra::Province::Crag;
    using Vertex=std::tuple<double,double,double>;
    std::set<unsigned> keys;
    int n=0,m=0,left=0,right=0;
    P::Survey::Rows window;
    std::vector<int> full(2049*2049,-1);
    int nodes=0;
    const auto node=[&](int x,int y){
        int& r=window.At(x,y);
        int& s=full[(y+1024)*2049+x+1024];
        if (r!=s) std::abort();
        if (s<0) s=r=nodes++;
    };
    if (!grid.Build([&](int x,int y,int X,int Y,int i,int j){
        node(x,y);node(X,Y);node(i,j);return true;
    },[]{return true;})) std::abort();
    std::printf("nodes %d\n",nodes);
    window.Free();
    const auto add=[&](const Block& b){
        std::printf("crag %d %.2f %.2f %.2f\n",b.Side,b.Centre.X,b.Centre.Y,b.Height);
        ++n;
        if (!keys.insert(b.Key).second || std::abs(b.Side)!=1) std::abort();
        ++(b.Side>0 ? left : right);
        for (int i=0;i<=a.Intervals;++i)
            if (Touches(b,a.At(i).X,a.At(i).Y,1.6)) std::abort();
        std::map<std::pair<Vertex,Vertex>,int> edges;
        std::set<Vertex> vertices;
        const auto edge=[&](Point x,Point y){
            const Vertex s{x.X,x.Y,x.Z},t{y.X,y.Y,y.Z};
            vertices.insert(s);
            if(s==t || ++edges[{s,t}]!=1) std::abort();
        };
        Fracture(b,[&](Point a0,Point a1,Point a2,double tone){
            for(auto t:{a0,a1,a2})
                if(!Touches(b,t.X,t.Y,.00001) || !std::isfinite(t.Z) || !(tone>0.)) std::abort();
            edge(a0,a1);edge(a1,a2);edge(a2,a0);
            const Point x{a1.X-a0.X,a1.Y-a0.Y,a1.Z-a0.Z},y{a2.X-a0.X,a2.Y-a0.Y,a2.Z-a0.Z};
            const double i=x.Y*y.Z-y.Y*x.Z,j=x.Z*y.X-y.Z*x.X,k=x.X*y.Y-y.X*x.Y;
            const double length=std::hypot(i,j,k);
            if (!(length>.00001)) std::abort();
            if (a0.Z==b.Centre.Z && a1.Z==a0.Z && a2.Z==a0.Z)
            {
                if (k>=0.) std::abort();
                for (auto pt:{a0,a1,a2})
                {
                    const auto h=g.Sample(pt.X,pt.Y);
                    if (!h || h->ElevationM<pt.Z+.349) std::abort();
                }
            }
            const auto binding=Verdant::Aesthetica::FallFacet::Bind(i/length,j/length,k/length,7.);
            if (!binding || std::abs(binding->Tx*i+binding->Ty*j+binding->Tz*k)>1.e-7) std::abort();
            ++m;
        });
        if (edges.size()!=420 || vertices.size()!=72) std::abort();
        for (const auto& e:edges)
            if (!edges.contains({e.first.second,e.first.first})) std::abort();
    };
    if (!Build(g,grid,[]{return true;},[](const Block&){return true;},add) ||
        !left || !right || m!=140*n || n>36) std::abort();
    const auto fail=[](const Block&){std::abort();};
    if (Build(g,grid,[]{return false;},[](const Block&){return true;},fail) ||
        !Build(g,grid,[]{return true;},[](const Block&){return false;},fail)) std::abort();
    std::printf("blocks %d faces %d\n",n,m);
    for (int i=-4;i<=18;++i)
    {
        std::printf("%3d ",i);
        for (int j=-22;j<=22;j+=2)
        {
            const auto s=g.Sample(p.X+u*i-v*j,p.Y+v*i+u*j);
            if(!s) std::abort();
            if(s->BankM<0.) std::printf("  ~");
            else std::printf("%3.0f",s->ElevationM-q.StageM);
        }
        std::puts("");
    }
}
int main(){for(unsigned seed:{232u,204u,17437u}) Test(seed);}
