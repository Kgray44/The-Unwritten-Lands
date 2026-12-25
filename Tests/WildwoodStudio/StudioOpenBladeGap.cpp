#include "WildwoodStudio/OpenBladeGap.h"
#include "BermudaPrivateFeatheredFixture.h"
#include <cassert>
#include <iostream>
using namespace WildwoodStudio;
namespace F=Ecology::BermudaFeatheredBeds;namespace G=Ecology::OpenBladeGap;namespace O=Ecology::BermudaOrganicBeds;
int main()
{
    const auto FSource=ExactBermudaFeatheredParts();assert(F::Valid(FSource));
    // Deliberately synthetic pivot/component locations, exact public counts.
    // The raw private CC0 geometry audit is separate, no native-source claim.
    G::Source Src;
    for(unsigned I=0;I<3;++I){auto& P=Src.Mesh[I];P.NativeVariant=11+I;P.Triangles=G::ExactTriangles[I];P.RadiusM=.06;P.MinZ=-.002;P.MaxZ=.09;
        for(unsigned J=0;J<G::ExactRoots[I];++J)P.Roots.push_back({{.001*J,0.,-.001},{.001*J,.0001,-.001}});}
    assert(!G::Valid(Src));Src.NativeGeometryMaterialVerified=true;assert(G::Valid(Src));
    auto Flat=[](double,double){ForestArt::Site H;H.Valid=true;H.HeightM=1.;H.Moisture=.8;H.RockPotential=.05;H.DrainageDistanceM=20.;return H;};
    auto Sun=[](double,double,const ForestArt::Site&){return .97;};auto Shade=[](double,double,const ForestArt::Site&){return .30;};auto Patch=[](double,double){return .95;};auto Clear=[](double,double,double){return true;};
    auto Wet=[&](double X,double Y){auto H=Flat(X,Y);H.Wet=true;return H;};auto Block=[](double,double,double){return false;};
    auto Fern=F::Build(0,0,123,FSource,true,Flat,Sun,Patch,Clear,Clear);assert(!Fern.Placement.Seats.empty());const auto Canonical=Fern.Placement.Seats;
    auto A=G::Build(0,0,123,Src,FSource,Canonical,true,Flat,Sun,Patch,Clear,Clear);
    auto B=G::Build(0,0,123,Src,FSource,Canonical,true,Flat,Sun,Patch,Clear,Clear);
    assert(!A.Seats.empty()&&A.Seats.size()==B.Seats.size()&&A.Seats.size()<=G::TileCap.Units&&A.Submitted.Roots<=G::TileCap.Roots&&A.Submitted.Triangles<=G::TileCap.Triangles);
    assert(A.Considered==A.HabitatRejected+A.GapRejected+A.FitRejected+A.ClearanceRejected+A.RootRejected+A.BudgetRejected+A.Seats.size());
    assert(G::Build(0,0,123,Src,FSource,Canonical,false,Flat,Sun,Patch,Clear,Clear).Seats.empty());
    assert(G::Build(0,0,123,Src,FSource,{},true,Flat,Sun,Patch,Clear,Clear).Seats.empty());
    assert(G::Build(0,0,123,Src,FSource,Canonical,true,Flat,Shade,Patch,Clear,Clear).Seats.empty());
    assert(G::Build(0,0,123,Src,FSource,Canonical,true,Wet,Sun,Patch,Clear,Clear).Seats.empty());
    assert(G::Build(0,0,123,Src,FSource,Canonical,true,Flat,Sun,Patch,Block,Clear).Seats.empty());
    assert(G::Build(0,0,123,Src,FSource,Canonical,true,Flat,Sun,Patch,Clear,Block).Seats.empty());
    O::RootIndex Roots;for(const auto& S:Canonical)Roots.Add(O::RootPoints(S,FSource.Mesh[S.Variant]));
    for(std::size_t I=0;I<A.Seats.size();++I){const auto& S=A.Seats[I];assert(S.Pose.Id==B.Seats[I].Pose.Id&&S.Pose.X==B.Seats[I].Pose.X&&S.Pose.Z==B.Seats[I].Pose.Z);
        assert(S.Pose.MaxResidualM<=G::RootResidualM&&S.Pose.NZ==1.&&S.Pose.NX==0.&&S.Pose.NY==0.);
        const auto& P=Src.Mesh[S.Variant];const auto Q=G::Points(S,P);assert(Roots.Clears(Q));Roots.Add(Q);
        double gap=1.e9;for(const auto& F:Canonical)gap=std::min(gap,std::hypot(S.Pose.X-F.Pose.X,S.Pose.Y-F.Pose.Y)-S.RadiusM-F.RadiusM);
        assert(gap>=0.&&gap<=G::EdgeM);
        for(const auto& R:P.Roots){const auto W=G::World(S,R.Bottom);assert(std::abs(Flat(W.X,W.Y).HeightM-W.Z)<=G::RootResidualM);}
    }
    Ecology::BermudaMicroPatch::Budget Used;const auto Near=G::Near(A.Seats,8.,8.,{},Used);assert(Used.Units==Near.size()&&Used.Roots<=G::NearCap.Roots&&Used.Triangles<=G::NearCap.Triangles);
    std::cout<<"Synthetic upright open-blade gap seats="<<A.Seats.size()<<" roots="<<A.Submitted.Roots<<" triangles="<<A.Submitted.Triangles<<"\n";
}
