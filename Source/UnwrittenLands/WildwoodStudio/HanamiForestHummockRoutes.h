#pragma once
#include "HanamiForestHummocks.h"
#include <array>
#include <vector>

namespace WildwoodStudio::HummockRoutes {
inline constexpr double Grid=4.,LocalRadius=5.,VisibleSpan=.10;
inline constexpr unsigned MaxRoutes=128;
struct Point{double X=0.,Y=0.;};
struct Site{double Span=0.,Cut=0.,Rise=0.,Canopy=0.;bool Safe=false;};
struct Route{std::array<Point,3> Points{};std::array<double,3> Spans{};double Length=0.,Score=0.;};
struct Survey{std::size_t GridSites=0,SafeSites=0,MeaningfulSites=0,RawRoutes=0,SafeRoutes=0;std::array<std::size_t,4> MeaningfulQuadrants{};std::vector<Route> Routes;};
inline bool Walkable(const AdaptiveQuery& q){return q.Valid&&!q.Wet&&!q.Channel&&q.DepthM<=.001&&q.DrainageM>=1.2&&q.NZ>0.&&std::hypot(q.NX,q.NY)/q.NZ<=.32&&q.Rock<.70;}
inline double Distance(Point a,Point b){return std::hypot(b.X-a.X,b.Y-a.Y);}
inline Site Observe(const AdaptiveMesh& base,const AdaptiveMesh& changed,Point p,bool fine){
    const auto a=base.Query(p.X,p.Y),b=changed.Query(p.X,p.Y);
    if(!Walkable(a)||!Walkable(b))return {};
    Site v;v.Safe=true;v.Canopy=std::min(a.Canopy,b.Canopy);
    // Whole source map scan uses a fixed coarse 1m screen. Exact finalists
    // repeat the predeclared 0.5m, 5m radius original local span measurement.
    const int radius=fine?10:5;const double pitch=fine?.5:1.;
    for(int y=-radius;y<=radius;++y)for(int x=-radius;x<=radius;++x){if(x*x+y*y>radius*radius)continue;
        const auto ct=base.Query(p.X+x*pitch,p.Y+y*pitch),tt=changed.Query(p.X+x*pitch,p.Y+y*pitch);
        if(!ct.Valid||!tt.Valid)continue;const double delta=tt.HeightM-ct.HeightM;
        v.Rise=std::max(v.Rise,delta);v.Cut=std::min(v.Cut,delta);
    }
    v.Span=v.Rise-v.Cut;return v;
}
inline bool Edge(const AdaptiveMesh& base,const AdaptiveMesh& changed,Point a,Point b){
    const double len=Distance(a,b);if(len<7.9||len>12.)return false;
    const double dx=(b.X-a.X)/len,dy=(b.Y-a.Y)/len;
    const int n=int(std::ceil(len));double old[2]={base.Query(a.X,a.Y).HeightM,changed.Query(a.X,a.Y).HeightM};
    for(int k=0;k<=n;++k){const Point p{a.X+dx*len*k/n,a.Y+dy*len*k/n};
        for(unsigned i=0;i<2;++i){const auto& m=i?changed:base;const auto q=m.Query(p.X,p.Y);
            if(!Walkable(q)||std::abs(q.HeightM-old[i])>.35)return false;old[i]=q.HeightM;
            for(double side:{-.65,.65})if(!Walkable(m.Query(p.X-dy*side,p.Y+dx*side)))return false;}
    }return true;
}
template<class Scope> Survey Find(const AdaptiveMesh& base,const AdaptiveMesh& changed,const Scope& scope){
    Survey out;if(base.HalfExtent()!=changed.HalfExtent()||base.Cells()!=changed.Cells()||base.Indices()!=changed.Indices())return out;
    const int n=int(std::floor(base.HalfExtent()/Grid))-2,width=2*n+1;
    std::vector<Site> sites(std::size_t(width)*std::size_t(width));
    const auto index=[&](int x,int y){return std::size_t(y+n)*std::size_t(width)+std::size_t(x+n);};
    const auto point=[](int x,int y){return Point{Grid*x,Grid*y};};
    for(int y=-n;y<=n;++y)for(int x=-n;x<=n;++x){++out.GridSites;auto q=Observe(base,changed,point(x,y),false);out.SafeSites+=q.Safe;
        if(q.Safe&&q.Span>=VisibleSpan){++out.MeaningfulSites;++out.MeaningfulQuadrants[unsigned(x>=0)+2u*unsigned(y>=0)];}sites[index(x,y)]=q;}
    // All dry grid triples, independent of the old scripted cherry route.
    // Each leg is one 8m axial or 11.31m diagonal, returned along same path.
    std::vector<Route> candidates;
    for(int y=-n+2;y<=n-2;++y)for(int x=-n+2;x<=n-2;++x)for(int dy=-2;dy<=2;dy+=2)for(int dx=-2;dx<=2;dx+=2){
        if(dx==0&&dy==0)continue;
        const int xx=x+dx,yy=y+dy,xxx=x-dx,yyy=y-dy;
        const auto&a=sites[index(xxx,yyy)],&b=sites[index(x,y)],&c=sites[index(xx,yy)];
        if(!a.Safe||!b.Safe||!c.Safe||unsigned(a.Span>=VisibleSpan)+unsigned(b.Span>=VisibleSpan)+unsigned(c.Span>=VisibleSpan)<2)continue;
        if(!scope(point(x,y))||!scope(point(xx,yy)))continue;
        ++out.RawRoutes;Route r;r.Points={point(xxx,yyy),point(x,y),point(xx,yy)};r.Spans={a.Span,b.Span,c.Span};r.Length=2.*(Distance(r.Points[0],r.Points[1])+Distance(r.Points[1],r.Points[2]));
        r.Score=a.Span+b.Span+c.Span+.05*(a.Canopy+b.Canopy+c.Canopy);candidates.push_back(r);
    }
    std::sort(candidates.begin(),candidates.end(),[](const Route&a,const Route&b){
        if(a.Score!=b.Score)return a.Score>b.Score;
        for(unsigned i=0;i<3;++i){if(a.Points[i].Y!=b.Points[i].Y)return a.Points[i].Y<b.Points[i].Y;if(a.Points[i].X!=b.Points[i].X)return a.Points[i].X<b.Points[i].X;}return false;});
    for(auto r:candidates){if(out.Routes.size()>=MaxRoutes)break;
        if(!Edge(base,changed,r.Points[0],r.Points[1])||!Edge(base,changed,r.Points[1],r.Points[2]))continue;
        unsigned visible=0;for(unsigned i=0;i<3;++i){r.Spans[i]=Observe(base,changed,r.Points[i],true).Span;visible+=unsigned(r.Spans[i]>=VisibleSpan);}
        if(visible<2)continue;++out.SafeRoutes;out.Routes.push_back(r);
    }
    return out;
}
}
