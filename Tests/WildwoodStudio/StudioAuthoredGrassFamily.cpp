#include "WildwoodStudio/AuthoredGrassFamily.h"
#include <cassert>
using namespace WildwoodStudio;
namespace A=WildwoodStudio::Ecology::AuthoredGrassFamily;
namespace I=WildwoodStudio::Ecology::BermudaOrganicBeds;
int main(){
    // Synthetic source metadata only. Real vendor dimensions, roots, UVs and
    // method must come from actual readback; no vendor asset is asserted here.
    A::Source S;S.Id=1;S.Kind=A::Family::ClovirenNanite;S.Mode=A::Wind::AuthoredWPO;S.NativeWidthM=.25;S.NativeDepthM=.24;S.NativeHeightM=.30;S.NativeRadiusM=.16;S.ProjectedUnionM2=.03;S.NativeTriangles=400;
    S.ExactPackageClosure=S.NativeGeometryReadback=S.RootRosterVerified=S.ProjectionMeasured=S.AuthoredMaterialReadback=S.OriginalWindMetadataPreserved=S.BindingToLivingAirReviewed=true;
    S.Habitat={{.6,1.},{.22,.95},{.4,1.},.40,.92,.56,1.4,true};S.Roots={{-.04,0.,-.01},{.04,0.,-.01}};
    const auto Calm=A::ClovirenControl(0.,0.),East=A::ClovirenControl(4.5,0.),West=A::ClovirenControl(-4.5,0.),North=A::ClovirenControl(0.,4.5);
    assert(Calm.Valid&&Calm.ArtistAmplitude==0.&&East.Valid&&East.ArtistAmplitude==1.&&East.DirectionDegrees==0.);
    assert(std::abs(West.DirectionDegrees-180.)<1.e-9&&std::abs(North.DirectionDegrees-90.)<1.e-9);
    assert(!A::ClovirenControl(std::numeric_limits<double>::quiet_NaN(),0.).Valid);
    assert(A::TrialEligible(S));auto Bad=S;Bad.BindingToLivingAirReviewed=false;assert(!A::TrialEligible(Bad));Bad=S;Bad.RootRosterVerified=false;assert(!A::TrialEligible(Bad));Bad=S;Bad.ProjectedUnionM2=1.;assert(!A::TrialEligible(Bad));
    auto T=S;T.Id=2;T.Kind=A::Family::ProjectNaturePivot;T.Mode=A::Wind::PivotHierarchy;T.Use=A::Role::Shade;T.Habitat.Light={.25,.59};
    auto Flat=[](double,double){ForestArt::Site H;H.Valid=true;H.HeightM=1.;H.NormalZ=1.;H.Moisture=.8;H.RockPotential=.05;H.DrainageDistanceM=20.;return H;};
    auto Light=[](double,double,const ForestArt::Site&){return .85;};auto Shade=[](double,double,const ForestArt::Site&){return .4;};auto Patch=[](double,double){return .9;};auto Clear=[](double,double,double){return true;};
    assert(A::Suitable(S,Flat(0,0),.85,.9)&&!A::Suitable(T,Flat(0,0),.85,.9));
    I::RootIndex Index;auto Plan=A::Build(-1,0,204,{S,T},{5,10,2000},1.,Flat,Light,Patch,Clear,Clear,Index);
    assert(Plan.Seats.size()==5&&Plan.Roots==10&&Plan.Triangles==2000&&!Plan.OpticalCoverageMeasured&&!Plan.ProductionAdmitted);
    for(const auto& Seat:Plan.Seats)assert(Seat.SourceId==1&&Seat.X<0.&&std::abs(Seat.Z-1.01)<1.e-10&&Seat.MaxRootResidualM==0.);
    I::RootIndex Other;auto Same=A::Build(-1,0,204,{T,S},{5,10,2000},1.,Flat,Light,Patch,Clear,Clear,Other);assert(Same.Seats.size()==Plan.Seats.size());
    for(unsigned K=0;K<Plan.Seats.size();++K)assert(Plan.Seats[K].Id==Same.Seats[K].Id);
    I::RootIndex Shaded;auto Sh=A::Build(0,0,204,{S,T},{5,10,2000},1.,Flat,Shade,Patch,Clear,Clear,Shaded);assert(Sh.Seats.size()==5);for(const auto& Seat:Sh.Seats)assert(Seat.SourceId==2);
    auto Wet=[&](double X,double Y){auto H=Flat(X,Y);H.Wet=true;return H;};I::RootIndex W;assert(A::Build(0,0,204,{S},{5,10,2000},1.,Wet,Light,Patch,Clear,Clear,W).Seats.empty());
    const auto Inclined=[&](double X,double Y){auto H=Flat(X,Y);H.HeightM=1.+.1*X;H.NormalX=-.1/std::sqrt(1.01);H.NormalZ=1./std::sqrt(1.01);H.Slope=.1;return H;};
    I::RootIndex SlopeIndex;const auto Sloped=A::Build(0,0,204,{S},{5,10,2000},1.,Inclined,Light,Patch,Clear,Clear,SlopeIndex);
    assert(Sloped.Seats.size()==5);for(const auto& Seat:Sloped.Seats)assert(Seat.MaxRootResidualM<1.e-9&&Seat.NX<0.&&Seat.NZ>.99);
    const auto Block=[](double,double,double){return false;};I::RootIndex R;auto Blocked=A::Build(0,0,204,{S},{5,10,2000},1.,Flat,Light,Patch,Clear,Block,R);assert(Blocked.Seats.empty()&&Blocked.ClearanceRejected>0);
}
