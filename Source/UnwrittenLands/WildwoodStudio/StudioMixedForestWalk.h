#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <limits>
#include <functional>
#include <queue>
#include <vector>
#include <utility>
namespace WildwoodStudio::MixedWalk {
// Source-only terrain path. A native resident capsule sweep and movement owner
// must admit every segment. This is not a navmesh or an optical visibility claim.
struct Point {double X=0.,Y=0.;bool operator==(const Point&)const=default;};
inline double Distance(Point a,Point b){return std::hypot(a.X-b.X,a.Y-b.Y);}
struct Habitat {bool Dry=false;double Height=0.,Canopy=0.,Exposure=0.;};
struct Route {std::vector<Point> Points;double Length=0.;unsigned OakStations=0;bool Valid()const{return Points.size()>2&&Length>=200.&&Length<=300.&&OakStations>0;}};
constexpr int Grid=55;constexpr double Step=8.;
constexpr int Index(int x,int y){return y*Grid+x;}
inline Point Location(int i){return {(i%Grid-Grid/2)*Step,(i/Grid-Grid/2)*Step};}
inline bool Inside(int x,int y){return x>=0&&y>=0&&x<Grid&&y<Grid;}
template<class Sample,class Edge,class OakNear>
std::vector<Route> Plan(const Sample& sample,const Edge& edge,const OakNear& oakNear)
{
    std::array<Habitat,Grid*Grid> Habitats{};
    for(int i=0;i<Grid*Grid;++i)Habitats[i]=sample(Location(i));
    struct Pair {int A=0,B=0;double Score=0.;};std::vector<Pair> Pairs;
    for(int y=4;y<Grid-4;y+=4)for(int x=4;x<Grid-4;x+=4){
        int a=Index(x,y);const auto& h=Habitats[a];if(!h.Dry||h.Canopy<.38)continue;
        constexpr std::array<std::array<int,2>,8> Directions{{{27,0},{-27,0},{0,27},{0,-27},{19,19},{-19,19},{19,-19},{-19,-19}}};
        for(const auto& d:Directions){
            const int gx=x+d[0],gy=y+d[1];if(!Inside(gx,gy))continue;int b=Index(gx,gy);const auto& k=Habitats[b];
            if(!k.Dry)continue;Pairs.push_back({a,b,.8*h.Canopy+.6*k.Exposure+.6*std::abs(h.Canopy-k.Canopy)});
        }
    }
    std::sort(Pairs.begin(),Pairs.end(),[](const Pair&a,const Pair&b){return a.Score!=b.Score?a.Score>b.Score:a.A!=b.A?a.A<b.A:a.B<b.B;});
    std::vector<Route> Out;
    std::array<std::int8_t,Grid*Grid*9> KnownEdges{}; // one immutable source-edge test, shared across all candidates
    // A* deterministic bounded search. Candidate pair order and tie-breaking
    // independent of runtime camera and streaming order.
    for(std::size_t trial=0;trial<std::min<std::size_t>(24,Pairs.size())&&Out.size()<4;++trial){
        const auto [start,goal,score]=Pairs[trial];(void)score;
        std::array<double,Grid*Grid> cost;cost.fill(std::numeric_limits<double>::infinity());
        std::array<int,Grid*Grid> parent;parent.fill(-1);
        using Key=std::pair<double,int>;std::priority_queue<Key,std::vector<Key>,std::greater<Key>> Open;
        cost[start]=0.;Open.push({Distance(Location(start),Location(goal)),start});
        unsigned popped=0;
        while(!Open.empty()&&popped++<1200){
            const auto [rank,i]=Open.top();Open.pop();const auto pos=Location(i);
            if(rank>cost[i]+Distance(pos,Location(goal))+1.e-7)continue;
            if(i==goal)break;
            for(int dy=-1;dy<=1;++dy)for(int dx=-1;dx<=1;++dx){
                if(!dx&&!dy)continue;const int x=i%Grid+dx,y=i/Grid+dy;
                if(!Inside(x,y))continue;const int k=Index(x,y);if(!Habitats[k].Dry)continue;
                const Point next=Location(k);const double dist=Distance(pos,next);
                if(cost[i]+dist+Distance(next,Location(goal))>300.)continue;
                const int e=(dy+1)*3+(dx+1),reverse=8-e;
                auto& Known=KnownEdges[i*9+e];
                if(!Known){Known=edge(pos,next)?1:-1;KnownEdges[k*9+reverse]=Known;}
                if(Known<0)continue;
                const double c=cost[i]+dist;
                if(c+1.e-7<cost[k]){cost[k]=c;parent[k]=i;Open.push({c+Distance(next,Location(goal)),k});}
            }
        }
        if(!std::isfinite(cost[goal])||cost[goal]<200.||cost[goal]>300.)continue;
        Route R;R.Length=cost[goal];for(int i=goal;i>=0;i=parent[i]){R.Points.push_back(Location(i));if(i==start)break;}
        if(R.Points.back()!=Location(start))continue;std::reverse(R.Points.begin(),R.Points.end());
        // Only compress collinear certified edges to <=24m, never cut a corner.
        std::vector<Point> Compact;
        for(const auto& p:R.Points){
            if(Compact.size()>=2){const auto a=Compact[Compact.size()-2],b=Compact.back();
                const double cross=(b.X-a.X)*(p.Y-b.Y)-(b.Y-a.Y)*(p.X-b.X);
                if(std::abs(cross)<1.e-8&&Distance(a,p)<=24.&&Distance(a,p)>Distance(a,b)){Compact.back()=p;continue;}}
            Compact.push_back(p);
        }
        R.Points=std::move(Compact);for(const auto& p:R.Points)R.OakStations+=unsigned(oakNear(p));
        if(R.Valid())Out.push_back(std::move(R));
    }
    return Out;
}
}
