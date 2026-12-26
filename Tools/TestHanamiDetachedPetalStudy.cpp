#include "../Source/UnwrittenLands/WildwoodStudio/HanamiDetachedPetalStudy.h"
#include <cassert>
#include <cstdio>
using namespace WildwoodStudio::HanamiDetachedPetals;
int main(){
 Air Calm{{0.,0.,0.},1.,0.,0.,0.,true},Gust{{3.,1.,.3},1.,1.,0.,0.,true};
 assert(Opportunity(Calm,1.)==1&&Opportunity(Gust,1.)==6&&Opportunity(Gust,3.)==0);
 auto Wet=Gust;Wet.Rain=.95;assert(Opportunity(Wet,1.)==0);
 auto C=Start(8,1,0,{0.,0.,5.},Calm,1.);auto G=Start(8,1,0,{0.,0.,5.},Gust,1.);
 assert(C.Id==G.Id&&C.Id&&C.Parent==8);
 for(unsigned I=0;I<20;++I){const double Time=1.+(I+1)*.04;Calm.Seconds=Time;Gust.Seconds=Time;assert(Step(C,Calm,Time,.04,0.,true)&&Step(G,Gust,Time,.04,0.,true));}
 assert(C.Position.X==0.&&C.Position.Y==0.&&C.Position.Z<5.&&G.Position.X>1.&&G.Position.Y>0.&&G.Position.Z>C.Position.Z);
 assert(!Step(G,Gust,2.,.04,10.,true));
 Pool Slots;for(unsigned V=0;V<Variants;++V)for(unsigned I=0;I<SlotsPerVariant;++I){auto Item=Start(V+1,1,I,{1.,2.,3.},Gust,Gust.Seconds);assert(Slots.Add(V,Item));assert(!Slots.Add(V,Item));}
 assert(Slots.Count()==MaxAlive&&!Slots.Add(0,Start(99,2,1,{1.,2.,3.},Gust,Gust.Seconds)));
 auto Stale=Start(5,2,1,{1.,2.,3.},Gust,Gust.Seconds);const auto At=Stale.Position;for(unsigned I=0;I<7;++I)assert(Step(Stale,{},20.,.05,0.,true));assert(Stale.Position.X==At.X);(void)Step(Stale,{},20.,.05,0.,true);assert(!Step(Stale,{},20.,.05,0.,true));
 assert(FullerOpportunity(Calm,Calm.Seconds)==3&&FullerOpportunity(Gust,Gust.Seconds)==12);
 Pool Full(true);assert(Full.Limit==FullSlotsPerVariant);
 for(unsigned T=0;T<12;++T){
  for(unsigned V=0;V<Variants;++V)for(unsigned I=0;I<FullSlotsPerVariant;++I){auto Item=Start(V+1,T+10,I,{0.,0.,3.},Gust,Gust.Seconds);assert(Full.Add(V,Item));assert(!Full.Add(V,Item));}
  assert(Full.Count()==FullMaxAlive);
  for(unsigned V=0;V<Variants;++V)for(unsigned I=0;I<FullSlotsPerVariant;++I)assert(Full.Retire(V,I));
  assert(Full.Count()==0);
 }
 std::printf("DETACHED_PETAL_STUDY_PASS capacity=%u physical_shed=0 native=0\n",MaxAlive);
}
