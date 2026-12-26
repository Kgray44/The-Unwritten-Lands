#include "../../Source/UnwrittenLands/WildwoodStudio/HanamiOuterCanopyStock.h"
#include <cassert>
#include <cstdio>
namespace G=WildwoodStudio::HanamiOuterCanopyStock;
int main(){
 const G::Key Focus{0,-6};std::vector<G::Candidate> All;
 for(int Y=-16;Y<16;++Y)for(int X=-16;X<16;++X){G::Key K{X,Y};if(!G::Outer(K,Focus))continue;
  const auto Id=std::uint64_t((Y+16)*32+X+17);All.push_back({K,Id,{1,4,2,24000,48000},.62,true,true,true});
 }
 const G::Cost Residual{48,220,144,900000,1800000};const auto A=G::Choose(Focus,All,Residual,{});assert(A.Valid&&A.Used.Tiles>20&&A.Used.Tiles<=48&&A.Used.Instances<=220&&A.Used.Mature<=144&&A.Used.FallbackTriangles<=900000);
 std::set<G::Key> Set(A.Keys.begin(),A.Keys.end());assert(Set.size()==A.Keys.size());for(auto K:Set)assert(G::Outer(K,Focus));
 std::reverse(All.begin(),All.end());const auto B=G::Choose(Focus,All,Residual,{});assert(B.Valid&&A.Keys==B.Keys);
 const G::Key K=*Set.begin();const auto Id=std::uint64_t((K.Y+16)*32+K.X+17);
 assert(G::Transition(K,Focus,false,0,Id,Set)==G::Change::BuildOuter);
 assert(G::Transition(K,Focus,true,Id,Id,Set)==G::Change::RetainOuter);
 assert(G::Transition(K,K,true,Id,Id,Set)==G::Change::RetainPrimary);
 assert(G::Transition(K,K,true,Id,Id+1,Set)==G::Change::Reject);
 assert(G::Transition(K,Focus,true,Id,Id,{})==G::Change::Retire);
 assert(!G::Choose(Focus,All,{48,220,144,0,1800000},{}).Valid);
 All.push_back(All.front());assert(!G::Choose(Focus,All,Residual,{}).Valid);All.pop_back();
 for(auto& R:All)R.MeasuredFallback=false;assert(G::Choose(Focus,All,Residual,{}).Keys.empty());
 std::printf("OUTER_CANOPY_SHARED_RESIDENCY_CONTRACT tiles=%u instances=%u mature=%u fallback_source=%llu no_native=1 optical=0\n",A.Used.Tiles,A.Used.Instances,A.Used.Mature,(unsigned long long)A.Used.FallbackTriangles);
}
