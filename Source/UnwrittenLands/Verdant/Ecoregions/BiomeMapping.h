#pragma once
#include "CommunityComposition.h"
#include <span>

namespace Verdant::Ecoregions::Mapping
{
// Fresh recipe only. Core owns identity; this map proposes ecology, not actor
// placement, physical water, asset admission, seasonal render or save edits.
inline constexpr std::uint32_t RecipeRevision=1;
enum class Contact : std::uint8_t { Unknown,Dry,Water };
enum class SoilSource : std::uint8_t { Missing,Surveyed,Proxy };
enum class CoastSource : std::uint8_t { Missing,Inland,Surveyed };
enum class Status : std::uint8_t { MissingInput,Water,Dry };
struct Site
{
    Contact WaterContact=Contact::Unknown;
    SoilSource SoilEvidence=SoilSource::Missing;
    CoastSource CoastEvidence=CoastSource::Missing;
    double ElevationM=0.,GradeX=0.,GradeY=0.,Moisture=0.,Exposure=0.,Rock=0.,Soil=0.;
    double DrainageDistanceM=0.,FlowAreaM2=0.,CoastDistanceM=0.;
    std::optional<double> CurvaturePerM; // omitted rather than invented
    bool SubstrateProxy=false;
};
struct Signature
{
    // Optional botanical lineage from the future admitted palette (e.g. cherry).
    // This is a proposed share of suitable hardwood, not another asset/type.
    std::uint32_t LineageId=0;
    double ShareOfHardwood=0.,MinTemperatureC=5.,MaxTemperatureC=19.,MinSoil=.20;
    bool Valid()const{
        return (LineageId!=0||ShareOfHardwood==0.)&&ShareOfHardwood>=0.&&ShareOfHardwood<=1.&&
            MinTemperatureC>=-25.&&MaxTemperatureC<=45.&&MaxTemperatureC-MinTemperatureC>=4.&&MinSoil>=0.&&MinSoil<=1.;
    }
};
struct Definition
{
    std::uint32_t RegionId=0;
    Climate Normal{}; // existing authored regional normal; not current weather
    Profiles Targets=Defaults; // same existing 16 family definitions
    Signature Accent{};
    bool Valid()const{return RegionId!=0&&Normal.Valid()&&Targets.Valid()&&Accent.Valid();}
};
struct Signals {double ClimateBand=0.,Drift=0.,Patch=0.,Grove=0.,Succession=0.,Storm=0.;};
struct Influence {const Definition* Region=nullptr;double Weight=0.;Signals Stable;};
inline constexpr std::size_t MaxRegions=8;
struct RegionalWeight {std::uint32_t RegionId=0;double Weight=0.;};
struct SignatureShare {std::uint32_t LineageId=0;double Share=0.;};
struct Sample
{
    Status State=Status::MissingInput;
    Community Ecology{};
    SoilSource SoilEvidence=SoilSource::Missing;
    CoastSource CoastEvidence=CoastSource::Missing;
    bool HasCurvature=false,SubstrateProxy=false,HistoryProceduralPrior=true;
    std::array<SignatureShare,MaxRegions> ProposedLineages{};
    std::size_t LineageCount=0;
    std::array<RegionalWeight,MaxRegions> RegionWeights{};
    std::size_t RegionCount=0;
};
inline bool Unit(double x){return std::isfinite(x)&&x>=0.&&x<=1.;}
inline bool Valid(const Site& S){
    return S.WaterContact==Contact::Dry&&(S.SoilEvidence==SoilSource::Surveyed||S.SoilEvidence==SoilSource::Proxy)&&(S.CoastEvidence==CoastSource::Inland||S.CoastEvidence==CoastSource::Surveyed)&&
        std::isfinite(S.ElevationM)&&std::abs(S.ElevationM)<=10000.&&std::isfinite(S.GradeX)&&std::isfinite(S.GradeY)&&
        std::abs(S.GradeX)<=50.&&std::abs(S.GradeY)<=50.&&Unit(S.Moisture)&&Unit(S.Exposure)&&Unit(S.Rock)&&Unit(S.Soil)&&
        std::isfinite(S.DrainageDistanceM)&&S.DrainageDistanceM>=0.&&std::isfinite(S.FlowAreaM2)&&S.FlowAreaM2>=0.&&
        (S.CoastEvidence==CoastSource::Inland||(std::isfinite(S.CoastDistanceM)&&S.CoastDistanceM>=0.))&&
        (!S.CurvaturePerM||std::isfinite(*S.CurvaturePerM));
}
inline bool Valid(const Signals& N){
    for(double V:{N.ClimateBand,N.Drift,N.Patch,N.Grove,N.Succession,N.Storm})if(!std::isfinite(V)||V< -1.||V>1.)return false;
    return true;
}
inline Community FromRegion(const Site& S,const Definition& D,const Signals& N,std::optional<double> ActualCanopy={})
{
    using Detail::Clamp;using Coast::Ramp;
    const auto& C=D.Normal;const double Z=S.ElevationM,Slope=std::hypot(S.GradeX,S.GradeY);
    const double Windward=(C.WindX*S.GradeX+C.WindY*S.GradeY)/(1.+Slope);
    const double Solar=Clamp(.54-.94*S.GradeY/(1.+Slope)+.15*S.Exposure);
    const double Exposure=Clamp(S.Exposure+.58*Windward+.16*Ramp(.25,.85,Slope));
    const bool Coastal=S.CoastEvidence==CoastSource::Surveyed;
    const double CoastBand=Coastal?(1.-Ramp(5.,54.,S.CoastDistanceM))*(1.-Ramp(4.,21.,Z)):0.;
    const double Salt=CoastBand*(.58+.42*Exposure),Bank=1.-Ramp(3.,24.,S.DrainageDistanceM);
    const double Rain=Clamp(C.Rainfall+.17*N.ClimateBand+.43*Windward);
    const double Temp=13.+C.OffsetC-.0065*Z+2.3*(Solar-.5)-1.7*Exposure+.9*N.ClimateBand;
    // Terrain owner supplied soil/substrate evidence. Do not invent sediment,
    // scour, talus or curvature for producers lacking these fields.
    const double Stone=S.Rock,Depth=S.Soil,Basin=S.CurvaturePerM?Ramp(-.008,.045,*S.CurvaturePerM):0.;
    const double Drain=Ramp(32.,1056.,S.FlowAreaM2),Flat=1.-Ramp(.05,.34,Slope);
    const double Flood=Clamp(Flat*(.58*Bank+.38*Drain+.25*Basin+.52*CoastBand*(1.-Ramp(.5,3.,Z))));
    const double Damp=Clamp(.72*S.Moisture+.19*Rain+.15*Flood+.09*Basin-.12*Exposure-.07*Solar);
    const double High=Z-C.TreelineM+14.*Exposure+6.*N.ClimateBand,Cold=1.-Ramp(8.5,13.7,Temp);
    // Deterministic prior cohort/disturbance, never current storm or camera.
    const double Damage=Ramp(.42,.87,N.Storm+.21*Exposure+.32*(C.Storminess-.5));
    const double Mature=Ramp(-.56,.57,N.Succession+.22*N.Grove-.36*Damage);
    const double Open=Ramp(.17,.81,N.Patch+.48*N.Grove+.23*(Solar-.5)-.19*Damp);
    const double Strand=Coastal?(1.-Ramp(2.,14.,S.CoastDistanceM))*(1.-Ramp(1.,6.,Z)):0.;
    const double Cliff=Ramp(.14,.65,Stone+.58*Slope+.14*Exposure);
    return Detail::Compose({Temp,Rain,Exposure,Solar,Salt,Flood,Bank,Damp,High,Cold,Damage,Mature,Open,N.Grove,Flat,N.Succession,Basin,N.Drift,Depth,Stone,Slope,Z,CoastBand,Strand,Cliff},ActualCanopy,D.Targets);
}
inline double SignaturePotential(const Site& S,const Definition& D,const Community& C){
    const auto& A=D.Accent;if(!A.LineageId||A.ShareOfHardwood==0.||A.MinSoil>=1.||C.Density<=0.f)return 0.;using Coast::Ramp;
    const double Temperature=Ramp(A.MinTemperatureC,A.MinTemperatureC+2.,C.TemperatureC)*(1.-Ramp(A.MaxTemperatureC-2.,A.MaxTemperatureC,C.TemperatureC));
    const double Soil=Ramp(A.MinSoil,std::min(1.,A.MinSoil+.24),S.Soil);
    const double Shelter=(1.-Ramp(.68,.97,C.Exposure))*(1.-Ramp(.45,1.1,std::hypot(S.GradeX,S.GradeY)));
    return C.Hardwood*A.ShareOfHardwood*Temperature*Soil*Shelter;
}
// Blend complete continuous community vectors rather than quantizing a winner
// or interpolating the authored integer profile rows. Canonical region order
// makes input scheduling/streaming order irrelevant. No asset binding here.
inline Sample Evaluate(const Site& S,std::span<const Influence> Regions,std::optional<double> ActualCanopy={})
{
    Sample Out;Out.SoilEvidence=S.SoilEvidence;Out.CoastEvidence=S.CoastEvidence;Out.HasCurvature=S.CurvaturePerM.has_value();Out.SubstrateProxy=S.SubstrateProxy;
    if(S.WaterContact==Contact::Water){Out.State=Status::Water;return Out;}
    if(!Valid(S)||Regions.empty()||Regions.size()>MaxRegions||(ActualCanopy&&!Unit(*ActualCanopy)))return Out;
    std::array<std::size_t,MaxRegions> Order{};double Mass=0.;
    for(std::size_t I=0;I<Regions.size();++I){const auto& V=Regions[I];if(!V.Region||!V.Region->Valid()||!Unit(V.Weight)||!Valid(V.Stable))return Out;Order[I]=I;}
    std::sort(Order.begin(),Order.begin()+static_cast<std::ptrdiff_t>(Regions.size()),[&](std::size_t A,std::size_t B){return Regions[A].Region->RegionId<Regions[B].Region->RegionId;});
    for(std::size_t I=0;I<Regions.size();++I){const auto& V=Regions[Order[I]];if(I&&Regions[Order[I-1]].Region->RegionId==V.Region->RegionId)return Out;Mass+=V.Weight;}
    if(!(Mass>0.))return Out;
    constexpr auto Members=std::array{&Community::TemperatureC,&Community::Rainfall,&Community::Humidity,&Community::Moisture,&Community::Exposure,&Community::Solar,&Community::Salt,&Community::Flood,&Community::Conifer,&Community::Hardwood,&Community::Pioneer,&Community::Wetwood,&Community::Age,&Community::Disturbance,&Community::Density,&Community::Closure,&Community::Canopy,&Community::Shrub,&Community::Grass,&Community::TuftHeight,&Community::Litter,&Community::Moss,&Community::Deadwood,&Community::Fungi,&Community::Shelter,&Community::Insects,&Community::Rustle,&Community::Creak,&Community::Crunch,&Community::Mud};
    std::array<double,Members.size()> Values{};std::array<double,FamilyCount> Families{};
    for(std::size_t I=0;I<Regions.size();++I){const auto& V=Regions[Order[I]];if(V.Weight==0.)continue;const double W=V.Weight/Mass;Out.RegionWeights[Out.RegionCount++]={V.Region->RegionId,W};const auto C=FromRegion(S,*V.Region,V.Stable,ActualCanopy);
        for(std::size_t J=0;J<Members.size();++J)Values[J]+=W*(C.*Members[J]);
        for(std::size_t J=0;J<FamilyCount;++J)Families[J]+=W*C.Weights[J];
        const double Accent=W*SignaturePotential(S,*V.Region,C);if(Accent>0.){const auto Id=V.Region->Accent.LineageId;std::size_t J=0;for(;J<Out.LineageCount;++J)if(Out.ProposedLineages[J].LineageId==Id)break;if(J==Out.LineageCount){Out.ProposedLineages[J].LineageId=Id;++Out.LineageCount;}Out.ProposedLineages[J].Share+=Accent;}
    }
    for(std::size_t I=0;I<Members.size();++I)Out.Ecology.*Members[I]=float(Values[I]);
    for(std::size_t I=0;I<FamilyCount;++I)Out.Ecology.Weights[I]=float(Families[I]);
    Out.Ecology.HasMeasuredCanopy=ActualCanopy.has_value();Out.State=Status::Dry;return Out;
}
}
