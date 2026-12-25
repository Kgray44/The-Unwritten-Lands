#include "../../Source/UnwrittenLands/WildwoodStudio/StudioMixedForestWalk.h"
#include <cassert>
#include <cstdio>
namespace M=WildwoodStudio::MixedWalk;
int main(){
    const auto site=[](M::Point p){return M::Habitat{std::abs(p.X)>4.||std::abs(p.Y)<35.,1.,p.X<0?.7:.4,p.X<0?.3:.7};};
    const auto clear=[&](M::Point a,M::Point b){for(int i=0;i<=16;++i){const double t=i/16.;if(!site({a.X+(b.X-a.X)*t,a.Y+(b.Y-a.Y)*t}).Dry)return false;}return true;};
    const auto oak=[](M::Point p){return p.X<0;};
    const auto routes=M::Plan(site,clear,oak);assert(!routes.empty());
    for(const auto& r:routes){assert(r.Valid()&&r.Length>=200.&&r.Length<=300.);double d=0.;for(std::size_t i=1;i<r.Points.size();++i){assert(clear(r.Points[i-1],r.Points[i]));d+=M::Distance(r.Points[i-1],r.Points[i]);}assert(std::abs(d-r.Length)<.001);}
    const auto repeat=M::Plan(site,clear,oak);assert(routes.front().Points==repeat.front().Points);
    M::Diagnostics co,fi;
    assert(M::Plan(site,clear,[](M::Point){return false;},&co,&fi).empty());assert(co.OakStarts==0&&fi.OakStarts==0&&co.EdgeTests==0&&fi.EdgeTests==0);
    // Sparse actual oak habitat cannot be starved by generic scenic pairs.
    const auto rare=[](M::Point p){return std::hypot(p.X+160.,p.Y-16.)<=15.;};
    auto anchored=M::Plan(site,clear,rare);assert(!anchored.empty()&&rare(anchored.front().Points.front()));
    const auto subGrid=[&](M::Point a,M::Point b){return M::Distance(a,b)<=6.&&clear(a,b);};
    M::Diagnostics oldGrid,newGrid;auto fine=M::Plan(site,subGrid,rare,&oldGrid,&newGrid);
    assert(!fine.empty()&&oldGrid.Found==0&&newGrid.GridStepM==4&&newGrid.Found>0&&fine.front().Valid());
    // Connected winding track with no admissible 216m directional endpoint.
    // Four 64m straight aisles plus genuine turns, no repeated nodes.
    const auto serpent=[](M::Point p){
        const bool aisle=p.X>=-32.&&p.X<=32.&&(p.Y==-24.||p.Y==-8.||p.Y==8.||p.Y==24.);
        const bool bend=(p.X==32.&&((p.Y>=-24.&&p.Y<=-8.)||(p.Y>=8.&&p.Y<=24.)))||(p.X==-32.&&p.Y>=-8.&&p.Y<=8.);
        return M::Habitat{aisle||bend,1.,.6,.4};};
    const auto serpentEdge=[&](M::Point a,M::Point b){return (a.X==b.X||a.Y==b.Y)&&serpent(a).Dry&&serpent(b).Dry;};
    const auto serpentOak=[](M::Point p){return p.X==-32.&&p.Y==-24.;};
    M::Diagnostics winding,unused;
    const auto windingRoute=M::Plan(serpent,serpentEdge,serpentOak,&winding,&unused);
    assert(!windingRoute.empty()&&winding.Components==1&&winding.LargestComponent>25&&winding.LongestGeodesicM>=200.);
    auto unique=windingRoute.front().Points;std::sort(unique.begin(),unique.end(),[](auto a,auto b){return a.X==b.X?a.Y<b.Y:a.X<b.X;});assert(std::adjacent_find(unique.begin(),unique.end())==unique.end());
    // Independently disconnected Oak islands cannot invent a route.
    const auto small=[](M::Point p){return M::Habitat{std::hypot(p.X+32.,p.Y)<=8.||std::hypot(p.X-32.,p.Y)<=8.,1.,.6,.4};};
    const auto smallEdge=[&](M::Point a,M::Point b){return small(a).Dry&&small(b).Dry;};
    M::Diagnostics disconnected,disconnectedFine;
    assert(M::Plan(small,smallEdge,[](M::Point){return true;},&disconnected,&disconnectedFine).empty());
    assert(disconnected.Components==2&&disconnectedFine.Components==2&&disconnected.LargestComponent<20);
    std::printf("PASS mixed forest source-only bounded 200-300m dry graph plans %zu first %.3fm\n",routes.size(),routes.front().Length);
}
