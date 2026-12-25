#pragma once
#include "StudioBiomeRecipe.h"
#include "ForestArt.h"

namespace WildwoodStudio::BiomePopulation
{
// Frozen owner of one independent population only; physical terrain recipe
// and geometry remain owned by Studio. No native asset registration here.
class Frozen
{
    std::optional<BiomeRecipe::Recipe> Data;
    std::uint64_t Key=0;
    std::uint32_t AdmittedSignature=0;
public:
    bool Begin(const BiomeRecipe::Recipe& In,const TerrainRecipe& Terrain,std::uint32_t SignatureLineage=0){
        if(Data||(SignatureLineage&&SignatureLineage!=BiomeRecipe::SignatureLineage::YoshinoCherry))return false; // no unknown lineage becomes Yoshino
        const auto Id=In.Fingerprint(Terrain);
        if(!Id)return false;
        Data=In;Key=*Id;AdmittedSignature=SignatureLineage;return true;
    }
    bool Active()const{return Data.has_value();}
    std::uint64_t Fingerprint()const{return Key;}
    std::uint64_t Seed(std::uint64_t TerrainSeed)const{return Active()?Mix64(TerrainSeed^Key^UINT64_C(0x3f61d267aeee9813)):TerrainSeed;}
    // Actual terrain contact/height/normal are never overwritten by ecology.
    // Moisture/exposure are the existing physical habitat; new canopy and
    // fern potentials are proposal signals only for the population sampler.
    ForestArt::Site Sample(const TerrainField& Field,double X,double Y,const TerrainSample& Physical)const{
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
            if(HanamiSpringFloor::Named(Data->Name)){
                double Strength=0.;for(std::size_t I=0;I<S.RegionCount;++I)
                    Strength+=S.RegionWeights[I].Weight*HanamiSpringFloor::RegionStrength(S.RegionWeights[I].RegionId);
                Strength=std::clamp(Strength,0.,1.);Out.Biome.HanamiFloor=Strength;
                const double Patch=ForestArt::Region(X,Y,7.2,Key,0x48414e41ull),Local=ForestArt::Region(X,Y,2.8,Key,0x18f7ull);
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
        }
        return Out;
    }
    const std::string& Name()const{return Data->Name;}
    // Portable evidence of missing mature resource roles. Aspen is an admitted
    // pioneer, not a stand-in for the entire mature hardwood functional group;
    // alder remains approved young underwood only.
    static double UnboundMatureShare(const ForestArt::Site& S){return S.Biome.Active?double(S.Biome.Hardwood+S.Biome.Wetwood-S.Biome.YoshinoShare):0.;}
};
}
