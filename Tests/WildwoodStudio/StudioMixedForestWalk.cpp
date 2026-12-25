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
    assert(M::Plan(site,clear,[](M::Point){return false;}).empty());
    std::printf("PASS mixed forest source-only bounded 200-300m dry graph plans %zu first %.3fm\n",routes.size(),routes.front().Length);
}
