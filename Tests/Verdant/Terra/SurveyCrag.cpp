#include "Verdant/Terra/ProvinceTalus.h"
#include "Verdant/Terra/ProvinceGrassRows.h"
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
    std::vector<Block> masses;
    const Stratum layer{p.X,p.Y,p.StageM,p.StageM-q.StageM};
    int aligned[2]{};
    const auto compare=[&](const Block& b){
        std::vector<Point> old,now;
        const auto collect=[](auto& points){
            return [&points](Point x,Point y,Point z,double){points.insert(points.end(),{x,y,z});};
        };
        if(Fracture(b,collect(old),true)) std::abort();
        const int level=Fracture(b,collect(now),true,&layer);
        if(old.size()!=420 || old.size()!=now.size()) std::abort();
        int changed=0;
        for(std::size_t i=0;i<old.size();++i)
        {
            const double delta=std::abs(old[i].Z-now[i].Z);
            if (old[i].X!=now[i].X || old[i].Y!=now[i].Y || !(delta<=.520001)) std::abort();
            if (delta>0.) ++changed;
        }
        if (!level) {if(changed) std::abort();return;}
        if ((level!=1 && level!=3) || !changed) std::abort();
        ++aligned[b.Side>0];
        for (int j=0;j<10;++j)
        {
            // Each pair of side triangles starts at the lower ring.
            const int k=42*j+6+6*level;
            const double thickness=old[k+5].Z-old[k].Z;
            if (!(std::abs(now[k+5].Z-now[k].Z-thickness)<1.e-8 &&
                  now[k].Z-now[k-6].Z>=.149999 && now[k+12].Z-now[k+6].Z>=.149999)) std::abort();
        }
    };
    int pieces=0;
    // Compare the two lowest wall spans at the same eligible parents.
    // This includes overlaps with other rocks and excludes buried area.
    double exposed[2]{};
    const auto above=[&](const Block& b,int pass){
        int face=0;
        Fracture(b,[&](Point A,Point B,Point C,double){
            const int local=face++%14;
            if(local<2 || local>5) return;
            const Point x{B.X-A.X,B.Y-A.Y,B.Z-A.Z},y{C.X-A.X,C.Y-A.Y,C.Z-A.Z};
            const double area=.5*std::hypot(x.Y*y.Z-y.Y*x.Z,x.Z*y.X-y.Z*x.X,x.X*y.Y-y.X*x.Y);
            constexpr int samples=10;
            const auto read=[&](double u0,double v0){
                const auto at=g.Sample(A.X+x.X*u0+y.X*v0,A.Y+x.Y*u0+y.Y*v0);
                if (!at) std::abort();
                if (A.Z+x.Z*u0+y.Z*v0>at->ElevationM+.01) exposed[pass]+=area/(samples*samples);
            };
            for(int i=0;i<samples;++i)
            for(int j=0;i+j<samples;++j){
                read((i+1./3.)/samples,(j+1./3.)/samples);
                if(i+j+1<samples) read((i+2./3.)/samples,(j+2./3.)/samples);
            }
        },pass!=0);
    };
    const auto add=[&](const Block& b,bool loose=false){
        masses.push_back(b);
        if (loose) ++pieces;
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
        const auto face=[&](Point a0,Point a1,Point a2,double tone){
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
                    if (!h || h->ElevationM<pt.Z+(loose ? .069 : .349)) std::abort();
                }
            }
            const auto binding=Verdant::Aesthetica::FallFacet::Bind(i/length,j/length,k/length,7.);
            if (!binding || std::abs(binding->Tx*i+binding->Ty*j+binding->Tz*k)>1.e-7) std::abort();
            ++m;
        };
        if (loose) Shard(b,face);
        else Fracture(b,face,true);
        if (edges.size()!=(loose ? 126u : 420u) || vertices.size()!=(loose ? 23u : 72u)) std::abort();
        for (const auto& e:edges)
            if (!edges.contains({e.first.second,e.first.first})) std::abort();
    };
    if (!Build(g,grid,[]{return true;},[](const Block&){return true;},add) ||
        !left || !right || m!=140*n || n>36) std::abort();
    const auto fail=[](const Block&){std::abort();};
    if (Build(g,grid,[]{return false;},[](const Block&){return true;},fail) ||
        !Build(g,grid,[]{return true;},[](const Block&){return false;},fail)) std::abort();
    const int parents=n;
    for (int i=0;i<parents;++i)
    {
        const auto parent=masses[i];
        compare(parent);
        above(parent,0);
        above(parent,1);
        Fragments(g,grid,parent,[](const Block&){return false;},fail);
        Fragments(g,grid,parent,[&](const Block& trial){
            for (const auto& old:masses)
                if (Touches(old,trial.Centre.X,trial.Centre.Y,Radius(trial)+.02)) return false;
            return true;
        },[&](const Block& trial){add(trial,true);});
    }
    std::printf("gross lower rock above ground (m2) %.3f -> %.3f\n",exposed[0],exposed[1]);
    if (!aligned[0] || !aligned[1]) std::abort();
    std::printf("paired beds %d %d\n",aligned[0],aligned[1]);
    if (pieces>3*parents || m!=140*parents+42*pieces) std::abort();
    std::printf("blocks %d fragments %d faces %d\n",parents,pieces,m);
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
void CheckRoots()
{
    using namespace P::Crag;
    GrassRows cache(7413);
    Block axis{{0.,0.,0.},1.,0.,1.,.25,1.,1u,1};
    if (!cache.Clear(axis) || cache.Add(0.,0.,-1.) || !cache.Add(0.,.75,.5)) std::abort();
    cache.Seal();
    if (cache.Clear(axis)) std::abort();
    axis.Centre.Y=-.00001;
    if (!cache.Clear(axis)) std::abort();
    if (!cache.Add(5.,0.,.1)) std::abort();
    axis.AxisX=.1;
    if (cache.Clear(axis)) std::abort();
    cache.Seal();
    if (cache.Clear(axis)) std::abort();
    Random draw{25512};
    std::vector<Point> discs;
    GrassRows field(7413);
    for(int i=0;i<7413;++i)
    {
        Point p{80.*draw.Next()-40.+(i%2 ? 0. : 400.),80.*draw.Next()-40.,.38+.22*draw.Next()};
        if(!field.Add(p.X,p.Y,p.Z)) std::abort();
        discs.push_back(p);
    }
    field.Seal();
    int clear=0;
    for(int i=0;i<512;++i)
    {
        const double angle=6.283*draw.Next();
        const Block b{{92.*draw.Next()-46.+(i%2 ? 0. : 400.),92.*draw.Next()-46.,0.},
            std::cos(angle),std::sin(angle),.1+draw.Next(),.1+.7*draw.Next(),1.,1u,1};
        const bool expected=std::none_of(discs.begin(),discs.end(),[&](Point p){return Touches(b,p.X,p.Y,p.Z);});
        if(field.Clear(b)!=expected) std::abort();
        if(expected) ++clear;
    }
    if(!clear || clear==512) std::abort();
    std::printf("grass test 7413 roots, %d of 512 clear\n",clear);
}
int main(){CheckRoots();for(unsigned seed:{232u,204u,17437u}) Test(seed);}
