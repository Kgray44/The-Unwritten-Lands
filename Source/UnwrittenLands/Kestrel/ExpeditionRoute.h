#pragma once
#include "LaunchSurvey.h"
#include <limits>
#include <queue>
#include <vector>
namespace Kestrel {
inline double ExpeditionLaunchRank(const LaunchCandidate& r,Vec origin,Vec wind){
    if(!r.Valid||!origin.Finite()||!wind.Finite(100.))return -1.e9;
    const double distance=std::hypot(r.Start.x-origin.x,r.Start.y-origin.y),headwind=-r.Heading.Dot(wind);
    // A reachable downhill route is not enough: 240's nearest route had
    // tailwind at sprint speed and never developed usable lift. Select a
    // substantially downhill launch with actual headwind margin.
    if(distance>200.||headwind<1.5||r.Drop10<3.||r.Drop25<10.)return -1.e9;
    return 2.*r.Drop10+r.Drop25+6.*headwind-.12*distance;
}
struct ExpeditionRoute {bool Valid=false;std::vector<Vec> Points;double DistanceM=0.;int Expanded=0;};
// Terrain-screened path, NOT a native collision or walking claim. Native
// movement must traverse it without rescue before it becomes an expedition.
template<class Sample> ExpeditionRoute FindExpeditionRoute(Vec start,Vec goal,const Sample& at){
    ExpeditionRoute result;
    const auto xy=[](Vec a,Vec b){return std::hypot(a.x-b.x,a.y-b.y);};
    if(!start.Finite()||!goal.Finite()||xy(start,goal)>200.)return result;
    const auto good=[](LaunchGround g){return g.Valid&&g.Dry&&g.Walkable&&std::isfinite(g.Height)&&std::abs(g.Height)<10000.;};
    const auto a=at(start),b=at(goal);if(!good(a)||!good(b))return result;start.z=a.Height;goal.z=b.Height;
    const auto edge=[&](Vec u,Vec v){
        const double d=xy(u,v);const int n=std::max(1,int(std::ceil(d)));
        double last=u.z;const Vec side=d>.001?Vec{-(v.y-u.y)/d,(v.x-u.x)/d,0.}:Vec{};
        for(int i=1;i<=n;++i){const auto p=u+(v-u)*(double(i)/n);const auto g=at(p);
            if(!good(g)||std::abs(g.Height-last)>.70*std::max(.2,d/n))return false;
            const auto l=at(p+side*.4),r=at(p-side*.4);if(!good(l)||!good(r)||std::abs(l.Height-g.Height)>.4||std::abs(r.Height-g.Height)>.4)return false;last=g.Height;
        }return true;
    };
    constexpr int width=105,mid=width/2,cells=width*width,cap=3600;constexpr double step=4.;
    struct Node{double cost=std::numeric_limits<double>::infinity();int parent=-1;bool known=false,closed=false;LaunchGround ground{};};
    struct Entry{double rank=0.;int index=0;bool operator<(const Entry& o)const{return rank>o.rank||(rank==o.rank&&index>o.index);}};
    std::vector<Node> nodes(cells);std::priority_queue<Entry> open;
    const int first=mid*width+mid;nodes[first].cost=0.;nodes[first].known=true;nodes[first].ground=a;open.push({xy(start,goal),first});
    const auto point=[&](int i){const auto& n=nodes[i];return Vec{start.x+(i%width-mid)*step,start.y+(i/width-mid)*step,n.ground.Height};};
    int end=-1;
    while(!open.empty()&&result.Expanded<cap){const int id=open.top().index;open.pop();auto& node=nodes[id];if(node.closed)continue;node.closed=true;++result.Expanded;const auto here=point(id);
        if(xy(here,goal)<=step*1.45&&edge(here,goal)){end=id;break;}
        for(int dy=-1;dy<=1;++dy)for(int dx=-1;dx<=1;++dx){if(!dx&&!dy)continue;const int x=id%width+dx,y=id/width+dy;if(x<0||y<0||x>=width||y>=width)continue;const int j=y*width+x;auto& next=nodes[j];if(next.closed)continue;
            if(!next.known){next.ground=at(point(j));next.known=true;}if(!good(next.ground))continue;const auto p=point(j);const double d=xy(here,p);
            const double cost=node.cost+d+.35*std::abs(p.z-here.z);if(cost>=next.cost||!edge(here,p))continue;next.cost=cost;next.parent=id;open.push({cost+xy(p,goal),j});
        }
    }
    if(end<0)return result;
    for(int i=end;i>=0;i=nodes[i].parent)result.Points.push_back(point(i));std::reverse(result.Points.begin(),result.Points.end());
    if(xy(result.Points.back(),goal)>.001)result.Points.push_back(goal);
    for(std::size_t i=1;i<result.Points.size();++i)result.DistanceM+=xy(result.Points[i-1],result.Points[i]);
    result.Valid=true;return result;
}
}
