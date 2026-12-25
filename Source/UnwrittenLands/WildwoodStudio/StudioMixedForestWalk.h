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
struct Diagnostics {unsigned DryNodes=0,OakStarts=0,Pairs=0,Attempts=0,NoPath=0,Found=0,EdgeTests=0,EdgeRejected=0;int GridStepM=0;};
template<int Grid,int Step,class Sample,class Edge,class OakNear>
std::vector<Route> PlanGrid(const Sample& sample,const Edge& edge,const OakNear& oakNear,Diagnostics& d)
{
    const auto Index=[](int x,int y){return y*Grid+x;};
    const auto Location=[](int i){return Point{double((i%Grid-Grid/2)*Step),double((i/Grid-Grid/2)*Step)};};
    const auto Inside=[](int x,int y){return x>=0&&y>=0&&x<Grid&&y<Grid;};
    d.GridStepM=Step;
    std::vector<Habitat> Habitats(Grid*Grid);
    for(int i=0;i<Grid*Grid;++i){Habitats[i]=sample(Location(i));d.DryNodes+=unsigned(Habitats[i].Dry);}
    struct Pair {int A=0,B=0;double Score=0.;};std::vector<Pair> Pairs;
    // Ground and forest constraints are unchanged. Anchor each actual plan
    // at a dry point within the real independently selected Oak cohort, not
    // arbitrary highest-scoring canopy endpoints with an Oak checked too late.
    constexpr int Stride=2, Margin=Step==8?2:4;
    for(int y=Margin;y<Grid-Margin;y+=Stride)for(int x=Margin;x<Grid-Margin;x+=Stride){
        int a=Index(x,y);const auto& h=Habitats[a];if(!h.Dry||h.Canopy<.38||!oakNear(Location(a)))continue;
        ++d.OakStarts;
        constexpr int Axis=216/Step,Diag=152/Step;
        constexpr std::array<std::array<int,2>,8> Directions{{{Axis,0},{-Axis,0},{0,Axis},{0,-Axis},{Diag,Diag},{-Diag,Diag},{Diag,-Diag},{-Diag,-Diag}}};
        for(const auto& v:Directions){
            const int gx=x+v[0],gy=y+v[1];if(!Inside(gx,gy))continue;int b=Index(gx,gy);const auto& k=Habitats[b];
            if(!k.Dry)continue;Pairs.push_back({a,b,.8*h.Canopy+.6*k.Exposure+.6*std::abs(h.Canopy-k.Canopy)});
        }
    }
    d.Pairs=unsigned(Pairs.size());
    std::sort(Pairs.begin(),Pairs.end(),[](const Pair&a,const Pair&b){return a.Score!=b.Score?a.Score>b.Score:a.A!=b.A?a.A<b.A:a.B<b.B;});
    std::vector<Route> Out;
    std::vector<std::int8_t> KnownEdges(Grid*Grid*9,0); // one immutable source-edge test, shared across all candidates
    // A* deterministic bounded search. Candidate pair order and tie-breaking
    // independent of runtime camera and streaming order.
    std::vector<unsigned> StartTrials(Grid*Grid,0);
    for(std::size_t trial=0;trial<Pairs.size()&&d.Attempts<96&&Out.size()<4;++trial){
        const auto [start,goal,score]=Pairs[trial];(void)score;
        if(StartTrials[start]>=3)continue;++StartTrials[start];++d.Attempts;
        std::vector<double> cost(Grid*Grid,std::numeric_limits<double>::infinity());
        std::vector<int> parent(Grid*Grid,-1);
        using Key=std::pair<double,int>;std::priority_queue<Key,std::vector<Key>,std::greater<Key>> Open;
        cost[start]=0.;Open.push({Distance(Location(start),Location(goal)),start});
        unsigned popped=0;
        while(!Open.empty()&&popped++<(Step==8?1200u:4000u)){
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
                if(!Known){++d.EdgeTests;Known=edge(pos,next)?1:-1;d.EdgeRejected+=unsigned(Known<0);KnownEdges[k*9+reverse]=Known;}
                if(Known<0)continue;
                const double c=cost[i]+dist;
                if(c+1.e-7<cost[k]){cost[k]=c;parent[k]=i;Open.push({c+Distance(next,Location(goal)),k});}
            }
        }
        if(!std::isfinite(cost[goal])||cost[goal]<200.||cost[goal]>300.){++d.NoPath;continue;}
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
        if(R.Valid()){++d.Found;Out.push_back(std::move(R));}
    }
    return Out;
}
template<class Sample,class Edge,class OakNear>
std::vector<Route> Plan(const Sample& sample,const Edge& edge,const OakNear& oakNear,Diagnostics* coarse=nullptr,Diagnostics* fine=nullptr)
{
    Diagnostics a,b;auto out=PlanGrid<55,8>(sample,edge,oakNear,a);
    // Dense forest can have certified narrow corridors between 8m nodes.
    // Try the same actual terrain/obstacle predicate at 4m; never shrink the
    // capsule or wet/slope constraints, nor the 200â€“300m travel requirement.
    if(out.empty())out=PlanGrid<109,4>(sample,edge,oakNear,b);
    if(coarse)*coarse=a;if(fine)*fine=b;return out;
}
}
