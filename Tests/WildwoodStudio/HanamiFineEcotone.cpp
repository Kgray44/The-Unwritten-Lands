#include "PNMeadowConnectedBladeInfill.h"
#include <cassert>
#include <cstdio>
#include <set>
namespace P=WildwoodStudio::PNMeadowConnectedBlade;namespace W=P::W;namespace A=P::A;
int main(){
 std::vector<P::Source> Sources;
 for(unsigned I=0;I<14;++I){P::Source S;S.Id=100+I;S.Cell=I;S.Triangles=21+I;S.OriginalPivot={.01,0.,.02};S.Heel={0.,0.,0.};S.Bottom={{{-.001,0.,0.},{.001,0.,0.}}};S.Emergence={{{-.001,0.,.055},{.001,0.,.055}}};assert(P::Valid(S));Sources.push_back(S);}
 const auto Flat=[](double X,double){A::Site H;H.Valid=true;H.Biome.Active=true;H.Biome.Grass=1.;H.HeightM=2.;H.NormalZ=1.;H.Moisture=.75;H.RockPotential=.05;H.DrainageDistanceM=2.+.1*X;H.Exposure=.8;return H;};
 const auto Sun=[](double,double,const A::Site&){return .94;};const auto Clear=[](double,double,double){return true;};
 const auto Wet=[&](double X,double Y){auto H=Flat(X,Y);H.Wet=true;return H;};const auto Dark=[](double,double,const A::Site&){return .1;};
 W::Plan Tall;std::vector<W::Source> TallSources;const W::Budget Used{0,0,0,0},Cap{16000,32000,1200000,12000000};
 assert(P::FineRootReserve(true,false,3000)==96&&P::FineRootReserve(true,true,3000)==400&&P::FineRootReserve(true,true,90)==30);
 auto Old=P::BuildInfill(0,0,123,true,Sources,Tall,TallSources,Used,Cap,Flat,Sun,Clear,Clear,true);
 auto Fine=P::BuildInfill(0,0,123,true,Sources,Tall,TallSources,Used,Cap,Flat,Sun,Clear,Clear,true,true);
 auto Again=P::BuildInfill(0,0,123,true,Sources,Tall,TallSources,Used,Cap,Flat,Sun,Clear,Clear,true,true);
 assert(Old.Valid&&Fine.Valid&&Again.Valid&&Old.Seats.size()<=48&&Fine.FineUnits>60&&Fine.Seats.size()>Old.Seats.size()&&Fine.FineAnchors>=2&&Fine.FineAnchors<=3&&Fine.Seats.size()<=200&&Fine.Total.Roots==Fine.Seats.size()*2&&Fine.Total.Roots<=400);
 assert(Fine.Seats.size()==Old.Seats.size()+Fine.FineUnits&&Fine.Seats.size()==Again.Seats.size());
 std::set<std::uint64_t> IDs;for(std::size_t I=0;I<Fine.Seats.size();++I){const auto& S=Fine.Seats[I];assert(IDs.insert(S.Id).second&&S.Id==Again.Seats[I].Id&&S.Origin.X==Again.Seats[I].Origin.X);if(I<Old.Seats.size())assert(S.Id==Old.Seats[I].Id&&S.Origin.X==Old.Seats[I].Origin.X);}
 const auto Short=P::BuildInfill(0,0,123,true,Sources,Tall,TallSources,Used,{16000,100,1200000,12000000},Flat,Sun,Clear,Clear,true,true);
 assert(Short.Valid&&Short.Total.Roots<=100);
 const auto W0=P::BuildInfill(0,0,123,true,Sources,Tall,TallSources,Used,Cap,Wet,Sun,Clear,Clear,true,true);const auto D0=P::BuildInfill(0,0,123,true,Sources,Tall,TallSources,Used,Cap,Flat,Dark,Clear,Clear,true,true);
 assert(W0.Valid&&D0.Valid&&W0.Seats.empty()&&D0.Seats.empty());
 assert(!P::BuildInfill(0,0,123,false,Sources,Tall,TallSources,Used,Cap,Flat,Sun,Clear,Clear,true,true).Valid);
 std::printf("HANAMI_FINE_ECOTONE synthetic baseline=%zu fine_additional=%u anchors=%u actual_asset=0 root_endpoints=%u no_native=1\n",Old.Seats.size(),Fine.FineUnits,Fine.FineAnchors,Fine.Total.Roots);
}
