#pragma once
#include "StudioBiomeField.h"
#include <istream>
#include <locale>
#include <sstream>
#include <string>
#include <string_view>

namespace WildwoodStudio::BiomeRecipe
{
// Versioned bounded data file, not executable or an asset admission manifest.
// The owning result stores definitions by value; temporary views never escape Sample/Fingerprint.
namespace Eco=Verdant::Ecoregions::Mapping;
struct Region
{
    std::string Name;
    Eco::Definition Definition;
    double X=0.,Y=0.,InnerM=0.,OuterM=0.,JitterM=0.;
    bool Background=false;
};
using Family=Verdant::Ecoregions::Family;
namespace SignatureLineage{inline constexpr std::uint32_t YoshinoCherry=0x48410101u;} // stable shared biome lineage ID, not a new wood type
namespace Eco=Verdant::Ecoregions::Mapping;
inline constexpr std::array<std::string_view,Verdant::Ecoregions::FamilyCount> FamilyNames{
    "old-growth","hardwood","mixed","young","mossy","meadow","clearing","riparian",
    "marsh","mountain","subalpine","alpine","dune","rocky-coast","coastal-wood","storm"};
inline bool NameValid(std::string_view Name){
    if(Name.empty()||Name.size()>48)return false;
    for(char C:Name)if(!((C>='a'&&C<='z')||(C>='0'&&C<='9')||C=='-'))return false;
    return true;
}
struct Recipe
{
    std::string Name;
    std::array<Region,Eco::MaxRegions> Regions{};
    std::size_t Size=0;
    std::array<BiomeField::RegionVolume,Eco::MaxRegions> Views() const{
        std::array<BiomeField::RegionVolume,Eco::MaxRegions> Result{};
        for(std::size_t I=0;I<std::min(Size,Regions.size());++I){const auto& R=Regions[I];Result[I]={&R.Definition,R.X,R.Y,R.InnerM,R.OuterM,R.JitterM,R.Background};}
        return Result;
    }
    std::optional<std::uint64_t> Fingerprint(const TerrainRecipe& R) const{
        if(!NameValid(Name)||Size>Regions.size())return {};
        const auto V=Views();return BiomeField::MapFingerprint(R,std::span(V.data(),Size));
    }
    Eco::Sample Sample(const TerrainField& Terrain,double X,double Y,const TerrainSample& Ground,std::optional<double> Canopy={}) const{
        if(Size>Regions.size())return {};
        const auto V=Views();return BiomeField::SampleInland(Terrain,X,Y,Ground,std::span(V.data(),Size),Canopy,Name=="rosewater-wide-meadow-v1"?0x48410114u:0u);
    }
};
// Text grammar documented alongside sample. Default profiles are canonical;
// optional named family rows override data only. Validation is fail-closed.
inline std::optional<Recipe> Read(std::istream& Input)
{
    Recipe Out;std::string Line;bool Header=false;std::size_t Lines=0;
    std::array<std::array<bool,Verdant::Ecoregions::FamilyCount>,Eco::MaxRegions> Seen{};
    std::array<bool,Eco::MaxRegions> Accent{};
    while(std::getline(Input,Line)){
        if(++Lines>160||Line.size()>768)return {};
        std::istringstream Row(Line);Row.imbue(std::locale::classic());std::string Kind;
        if(!(Row>>Kind)||Kind[0]=='#')continue;
        if(!Header){
            unsigned Version=0;
            if(Kind!="biome-map"||!(Row>>Version>>Out.Name)||Version!=1||!NameValid(Out.Name))return {};
            Header=true;
        }else if(Kind=="region"){
            if(Out.Size>=Out.Regions.size())return {};
            auto& R=Out.Regions[Out.Size];std::string Mode;std::int64_t Id=0;
            auto& C=R.Definition.Normal;
            if(!(Row>>Id>>R.Name>>Mode>>R.X>>R.Y>>R.InnerM>>R.OuterM>>R.JitterM>>C.OffsetC>>C.Rainfall>>C.WindX>>C.WindY>>C.Storminess>>C.TreelineM)||
                Id<=0||Id>UINT32_MAX||!NameValid(R.Name)||(Mode!="background"&&Mode!="local"))return {};
            R.Definition.RegionId=static_cast<std::uint32_t>(Id);R.Background=Mode=="background";
            if(R.Background&&(R.X!=0.||R.Y!=0.||R.InnerM!=0.||R.OuterM!=0.||R.JitterM!=0.))return {};
            if(!BiomeField::Valid({&R.Definition,R.X,R.Y,R.InnerM,R.OuterM,R.JitterM,R.Background}))return {};
            for(std::size_t I=0;I<Out.Size;++I)if(Out.Regions[I].Name==R.Name||Out.Regions[I].Definition.RegionId==R.Definition.RegionId)return {};
            ++Out.Size;
        }else if(Kind=="family"||Kind=="accent"){
            std::string Name;if(!(Row>>Name))return {};std::size_t R=0;
            while(R<Out.Size&&Out.Regions[R].Name!=Name)++R;
            if(R==Out.Size)return {};auto& D=Out.Regions[R].Definition;
            if(Kind=="accent"){
                std::int64_t Id=0;
                if(Accent[R]||!(Row>>Id>>D.Accent.ShareOfHardwood>>D.Accent.MinTemperatureC>>D.Accent.MaxTemperatureC>>D.Accent.MinSoil)||Id<=0||Id>UINT32_MAX)return {};
                D.Accent.LineageId=static_cast<std::uint32_t>(Id);if(!D.Accent.Valid())return {};Accent[R]=true;
            }else{
                std::string Label;if(!(Row>>Label))return {};
                const auto At=std::find(FamilyNames.begin(),FamilyNames.end(),Label);
                if(At==FamilyNames.end())return {};
                const auto F=static_cast<std::size_t>(At-FamilyNames.begin());
                if(Seen[R][F])return {};
                std::array<std::uint8_t,13> V{};
                for(auto& X:V){unsigned N=0;if(!(Row>>N)||N>100)return {};X=static_cast<std::uint8_t>(N);}
                const Verdant::Ecoregions::Profile P{V[0],V[1],V[2],V[3],V[4],V[5],V[6],V[7],V[8],V[9],V[10],V[11],V[12]};
                if(!P.Valid())return {};D.Targets.Rows[F]=P;Seen[R][F]=true;
            }
        }else return {};
        std::string Extra;if(Row>>Extra)return {};
    }
    if(Input.bad()||!Input.eof()||!Header||Out.Size==0)return {};
    unsigned Background=0;for(std::size_t I=0;I<Out.Size;++I){Background+=unsigned(Out.Regions[I].Background);if(!Out.Regions[I].Definition.Valid())return {};}
    if(Background!=1)return {};
    return Out;
}
}
