#include "WildwoodStudio/BermudaSharedSeatAtlas.h"
#include "StudioMediumSwardPrivateApproval-b2f1-Transferred/BermudaMediumSwardSources.h"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <string>
namespace G=WildwoodStudio::Ecology::BermudaSharedSeatAtlas;
namespace C=WildwoodStudio::Ecology::BermudaConformingSward;
namespace I=WildwoodStudio::Ecology::BermudaOrganicBeds;
namespace A=WildwoodStudio::ForestArt;
int main(int Argc,char** Argv){
    assert(Argc==2);
    const auto Data=WildwoodStudio::BermudaMediumSwardApproved::Source();
    assert(G::M::Valid(Data));
    const auto Flat=[](double,double){A::Site H;H.Valid=true;H.HeightM=1.;H.Moisture=.8;H.RockPotential=.05;H.DrainageDistanceM=20.;H.Biome.Active=true;H.Biome.Grass=1.;return H;};
    const auto Bowl=[&](double X,double Y){auto H=Flat(X,Y);H.HeightM+=.4*(X*X+Y*Y);return H;};
    const auto Light=[](double,double,const A::Site&){return .97;};const auto Patch=[](double,double){return .95;};
    const auto Clear=[](double,double,double){return true;};
    G::DiscoverStats Mapped,Unmapped;
    const auto NoBiome=[&](double X,double Y){auto H=Flat(X,Y);H.Biome={};return H;};
    assert(G::Discover(-1,0,123,Data,NoBiome,Light,Patch,Clear,&Unmapped).empty()&&Unmapped.Considered>0&&Unmapped.MapInactive==Unmapped.Considered);
    auto Rows=G::Discover(-1,0,123,Data,Flat,Light,Patch,Clear,&Mapped);
    assert(Mapped.Accepted==Rows.size()&&Mapped.Considered==Mapped.Accepted+Mapped.MapInactive+Mapped.GrassAbsent+Mapped.LightRejected+Mapped.PhysicalRejected+Mapped.ClearanceRejected+Mapped.Nonfinite);
    assert(!Rows.empty());G::TileTriangleMap Actual{{{-1,0},0}};
    auto Chosen=G::Select(Rows,{},-2.,2.,G::Residual(0),Actual);assert(!Chosen.empty()&&Chosen.size()<=G::MaxCells);
    assert(G::Select(Rows,{},-2.,2.,G::Residual(0),{}).empty());
    Actual.begin()->second=WildwoodStudio::HanamiBroadField::NearTriangleCap;
    assert(G::Select(Rows,{},-2.,2.,G::Residual(0),Actual).empty());
    for(unsigned Variant=0;Variant<2;++Variant){
        std::ifstream File(std::string(Argv[1])+"/Source"+std::to_string(Variant)+".bin",std::ios::binary);std::uint32_t Count=0;File.read(reinterpret_cast<char*>(&Count),sizeof Count);assert(File&&Count==3*Data.Part[Variant].Triangles);
        std::vector<C::Vertex> V;std::vector<unsigned> IX;
        for(unsigned K=0;K<Count;++K){double Raw[12]{};File.read(reinterpret_cast<char*>(Raw),sizeof Raw);assert(File);C::Vertex X;X.Position={Raw[0],Raw[1],Raw[2]};X.Tex={Raw[3],Raw[4]};X.Normal={Raw[5],Raw[6],Raw[7]};X.RootUV={Raw[8],Raw[9]};X.HeightOrdinal={Raw[10],Raw[11]};X.Tangent={1.,0.,0.};V.push_back(X);IX.push_back(K);}
        assert(File.peek()==std::ifstream::traits_type::eof());
        C::Source S;assert(C::Decode(Data.Part[Variant],V,IX,S)&&G::ExactSource(S,Variant));
        G::Candidate P{1,Variant,0,0,0.,0.,1.,.7,1.};
        I::RootIndex World;
        const auto Bed=G::Build(S,P,Variant,13,true,Bowl,Light,Patch,Clear,Clear,World);
        assert(Bed.Valid&&Bed.SubmittedTriangles==S.Triangles&&G::VerifyRow(Bed,Bed.Texels));
        I::RootIndex ReferenceIndex;
        const auto Ref=C::Build(S,0.,0.,P.Yaw,{0.,0.,1.},C::NearRoots,C::NearTriangles,Bowl,Light,Patch,Clear,Clear,ReferenceIndex);
        assert(Ref.Roots.size()==Bed.Accepted.size());
        for(std::size_t K=0;K<Ref.Roots.size();++K){const auto& R=Ref.Roots[K];assert(R.Ordinal==Bed.Accepted[K].Ordinal&&std::abs(R.BottomZ-Bed.Accepted[K].BottomZ)<1.e-8);}
        auto Stale=Bed.Texels;Stale[Bed.Accepted.front().Ordinal].Generation=12;assert(!G::VerifyRow(Bed,Stale));
        const auto Denied=G::Build(S,P,Variant,14,true,Bowl,Light,Patch,Clear,Clear,World);assert(!Denied.Valid);
        G::RowLease Lease{P.Id,13,0,unsigned(Bed.Accepted.size()),true,false};assert(!G::Commit(Lease,13,P.Id));
        Lease.VerifiedRoots=Lease.AcceptedRoots;assert(G::Commit(Lease,13,P.Id));
        std::printf("ACTUAL_PRIVATE_RAW_SOURCE_CPU variant=%u roots=%zu accepted=%zu source_triangles=%u height_error_m=%.9f no_gpu_or_optical=1\n",Variant,S.Blades.size(),Bed.Accepted.size(),Bed.SubmittedTriangles,Bed.MaxOffsetErrorM);
    }
}
