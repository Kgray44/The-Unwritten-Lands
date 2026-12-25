#include "HanamiMappedBiome.h"
#include "StudioBiomePopulation.h"
#include "StudioAdaptiveField.h"
#include <cstdio>
#include <map>
#include <unordered_map>
#include <bit>
#include <chrono>
#include <string_view>
#include <cassert>
namespace W=WildwoodStudio;namespace H=Unwritten::Hanami;namespace A=W::ForestArt;
int main(int argc,char** argv){
    const bool Seed32=argc==2&&std::string_view(argv[1])=="--seed32";if(argc>2||(argc==2&&!Seed32))return 2;
    W::TerrainRecipe T;T.Seed=Seed32?0x48414e414d493032ull:0x48414e414d493031ull;T.Version=W::RosewaterTerrainVersion;T.HalfExtentM=256.;T.ReliefM=84.;T.MicroReliefM=.42;T.FineReliefM=.055;
    W::TerrainField F;assert(F.Build(T));const auto& L=F.GetRosewaterLayout();
    const auto Source=[&](double X,double Y){return F.SampleMesh(X,Y,1.);};
    const auto PW=W::Rosewater::FindWalk(L,Source);assert(PW.Found&&PW.MeadowFound);
    const auto Pt=[](const W::Rosewater::Point& P){return H::Point{P.X,P.Y,P.Z};};
    H::RegionAnchors R;R.First.Approach=Pt(PW.Approach);R.First.Grove=Pt(PW.Grove);R.First.Bank=Pt(PW.Bank);R.First.WetReach=Pt(PW.WetReach);R.First.Meadow=Pt(PW.Meadow);R.First.Found=PW.Found;R.First.MeadowFound=PW.MeadowFound;
    R.IslandCrown=Pt(L.IslandCrown);R.Ridge=Pt(L.Ridge);R.ActualIslandDry=H::Dry(Source(R.IslandCrown.X,R.IslandCrown.Y));R.ActualRidgeDry=H::Dry(Source(R.Ridge.X,R.Ridge.Y));
    const auto O=L.Local(L.OutletSill.X,L.OutletSill.Y);for(double Offset:{6.,-6.,9.,-9.,12.,-12.}){const auto P=L.World(O.X+Offset,O.Y);const auto Q=Source(P.X,P.Y);if(H::Dry(Q)){R.OutletBank={P.X,P.Y,Q.HeightM};R.ActualOutletDry=true;break;}}
    const auto Recipe=H::AuthorRosewaterInteriorCohorts(T,R,L,Source);if(!Recipe){std::printf("HANAMI_BLOOM_V7_GATE seed=%llx recipe_failed=1 native=0 optical=0\n",static_cast<unsigned long long>(T.Seed));return 2;}W::BiomePopulation::Frozen Population;assert(Population.Begin(*Recipe,T,H::YoshinoLineage,true));
    const auto Prev=H::AuthorRosewaterConnectedGroves(T,R,L,Source);assert(Prev&&Prev->Fingerprint(T)==Recipe->Fingerprint(T));W::BiomePopulation::Frozen Previous;assert(Previous.Begin(*Prev,T,H::YoshinoLineage,true)&&Previous.Fingerprint()!=Population.Fingerprint()&&Previous.Seed(T.Seed)==Population.Seed(T.Seed));
    W::AdaptiveMesh Mesh;W::AdaptivePlan MP;assert(W::BuildStudioAdaptive(F,Mesh,MP));
    const auto Physical=[&](double X,double Y){
        W::TerrainSample P;const auto Q=Mesh.Query(X,Y);if(!Q.Valid)return W::TerrainSample{};
        P.Valid=true;P.HeightM=Q.HeightM;P.WaterSurfaceM=Q.WaterM;P.WaterDepthM=Q.DepthM;P.Wet=Q.Wet;P.Channel=Q.Channel;
        P.NormalX=Q.NX;P.NormalY=Q.NY;P.NormalZ=Q.NZ;P.Slope=std::hypot(Q.NX,Q.NY)/Q.NZ;
        P.Moisture=Q.Moisture;P.Exposure=Q.Exposure;P.CanopyPotential=Q.Canopy;P.FernPotential=Q.Fern;P.RockPotential=Q.Rock;P.DrainageDistanceM=Q.DrainageM;
        return P;
    };
    A::CrownMetrics M{{10.050,10.137,7.001},{5.304,3.927,2.764}};M.CC0Production=true;M.SpatialLayers=true;M.GeologicalLayers=true;M.Yoshino=true;
    M.Scans[unsigned(A::Role::Yoshino)][0]={13.67588135,13.84561401,8.462453};M.YoshinoProxyRadiusM=.11;M.YoshinoProxyHalfHeightM=.18;M.YoshinoProxyEmbedM=.06;M.YoshinoRootedMicrocells=true;M.YoshinoConnectedGroves=true;M.YoshinoInteriorCohorts=true;M.YoshinoLandmark=true;M.YoshinoLandmarkX=L.IslandCrown.X;M.YoshinoLandmarkY=L.IslandCrown.Y;
    const auto Distance=[](double X,double Y,const H::Point& P,const H::Point& Q){const double DX=Q.X-P.X,DY=Q.Y-P.Y;const double U=std::clamp(((X-P.X)*DX+(Y-P.Y)*DY)/(DX*DX+DY*DY),0.,1.);return std::hypot(X-P.X-U*DX,Y-P.Y-U*DY);};
    const auto Clear=[&](const A::Placement& V){if(std::hypot(V.X-R.First.Approach.X,V.Y-R.First.Approach.Y)<=2.+V.HeelRadiusM)return false;return (V.Interaction!=A::Contact::Trunk&&V.Interaction!=A::Contact::Obstacle) || (Distance(V.X,V.Y,R.First.Approach,R.First.Grove)>=.9+V.HeelRadiusM&&Distance(V.X,V.Y,R.First.Grove,R.First.Bank)>=.9+V.HeelRadiusM);};
    struct Coord{std::uint64_t X,Y;bool operator==(const Coord&)const=default;};
    struct Hash{std::size_t operator()(Coord K)const{return std::size_t(A::Mix(K.X^A::Mix(K.Y)));}};
    std::unordered_map<Coord,A::Site,Hash> Cache;
    const auto Sample=[&](double X,double Y){const Coord K{std::bit_cast<std::uint64_t>(X),std::bit_cast<std::uint64_t>(Y)};
        if(const auto I=Cache.find(K);I!=Cache.end())return I->second;
        auto S=Population.Sample(F,X,Y,Physical(X,Y));Cache.emplace(K,S);return S;};
    struct Stats{std::uint64_t Dry=0,Rooting=0,StrictCherry=0,Spruce=0,Aspen=0,Cherry=0,Other=0,CoreMature=0,CoreCherry=0;
        double WeightedDryM2=0,WeightedRootableM2=0,WeightedStrictSeatM2=0,WeightedCanopySum=0,WeightedSignatureSum=0,WeightedCoreSum=0,WeightedTrees=0,WeightedCherry=0,CrownEnvelopeM2=0;};
    std::map<std::uint32_t,Stats> StatsByRegion;
    struct TreePoint{double X,Y;};std::map<std::uint32_t,std::vector<TreePoint>> CherrySites;
    for(std::size_t I=0;I<Recipe->Size;++I)StatsByRegion.try_emplace(Recipe->Regions[I].Definition.RegionId);
    const auto RegionAt=[&](double X,double Y,const W::TerrainSample& P){
        const auto Rcp=Recipe->Sample(F,X,Y,P);
        return Rcp;
    };
    const auto Dominant=[](const W::BiomeRecipe::Eco::Sample& Rcp){
        std::uint32_t Id=0;double Weight=-1.;for(std::size_t I=0;I<Rcp.RegionCount;++I){const auto& B=Rcp.RegionWeights[I];if(B.Weight>Weight||(B.Weight==Weight&&B.RegionId<Id)){Id=B.RegionId;Weight=B.Weight;}}return Id;};
    const auto CorrectSeat=[&](double X,double Y,const A::Site& S){
        if(!A::Safe(S,.26,3.)||S.Wet||S.WaterDepthM>.001)return false;
        for(unsigned I=0;I<8;++I){const double Angle=I*A::Pi/4.;const auto Hh=Sample(X+.35*std::cos(Angle),Y+.35*std::sin(Angle));
            if(!A::Safe(Hh,.26,3.)||Hh.Wet||Hh.WaterDepthM>.001||std::abs(Hh.HeightM-S.HeightM)>.11)return false;}
        return true;
    };
    unsigned Invalid=0,Water=0;constexpr double SurveyStep=4.;const double Area=SurveyStep*SurveyStep;
    for(double Y=-T.HalfExtentM+SurveyStep*.5;Y<T.HalfExtentM;Y+=SurveyStep)
      for(double X=-T.HalfExtentM+SurveyStep*.5;X<T.HalfExtentM;X+=SurveyStep){
        const auto P=Physical(X,Y);const auto Rcp=RegionAt(X,Y,P);
        if(Rcp.State==W::BiomeRecipe::Eco::Status::Water){++Water;continue;}
        if(Rcp.State!=W::BiomeRecipe::Eco::Status::Dry){++Invalid;continue;}
        const auto S=Sample(X,Y);const auto D=Dominant(Rcp);assert(D&&StatsByRegion.contains(D));
        auto& C=StatsByRegion.at(D);++C.Dry;
        const bool Rootable=A::Safe(S,.60,1.9)&&!S.Wet&&S.WaterDepthM<=.001;
        const bool StrictSeat=CorrectSeat(X,Y,S);
        C.Rooting+=Rootable;C.StrictCherry+=StrictSeat&&S.Biome.YoshinoShare>0.;
        double Sum=0.;for(std::size_t I=0;I<Rcp.RegionCount;++I){
            const auto& V=Rcp.RegionWeights[I];assert(StatsByRegion.contains(V.RegionId));auto& Wgt=StatsByRegion.at(V.RegionId);
            Wgt.WeightedDryM2+=Area*V.Weight;if(Rootable)Wgt.WeightedRootableM2+=Area*V.Weight;if(StrictSeat)Wgt.WeightedStrictSeatM2+=Area*V.Weight;Wgt.WeightedCanopySum+=Area*V.Weight*S.CanopyPotential;Wgt.WeightedSignatureSum+=Area*V.Weight*S.Biome.YoshinoShare;Wgt.WeightedCoreSum+=Area*V.Weight*S.Biome.SignatureCore;Sum+=V.Weight;
        }assert(std::abs(Sum-1.)<.00001);
      }
    const auto Start=std::chrono::steady_clock::now();
    std::map<std::uint64_t,A::Placement> Trees;
    const int Lo=int(std::floor(-T.HalfExtentM/A::TileM)),Hi=int(std::ceil(T.HalfExtentM/A::TileM));
    for(int Y=Lo;Y<Hi;++Y){
      for(int X=Lo;X<Hi;++X){const auto Plan=A::PlanTile(Population.Seed(T.Seed),X,Y,Sample,Clear,&M,false,true,true,true);
        for(const auto& P:Plan.Items)if(A::Mature(P.Kind)){
            assert(A::Owns(P,X,Y)&&Trees.emplace(P.Id,P).second);
            const auto S=Sample(P.X,P.Y);assert(A::Safe(S,.60,1.9)&&!S.Wet&&S.WaterDepthM<=.001&&Clear(P)&&A::BiomeAdmits(S,P));
            if(P.Kind==A::Role::Yoshino)assert(CorrectSeat(P.X,P.Y,S));
            const auto Rcp=RegionAt(P.X,P.Y,Physical(P.X,P.Y));const auto D=Dominant(Rcp);assert(D&&StatsByRegion.contains(D));
            auto& C=StatsByRegion.at(D);C.Spruce+=P.Kind==A::Role::Spruce;C.Aspen+=P.Kind==A::Role::Aspen;C.Cherry+=P.Kind==A::Role::Yoshino;C.Other+=P.Kind!=A::Role::Spruce&&P.Kind!=A::Role::Aspen&&P.Kind!=A::Role::Yoshino;
            for(std::size_t I=0;I<Rcp.RegionCount;++I){const auto& V=Rcp.RegionWeights[I];auto& Wgt=StatsByRegion.at(V.RegionId);Wgt.WeightedTrees+=V.Weight;if(P.Kind==A::Role::Yoshino)Wgt.WeightedCherry+=V.Weight;if(V.RegionId==D&&V.Weight>=.67){++C.CoreMature;C.CoreCherry+=P.Kind==A::Role::Yoshino;}}
            // An authored source bounding ellipse is an envelope only. Its sum
            // double-counts overlapping crowns and is not measured coverage.
            if(P.Kind==A::Role::Yoshino){CherrySites[D].push_back({P.X,P.Y});const auto* Dims=M.Scan(P.Kind,P.Variant);assert(Dims);C.CrownEnvelopeM2+=A::Pi*.25*Dims->WidthM*Dims->DepthM*P.Scale*P.Scale;}
        }}
      // Exact spatial samples are reused between adjacent signed tiles, but the
      // cache is physically optional and bounded to one tile row for memory.
      Cache.clear();
    }
    const double Seconds=std::chrono::duration<double>(std::chrono::steady_clock::now()-Start).count();
    std::uint64_t Unique=0,TotalCherry=0;
    for(std::size_t I=0;I<Recipe->Size;++I){const auto& Reg=Recipe->Regions[I];const auto& C=StatsByRegion.at(Reg.Definition.RegionId);const auto Count=C.Spruce+C.Aspen+C.Cherry+C.Other;Unique+=Count;TotalCherry+=C.Cherry;
        std::printf("HANAMI_REGION %s stable_id=%u dry_grid_samples=%llu root_eligible_grid=%llu strict_cherry_grid=%llu estimated_blended_dry_m2=%.2f blended_canopy_potential=%.6f blended_cherry_share=%.6f blended_competition_core=%.6f trees=%llu spruce=%llu aspen=%llu yoshino=%llu other=%llu blended_tree_membership=%.3f blended_yoshino_membership=%.3f yoshino_crown_envelope_sum_m2=%.3f\n",
            Reg.Name.c_str(),Reg.Definition.RegionId,static_cast<unsigned long long>(C.Dry),static_cast<unsigned long long>(C.Rooting),static_cast<unsigned long long>(C.StrictCherry),C.WeightedDryM2,C.WeightedDryM2?C.WeightedCanopySum/C.WeightedDryM2:0.,C.WeightedDryM2?C.WeightedSignatureSum/C.WeightedDryM2:0.,C.WeightedDryM2?C.WeightedCoreSum/C.WeightedDryM2:0.,static_cast<unsigned long long>(Count),static_cast<unsigned long long>(C.Spruce),static_cast<unsigned long long>(C.Aspen),static_cast<unsigned long long>(C.Cherry),static_cast<unsigned long long>(C.Other),C.WeightedTrees,C.WeightedCherry,C.CrownEnvelopeM2);
    }
    assert(Unique==Trees.size());
    double MinCherry=1.e9;unsigned Conflict=0;
    for(auto I=Trees.begin();I!=Trees.end();++I)for(auto J=std::next(I);J!=Trees.end();++J){
        const auto& P=I->second;const auto& Q=J->second;
        if(P.Kind!=A::Role::Yoshino&&Q.Kind!=A::Role::Yoshino)continue;
        Conflict+=unsigned(A::PhysicalConflict(P,Q));
        if(P.Kind==A::Role::Yoshino&&Q.Kind==A::Role::Yoshino)MinCherry=std::min(MinCherry,std::hypot(P.X-Q.X,P.Y-Q.Y));
    }
    std::printf("HANAMI_MICROCELL_GEOMETRY min_cherry_spacing_m=%.6f physical_conflicts=%u map_geometry_same=1 background_seed_same=1 native=0\n",MinCherry,Conflict);
    std::printf("HANAMI_MAPPED_COVERAGE seed=%llx signed_tiles=%d survey_step_m=%.1f water_grid=%u invalid_grid=%u total_planned_mature=%llu unique_yoshino=%llu seconds=%.3f actual_native_registered=0 optical_coverage=0\n",static_cast<unsigned long long>(T.Seed),(Hi-Lo)*(Hi-Lo),SurveyStep,Water,Invalid,static_cast<unsigned long long>(Unique),static_cast<unsigned long long>(TotalCherry),Seconds);
    constexpr std::array<std::uint32_t,4> DistrictIds{0x48410112u,0x48410208u,0x48410309u,0x48410117u};
    const auto& Island=StatsByRegion.at(0x48410115u);const auto& Background=StatsByRegion.at(0x48410111u);
    double AllDry=0.,AllRootable=0.,AllStrict=0.,DistrictDry=0.,DistrictRootable=0.,DistrictStrict=0.;
    for(const auto& Entry:StatsByRegion){AllDry+=Entry.second.WeightedDryM2;AllRootable+=Entry.second.WeightedRootableM2;AllStrict+=Entry.second.WeightedStrictSeatM2;}
    unsigned LargeGroves=0,CoreDistricts=0;bool PerDistrict=true;
    const auto DryLink=[&](TreePoint P,TreePoint Q){
        const double D=std::hypot(P.X-Q.X,P.Y-Q.Y);if(D>18.||D<=0.)return false;
        const int Steps=std::max(1,int(std::ceil(D/2.)));
        for(int I=0;I<=Steps;++I){const double U=double(I)/Steps;const auto V=Physical(P.X+(Q.X-P.X)*U,P.Y+(Q.Y-P.Y)*U);
            if(!V.Valid||V.Wet||V.Channel||V.Pond||V.WaterDepthM>.001||V.Slope>.60)return false;}
        return true;
    };
    for(const auto Id:DistrictIds){
        const auto& C=StatsByRegion.at(Id);const auto& Sites=CherrySites[Id];
        DistrictDry+=C.WeightedDryM2;DistrictRootable+=C.WeightedRootableM2;DistrictStrict+=C.WeightedStrictSeatM2;
        std::vector<unsigned char> Seen(Sites.size());unsigned Groups=0,Largest=0,LocalLarge=0;
        for(std::size_t I=0;I<Sites.size();++I)if(!Seen[I]){
            std::vector<std::size_t> Open{I};Seen[I]=1;
            for(std::size_t At=0;At<Open.size();++At)for(std::size_t J=0;J<Sites.size();++J)
                if(!Seen[J]&&DryLink(Sites[Open[At]],Sites[J])){Seen[J]=1;Open.push_back(J);}
            ++Groups;Largest=std::max(Largest,unsigned(Open.size()));LocalLarge+=Open.size()>=20;
        }
        LargeGroves+=LocalLarge;const double CoreShare=C.CoreMature?double(C.CoreCherry)/double(C.CoreMature):0.;
        CoreDistricts+=C.CoreMature>=20&&CoreShare>.60;
        PerDistrict=PerDistrict&&C.Cherry>=20&&C.Spruce+C.Aspen>0;
        std::printf("HANAMI_BLOOM_DISTRICT id=%u dominant_yoshino=%llu core_mature=%llu core_yoshino=%llu core_share=%.6f source_clusters=%u source_20plus_groves=%u largest_source_grove=%u blended_dry_m2=%.2f blended_rootable_m2=%.2f blended_strict_seat_m2=%.2f\n",
            Id,static_cast<unsigned long long>(C.Cherry),static_cast<unsigned long long>(C.CoreMature),static_cast<unsigned long long>(C.CoreCherry),CoreShare,Groups,LocalLarge,Largest,C.WeightedDryM2,C.WeightedRootableM2,C.WeightedStrictSeatM2);
    }
    const double DistrictFraction=DistrictDry/AllDry,RootableFraction=DistrictRootable/AllRootable,StrictFraction=DistrictStrict/AllStrict;
    const auto Near=[&](H::Point P){unsigned Flower=0,Mixed=0;for(const auto& Entry:Trees){const auto& V=Entry.second;if(std::hypot(P.X-V.X,P.Y-V.Y)>15.)continue;if(V.Kind==A::Role::Yoshino)++Flower;else ++Mixed;}return std::pair{Flower,Mixed};};
    const auto Approach=Near(R.First.Approach),Grove=Near(R.First.Grove),Bank=Near(R.First.Bank);
    const auto LandmarkId=A::Mix(A::Mix(Population.Seed(T.Seed)^UINT64_C(0x35e827a8b6c0db21)));const bool Landmark=Trees.contains(LandmarkId)&&Trees.at(LandmarkId).Kind==A::Role::Yoshino&&std::hypot(Trees.at(LandmarkId).X-L.IslandCrown.X,Trees.at(LandmarkId).Y-L.IslandCrown.Y)<=5.000001;
    const bool Prominent=Landmark&&Unique>=(Seed32?723u:726u)&&Conflict==0&&MinCherry>=7.5&&DistrictFraction>=.30&&DistrictFraction<=.45&&TotalCherry>=(Seed32?296u:305u)&&PerDistrict&&CoreDistricts>=3&&LargeGroves>=3&&Island.Cherry>=1&&
        Background.Spruce>0&&Background.Aspen>0&&Background.Spruce+Background.Aspen>=(Seed32?232u:273u)&&Grove.first>0&&Bank.first>0&&(Approach.second+Grove.second+Bank.second)>0;
    std::printf("HANAMI_BLOOM_V7_GATE seed=%llx district_dry_fraction=%.6f district_rootable_fraction=%.6f district_strict_seat_fraction=%.6f core_districts_over60=%u source_20plus_groves=%u island_cherry=%llu total_cherry=%llu landmark=%u approach_cherry=%u grove_cherry=%u bank_cherry=%u local_mixed=%u strict_source_target=%u native=0 optical=0\n",static_cast<unsigned long long>(T.Seed),DistrictFraction,RootableFraction,StrictFraction,CoreDistricts,LargeGroves,static_cast<unsigned long long>(Island.Cherry),static_cast<unsigned long long>(TotalCherry),unsigned(Landmark),Approach.first,Grove.first,Bank.first,Approach.second+Grove.second+Bank.second,unsigned(Prominent));
    return Prominent?0:2;
}
