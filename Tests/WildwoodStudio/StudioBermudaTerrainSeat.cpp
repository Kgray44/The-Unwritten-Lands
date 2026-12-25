#include "WildwoodStudio/BermudaTerrainSeat.h"
#include "BermudaPrivateNativeBottomFixture.h"
#include <cassert>
#include <iostream>
using namespace WildwoodStudio;
using namespace WildwoodStudio::Ecology::BermudaSeat;
int main(){
  const auto RootData=ExactBermudaRoots();assert(Valid(RootData));
  // Same exact native ground-role policy: small rooted grass may interleave
  // blade envelopes but its actual heel remains excluded at both root probes.
  ForestArt::CrownMetrics Metrics;Metrics.Scans[unsigned(ForestArt::Role::Grass)][0]={.21,.36,.18};
  ForestArt::Placement Existing;Existing.Kind=ForestArt::Role::Grass;Existing.Interaction=ForestArt::Contact::Rooted;Existing.HeelRadiusM=.12;Existing.Scale=1.;
  assert(InterleaveGrass(Existing,Metrics));assert(!ClearsGrassHeel(.14,0.,.004,Existing));assert(ClearsGrassHeel(.16,0.,.004,Existing));
  auto Other=Existing;Other.Kind=ForestArt::Role::Fern;assert(!InterleaveGrass(Other,Metrics));
  Other=Existing;Other.Interaction=ForestArt::Contact::Obstacle;assert(!InterleaveGrass(Other,Metrics));
  Other=Existing;Other.Interaction=ForestArt::Contact::Trunk;assert(!InterleaveGrass(Other,Metrics));
  Other=Existing;Other.Scale=3.;assert(!InterleaveGrass(Other,Metrics));
  Other=Existing;Other.Variant=1;assert(!InterleaveGrass(Other,Metrics));
  Other=Existing;Other.HalfLengthM=.1;assert(!InterleaveGrass(Other,Metrics));
  auto Flat=[](double,double){ForestArt::Site H;H.Valid=true;H.HeightM=1.;H.Moisture=.8;H.RockPotential=.05;H.DrainageDistanceM=20.;return H;};
  const auto Light=[](double,double,const ForestArt::Site&){return .97;};
  const auto Patch=[](double,double){return .95;};
  const auto Clear=[](double,double,double){return true;};
  auto P=Build(0,0,102,RootData,true,Flat,Light,Patch,Clear,Clear);assert(P.Seats.size()==TileCap);
  const auto Repeat=Build(0,0,102,RootData,true,Flat,Light,Patch,Clear,Clear);assert(Repeat.Seats.size()==P.Seats.size());
  for(unsigned I=0;I<P.Seats.size();++I){assert(P.Seats[I].Id==Repeat.Seats[I].Id&&P.Seats[I].MaxResidualM==0.);for(unsigned J=0;J<I;++J)assert(std::hypot(P.Seats[I].X-P.Seats[J].X,P.Seats[I].Y-P.Seats[J].Y)>=2.*OuterRadiusM);}
  auto Disabled=Build(0,0,102,RootData,false,Flat,Light,Patch,Clear,Clear);assert(Disabled.Seats.empty());
  auto Unverified=RootData;Unverified.ReceiptVerified=false;assert(Build(0,0,102,Unverified,true,Flat,Light,Patch,Clear,Clear).Seats.empty());
  auto MissingNative=RootData;MissingNative.NativeBottomVerified=false;assert(Build(0,0,102,MissingNative,true,Flat,Light,Patch,Clear,Clear).Seats.empty());
  const auto One=P.Seats.front();const auto RR=RootData.Roots[0];assert(std::hypot(RR.X-RR.BottomX,RR.Y-RR.BottomY)>.00001);
  const double BX=One.X+RR.BottomX*std::cos(One.Yaw)-RR.BottomY*std::sin(One.Yaw),BY=One.Y+RR.BottomX*std::sin(One.Yaw)+RR.BottomY*std::cos(One.Yaw);
  auto BottomReject=[&](double X,double Y,double){return std::hypot(X-BX,Y-BY)>1.e-9;};
  const auto NoBottom=Build(0,0,102,RootData,true,Flat,Light,Patch,Clear,BottomReject);for(const auto& V:NoBottom.Seats)assert(V.Id!=One.Id);
  auto Wet=[&](double X,double Y){auto H=Flat(X,Y);H.Wet=true;return H;};assert(Build(0,0,102,RootData,true,Wet,Light,Patch,Clear,Clear).Seats.empty());
  auto Shade=[](double,double,const ForestArt::Site&){return .4;};assert(Build(0,0,102,RootData,true,Flat,Shade,Patch,Clear,Clear).Seats.empty());
  auto Reject=[](double,double,double){return false;};assert(Build(0,0,102,RootData,true,Flat,Light,Patch,Reject,Clear).Seats.empty());assert(Build(0,0,102,RootData,true,Flat,Light,Patch,Clear,Reject).Seats.empty());
  auto Tilt=[&](double X,double Y){auto H=Flat(X,Y);H.HeightM=1.+.2*X;H.NormalX=-.2/std::sqrt(1.04);H.NormalZ=1./std::sqrt(1.04);H.Slope=.2;return H;};
  auto T=Build(0,0,102,RootData,true,Tilt,Light,Patch,Clear,Clear);assert(!T.Seats.empty());for(const auto& S:T.Seats)assert(S.MaxResidualM<1.e-10);
  auto Crater=[&](double X,double Y){auto H=Flat(X,Y);H.HeightM+=.06*std::sin(X*40.)*std::cos(Y*40.);return H;};auto R=Build(0,0,102,RootData,true,Crater,Light,Patch,Clear,Clear);assert(R.Seats.empty()&&R.FitRejected>0);
  auto Adj=Build(-1,0,102,RootData,true,Flat,Light,Patch,Clear,Clear);for(const auto& S:Adj.Seats)for(const auto& V:P.Seats)assert(S.Id!=V.Id&&std::hypot(S.X-V.X,S.Y-V.Y)>=2.*OuterRadiusM);
  std::vector<Seat> Pool=P.Seats;Pool.insert(Pool.end(),Adj.Seats.begin(),Adj.Seats.end());auto Resident=Near(Pool,5.,5.,{});assert(Resident.size()<=NearCap);assert(Near(Pool,100.,100.,{}).empty());
  std::vector<Seat> Dense;for(unsigned I=0;I<100;++I){Seat S;S.Id=I+1;S.X=double(I)*.01;Dense.push_back(S);}assert(Near(Dense,0.,0.,{}).size()==NearCap);
  Seat Fringe;Fringe.Id=999;Fringe.X=11.;assert(Near({Fringe},0.,0.,{}).empty());assert(Near({Fringe},0.,0.,{999}).size()==1);assert(Near({Fringe},-2.,0.,{999}).empty());
  std::cout<<"Exact private roots="<<RootData.Roots.size()<<" plan seats="<<P.Seats.size()<<" curved fit rejected="<<R.FitRejected<<'\n';
}
