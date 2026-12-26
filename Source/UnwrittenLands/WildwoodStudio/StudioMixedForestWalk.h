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
struct Diagnostics {unsigned DryNodes=0,OakStarts=0,Components=0,LargestComponent=0,Attempts=0,NoPath=0,Found=0,EdgeTests=0,EdgeRejected=0;double LongestGeodesicM=0.;int GridStepM=0;};
struct NoCancel {constexpr bool operator()()const{return false;}};
template<int Grid,int Step,class Sample,class Edge,class OakNear,class Cancel=NoCancel>
std::vector<Route> PlanGrid(const Sample& sample,const Edge& edge,const OakNear& oakNear,Diagnostics& d,const Cancel& cancel={})
{
    const auto Index=[](int x,int y){return y*Grid+x;};
    const auto Location=[](int i){return Point{double((i%Grid-Grid/2)*Step),double((i/Grid-Grid/2)*Step)};};
    const auto Inside=[](int x,int y){return x>=0&&y>=0&&x<Grid&&y<Grid;};
    d.GridStepM=Step;
    std::vector<Habitat> Habitats(Grid*Grid);
    for(int i=0;i<Grid*Grid;++i){if(cancel())return {};Habitats[i]=sample(Location(i));d.DryNodes+=unsigned(Habitats[i].Dry);}
    // Every dry Oak anchor is considered, not merely a directional 216m endpoint.
    std::vector<int> Anchors;
    constexpr int Margin=Step==8?2:4;
    for(int y=Margin;y<Grid-Margin;++y)for(int x=Margin;x<Grid-Margin;++x){
        if(cancel())return {};const int a=Index(x,y);if(!Habitats[a].Dry||Habitats[a].Canopy<.38||!oakNear(Location(a)))continue;
        Anchors.push_back(a);
    }
    d.OakStarts=unsigned(Anchors.size());
    std::vector<std::int8_t> KnownEdges(Grid*Grid*9,0);
    // Evaluate a symmetric immutable edge exactly once. Component expansion
    // is restricted to reachable Oak-connected terrain rather than all land.
    const auto Adjacent=[&](int i,auto&& visit){
        for(int dy=-1;dy<=1;++dy)for(int dx=-1;dx<=1;++dx){
            if(!dx&&!dy)continue;
            const int x=i%Grid+dx,y=i/Grid+dy;if(!Inside(x,y))continue;
            const int k=Index(x,y);if(!Habitats[k].Dry)continue;
            const int e=(dy+1)*3+(dx+1);auto& Known=KnownEdges[i*9+e];
            if(!Known){++d.EdgeTests;Known=edge(Location(i),Location(k))?1:-1;d.EdgeRejected+=unsigned(Known<0);KnownEdges[k*9+8-e]=Known;}
            if(Known>0)visit(k);
        }
    };
    std::vector<int> Component(Grid*Grid,-1);
    std::vector<std::vector<int>> Groups;
    for(int start:Anchors){
        if(cancel())return {};if(Component[start]>=0)continue;
        const int id=int(Groups.size());Groups.push_back({start});auto& nodes=Groups.back();Component[start]=id;
        for(std::size_t cursor=0;cursor<nodes.size();++cursor){if(cancel())return {};Adjacent(nodes[cursor],[&](int next){if(Component[next]<0){Component[next]=id;nodes.push_back(next);}});}
        d.LargestComponent=std::max(d.LargestComponent,unsigned(nodes.size()));
    }
    d.Components=unsigned(Groups.size());
    struct Candidate {Route Path;double Score=0.;int Anchor=0;};
    std::vector<Candidate> Best;
    const auto Record=[&](const std::vector<int>& path,double length,int start){
        // No repeated nodes, no manufactured distance via backtracking.
        if(length<200.||length>300.||path.size()<3)return;
        Route r;r.Length=length;
        for(int i:path){const auto p=Location(i);
            if(r.Points.size()>=2){const auto a=r.Points[r.Points.size()-2],b=r.Points.back();
                const double cross=(b.X-a.X)*(p.Y-b.Y)-(b.Y-a.Y)*(p.X-b.X);
                if(std::abs(cross)<1.e-8&&Distance(a,p)<=24.&&Distance(a,p)>Distance(a,b)){r.Points.back()=p;continue;}}
            r.Points.push_back(p);
        }
        for(const auto& p:r.Points)r.OakStations+=unsigned(oakNear(p));
        if(!r.Valid())return;
        const auto& h=Habitats[start];const auto& k=Habitats[path.back()];
        const double score=.8*h.Canopy+.6*k.Exposure+.6*std::abs(h.Canopy-k.Canopy)+.002*Distance(r.Points.front(),r.Points.back());
        Best.push_back({std::move(r),score,start});
    };
    for(int start:Anchors){
        if(cancel())return {};
        ++d.Attempts;
        const auto& nodes=Groups[Component[start]];
        if(nodes.size()<std::size_t(std::ceil(200./(Step*std::sqrt(2.))))+1){++d.NoPath;continue;}
        std::vector<double> cost(Grid*Grid,std::numeric_limits<double>::infinity());
        std::vector<int> parent(Grid*Grid,-1);
        using Key=std::pair<double,int>;std::priority_queue<Key,std::vector<Key>,std::greater<Key>> open;
        cost[start]=0.;open.push({0.,start});
        int goal=-1;double score=-1.;
        while(!open.empty()){
            if(cancel())return {};
            const auto [rank,i]=open.top();open.pop();if(rank>cost[i]+1.e-7)continue;
            d.LongestGeodesicM=std::max(d.LongestGeodesicM,rank);
            if(rank>=205.&&rank<=290.){
                const auto& h=Habitats[i];const double q=.6*h.Exposure+.6*std::abs(Habitats[start].Canopy-h.Canopy)+.002*Distance(Location(start),Location(i));
                if(q>score){goal=i;score=q;}}
            Adjacent(i,[&](int k){const double c=rank+Distance(Location(i),Location(k));if(c+1.e-7<cost[k]){cost[k]=c;parent[k]=i;open.push({c,k});}});
        }
        if(goal>=0){
            std::vector<int> path;for(int i=goal;i>=0;i=parent[i])path.push_back(i);
            std::reverse(path.begin(),path.end());Record(path,cost[goal],start);continue;
        }
        // A compact, winding component can contain a substantial real walk
        // without a 200m shortest-path diameter. Search a deterministic
        // simple DFS tree (not a repeated loop), bounded to one visit/node.
        std::vector<std::uint8_t> visited(Grid*Grid,0);
        struct Frame{int Node=0;double Length=0.;std::vector<int> Next;std::size_t Cursor=0;};
        const auto MakeFrame=[&](int i,double length){Frame frame;frame.Node=i;frame.Length=length;
            Adjacent(i,[&](int k){if(!visited[k])frame.Next.push_back(k);});
            std::sort(frame.Next.begin(),frame.Next.end(),[&](int a,int b){const double x=Distance(Location(start),Location(a)),y=Distance(Location(start),Location(b));return x!=y?x>y:a<b;});return frame;};
        visited[start]=1;std::vector<Frame> stack;stack.push_back(MakeFrame(start,0.));
        bool found=false;
        while(!stack.empty()){
            if(cancel())return {};
            auto& top=stack.back();
            if(top.Length>=205.){
                std::vector<int> path;for(const auto& f:stack)path.push_back(f.Node);
                Record(path,top.Length,start);found=true;break;
            }
            if(top.Cursor==top.Next.size()){stack.pop_back();continue;}
            const int k=top.Next[top.Cursor++];if(visited[k])continue;
            const double length=top.Length+Distance(Location(top.Node),Location(k));visited[k]=1;stack.push_back(MakeFrame(k,length));
        }
        if(!found)++d.NoPath;
    }
    std::sort(Best.begin(),Best.end(),[](const Candidate& a,const Candidate& b){return a.Score!=b.Score?a.Score>b.Score:a.Anchor<b.Anchor;});
    std::vector<Route> Out;for(auto& c:Best){if(Out.size()==4)break;Out.push_back(std::move(c.Path));}
    d.Found=unsigned(Out.size());return Out;
}
template<class Sample,class Edge,class OakNear,class Cancel=NoCancel>
std::vector<Route> Plan(const Sample& sample,const Edge& edge,const OakNear& oakNear,Diagnostics* coarse=nullptr,Diagnostics* fine=nullptr,const Cancel& cancel={})
{
    Diagnostics a,b;auto out=PlanGrid<55,8>(sample,edge,oakNear,a,cancel);
    // Dense forest can have certified narrow corridors between 8m nodes.
    // Try the same actual terrain/obstacle predicate at 4m; never shrink the
    // capsule or wet/slope constraints, nor the 200â€“300m travel requirement.
    if(out.empty()&&!cancel())out=PlanGrid<109,4>(sample,edge,oakNear,b,cancel);
    if(coarse)*coarse=a;if(fine)*fine=b;return out;
}
}
