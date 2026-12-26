#include "HanamiTravelGrassStock.h"
#include <cassert>
#include <iostream>
namespace T=WildwoodStudio::HanamiTravelGrassStock;
int main(){
 using namespace T;
 std::vector<ReadyPlan> Rows;
 // Both geographically distinct real survey neighborhoods modeled as
 // signed fixture tiles, with exact synthetic readiness and habitat flags.
 for(int y=-12;y<=16;++y)for(int x=-12;x<=12;++x){
  Rows.push_back({{x,y,Role::Broad},1,1,{192,512000,10000,2},1.,true,true,true,true});
  Rows.push_back({{x,y,Role::Horizon},1,1,{80,0,25000,0},1.,true,true,true,true});
 }
 auto South=Select(Rows,6.059606,-84.926886,{});auto North=Select(Rows,27.268229,100.049948,{});
 assert(South.Valid&&North.Valid&&!South.Desired.empty()&&!North.Desired.empty());
 Ledger S,N;for(const auto& p:South.Desired){assert(Spend(S,p.second));assert(Range(p.first,6.059606,-84.926886,false));}
 for(const auto& p:North.Desired){assert(Spend(N,p.second));assert(Range(p.first,27.268229,100.049948,false));}
 assert(S.BroadCount==9&&N.BroadCount==9&&S.HorizonCount==24&&N.HorizonCount==24);
 assert(S.Roots<=H::ExistingRootBudget&&S.TallTriangles<=H::ExistingTallBudget);
 for(const auto& p:South.Desired)if(p.first.Layer==Role::Broad)assert(!North.Desired.count(p.first));
 LeaseBook L;
 auto Act=L.Next(South);assert(Act.Kind==Operation::Build);assert(L.Next(North).Kind==Operation::None);
 assert(!L.CompleteBuild(Act.Plan,North,true));assert(!L.AbandonBuild(Act.Plan,false));assert(L.AbandonBuild(Act.Plan,true));
 Act=L.Next(South);assert(L.CompleteBuild(Act.Plan,South,true));
 auto Changed=South;Changed.Desired[Act.Plan.Tile].CanonicalGeneration++;
 auto Ret=L.Next(Changed);assert(Ret.Kind==Operation::Retire);assert(!L.CompleteRetirement(Ret.Plan,false));assert(L.CompleteRetirement(Ret.Plan,true));
 assert(L.Resident().empty());Act=L.Next(Changed);assert(Act.Kind==Operation::Build&&Act.Plan.CanonicalGeneration==2);
 auto Fake=Act.Plan;Fake.Stock.Roots++;assert(!L.CompleteBuild(Fake,Changed,true));assert(L.AbandonBuild(Act.Plan,true));
 auto Invalid=Rows;Invalid[0].CompleteCrownHalo=false;
 assert(!Good(Invalid[0]));Invalid[0].Stock.Roots=B::RootCap+1;assert(!Good(Invalid[0]));
 Rows.push_back(Rows[0]);assert(!Select(Rows,6.059606,-84.926886,{}).Valid);assert(L.Next(Selection{}).Kind==Operation::None);
 std::cout<<"TRAVEL_GRASS_STOCK synthetic south="<<S.BroadCount<<"/"<<S.HorizonCount<<" north="<<N.BroadCount<<"/"<<N.HorizonCount<<" roots="<<S.Roots<<" tall_source="<<S.TallTriangles<<" no_native=1\n";
}
