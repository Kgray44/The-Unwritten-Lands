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
 std::array<CrownOpportunity,FullMaxCrowns> R{};R[0]={3.,6};R[1]={10.,12};R[2]={14.,8};R[3]={20.,12};R[4]={22.,8};R[5]={2.,0};
 auto B=ReallocateLocal(R,6);assert(B.Original==46&&B.Assigned==46&&B.Donated==10&&B.Count[0]>6&&B.Count[1]>12&&B.Count[2]==8&&B.Count[3]==6&&B.Count[4]==4&&B.Count[5]==0);
 assert(B.Count[0]<=12&&B.Count[1]<=24);auto B2=ReallocateLocal(R,6);assert(B.Count==B2.Count);
 R[0].RootRangeM=16.;R[1].RootRangeM=16.;B=ReallocateLocal(R,6);assert(B.Assigned==B.Original&&B.Donated==0&&B.Count[3]==12);
 R[0].Base=13;assert(ReallocateLocal(R,6).Assigned==0);
 // Same actual crown opportunity conservation, stronger near allocation.
 R={};R[0]={3.,12};R[1]={10.,6};R[2]={14.,12};R[3]={20.,12};R[4]={22.,8};R[5]={2.,0};
 auto D=ReallocateCurtain(R,6);assert(D.Original==50&&D.Assigned==50&&D.Donated==24&&D.Count[0]>12&&D.Count[1]>6&&D.Count[2]==3&&D.Count[3]==3&&D.Count[4]==2&&D.Count[5]==0);
 assert(D.Count[0]<=CurtainNearMax&&D.Count[1]<=24&&D.Count==ReallocateCurtain(R,6).Count);
 R[0].RootRangeM=13.;R[1].RootRangeM=13.;assert(ReallocateCurtain(R,6).Donated==0);
 for(unsigned I=0;I<CurtainNearMax;++I){const auto P0=CurtainPocket(8,2,I);assert(Finite(P0)&&std::abs(P0.X)<=.65&&std::abs(P0.Y)<=.65&&P0.Z>=.35&&P0.Z<=.605);const auto P1=CurtainPocket(8,2,I);assert(P0.X==P1.X&&P0.Y==P1.Y&&P0.Z==P1.Z);}
 const auto P0=CurtainPocket(8,2,0),P1=CurtainPocket(8,2,1);assert(std::abs(P0.X-P1.X)<=.08&&std::abs(P0.Y-P1.Y)<=.08&&std::abs(P0.Z-P1.Z)<=.025);
 Pool Full(true);assert(Full.Limit==FullSlotsPerVariant);
 for(unsigned T=0;T<12;++T){
  for(unsigned V=0;V<Variants;++V)for(unsigned I=0;I<FullSlotsPerVariant;++I){auto Item=Start(V+1,T+10,I,{0.,0.,3.},Gust,Gust.Seconds);assert(Full.Add(V,Item));assert(!Full.Add(V,Item));}
  assert(Full.Count()==FullMaxAlive);
  for(unsigned V=0;V<Variants;++V)for(unsigned I=0;I<FullSlotsPerVariant;++I)assert(Full.Retire(V,I));
  assert(Full.Count()==0);
 }
 std::printf("DETACHED_PETAL_STUDY_PASS capacity=%u physical_shed=0 native=0\n",MaxAlive);
}
