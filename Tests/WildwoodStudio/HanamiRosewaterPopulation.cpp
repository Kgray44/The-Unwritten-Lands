#include "HanamiMappedBiome.h"
#include "StudioBiomePopulation.h"
#include "StudioAdaptiveField.h"
#include <cstdio>
#include <map>
#include <cassert>
namespace W=WildwoodStudio;namespace H=Unwritten::Hanami;namespace A=W::ForestArt;
int main(){
    W::TerrainRecipe T;T.Seed=0x48414e414d493031ull;T.Version=W::RosewaterTerrainVersion;T.HalfExtentM=256.;T.ReliefM=84.;T.MicroReliefM=.42;T.FineReliefM=.055;
    W::TerrainField F;assert(F.Build(T));const auto& L=F.GetRosewaterLayout();
    const auto Source=[&](double X,double Y){return F.SampleMesh(X,Y,1.);};
    const auto PW=W::Rosewater::FindWalk(L,Source);assert(PW.Found&&PW.MeadowFound);
    const auto Pt=[](const W::Rosewater::Point& P){return H::Point{P.X,P.Y,P.Z};};
    H::RegionAnchors R;R.First.Approach=Pt(PW.Approach);R.First.Grove=Pt(PW.Grove);R.First.Bank=Pt(PW.Bank);R.First.WetReach=Pt(PW.WetReach);R.First.Meadow=Pt(PW.Meadow);R.First.Found=PW.Found;R.First.MeadowFound=PW.MeadowFound;
    R.IslandCrown=Pt(L.IslandCrown);R.Ridge=Pt(L.Ridge);R.ActualIslandDry=H::Dry(Source(R.IslandCrown.X,R.IslandCrown.Y));R.ActualRidgeDry=H::Dry(Source(R.Ridge.X,R.Ridge.Y));
    const auto O=L.Local(L.OutletSill.X,L.OutletSill.Y);for(double Offset:{6.,-6.,9.,-9.,12.,-12.}){const auto P=L.World(O.X+Offset,O.Y);const auto Q=Source(P.X,P.Y);if(H::Dry(Q)){R.OutletBank={P.X,P.Y,Q.HeightM};R.ActualOutletDry=true;break;}}
    const auto Recipe=H::AuthorRosewaterMap(T,R,Source);assert(Recipe);W::BiomePopulation::Frozen Population;assert(Population.Begin(*Recipe,T,H::YoshinoLineage));
    W::AdaptiveMesh Mesh;W::AdaptivePlan MP;assert(W::BuildStudioAdaptive(F,Mesh,MP));
    const auto Sample=[&](double X,double Y){
        W::TerrainSample P;const auto Q=Mesh.Query(X,Y);if(!Q.Valid)return A::Site{};
        P.Valid=true;P.HeightM=Q.HeightM;P.WaterSurfaceM=Q.WaterM;P.WaterDepthM=Q.DepthM;P.Wet=Q.Wet;P.Channel=Q.Channel;
        P.NormalX=Q.NX;P.NormalY=Q.NY;P.NormalZ=Q.NZ;P.Slope=std::hypot(Q.NX,Q.NY)/Q.NZ;
        P.Moisture=Q.Moisture;P.Exposure=Q.Exposure;P.CanopyPotential=Q.Canopy;P.FernPotential=Q.Fern;P.RockPotential=Q.Rock;P.DrainageDistanceM=Q.DrainageM;
        return Population.Sample(F,X,Y,P);
    };
    A::CrownMetrics M{{10.050,10.137,7.001},{5.304,3.927,2.764}};M.CC0Production=true;M.SpatialLayers=true;M.GeologicalLayers=true;M.Yoshino=true;
    M.Scans[unsigned(A::Role::Yoshino)][0]={13.67588135,13.84561401,8.462453};M.YoshinoProxyRadiusM=.11;M.YoshinoProxyHalfHeightM=.18;M.YoshinoProxyEmbedM=.06;
    const auto Distance=[](double X,double Y,const H::Point& P,const H::Point& Q){const double DX=Q.X-P.X,DY=Q.Y-P.Y;const double U=std::clamp(((X-P.X)*DX+(Y-P.Y)*DY)/(DX*DX+DY*DY),0.,1.);return std::hypot(X-P.X-U*DX,Y-P.Y-U*DY);};
    const auto Clear=[&](const A::Placement& V){if(std::hypot(V.X-R.First.Approach.X,V.Y-R.First.Approach.Y)<=2.+V.HeelRadiusM)return false;return (V.Interaction!=A::Contact::Trunk&&V.Interaction!=A::Contact::Obstacle) || (Distance(V.X,V.Y,R.First.Approach,R.First.Grove)>=.9+V.HeelRadiusM&&Distance(V.X,V.Y,R.First.Grove,R.First.Bank)>=.9+V.HeelRadiusM);};
    const auto Seed=Population.Seed(T.Seed);
    const auto Inspect=[&](const char* Label,H::Point P){
        const auto S=Sample(P.X,P.Y);
        const auto C=Recipe->Sample(F,P.X,P.Y,Source(P.X,P.Y)).Ecology;
        std::printf("SITE %s xy=%.3f,%.3f drainage=%.3f slope=%.3f density=%.3f closure=%.3f spruce=%.3f pioneer=%.3f hardwood=%.3f cherry=%.3f families",Label,P.X,P.Y,S.DrainageDistanceM,S.Slope,S.Biome.Density,S.Biome.Closure,S.Biome.Conifer,S.Biome.Pioneer,S.Biome.Hardwood,S.Biome.YoshinoShare);
        for(unsigned I=0;I<C.Weights.size();++I)std::printf(" %u:%.3f",I,C.Weights[I]);std::puts("");
        unsigned count=0,basic=0,selected=0,chosen=0,seat=0,ring=0,clear=0,noSlope=0,noDrain=0,ringSlope=0,ringDrain=0,ringDelta=0,ringWet=0;
        for(int J=int(std::floor((P.Y-18.)/5.3))-1;J<=int(std::floor((P.Y+18.)/5.3))+1;++J)
        for(int I=int(std::floor((P.X-18.)/5.3))-1;I<=int(std::floor((P.X+18.)/5.3))+1;++I){
            const auto K=A::Key(I,J,Seed,0xF023ull);const double GX=(I+.5)*5.3+(J%2!=0?.5*5.3:0.),GY=(J+.5)*5.3;
            const double X=GX+1.8*(A::Unit(K^1ull)-.5)+2.6*(A::Region(GX,GY,19.,Seed,0x7a3aull)-.5),Y=GY+1.8*(A::Unit(K^2ull)-.5)+2.6*(A::Region(GX,GY,19.,Seed,0x7a3bull)-.5);
            if(std::hypot(X-P.X,Y-P.Y)>15.)continue;
            ++count;const auto Z=Sample(X,Y);if(!A::Safe(Z,.60,1.9)||Z.Wet||Z.WaterDepthM>.001)continue;++basic;
            const double Ch=Z.Biome.YoshinoShare,Ad=Z.Biome.Conifer+Z.Biome.Pioneer+Ch;
            if(Ad<=0.||A::Unit(K^3ull)>std::clamp(Z.Biome.Density*Ad*(.55+.45*Z.Biome.Closure),0.,.98))continue;++selected;
            const double B=Z.Biome.Pioneer/Ad,U=A::Unit(K^4ull);
            if(!(Ch>0.&&U>=B&&U<B+Ch/Ad))continue;++chosen;
            if(!A::Safe(Z,.26,3.)){noSlope+=Z.Slope>.26;noDrain+=Z.DrainageDistanceM<3.;continue;}++seat;
            bool OK=true;for(unsigned Q=0;Q<8;++Q){const double Angle=Q*A::Pi/4.;const auto N=Sample(X+.35*std::cos(Angle),Y+.35*std::sin(Angle));if(!A::Safe(N,.26,3.)||N.Wet||N.WaterDepthM>.001||std::abs(N.HeightM-Z.HeightM)>.11){OK=false;ringSlope+=N.Slope>.26;ringDrain+=N.DrainageDistanceM<3.;ringDelta+=std::abs(N.HeightM-Z.HeightM)>.11;ringWet+=N.Wet||N.WaterDepthM>.001;}}
            if(!OK)continue;++ring;A::Placement V{};V.X=X;V.Y=Y;V.Interaction=A::Contact::Trunk;V.HeelRadiusM=.60;if(Clear(V))++clear;
        }
        std::printf("CANDIDATES %s total=%u basic=%u selected=%u chosen=%u seat=%u ring=%u clear=%u slopeFail=%u drainageFail=%u ringSlope=%u ringDrain=%u ringDelta=%u ringWet=%u\n",Label,count,basic,selected,chosen,seat,ring,clear,noSlope,noDrain,ringSlope,ringDrain,ringDelta,ringWet);
    };
    Inspect("Approach",R.First.Approach);Inspect("Grove",R.First.Grove);Inspect("Bank",R.First.Bank);
    std::map<std::uint64_t,A::Placement> Trees;
    const int TX=int(std::floor(R.First.Grove.X/A::TileM)),TY=int(std::floor(R.First.Grove.Y/A::TileM));
    for(int Y=TY-3;Y<=TY+3;++Y)for(int X=TX-3;X<=TX+3;++X){const auto Plan=A::PlanTile(Population.Seed(T.Seed),X,Y,Sample,Clear,&M,false,true,true,true);for(const auto& P:Plan.Items)if(A::Mature(P.Kind))Trees.emplace(P.Id,P);}
    unsigned TotalCherry=0;for(const auto& P:Trees)TotalCherry+=P.second.Kind==A::Role::Yoshino;
    const auto Check=[&](const char* Label,H::Point P){unsigned Cherry=0,Conifer=0,Aspen=0;double Nearest=1.e9;
        for(const auto& I:Trees){const auto& V=I.second;const double D=std::hypot(P.X-V.X,P.Y-V.Y);if(V.Kind==A::Role::Yoshino)Nearest=std::min(Nearest,D);if(D<=15.){Cherry+=V.Kind==A::Role::Yoshino;Conifer+=V.Kind==A::Role::Spruce;Aspen+=V.Kind==A::Role::Aspen;}}
        const auto S=Sample(P.X,P.Y);std::printf("ROSEWATER_POPULATION %s cherry15=%u spruce15=%u aspen15=%u nearest_cherry_m=%.4f mapped_signature=%.6f canopy=%.6f physical_moisture=%.6f\n",Label,Cherry,Conifer,Aspen,Nearest,S.Biome.YoshinoShare,S.CanopyPotential,S.Moisture);return std::pair{Cherry,Conifer+Aspen};};
    const auto Approach=Check("Approach",R.First.Approach),Grove=Check("Grove",R.First.Grove),Bank=Check("Bank",R.First.Bank);
    std::printf("ROSEWATER_POPULATION total_planned_mature=%zu actual_source_metrics_cherry=%u native_registered=0 optical=0\n",Trees.size(),TotalCherry);
    return TotalCherry&&Grove.first&&Bank.first&&(Approach.second||Grove.second||Bank.second)?0:2;
}

