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
    assert(A::DenseWeight(.25,.6,.9)==0.&&A::DenseWeight(.85,.6,.9)>A::DenseWeight(.48,.6,.9));
    assert(A::DenseWeight(.85,1.,.9)==0.&&A::DenseWeight(.85,.05,.9)==0.);
    using Role=ForestArt::Role;using Contact=ForestArt::Contact;
    assert(A::DenseRootInterleave(Role::Fern,Contact::Rooted)&&A::DenseRootInterleave(Role::ShrubFringe,Contact::None));
    assert(!A::DenseRootInterleave(Role::Stone,Contact::None)&&!A::DenseRootInterleave(Role::Deadwood,Contact::None)&&!A::DenseRootInterleave(Role::Fern,Contact::Obstacle)&&!A::DenseRootInterleave(Role::Grass,Contact::Trunk));
    ForestArt::Placement P;P.X=.6;P.Y=.6;P.HeelRadiusM=.12;
    assert(!A::DenseHeelClear(.6,.6,.004,P)&&!A::DenseHeelClear(.7,.6,.004,P)&&A::DenseHeelClear(.76,.6,.004,P));
    // Authored source clump has distinct leaves closer than 8mm; its native
    // internal geometry is preserved. Inter-clump index is still 8mm.
    auto Full=S;Full.Id=3;Full.NativeTriangles=900;Full.ProjectedUnionM2=.052;Full.Roots={{0.,0.,-.01},{.003,0.,-.01},{.06,0.,-.01}};
    I::RootIndex DenseIndex;const auto D=A::Build(0,0,204,{S,Full},{100,300,90000},4.,Flat,Light,Patch,Clear,Clear,DenseIndex,{true,8.,8.,5.});
    assert(D.Seats.size()>20&&D.Roots>40&&D.SumProjectedUnionM2>.60);
    bool FullUsed=false;for(const auto& K:D.Seats){assert(std::hypot(K.X-8.,K.Y-8.)<=5.000001);FullUsed|=K.SourceId==3;}assert(FullUsed);
    I::RootIndex Spacing;std::vector<I::Point> NativeTuple{{0.,0.},{.003,0.}};assert(Spacing.Clears(NativeTuple));Spacing.Add(NativeTuple);assert(!Spacing.Clears({{.007,0.}})&&Spacing.Clears({{.012,0.}}));
    I::RootIndex DryShade;auto Dark=[](double,double,const ForestArt::Site&){return .25;};assert(A::Build(0,0,204,{S,Full},{100,300,90000},4.,Flat,Dark,Patch,Clear,Clear,DryShade,{true,8.,8.,5.}).Seats.empty());
    const auto Block=[](double,double,double){return false;};I::RootIndex R;auto Blocked=A::Build(0,0,204,{S},{5,10,2000},1.,Flat,Light,Patch,Clear,Block,R);assert(Blocked.Seats.empty()&&Blocked.ClearanceRejected>0);
    // Bright independently governed meadow; closed canopy retains exactly
    // the previous grass lattice/IDs and does not acquire extra density.
    const auto Sunny=[&](double X,double Y){auto H=Flat(X,Y);H.Exposure=.85;return H;};
    auto Open=Sunny(0.,0.);assert(A::MeadowProjectionGoal(Open,.88,.2)>.25&&A::MeadowProjectionGoal(Open,.4,.2)==0.);
    assert(A::MeadowProjectionGoal(Open,.88,.2)>A::MeadowProjectionGoal(Open,.88,.8));
    assert(A::MeadowParentIndependent(Open,.55)&&!A::MeadowParentIndependent(Open,.4));
    assert(A::MeadowRootInterleave(Role::LivingMoss,Contact::Rooted)&&!A::MeadowRootInterleave(Role::Moss,Contact::None));
    assert(!A::MeadowRootInterleave(Role::LivingMoss,Contact::Obstacle)&&!A::MeadowRootInterleave(Role::Root,Contact::Rooted));
    auto Impossible=Full;Impossible.Id=4;Impossible.ProjectedUnionM2=.055;Impossible.Roots[0].Z=.04;
    I::RootIndex MeadowIndex;auto M=A::Build(0,0,779,{S,Full,Impossible},{640,32000,6000000},18.,Sunny,Light,Patch,Clear,Clear,MeadowIndex,{true,8.,8.,5.,true});
    assert(M.Seats.size()>100&&M.SumProjectedUnionM2>3.&&M.MeadowCells>0&&M.MeadowGoalMet>0&&M.AlternativeFits>0&&M.Triangles<=6000000&&M.Roots<=32000);
    unsigned Accepted=0;for(const auto& Count:M.BySource){assert(Count.Tried==Count.Accepted+Count.Budget+Count.Clearance+Count.Fit+Count.Spacing);Accepted+=Count.Accepted;if(Count.Id==4)assert(Count.Accepted==0&&Count.Fit>0);}
    assert(Accepted==M.Seats.size());for(const auto& K:M.Seats)assert(K.SourceId!=4&&K.MaxRootResidualM<=Ecology::BermudaSeat::RootResidualM);
    I::RootIndex MeadowSame;auto M2=A::Build(0,0,779,{Impossible,Full,S},{640,32000,6000000},18.,Sunny,Light,Patch,Clear,Clear,MeadowSame,{true,8.,8.,5.,true});
    assert(M.Seats.size()==M2.Seats.size()&&M.SumProjectedUnionM2==M2.SumProjectedUnionM2);for(unsigned K=0;K<M.Seats.size();++K)assert(M.Seats[K].Id==M2.Seats[K].Id&&M.Seats[K].SourceId==M2.Seats[K].SourceId);
    I::RootIndex ShA,ShB;const auto DarkGrass=A::Build(0,0,204,{T},{100,300,90000},4.,Sunny,Shade,Patch,Clear,Clear,ShA,{true,8.,8.,5.});
    const auto DarkMeadow=A::Build(0,0,204,{T},{100,300,90000},4.,Sunny,Shade,Patch,Clear,Clear,ShB,{true,8.,8.,5.,true});
    assert(DarkGrass.Seats.size()==DarkMeadow.Seats.size()&&DarkMeadow.MeadowCells==0);for(unsigned K=0;K<DarkGrass.Seats.size();++K)assert(DarkGrass.Seats[K].Id==DarkMeadow.Seats[K].Id);
    I::RootIndex WetMeadow;assert(A::Build(0,0,204,{S},{100,300,90000},4.,Wet,Light,Patch,Clear,Clear,WetMeadow,{true,8.,8.,5.,true}).Seats.empty());

}
