#include "../../Source/UnwrittenLands/WildwoodStudio/HanamiInitialDecorativePatch.h"
#include <cassert>
using namespace WildwoodStudio::HanamiThe8Ground;
int main(){
 // Synthetic pure contract fixture only; never a real asset or native approval.
 SourceAdmission held{};using namespace Verdant::Zephyr::HanamiGround;Crown c{42,2.,2.,true};
 auto habitat=[](double,double){return Habitat{true,false,false,true,0.,.10,.45,.55,.1,.8,.8};};
 InitialCarpetInput p{7,100,{}};for(unsigned i=0;i<29;++i)p.ActualComponentPoints.push_back({3.+.015*double(i%6),3.+.015*double(i/6),1.,true,true});
 assert(PrepareInitialCarpets(held,c,0,0,true,{}, {p},habitat).Patches.empty());
 SourceAdmission proof{1,{0,0,0,99,0},{0,0,77},{0,0,29},true,true,true};
 auto valid=PrepareInitialCarpets(proof,c,0,0,true,{}, {p},habitat);assert(valid.Patches.size()==1&&valid.ReservedIds.size()==29&&valid.Patches[0].Claim.ExistingTokens==valid.ReservedIds);
 assert(std::find(valid.ReservedIds.begin(),valid.ReservedIds.end(),InitialReserveId(c.Tree,100))!=valid.ReservedIds.end());
 assert(PrepareInitialCarpets(proof,c,0,0,false,{}, {p},habitat).Patches.empty());
 assert(PrepareInitialCarpets(proof,c,0,0,true,{InitialReserveId(c.Tree,100)}, {p},habitat).Patches.empty());
 auto q=p;q.Patch=8;q.FirstReserveOrdinal=200;assert(PrepareInitialCarpets(proof,c,0,0,true,{}, {p,q},habitat).Patches.empty());
 q=p;q.ActualComponentPoints[0].ActualTerrainSupport=false;assert(PrepareInitialCarpets(proof,c,0,0,true,{}, {q},habitat).Patches.empty());
 std::vector<CloverSite> cl={{4.,4.,1.,0.,true,true},{4.08,4.,1.,0.,true,true}};assert(PrepareCloverEdge(held,3,cl,habitat).empty());assert(PrepareCloverEdge(proof,3,cl,habitat).size()==2);cl[1].X=4.02;assert(PrepareCloverEdge(proof,3,cl,habitat).empty());
}
