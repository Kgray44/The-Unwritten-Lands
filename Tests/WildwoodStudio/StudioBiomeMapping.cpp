#include "../../Source/UnwrittenLands/WildwoodStudio/StudioBiomeField.h"
#include <cassert>
#include <iostream>
#include <limits>
namespace M=Verdant::Ecoregions::Mapping;
namespace V=Verdant::Ecoregions;
namespace W=WildwoodStudio;
using V::Family;
static void Range(const M::Sample& S){
    assert(S.State==M::Status::Dry);double total=0.;for(float x:S.Ecology.Weights){assert(x>=0.f&&x<=1.f);total+=x;}assert(std::abs(total-1.)<1.e-5);
    assert(std::abs(S.Ecology.Conifer+S.Ecology.Hardwood+S.Ecology.Pioneer+S.Ecology.Wetwood-1.)<1.e-5);
    double accents=0.;for(std::size_t i=0;i<S.LineageCount;++i)accents+=S.ProposedLineages[i].Share;
    assert(accents>=0.&&accents<=S.Ecology.Hardwood+1.e-6);
}
int main(){
    M::Definition Mixed;Mixed.RegionId=7;Mixed.Normal=V::Defaults.Wildwood;
    M::Definition Blossom=Mixed;Blossom.RegionId=9;Blossom.Normal.OffsetC=3.f;Blossom.Accent={1001,.8,3.,22.,.15};
    for(auto& row:Blossom.Targets.Rows){row.Conifer=5;row.Hardwood=90;row.Pioneer=4;row.Wetwood=1;row.Litter=90;row.Shrub=55;}
    M::Definition Ridge=Mixed;Ridge.RegionId=13;Ridge.Normal=V::Defaults.Ridge;Ridge.Normal.TreelineM=40.f;
    M::Site Site;Site.WaterContact=M::Contact::Dry;Site.SoilEvidence=M::SoilSource::Surveyed;Site.CoastEvidence=M::CoastSource::Inland;
    Site.ElevationM=20.;Site.Moisture=.48;Site.Exposure=.20;Site.Rock=.10;Site.Soil=.82;Site.DrainageDistanceM=30.;Site.FlowAreaM2=50.;Site.CurvaturePerM=0.;
    const std::array MixedOnly{M::Influence{&Mixed,1.,{0.,.1,.1,.3,.2,-.4}}};
    const std::array FlowerOnly{M::Influence{&Blossom,1.,{0.,.1,.1,.3,.2,-.4}}};
    const auto A=M::Evaluate(Site,MixedOnly),B=M::Evaluate(Site,FlowerOnly);Range(A);Range(B);assert(B.Ecology.Hardwood>A.Ecology.Hardwood&&B.LineageCount==1&&B.ProposedLineages[0].LineageId==1001&&B.ProposedLineages[0].Share>0.);
    std::array Blend{MixedOnly[0],FlowerOnly[0]};Blend[0].Weight=.5;Blend[1].Weight=.5;const auto C=M::Evaluate(Site,Blend);Range(C);assert(std::abs(C.Ecology.Hardwood-.5*(A.Ecology.Hardwood+B.Ecology.Hardwood))<1.e-6);
    std::swap(Blend[0],Blend[1]);const auto Reverse=M::Evaluate(Site,Blend);assert(Reverse.Ecology==C.Ecology&&Reverse.ProposedLineages[0].Share==C.ProposedLineages[0].Share);
    const auto Shaded=M::Evaluate(Site,Blend,1.);assert(Shaded.Ecology.HasMeasuredCanopy&&Shaded.Ecology.Weights==C.Ecology.Weights&&Shaded.Ecology.Density==C.Ecology.Density&&Shaded.Ecology.Moisture>=C.Ecology.Moisture);
    auto Wet=Site;Wet.WaterContact=M::Contact::Water;assert(M::Evaluate(Wet,Blend).State==M::Status::Water);
    Wet=Site;Wet.WaterContact=M::Contact::Unknown;assert(M::Evaluate(Wet,Blend).State==M::Status::MissingInput);
    Wet=Site;Wet.SoilEvidence=M::SoilSource::Missing;assert(M::Evaluate(Wet,Blend).State==M::Status::MissingInput);
    Wet=Site;Wet.Moisture=std::numeric_limits<double>::quiet_NaN();assert(M::Evaluate(Wet,Blend).State==M::Status::MissingInput);
    auto Duplicate=Blend;Duplicate[0].Region=Duplicate[1].Region;assert(M::Evaluate(Site,Duplicate).State==M::Status::MissingInput);
    auto High=Site;High.ElevationM=90.;High.Exposure=.9;const std::array RidgeOnly{M::Influence{&Ridge,1.,{0.,0.,0.,0.,0.,0.}}};const auto Peak=M::Evaluate(High,RidgeOnly);Range(Peak);assert(Peak.Ecology.Weight(Family::Alpine)>.8f&&Peak.Ecology.Density<.12f);
    W::TerrainRecipe Recipe;Recipe.Seed=92461;Recipe.HalfExtentM=256.;W::TerrainField Field;assert(Field.Build(Recipe));
    const std::array Volumes{W::BiomeField::RegionVolume{&Mixed,0.,0.,0.,0.,0.,true},W::BiomeField::RegionVolume{&Blossom,15.,15.,30.,100.,8.,false}};
    const auto MapKey=W::BiomeField::MapFingerprint(Recipe,Volumes);assert(MapKey);
    auto Reordered=Volumes;std::swap(Reordered[0],Reordered[1]);assert(W::BiomeField::MapFingerprint(Recipe,Reordered)==MapKey);
    auto Changed=Volumes;Changed[1].OuterM+=1.;assert(W::BiomeField::MapFingerprint(Recipe,Changed)!=MapKey);
    auto OtherPalette=Blossom;OtherPalette.Targets.Rows[0].Grass=7;Changed=Volumes;Changed[1].Definition=&OtherPalette;assert(W::BiomeField::MapFingerprint(Recipe,Changed)!=MapKey);
    unsigned ValidCount=0,Seams=0,Accents=0;for(int x=-112;x<=112;x+=16)for(int y=-112;y<=112;y+=16){
        const auto P=Field.SampleMesh(x,y,1.);const auto V1=W::BiomeField::SampleInland(Field,x,y,P,Volumes);
        if(V1.State!=M::Status::Dry)continue;Range(V1);++ValidCount;assert(V1.SoilEvidence==M::SoilSource::Proxy&&V1.SubstrateProxy&&!V1.HasCurvature);if(V1.LineageCount)++Accents;
        const auto Left=W::BiomeField::SampleInland(Field,x-1.e-5,y,Field.SampleMesh(x-1.e-5,y,1.),Volumes);const auto Right=W::BiomeField::SampleInland(Field,x+1.e-5,y,Field.SampleMesh(x+1.e-5,y,1.),Volumes);
        if(Left.State==M::Status::Dry&&Right.State==M::Status::Dry){for(unsigned i=0;i<V::FamilyCount;++i)assert(std::abs(Left.Ecology.Weights[i]-Right.Ecology.Weights[i])<.003);++Seams;}
    }
    assert(ValidCount>30&&Seams>30&&Accents>0);const auto Missing=W::BiomeField::SampleInland(Field,0.,0.,W::TerrainSample{},Volumes);assert(Missing.State==M::Status::MissingInput);
    W::TerrainSample StandingWater;StandingWater.Valid=true;StandingWater.Wet=true;StandingWater.WaterDepthM=.35;assert(W::BiomeField::SampleInland(Field,0.,0.,StandingWater,Volumes).State==M::Status::Water);
    std::cout<<"Shared biome map dry="<<ValidCount<<" seam="<<Seams<<" signature proposals="<<Accents<<"; no asset or native placement claims\n";
}
