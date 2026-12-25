#include "WildwoodStudio/BermudaConformingSward.h"
#include <cassert>
using namespace WildwoodStudio;
namespace G=WildwoodStudio::Ecology::BermudaConformingSward;
namespace M=WildwoodStudio::Ecology::BermudaMicroPatch;
namespace I=WildwoodStudio::Ecology::BermudaOrganicBeds;
int main()
{
    // Synthetic geometry/callback fixture only. Actual source-buffer geometry
    // and renderer material/vertex factory must later be qualified independently.
    M::SourcePart Part;Part.Variant=0;Part.Triangles=3;Part.StaticRadiusM=.6;Part.ClearanceRadiusM=.603;
    Part.Roots={{0,{-.35,0.,-.35,0.}},{1,{0.,0.,0.,0.}},{2,{.35,0.,.35,0.}}};
    std::vector<G::Vertex> V;std::vector<unsigned> IX;
    for(auto R:Part.Roots){const auto O=R.OriginalOrdinal;const double X=R.Local.X;
        for(unsigned K=0;K<3;++K){const double H=K==0?0.:.08;const double Y=K==2?.04:0.;
            G::Vertex P;P.Position={X,Y,H};P.Normal={0.,1.,0.};P.Tangent={1.,0.,0.};P.Tex={.25*K,.5*K};
            P.RootUV={X,0.};P.HeightOrdinal={H,(O+.5)/4096.};IX.push_back(unsigned(V.size()));V.push_back(P);}}
    G::Source S;assert(G::Decode(Part,V,IX,S));
    auto Changed=IX;Changed[2]=3;G::Source Invalid;assert(!G::Decode(Part,V,Changed,Invalid));
    auto BadUV=V;BadUV[0].RootUV.U+=.01;assert(!G::Decode(Part,BadUV,IX,Invalid));
    const auto Flat=[](double,double){ForestArt::Site H;H.Valid=true;H.HeightM=1.;H.Moisture=.8;H.RockPotential=.05;H.DrainageDistanceM=20.;return H;};
    const auto Bowl=[&](double X,double Y){auto H=Flat(X,Y);H.HeightM+=.4*(X*X+Y*Y);return H;};
    const auto Light=[](double,double,const ForestArt::Site&){return .97;};const auto Patch=[](double,double){return .95;};
    const auto Clear=[](double,double,double){return true;};
    I::RootIndex Index;
    auto Out=G::Build(S,0.,0.,0.,{0.,0.,0.},3,3,Bowl,Light,Patch,Clear,Clear,Index);
    assert(Out.Roots.size()==3&&Out.Indices.size()==9&&Out.Vertices.size()==V.size());
    assert(Out.Roots[0].BottomZ>Out.Roots[1].BottomZ+.04);
    for(unsigned J=0;J<V.size();++J){const auto& A=V[J];const auto& B=Out.Vertices[J];assert(G::Near(B.Position.X,A.Position.X)&&G::Near(B.Position.Y,A.Position.Y)&&G::Near(B.Position.Z-Out.Roots[J/3].BottomZ,A.Position.Z)&&B.Tex.U==A.Tex.U&&B.HeightOrdinal.U==A.HeightOrdinal.U&&B.HeightOrdinal.V==A.HeightOrdinal.V&&B.RootUV.U==A.RootUV.U);}
    const auto Dup=G::Build(S,0.,0.,0.,{},3,3,Bowl,Light,Patch,Clear,Clear,Index);assert(Dup.Roots.empty()&&Dup.SpacingRejected==3);
    const auto Wet=[&](double X,double Y){auto H=Bowl(X,Y);H.Wet=X<-.1;return H;};
    const auto Obst=[](double X,double,double){return X<.1;};
    I::RootIndex Second;auto Mixed=G::Build(S,0.,0.,0.,{},3,3,Wet,Light,Patch,Obst,Clear,Second);
    assert(Mixed.Roots.size()==1&&Mixed.Roots[0].Ordinal==1&&Mixed.HabitatRejected==1&&Mixed.ClearanceRejected==1&&Mixed.Indices.size()==3);
    I::RootIndex Limited;auto Cap=G::Build(S,0.,0.,0.,{},3,1,Flat,Light,Patch,Clear,Clear,Limited);
    assert(Cap.Roots.size()==1&&Cap.Indices.size()==3&&Cap.BudgetRejected==2);
    I::RootIndex Rot;auto Turn=G::Build(S,10.,10.,ForestArt::Pi/2.,{8.,8.,0.},3,3,Flat,Light,Patch,Clear,Clear,Rot);
    assert(Turn.Roots.size()==3&&G::Near(Turn.Vertices[0].Position.X,2.)&&G::Near(Turn.Vertices[0].Position.Y,1.65)&&G::Near(Turn.Vertices[0].RootUV.U,2.)&&G::Near(Turn.Vertices[0].RootUV.V,1.65)&&G::Near(Turn.Vertices[0].Normal.X,-1.)&&G::Near(Turn.Vertices[0].Tangent.Y,1.));
}
