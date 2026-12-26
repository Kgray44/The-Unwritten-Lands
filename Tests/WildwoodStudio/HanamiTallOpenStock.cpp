#include "../../Source/UnwrittenLands/WildwoodStudio/HanamiWildGrassPlan.h"
#include <cassert>
#include <iostream>
namespace W=WildwoodStudio::HanamiWildGrass;namespace G=W::G;namespace A=W::A;
// Synthetic blade root/edge fixture deliberately not licensed source geometry.
// Exact actual native root connectivity and source edges must pass Begin.
static W::Source Synthetic(unsigned I,bool Low,double Height,double Projection,unsigned Tri,unsigned Fallback){
 W::Source N;auto& S=N.Data;S.Id=I+1;S.Kind=G::Family::ClovirenNanite;S.Use=G::Role::Meadow;S.Mode=G::Wind::AuthoredWPO;S.NativeNanite=true;
 S.NativeWidthM=.45;S.NativeDepthM=.42;S.NativeHeightM=Height;S.NativeRadiusM=.3;S.ProjectedUnionM2=Projection;S.NativeTriangles=Tri;N.Fallback=Fallback;N.Low=Low;
 S.ExactPackageClosure=S.NativeGeometryReadback=S.RootRosterVerified=S.ProjectionMeasured=S.AuthoredMaterialReadback=S.OriginalWindMetadataPreserved=S.BindingToLivingAirReviewed=true;
 S.Habitat={{.32,1.},{.15,.95},{0.,1.},.40,.92,.56,1.4,true};
 for(unsigned J=0;J<8;++J){const double X=(double(J%4)-1.5)*.06,Y=(double(J/4)-.5)*.07;S.Roots.push_back({X,Y,0.});N.Emergence.push_back({X,Y,.055});}
 return N;
}
int main(){
 const auto Flat=[](double,double){A::Site H;H.Valid=true;H.NormalZ=1.;H.HeightM=0.;H.Slope=0.;H.Moisture=.55;H.RockPotential=.1;H.Exposure=.8;H.DrainageDistanceM=4.;H.Biome.Active=true;H.Biome.Grass=.75;return H;};
 const auto Sun=[](double,double,const A::Site&){return .92;};const auto Shade=[](double,double,const A::Site&){return .19;};
 const auto Clear=[](double,double,double){return true;};
 const double Heights[]={.412687,.361117,.366225,.630028,.644104,.518410,.148712,.143473,.174,.285276};
 const double Areas[]={.0295065,.0410605,.07083525,.041778,.054068,.07668675,.003303,.004489,.0172975,.019795};
 const unsigned Tris[]={4940,6500,10660,5720,7020,9100,1560,2080,4420,4680};
 const unsigned Fallback[]={490,564,767,563,634,789,255,252,316,545};
 std::vector<W::Source> Sources;for(unsigned I=0;I<10;++I){Sources.push_back(Synthetic(I,I>=6,Heights[I],Areas[I],Tris[I],Fallback[I]));assert(W::Valid(Sources.back()));}
 auto Bad=Sources[6];Bad.Emergence[0].Z=.04;assert(!W::Valid(Bad));
 assert(W::LowSwardCoverageGoal(Flat(0.,0.),.92,.70)>W::OpenCoverageGoal(Flat(0.,0.),.92,.70));assert(W::LowSwardCoverageGoal(Flat(0.,0.),.19,.70)==0.);
 const W::Budget Limit{128,1200,100000,1200000};const auto Trial=W::Build(0,0,31,Sources,Limit,Flat,Sun,Clear,Clear,true,true,false,true);
 const auto Replay=W::Build(0,0,31,Sources,Limit,Flat,Sun,Clear,Clear,true,true,false,true);
 const auto Candidate=W::Build(0,0,31,Sources,Limit,Flat,Sun,Clear,Clear,true,true,false,true,true);
 const auto CandidateReplay=W::Build(0,0,31,Sources,Limit,Flat,Sun,Clear,Clear,true,true,false,true,true);
 const auto Mid=[](double,double,const A::Site&){return .50;};
 const auto MidOld=W::Build(0,0,31,Sources,Limit,Flat,Mid,Clear,Clear,true,true,false,true);
 const auto MidNew=W::Build(0,0,31,Sources,Limit,Flat,Mid,Clear,Clear,true,true,false,true,true);
 const auto Dark=W::Build(0,0,31,Sources,Limit,Flat,Shade,Clear,Clear,true,true,false,true);
 const auto Far=W::Build(0,0,31,Sources,Limit,Flat,Sun,Clear,Clear,true,false,true,false);
 assert(Trial.LowUnits>0&&Trial.TallAccentUnits*5<=Trial.LowUnits+5&&Trial.LowProjection>0.&&Trial.LowUnits+Trial.TallAccentUnits==Trial.Cost.Units);
 assert(Trial.Cost.Units<=Limit.Units&&Trial.Cost.Roots<=Limit.Roots&&Trial.Cost.Fallback<=Limit.Fallback&&Trial.Cost.Source<=Limit.Source&&Dark.Seats.empty()&&Far.LowUnits==0);
 assert(Replay.Seats.size()==Trial.Seats.size());for(std::size_t I=0;I<Trial.Seats.size();++I)assert(Replay.Seats[I].Pose.Id==Trial.Seats[I].Pose.Id&&Replay.Seats[I].Pose.X==Trial.Seats[I].Pose.X&&Replay.Seats[I].Pose.Z==Trial.Seats[I].Pose.Z);
 assert(Candidate.TallOpenAccepted>0&&Candidate.TallOpenProjection>0.&&Candidate.SourceProjection>Trial.SourceProjection&&Candidate.Cost.Roots<=Limit.Roots&&Candidate.Cost.Source<=Limit.Source&&Candidate.Cost.Fallback<=Limit.Fallback&&Candidate.Cost.Units<=Limit.Units);
 assert(Candidate.LowUnits+Candidate.TallAccentUnits+Candidate.TallOpenAccepted==Candidate.Cost.Units);
 assert(CandidateReplay.Seats.size()==Candidate.Seats.size()&&MidOld.Seats.size()==MidNew.Seats.size());
 for(std::size_t I=0;I<Candidate.Seats.size();++I)assert(Candidate.Seats[I].Pose.Id==CandidateReplay.Seats[I].Pose.Id&&Candidate.Seats[I].SourceIndex==CandidateReplay.Seats[I].SourceIndex);
 for(std::size_t I=0;I<MidOld.Seats.size();++I)assert(MidOld.Seats[I].Pose.Id==MidNew.Seats[I].Pose.Id&&MidOld.Seats[I].SourceIndex==MidNew.Seats[I].SourceIndex);
 assert(MidNew.TallOpenRequests==0&&W::TallOpenWeight(Flat(0.,0.),.50,.7)==0.);
 auto Wet=Flat(0.,0.);Wet.Wet=true;assert(W::TallOpenWeight(Wet,.92,.7)==0.);
 std::cout<<"TALL_OPEN_SYNTHETIC_POLICY_PASS old="<<Trial.SourceProjection<<" new="<<Candidate.SourceProjection<<" accepted="<<Candidate.TallOpenAccepted<<" same_edge=1 native=0\n";
 std::cout<<"LOW_SWARD_SYNTHETIC_POLICY_PASS low="<<Trial.LowUnits<<" tall="<<Trial.TallAccentUnits<<" low_source_projection_sum="<<Trial.LowProjection<<" shade=0 far_low=0 actual_native_source_pending=1\n";
}
