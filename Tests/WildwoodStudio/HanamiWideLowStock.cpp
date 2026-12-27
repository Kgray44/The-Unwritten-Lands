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
 const auto Margin=[](double,double,const A::Site&){return .56;};const auto Dark=[](double,double,const A::Site&){return .19;};const auto Clear=[](double,double,double){return true;};
 std::vector<W::Source> Sources;for(unsigned I=0;I<10;++I)Sources.push_back(Synthetic(I,I>=6,I<6?.50:.15,.005,1200,250));
 for(unsigned I=10;I<12;++I){auto S=Synthetic(I,true,I==10?.154:.238,.040,1400,270);S.Data.NativeWidthM=.62;S.Data.NativeDepthM=.55;Sources.push_back(S);}
 assert(W::WideLowSourceGain(Sources[10],Sources[6])&&W::WideLowSourceGain(Sources[11],Sources[8]));
 auto Bad=Sources[10];Bad.Data.ProjectedUnionM2=.005;assert(!W::WideLowSourceGain(Bad,Sources[6]));
 const W::Budget Large{96,1000,95000,850000},Small{12,1000,95000,850000};
 const auto Near=W::Build(0,0,31,Sources,Large,Flat,Margin,Clear,Clear,true,false,false,false,false,true);
 const auto Medium=W::Build(0,0,31,Sources,Small,Flat,Margin,Clear,Clear,true,false,false,false,false,true);
 const auto Far=W::Build(0,0,31,Sources,Small,Flat,Margin,Clear,Clear,true,false,true,false,false,true);
 const auto Shade=W::Build(0,0,31,Sources,Large,Flat,Dark,Clear,Clear,true,false,false,false,false,true);
 assert(!Near.Seats.empty()&&!Medium.Seats.empty()&&!Far.Seats.empty()&&Shade.Seats.empty());
 assert(Medium.Cost.Units<=Small.Units&&Far.Cost.Units<=Small.Units&&Near.Cost.Units<=Large.Units&&Near.Cost.Roots<=Large.Roots);
 for(std::size_t I=0;I<Medium.Seats.size();++I)assert(I<Near.Seats.size()&&Medium.Seats[I].Pose.Id==Near.Seats[I].Pose.Id&&Medium.Seats[I].SourceIndex==Near.Seats[I].SourceIndex);
 bool Found=false;for(const auto& X:Near.Seats){assert(X.SourceIndex>=6);Found|=X.SourceIndex>=10;}assert(Found);
 assert(W::Build(0,0,31,Sources,Large,Flat,Margin,Clear,Clear,true,false,false,false,false,false).Seats.empty());
 std::cout<<"WIDE_LOW_SYNTHETIC_POLICY_PASS actual_native_source_pending=1\n";
}
