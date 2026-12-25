#include "../../../Source/UnwrittenLands/WildwoodStudio/StudioAdaptiveField.h"
#include <cassert>
#include <cmath>
#include <iostream>
#include <map>
#include <string>
#include <utility>
using namespace WildwoodStudio;

static void CheckTopology(const AdaptiveMesh& M,const AdaptivePlan& P)
{
    assert(P.Valid()&&M.Indices().size()==P.Triangles*3&&M.CellFaceOffsets().size()==P.Cell.size()+1);
    const auto& V=M.Vertices();const auto& I=M.Indices();
    std::map<std::pair<std::uint32_t,std::uint32_t>,unsigned> Edges;
    double Area=0.;
    for(std::size_t K=0;K<I.size();K+=3){
        const auto A=I[K],B=I[K+1],C=I[K+2];
        assert(A<V.size()&&B<V.size()&&C<V.size());
        for(const auto& Edge:{std::pair{A,B},std::pair{B,C},std::pair{C,A}}){
            const auto Key=std::minmax(Edge.first,Edge.second);
            ++Edges[{Key.first,Key.second}];
        }
        const double U=(M.X(V[B])-M.X(V[A]))*(M.Y(V[C])-M.Y(V[A]))-
                       (M.X(V[C])-M.X(V[A]))*(M.Y(V[B])-M.Y(V[A]));
        assert(U<0.);Area-=U*.5;
        const double X=(M.X(V[A])+M.X(V[B])+M.X(V[C]))/3.;
        const double Y=(M.Y(V[A])+M.Y(V[B])+M.Y(V[C]))/3.;
        const auto Q=M.Query(X,Y);assert(Q.Valid&&Q.Face==K/3);
        assert(std::abs(Q.HeightM-(double(V[A].HeightM)+V[B].HeightM+V[C].HeightM)/3.)<1.e-6);
        assert(std::abs(Q.WaterM-(double(V[A].WaterM)+V[B].WaterM+V[C].WaterM)/3.)<1.e-6);
        assert(std::abs(Q.Moisture-(double(V[A].Moisture)+V[B].Moisture+V[C].Moisture)/3.)<1.e-6);
        assert(Q.NZ>0&&std::abs(std::sqrt(Q.NX*Q.NX+Q.NY*Q.NY+Q.NZ*Q.NZ)-1.)<1.e-7);
    }
    assert(std::abs(Area-double(P.Width)*P.Width)<1.e-8);
    const int Bound=P.Width*8;
    for(const auto& Pair:Edges){
        const auto& A=V[Pair.first.first];const auto& B=V[Pair.first.second];
        const bool Boundary=(A.X8==0&&B.X8==0)||(A.X8==Bound&&B.X8==Bound)||(A.Y8==0&&B.Y8==0)||(A.Y8==Bound&&B.Y8==Bound);
        assert(Pair.second==(Boundary?1u:2u)); // No unmatched interior T junction or duplicate face.
        const auto Q=M.Query((M.X(A)+M.X(B))*.5,(M.Y(A)+M.Y(B))*.5);
        assert(Q.Valid&&std::abs(Q.HeightM-(double(A.HeightM)+B.HeightM)*.5)<1.e-6);
    }
    for(const auto& A:V){
        const auto Q=M.Query(M.X(A),M.Y(A));assert(Q.Valid);
        assert(std::abs(Q.HeightM-A.HeightM)<1.e-6);
        assert(std::abs(Q.WaterM-A.WaterM)<1.e-6);
    }
}
static void Synthetic()
{
    std::vector<AdaptiveIntent> Intent(16);
    Intent[5]={90,95};Intent[6]={80,-1};Intent[9]={70,-1};Intent[10]={60,-1};
    const auto P=MakeAdaptivePlan(4,Intent,250);
    assert(P.Valid()&&P.Levels[0]>0&&P.Levels[1]>0&&P.Levels[2]>0);
    const auto P2=MakeAdaptivePlan(4,Intent,250);assert(P.Cell==P2.Cell&&P.Triangles==P2.Triangles);
    AdaptiveMesh M;
    assert(M.Build(P,[](double X,double Y,AdaptiveVertex& A){
        A.HeightM=float(.18*X+.11*Y+.08*std::sin(7.*X)*std::sin(5.*Y));
        A.WaterM=float(.02*Y);A.DrainageM=2.f;A.Moisture=float((X+2.)/4.);return true;
    }));
    assert(M.ClassifyHabitat([&](const AdaptiveVertex& V,AdaptiveHabitat& H){H.Moisture=float((M.X(V)+2.)/4.);return true;}));
    const auto Before=M.Query(.1,.2);
    assert(!M.ClassifyHabitat([](const AdaptiveVertex&,AdaptiveHabitat& H){H.Moisture=2.f;return true;}));
    const auto After=M.Query(.1,.2);assert(Before.HeightM==After.HeightM&&Before.Moisture==After.Moisture);
    CheckTopology(M,P);
    const auto Tight=MakeAdaptivePlan(4,Intent,44);assert(Tight.Valid()&&Tight.Triangles<=44);
    assert(!MakeAdaptivePlan(4,Intent,31).Valid());
    auto Malformed=P;Malformed.Cell[0]=255;
    assert(!Malformed.Valid());
    std::cout<<"ADAPTIVE SYNTHETIC vertices="<<M.Vertices().size()<<" triangles="<<P.Triangles
             <<" coarse="<<P.Levels[0]<<" half="<<P.Levels[1]<<" quarter="<<P.Levels[2]<<" topology=PASS\n";
}
static void FineAuthority()
{
    TerrainRecipe R;R.HalfExtentM=96.;R.CellM=4.;R.ChannelThresholdM2=1200.;
    TerrainField A,B;assert(A.Build(R));R.FineReliefM=.055;assert(B.Build(R));
    unsigned Dry=0,Wet=0;double Maximum=0.;
    for(int Y=-92;Y<=92;Y+=4)for(int X=-92;X<=92;X+=4){
        const auto U=A.SurfaceSample(double(X)+.11,double(Y)+.37),V=B.SurfaceSample(double(X)+.11,double(Y)+.37);
        assert(U.Valid&&V.Valid&&std::abs(V.FineHeightM)<=.055+1.e-12);
        assert(std::abs((V.HeightM-U.HeightM)-V.FineHeightM)<1.e-10);
        assert(U.WaterSurfaceM==V.WaterSurfaceM);
        if(U.Wet||U.Channel||U.DrainageDistanceM<1.5){assert(V.FineHeightM==0.);++Wet;}
        else if(std::abs(V.FineHeightM)>1.e-6){++Dry;Maximum=std::max(Maximum,std::abs(V.FineHeightM));}
    }
    assert(Dry>0&&Wet>0&&Maximum<=.055+1.e-12);
    std::cout<<"ADAPTIVE FINE dry_samples="<<Dry<<" protected_samples="<<Wet<<" max_abs_m="<<Maximum<<" authority=PASS\n";
}
static void ActualSmallField()
{
    TerrainRecipe R;R.HalfExtentM=96.;R.CellM=4.;R.ChannelThresholdM2=1200.;R.FineReliefM=.055;
    TerrainField F;assert(F.Build(R));AdaptiveMesh M;AdaptivePlan P;
    assert(BuildStudioAdaptive(F,M,P,150'000));
    assert(P.Levels[1]>0&&P.Levels[2]>0);
    CheckTopology(M,P);
    std::cout<<"ADAPTIVE SMALL_ACTUAL cells="<<P.Cell.size()<<" vertices="<<M.Vertices().size()
             <<" triangles="<<P.Triangles<<" levels="<<P.Levels[0]<<","<<P.Levels[1]<<","<<P.Levels[2]<<" topology=PASS\n";
}
static void FullActualPlan()
{
    TerrainRecipe R;R.HalfExtentM=256.;R.CellM=4.;R.FineReliefM=.055;
    TerrainField F;assert(F.Build(R));
    const auto Intent=StudioAdaptiveIntents(F,512);
    const auto P=MakeAdaptivePlan(512,Intent,StudioAdaptiveTriangleBudget);
    assert(P.Valid()&&P.Levels[1]>0&&P.Levels[2]>0);
    assert(P.Levels[0]+P.Levels[1]+P.Levels[2]==512u*512u);
    // Euler upper bound for a single conforming rectangular triangulation:
    // outer boundary <=4*512*4 segments, V=(F+B+2)/2.
    const auto Upper=(P.Triangles+8192u+2u)/2u;
    const auto PortableBytes=Upper*sizeof(AdaptiveVertex)+P.Triangles*3*sizeof(std::uint32_t)+(P.Cell.size()+1)*sizeof(std::size_t);
    std::cout<<"ADAPTIVE FULL_PLAN cells="<<P.Cell.size()<<" triangles="<<P.Triangles<<" levels="<<P.Levels[0]<<","<<P.Levels[1]<<","<<P.Levels[2]
             <<" vertex_upper_bound="<<Upper<<" portable_bytes_upper_bound="<<PortableBytes<<" actual_mesh_not_built=1\\n";
}
int main(int Argc,char** Argv)
{
    Synthetic();FineAuthority();
    if(Argc==2&&std::string(Argv[1])=="--actual-field")ActualSmallField();
    if(Argc==2&&std::string(Argv[1])=="--full-plan")FullActualPlan();
    return 0;
}
