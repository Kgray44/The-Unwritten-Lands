#include "../../Source/UnwrittenLands/WildwoodStudio/StudioAttendedAsyncStream.h"
#include <cassert>
#include <set>
#include <utility>
#include <vector>
using namespace WildwoodStudio::AttendedAsyncStream;
int main(){
 static_assert(CanopyJobLimit(true)==2&&CanopyJobLimit(false)==1&&NearJobs==2);
 static_assert(!ColdHandoff(false,true,0,0,0,0)&&!ColdHandoff(true,false,0,0,0,0));
 static_assert(!ColdHandoff(true,true,1,0,0,0)&&!ColdHandoff(true,true,0,1,0,0));
 static_assert(!ColdHandoff(true,true,0,0,1,0)&&!ColdHandoff(true,true,0,0,0,1));
 static_assert(ColdHandoff(true,true,0,0,0,0));
 // Real sampled arrival tile (0,-7), signed world excludes outside cells.
 const Key here{0,-7};constexpr int bound=16;
 using Coord=std::pair<int,int>;
 std::set<Coord> near,canopy;
 auto fill=[&](auto& rows,int radius){for(int y=-radius;y<=radius;++y)for(int x=-radius;x<=radius;++x){
  Key k{here.X+x,here.Y+y};if(InWorld(k,bound))rows.emplace(k.X,k.Y);}};
 fill(near,1);fill(canopy,1);assert(near.size()==9&&canopy.size()==9);
 struct Job{Key k;int ready;};
 std::vector<Job> pending;std::set<Coord> ready;int issued=0,peak=0,consumed=0;
 for(int tick=0;tick<10000&&canopy.size()<696;++tick){
  for(auto i=pending.begin();i!=pending.end();){if(i->ready<=tick){assert(ready.emplace(i->k.X,i->k.Y).second);i=pending.erase(i);}else ++i;}
  const auto eligible=[&](Key k){return !canopy.contains({k.X,k.Y})&&!ready.contains({k.X,k.Y})&&std::none_of(pending.begin(),pending.end(),[&](const Job& j){return j.k==k;});};
  while(pending.size()<static_cast<std::size_t>(CanopyJobLimit(true))&&pending.size()+ready.size()<CanopyCache){
   const auto k=Next(here,here,CanopyFull,bound,eligible);if(!k)break;
   pending.push_back({*k,tick+1+(issued%7)});++issued;
  }
  peak=std::max(peak,static_cast<int>(pending.size()));
  if(const auto k=Pick(here,CanopyFull,bound,[&](Key a){return ready.contains({a.X,a.Y});})){
   assert(canopy.emplace(k->X,k->Y).second);ready.erase({k->X,k->Y});++consumed;
  }
 }
 fill(near,NearFull);assert(near.size()==81&&canopy.size()==696&&peak==2&&issued==687&&consumed==687);
 assert(pending.empty()&&ready.empty()&&ColdHandoff(true,true,0,0,0,0));
}
