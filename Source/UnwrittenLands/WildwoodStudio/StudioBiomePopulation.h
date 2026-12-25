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
public:
    bool Begin(const BiomeRecipe::Recipe& In,const TerrainRecipe& Terrain){
        if(Data)return false;
        const auto Id=In.Fingerprint(Terrain);
        if(!Id)return false;
        Data=In;Key=*Id;return true;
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
        Out.CanopyPotential=std::clamp(double(C.Closure)*(C.Conifer+C.Pioneer),0.,1.);
        Out.FernPotential=Fern;
        double Signature=0.;for(std::size_t I=0;I<S.LineageCount;++I)Signature+=S.ProposedLineages[I].Share;
        Out.Biome={true,C.Conifer,C.Hardwood,C.Pioneer,C.Wetwood,C.Density,C.Closure,C.Age,C.Shrub,C.Grass,Fern,C.Moss,C.Litter,C.Deadwood,Signature};
        return Out;
    }
    const std::string& Name()const{return Data->Name;}
    // Portable evidence of missing mature resource roles. Aspen is an admitted
    // pioneer, not a stand-in for the entire mature hardwood functional group;
    // alder remains approved young underwood only.
    static double UnboundMatureShare(const ForestArt::Site& S){return S.Biome.Active?double(S.Biome.Hardwood+S.Biome.Wetwood):0.;}
};
}
