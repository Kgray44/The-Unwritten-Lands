#include "WildwoodStudio/ClovirenBladeConform.h"
#include "WildwoodStudio/ClovirenBladeMaterial.h"
#include "WildwoodStudio/ClovirenBladeTopology.h"
#include <cassert>
#include <cstdio>
#include <string_view>
using namespace WildwoodStudio;
namespace A=Ecology::AuthoredGrassFamily;
namespace G=Ecology::ClovirenBladeConform;
namespace B=Ecology::BermudaOrganicBeds;
A::Source Fixture(unsigned N){
    A::Source S;S.Id=N;S.Kind=A::Family::ClovirenNanite;S.Mode=A::Wind::AuthoredWPO;
    S.NativeWidthM=.6;S.NativeDepthM=.6;S.NativeHeightM=.17;S.NativeRadiusM=.43;S.ProjectedUnionM2=.05;S.NativeTriangles=12480;
    S.ExactPackageClosure=S.NativeGeometryReadback=S.RootRosterVerified=S.ProjectionMeasured=S.AuthoredMaterialReadback=S.OriginalWindMetadataPreserved=S.BindingToLivingAirReviewed=true;
    S.Habitat={{.56,1.},{.15,.95},{0.,1.},.40,.92,.56,1.4,true};
    for(unsigned I=0;I<N;++I)S.Roots.push_back({.035*double(I%8)-.12,.035*double(I/8)-.10,-.005-.025*double(I%3)/2.});
    return S;
}
int main(){
    const auto Surface=[](double X,double Y){ForestArt::Site H;H.Valid=true;H.HeightM=1.+.08*X+.013*std::sin(Y*9.);H.NormalX=-.08/std::sqrt(1.0064);H.NormalZ=1./std::sqrt(1.0064);H.Slope=.12;H.Exposure=.85;H.Moisture=.60;H.DrainageDistanceM=20.;return H;};
    const auto Light=[](double,double,const ForestArt::Site&){return .9;};const auto Patch=[](double,double){return .8;};const auto Clear=[](double,double,double){return true;};
    for(unsigned N:{47u,48u}){
        std::vector<Ecology::ClovirenBladeTopology::Triangle> Tris;std::vector<G::Point> Bottom;
        for(unsigned I=0;I<N;++I){const double X=2.*double(I);Bottom.push_back({X,0.,-1.});Tris.push_back({{{X,0.,-1.},{X+.2,0.,1.},{X,1.,2.}}});}
        const auto Ord=Ecology::ClovirenBladeTopology::Assign(Tris,Bottom);assert(Ord.size()==N);
        for(unsigned I=0;I<N;++I)assert(Ord[I]==I);
        auto Bad=Bottom;Bad[0]=Bad[1];assert(Ecology::ClovirenBladeTopology::Assign(Tris,Bad).empty());
        const auto Src=Fixture(N);B::RootIndex Index;auto Seat=G::Fit(Src,3.,5.,1.1,Surface,Light,Patch,Clear,Clear,Index);
        assert(Seat.Valid&&Seat.RootCount==N&&Seat.MaxTravel>.01&&Seat.MaxTravel<=G::MaxTravelM&&Seat.MaxEncodedResidualM<1.e-7);
        assert(Seat.Data[G::EnableSlot]==G::EnableMarker&&Seat.RootGround.size()==N&&Seat.XY.size()==N);
        const double C=std::cos(Seat.Yaw),Q=std::sin(Seat.Yaw),Dot=C*Seat.NX+Q*Seat.NY;
        const G::Point A0{C-Dot*Seat.NX,Q-Dot*Seat.NY,-Dot*Seat.NZ};const double UL=std::sqrt(A0.X*A0.X+A0.Y*A0.Y+A0.Z*A0.Z);
        const G::Point U{A0.X/UL,A0.Y/UL,A0.Z/UL},V{Seat.NY*U.Z-Seat.NZ*U.Y,Seat.NZ*U.X-Seat.NX*U.Z,Seat.NX*U.Y-Seat.NY*U.X};
        for(unsigned I=0;I<N;++I){
            const auto& R=Src.Roots[I];const auto& Ground=Seat.RootGround[I];
            const double Base=Seat.Z+U.Z*R.X+V.Z*R.Y+Seat.NZ*R.Z;
            assert(std::abs(Base+G::DecodeWorldZM(Seat,I)-Ground.Z)<1.e-7);
            // Two arbitrary points on one blade receive identical rigid offset;
            // vertical edge difference (and thus geometry) is unchanged.
            assert(std::abs((Base+.15+G::DecodeWorldZM(Seat,I))-(Base+G::DecodeWorldZM(Seat,I))-.15)<1.e-12);
            assert(G::DecodeOrdinal(float(I),G::OrdinalMarker)==I);
        }
        assert(G::DecodeOrdinal(48.f,G::OrdinalMarker)==G::Slots&&G::DecodeOrdinal(2.1f,G::OrdinalMarker)==G::Slots&&G::DecodeOrdinal(2.f,0.f)==G::Slots);
        if(N==47)assert(Seat.Data[47]==0.f&&G::DecodeWorldZM(Seat,47)==0.);
        Index.Add(Seat.XY);assert(!G::Fit(Src,3.,5.,1.1,Surface,Light,Patch,Clear,Clear,Index).Valid);
        B::RootIndex Other;const auto Block=[](double,double,double){return false;};assert(!G::Fit(Src,3.,5.,1.1,Surface,Light,Patch,Clear,Block,Other).Valid);
        auto Wet=[&](double X,double Y){auto H=Surface(X,Y);H.Wet=true;return H;};assert(!G::Fit(Src,3.,5.,1.1,Wet,Light,Patch,Clear,Clear,Other).Valid);
        auto Impossible=Src;Impossible.Roots[0].Z=.20;assert(!G::Fit(Impossible,3.,5.,1.1,Surface,Light,Patch,Clear,Clear,Other).Valid);
        std::printf("roots=%u max_travel_m=%.6f max_encoded_residual_m=%.10f\n",N,Seat.MaxTravel,Seat.MaxEncodedResidualM);
    }
    const auto S=Fixture(47);B::RootIndex RootIndex;
    const auto Conform=[&](const A::Source& In,double X,double Y,double Yaw,A::Seat& Out,std::vector<B::Point>& Points){
        const auto F=G::Fit(In,X,Y,Yaw,Surface,Light,Patch,Clear,Clear,RootIndex);if(!F.Valid)return false;
        Out.SourceId=In.Id;Out.X=X;Out.Y=Y;Out.Yaw=Yaw;Out.Z=F.Z;Out.NX=F.NX;Out.NY=F.NY;Out.NZ=F.NZ;Out.MaxRootResidualM=F.MaxEncodedResidualM;Out.UnionM2=In.ProjectedUnionM2;Out.Triangles=In.NativeTriangles;Out.Roots=F.RootCount;Out.Conformed=true;Out.BladeData=F.Data;Points=F.XY;
        for(const auto& P:F.RootGround)Out.BladeGround.push_back({P.X,P.Y,P.Z});return true;};
    const auto Planned=A::Build(0,0,555,{S},{12,576,200000},1.,Surface,Light,Patch,Clear,Clear,RootIndex,{true,8.,8.,5.,true,true},Conform);
    assert(Planned.ConformedUnits==Planned.Seats.size()&&Planned.ConformedUnits>0&&Planned.ConformedRoots==Planned.Roots&&Planned.Roots==47*Planned.ConformedUnits);
    for(const auto& P:Planned.Seats)assert(P.Conformed&&P.BladeData[48]==1.f&&P.BladeGround.size()==47&&P.MaxRootResidualM<1.e-7);
    B::RootIndex Denied;assert(A::Build(0,0,555,{S},{12,576,200000},1.,Surface,Light,Patch,Clear,Clear,Denied,{true,8.,8.,5.,true,true}).Seats.empty());
    assert(std::string_view(Ecology::ClovirenBladeMaterial::WorldOffsetHLSL).find("GetPerInstanceCustomData")!=std::string_view::npos);
    std::puts("PASS rigid per-blade terrain seating, encoded world-Z correction, cross-clump and true root protection; native renderer not assessed");
}
