#include "../../Source/UnwrittenLands/WildwoodStudio/HanamiMappedBiome.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/StudioBiomePopulation.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/StudioAdaptiveField.h"
#include <cassert>
#include <cstdio>
namespace W=WildwoodStudio;namespace H=Unwritten::Hanami;namespace A=W::ForestArt;namespace WM=W::HanamiWoodlandMap;
// Diagnostic only. Existing approved source and current rooted map unchanged.
// Explicit young/mixed-stand habitat hypothesis independently of the old raw
// canopy prior: actual dry, lower-grade, draining, soil-rich sheltered benches.
// This is not native plant admission, no terrain modification, no visual claim.
static double SecondaryHabitat(const A::Site& R){
 if(!R.Valid||R.Wet||R.Channel||R.WaterDepthM<0.||R.WaterDepthM>.001||R.NormalZ<.90||R.Slope>=.44||R.RockPotential>=.56||R.Moisture<=.22||R.Moisture>=.97||R.Exposure>=.82||R.DrainageDistanceM<=3.)return 0.;
 return std::min({WM::Curve(.22,.43,R.Moisture),1.-WM::Curve(.88,.97,R.Moisture),1.-WM::Curve(.25,.44,R.Slope),1.-WM::Curve(.28,.56,R.RockPotential),WM::Curve(3.,8.,R.DrainageDistanceM),1.-WM::Curve(.60,.82,R.Exposure)});
}
static bool Area(const A::Site& P){return P.Biome.Active&&P.Biome.Closure>=.53&&P.Biome.Density>=.34&&P.CanopyPotential>=.35;}
// Pure projected mapped-community proposal: same actual conifer/aspen source
// targets as existing core plus lower canopy young transition, no claimed stock.
static A::Site Hypothesis(const A::Site& Old,const A::Site& Raw,double Meadow,double Cherry,double Broad,double Gap,double Age,bool Max){
 if(!Old.Biome.Active||Old.Biome.SignatureDistrictInterior>.42||Old.Biome.SignatureGroveIntent>.35||Old.Biome.SignatureCore>.18||Old.Biome.YoshinoShare>.26)return Old;
 const auto Existing=WM::Respond(Old,Raw,Meadow,Cherry,Max?1.:Broad,Max?0.:Gap,Age);
 const double Shield=(1.-WM::Curve(.015,.18,Meadow))*(1.-WM::Curve(.10,.42,Cherry));
 const double Physical=SecondaryHabitat(Raw);const double Stand=Max?1.:WM::Curve(.07,.42,Broad);const double Glade=Max?1.:1.-.85*WM::Curve(.73,.95,Gap);
 const double Wt=std::clamp(Physical*Shield*Stand*Glade,0.,1.);if(Wt<=Existing.Biome.WoodlandMapStrength)return Existing;
 auto Out=Old;auto& B=Out.Biome;B.WoodlandMapStrength=Wt;
 // Separate secondary canopy: younger real aspen-dominant edge/colony with
 // conifer successor; no hardwood/wetwood reclassification of old population.
 const double M=WM::Curve(.20,.78,Age),Pioneer=.39+.12*(1.-M),Wet=.04+.06*WM::Curve(.70,.94,Raw.Moisture),Hard=std::max(.13+.04*M,B.YoshinoShare),Conifer=1.-Pioneer-Wet-Hard;
 B.Conifer=WM::Lerp(B.Conifer,Conifer,Wt);B.Pioneer=WM::Lerp(B.Pioneer,Pioneer,Wt);B.Hardwood=WM::Lerp(B.Hardwood,Hard,Wt);B.Wetwood=WM::Lerp(B.Wetwood,Wet,Wt);B.Closure=WM::Lerp(B.Closure,.67+.21*M,Wt);B.Density=WM::Lerp(B.Density,.77+.17*M,Wt);B.Age=WM::Lerp(B.Age,.36+.46*M,Wt);Out.CanopyPotential=std::clamp(B.Closure*(B.Conifer+B.Pioneer+B.YoshinoShare),0.,1.);return Out;
}
int main(){
    for(std::uint64_t Seed:{UINT64_C(0x48414e414d493031),UINT64_C(0x48414e414d493032)}){
        W::TerrainRecipe T;T.Seed=Seed;T.Version=W::RosewaterTerrainVersion;T.HalfExtentM=256.;T.ReliefM=84.;T.MicroReliefM=.42;T.FineReliefM=.055;
        W::TerrainField Historical,Field;assert(Historical.Build(T));T.ContinuousDryValley=true;assert(Field.Build(T));const auto& Layout=Field.GetRosewaterLayout();
        const auto Source=[&](double X,double Y){return Field.SampleMesh(X,Y,1.);};const auto Walk=W::Rosewater::FindWalk(Layout,Source);assert(Walk.Found&&Walk.MeadowFound);
        const auto Pt=[](const W::Rosewater::Point& p){return H::Point{p.X,p.Y,p.Z};};H::RegionAnchors R;R.First={Pt(Walk.Approach),Pt(Walk.Grove),Pt(Walk.Bank),Pt(Walk.WetReach),Pt(Walk.Meadow),true,true,false,false,false};
        R.IslandCrown=Pt(Layout.IslandCrown);R.Ridge=Pt(Layout.Ridge);R.ActualIslandDry=H::Dry(Source(R.IslandCrown.X,R.IslandCrown.Y));R.ActualRidgeDry=H::Dry(Source(R.Ridge.X,R.Ridge.Y));const auto Outlet=Layout.Local(Layout.OutletSill.X,Layout.OutletSill.Y);
        for(double Offset:{6.,-6.,9.,-9.,12.,-12.}){const auto Pnt=Layout.World(Outlet.X+Offset,Outlet.Y);const auto Q=Source(Pnt.X,Pnt.Y);if(H::Dry(Q)){R.OutletBank={Pnt.X,Pnt.Y,Q.HeightM};R.ActualOutletDry=true;break;}}
        const auto Recipe=H::AuthorRosewaterInteriorCohorts(T,R,Layout,Source);assert(Recipe);W::BiomePopulation::Frozen Base,New,Repeat;assert(Base.Begin(*Recipe,T,H::YoshinoLineage,true)&&New.Begin(*Recipe,T,H::YoshinoLineage,true,true)&&Repeat.Begin(*Recipe,T,H::YoshinoLineage,true,true));assert(Base.Fingerprint()!=New.Fingerprint()&&Base.Seed(T.Seed)!=New.Seed(T.Seed)&&Repeat.Fingerprint()==New.Fingerprint()&&Repeat.Seed(T.Seed)==New.Seed(T.Seed));
        W::AdaptiveMesh Mesh;W::AdaptivePlan MP;W::PhysicalGroundRelief::Stats Macro;W::ForestHummocks::Stats Hummocks;assert(W::BuildStudioAdaptive(Field,Mesh,MP,W::StudioAdaptiveTriangleBudget,&Macro,nullptr,nullptr,&Hummocks,&Historical));
        const auto Physical=[&](double X,double Y){W::TerrainSample P;const auto Q=Mesh.Query(X,Y);if(!Q.Valid)return P;P.Valid=true;P.HeightM=Q.HeightM;P.WaterSurfaceM=Q.WaterM;P.WaterDepthM=Q.DepthM;P.Wet=Q.Wet;P.Channel=Q.Channel;P.NormalX=Q.NX;P.NormalY=Q.NY;P.NormalZ=Q.NZ;P.Slope=std::hypot(Q.NX,Q.NY)/Q.NZ;P.Moisture=Q.Moisture;P.Exposure=Q.Exposure;P.CanopyPotential=Q.Canopy;P.FernPotential=Q.Fern;P.RockPotential=Q.Rock;P.DrainageDistanceM=Q.DrainageM;return P;};
        const auto Old=[&](double X,double Y){return Base.Sample(Field,X,Y,Physical(X,Y),true);};const auto Candidate=[&](double X,double Y){return New.Sample(Field,X,Y,Physical(X,Y),true);};
        unsigned Dry=0,Wet=0,OldArea=0,CurrentArea=0,ExistingMax=0,SecondaryMax=0,SecondaryActual=0,Protected=0,PotentialSecondary=0,PotentialCurrent=0,StrongSecondary=0;
        for(int Y=-216;Y<=216;Y+=8)for(int X=-216;X<=216;X+=8){const auto P=Physical(X,Y);const auto Raw=A::FromTerrain(P);if(!Raw.Valid)continue;const auto B=Old(X,Y),C=Candidate(X,Y);if(Raw.Wet||Raw.Channel||Raw.WaterDepthM>.001){++Wet;continue;}++Dry;
          const auto S0=Recipe->Sample(Field,X,Y,P);double Meadow=0.,Cherry=0.;for(std::size_t I=0;I<S0.RegionCount;++I)for(std::size_t J=0;J<Recipe->Size;++J){const auto& D=Recipe->Regions[J].Definition;if(D.RegionId!=S0.RegionWeights[I].RegionId)continue;const double WT=S0.RegionWeights[I].Weight;if(D.RegionId==0x48410114u)Meadow=std::max(Meadow,WT);if(D.Accent.LineageId==H::YoshinoLineage&&D.Accent.ShareOfHardwood>=.95)Cherry=std::max(Cherry,WT);}
          const double Broad=A::Region(X,Y,53.,Base.Fingerprint(),UINT64_C(0x574f4f4442524f41)),Gap=A::Region(X,Y,18.,Base.Fingerprint(),UINT64_C(0x574f4f44474c4144)),Age=A::Region(X,Y,37.,Base.Fingerprint(),UINT64_C(0x574f4f4441474531));
          const auto Verify=WM::Respond(B,Raw,Meadow,Cherry,Broad,Gap,Age);assert(Verify.Biome.WoodlandMapStrength==C.Biome.WoodlandMapStrength&&Verify.CanopyPotential==C.CanopyPotential);const auto M=WM::Respond(B,Raw,Meadow,Cherry,1.,0.,Age);const auto N=Hypothesis(B,Raw,Meadow,Cherry,Broad,Gap,Age,true);const auto S=Hypothesis(B,Raw,Meadow,Cherry,Broad,Gap,Age,false);OldArea+=Area(B);CurrentArea+=Area(C);ExistingMax+=Area(M);SecondaryMax+=Area(N);SecondaryActual+=Area(S);PotentialSecondary+=SecondaryHabitat(Raw)>=.55;PotentialCurrent+=WM::Strength(Raw,0.,0.,1.,0.)>=.55;StrongSecondary+=S.Biome.WoodlandMapStrength>=.55;
          if(B.Biome.SignatureDistrictInterior>.42||B.Biome.SignatureGroveIntent>.35||B.Biome.SignatureCore>.18||std::hypot(X-Walk.Meadow.X,Y-Walk.Meadow.Y)<6.){++Protected;assert(M.Biome.WoodlandMapStrength==0.&&N.Biome.WoodlandMapStrength==0.&&S.Biome.WoodlandMapStrength==0.);}
        }
        assert(Dry>0&&Wet>0&&Protected>0&&CurrentArea>=OldArea&&ExistingMax>=CurrentArea);
        std::printf("WOODLAND_CAPACITY seed=%llu dry=%u wet=%u protected=%u original=%u proven=%u maximum_current_habitat=%u secondary_habitat_potential=%u current_habitat_potential=%u secondary_maximum=%u secondary_spatial_hypothesis=%u secondary_strong=%u original_fraction=%.6f proven_fraction=%.6f max_current_fraction=%.6f secondary_max_fraction=%.6f secondary_spatial_fraction=%.6f native=0 hypothesis_only=1\n",static_cast<unsigned long long>(Seed),Dry,Wet,Protected,OldArea,CurrentArea,ExistingMax,PotentialSecondary,PotentialCurrent,SecondaryMax,SecondaryActual,StrongSecondary,double(OldArea)/Dry,double(CurrentArea)/Dry,double(ExistingMax)/Dry,double(SecondaryMax)/Dry,double(SecondaryActual)/Dry);std::fflush(stdout);
    }
}
