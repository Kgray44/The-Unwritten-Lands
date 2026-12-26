#pragma once
#include "StudioBiomeRecipe.h"
#include "ForestArt.h"
#include "HanamiWoodlandMap.h"

namespace WildwoodStudio::BiomePopulation
{
// Frozen owner of one independent population only; physical terrain recipe
// and geometry remain owned by Studio. No native asset registration here.
class Frozen
{
    std::optional<BiomeRecipe::Recipe> Data;
    std::uint64_t Key=0,MapSeedKey=0,BaseKey=0;
    std::uint32_t AdmittedSignature=0;
    bool RootedCompetition=false,WoodlandExpansion=false;
public:
    bool Begin(const BiomeRecipe::Recipe& In,const TerrainRecipe& Terrain,std::uint32_t SignatureLineage=0,bool ExplicitRootedCompetition=false,bool ExplicitWoodlandExpansion=false){
        if(Data||(SignatureLineage&&SignatureLineage!=BiomeRecipe::SignatureLineage::YoshinoCherry))return false; // no unknown lineage becomes Yoshino
        const auto Id=In.Fingerprint(Terrain);
        if(!Id)return false;
        const bool NaturalMap=In.Name=="rosewater-hollow-v9-natural-landforms";
        if(NaturalMap!=Terrain.NaturalDryLandforms||(NaturalMap&&(!ExplicitRootedCompetition||!Terrain.NaturalInletBanks||!Terrain.ContinuousDryValley)))return false;
        if(ExplicitRootedCompetition&&!NaturalMap&&(In.Name!="rosewater-hollow-v4"&&In.Name!="rosewater-hollow-v5"&&In.Name!="rosewater-hollow-v6"&&In.Name!="rosewater-hollow-v7"))return false;
        if(ExplicitRootedCompetition&&SignatureLineage!=BiomeRecipe::SignatureLineage::YoshinoCherry)return false;
        if(ExplicitWoodlandExpansion&&(!ExplicitRootedCompetition||(In.Name!="rosewater-hollow-v7"&&!NaturalMap)||!Terrain.ContinuousDryValley))return false;
        Data=In;MapSeedKey=*Id;Key=NaturalMap?Mix64(*Id^UINT64_C(0x4e41545552414c39)):ExplicitRootedCompetition&&In.Name=="rosewater-hollow-v7"?Mix64(*Id^UINT64_C(0x26fec88d853a2b7d)):ExplicitRootedCompetition&&In.Name=="rosewater-hollow-v6"?Mix64(*Id^UINT64_C(0x48da31c5e2697fb1)):ExplicitRootedCompetition&&In.Name=="rosewater-hollow-v5"?Mix64(*Id^UINT64_C(0x52efd35117cb6591)):*Id;BaseKey=Key;WoodlandExpansion=ExplicitWoodlandExpansion;if(WoodlandExpansion)Key=Mix64(BaseKey^HanamiWoodlandMap::RevisionSalt);AdmittedSignature=SignatureLineage;RootedCompetition=ExplicitRootedCompetition;return true;
    }
    bool Active()const{return Data.has_value();}
    std::uint64_t Fingerprint()const{return Key;}
    std::uint64_t Seed(std::uint64_t TerrainSeed)const{return Active()?Mix64(TerrainSeed^MapSeedKey^UINT64_C(0x3f61d267aeee9813)^(WoodlandExpansion?HanamiWoodlandMap::PopulationSeedSalt:0u)):TerrainSeed;}
    // Actual terrain contact/height/normal are never overwritten by ecology.
    // Moisture/exposure are the existing physical habitat; new canopy and
    // fern potentials are proposal signals only for the population sampler.
    ForestArt::Site Sample(const TerrainField& Field,double X,double Y,const TerrainSample& Physical,bool ApplySpringFloor=true)const{
        auto Out=ForestArt::FromTerrain(Physical);
        if(!Active())return Out;
        const auto S=Data->Sample(Field,X,Y,Physical);
        if(S.State==BiomeRecipe::Eco::Status::Water)return Out;
        if(S.State!=BiomeRecipe::Eco::Status::Dry)return {};
        const auto& C=S.Ecology;
        const double Fern=std::clamp(double(C.Shrub)*(.35+.65*double(C.Moisture))*(1.-.65*double(C.Exposure)),0.,1.);
        // Density is proposed; actual admitted species share may leave genuine
        // open gaps until suitable additional species assets are qualified.
        double Admitted=0.,Signature=0.;for(std::size_t I=0;I<S.LineageCount;++I){const auto& L=S.ProposedLineages[I];if(AdmittedSignature&&L.LineageId==AdmittedSignature)Admitted+=L.Share;else Signature+=L.Share;}
        Admitted=std::clamp(Admitted,0.,double(C.Hardwood)); // lineage is a subset of existing hardwood, never extra biomass
        Out.CanopyPotential=std::clamp(double(C.Closure)*(C.Conifer+C.Pioneer+Admitted),0.,1.);
        Out.FernPotential=Fern;
        Out.Biome={true,C.Conifer,C.Hardwood,C.Pioneer,C.Wetwood,C.Density,C.Closure,C.Age,C.Shrub,C.Grass,Fern,C.Moss,C.Litter,C.Deadwood,Signature,Admitted};
        if(AdmittedSignature){
            // Separate flowering understory opportunity: partial shade and
            // moist, supported soil, not grass density or cherry petal stock.
            const double Light=std::clamp(double(C.Exposure)*(1.-double(C.Closure)*.55),0.,1.);
            const double Soil=std::clamp((1.-Physical.RockPotential)*(.45+.55*Physical.Moisture),0.,1.);
            Out.Biome.Flower=std::clamp(Soil*(.30+.70*Light),0.,1.);
            // The map can classify a dry channel margin as Dry while the physical owner
            // still marks Channel. Never apply the signature floor in any physical water/channel seat.
            if(ApplySpringFloor&&HanamiSpringFloor::Named(Data->Name)&&!Physical.Wet&&!Physical.Channel&&Physical.WaterDepthM<=.001){
                double Strength=0.;for(std::size_t I=0;I<S.RegionCount;++I)
                    Strength+=S.RegionWeights[I].Weight*HanamiSpringFloor::RegionStrength(S.RegionWeights[I].RegionId);
                Strength=std::clamp(Strength,0.,1.);Out.Biome.HanamiFloor=Strength;
                const double Patch=ForestArt::Region(X,Y,7.2,BaseKey,0x48414e41ull),Local=ForestArt::Region(X,Y,2.8,BaseKey,0x18f7ull);
                const auto W=HanamiSpringFloor::Weights(Physical.Moisture,Physical.Exposure,1.-double(C.Closure),Physical.RockPotential,Patch,Local);
                // Existing mapped role admission remains the only writer.
                // Keep enough grass/fern/flowers on actual planned light
                // response instead of filtering most new colonies away.
                using HanamiSpringFloor::Mix;
                Out.Biome.Grass=Mix(Out.Biome.Grass,std::clamp(.35+.65*W.Grass,0.,1.),Strength);
                Out.Biome.Fern=Mix(Out.Biome.Fern,std::clamp(.25+.75*W.Fern,0.,1.),Strength);
                Out.Biome.Flower=Mix(Out.Biome.Flower,std::clamp(.18+.82*W.Flowers,0.,1.),Strength);
                Out.Biome.Shrub=Mix(Out.Biome.Shrub,std::clamp(.18+.82*W.Shrub,0.,1.),Strength);
                Out.Biome.Moss=Mix(Out.Biome.Moss,std::clamp(.18+.82*W.Moss,0.,1.),Strength);
                Out.Biome.Litter=Mix(Out.Biome.Litter,std::clamp(.20+.80*W.Litter,0.,1.),Strength);
            }
            if(RootedCompetition&&Admitted>0.&&C.Hardwood>0.){
                // Separate continuous authored core influence from habitat
                // viability. Competition may reserve available HARDWOOD
                // only, never move wetwood/soil/water or manufacture biomass.
                double Intent=0.;
                for(std::size_t I=0;I<S.RegionCount;++I)for(std::size_t J=0;J<Data->Size;++J){
                    const auto& D=Data->Regions[J].Definition;
                    if(D.RegionId==S.RegionWeights[I].RegionId&&D.Accent.LineageId==AdmittedSignature&&D.Accent.ShareOfHardwood>=.95)
                        Intent=std::max(Intent,S.RegionWeights[I].Weight);
                }
                const double Viable=std::clamp((Admitted/double(C.Hardwood)-.18)/.52,0.,1.);
                const double Local=std::clamp((Intent-.42)/.33,0.,1.);
                Out.Biome.SignatureCore=Local*Local*(3.-2.*Local)*Viable;
                // Intent is separate from absolute hardwood mass; actual
                // admitted lineage, woodland density and rooted seats remain required.
                if(Data->Name=="rosewater-hollow-v6"||Data->Name=="rosewater-hollow-v7"||Data->Name=="rosewater-hollow-v9-natural-landforms"){
                    const double Habitat=std::clamp((Admitted/double(C.Hardwood)-.12)/.32,0.,1.);
                    double Woodland=std::clamp((double(C.Density)-.14)/.20,0.,1.);
                    if(Data->Name=="rosewater-hollow-v7"||Data->Name=="rosewater-hollow-v9-natural-landforms"){
                        // A coherent named flowering interior can occupy
                        // sheltered rootable benches whose baseline generic
                        // canopy density is low. Actual lineage remains viable;
                        // no change in wet, grade, seat or spacing thresholds.
                        Out.Biome.SignatureDistrictInterior=Intent;
                        const double Interior=std::clamp((Intent-.67)/.18,0.,1.);
                        const double RootedWoodland=std::clamp((double(C.Density)-.08)/.14,0.,1.);
                        Woodland=std::max(Woodland,RootedWoodland*Interior);
                    }
                    Out.Biome.SignatureGroveIntent=Intent*Habitat*Woodland;
                }
            }
        }
        if(WoodlandExpansion){double Meadow=0.,Cherry=0.;for(std::size_t I=0;I<S.RegionCount;++I)for(std::size_t J=0;J<Data->Size;++J){const auto& D=Data->Regions[J].Definition;if(D.RegionId!=S.RegionWeights[I].RegionId)continue;const double W=S.RegionWeights[I].Weight;if(D.RegionId==0x48410114u)Meadow=std::max(Meadow,W);if(D.Accent.LineageId==AdmittedSignature&&D.Accent.ShareOfHardwood>=.95)Cherry=std::max(Cherry,W);}
            const auto Raw=ForestArt::FromTerrain(Physical);const double Broad=ForestArt::Region(X,Y,53.,BaseKey,UINT64_C(0x574f4f4442524f41)),Gap=ForestArt::Region(X,Y,18.,BaseKey,UINT64_C(0x574f4f44474c4144)),Age=ForestArt::Region(X,Y,37.,BaseKey,UINT64_C(0x574f4f4441474531));
            Out=HanamiWoodlandMap::Respond(Out,Raw,Meadow,Cherry,Broad,Gap,Age);
        }
        return Out;
    }
    bool ExpandedWoodland()const{return WoodlandExpansion;}
    const std::string& Name()const{return Data->Name;}
    // Portable evidence of missing mature resource roles. Aspen is an admitted
    // pioneer, not a stand-in for the entire mature hardwood functional group;
    // alder remains approved young underwood only.
    static double UnboundMatureShare(const ForestArt::Site& S){return S.Biome.Active?double(S.Biome.Hardwood+S.Biome.Wetwood-S.Biome.YoshinoShare):0.;}
};
}
