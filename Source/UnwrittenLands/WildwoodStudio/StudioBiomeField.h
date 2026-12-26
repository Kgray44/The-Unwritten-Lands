#pragma once
#include "StudioTerrain.h"
#include <bit>
#include "../Verdant/Ecoregions/BiomeMapping.h"

namespace WildwoodStudio::BiomeField
{
namespace Eco=Verdant::Ecoregions::Mapping;
// A region definition and a deterministic continuous spatial influence. One
// explicit fallback plus any overlapping authored local volumes. All values SI.
struct RegionVolume
{
    const Eco::Definition* Definition=nullptr;
    double X=0.,Y=0.,InnerM=0.,OuterM=0.,EdgeJitterM=0.;
    bool Background=false;
};
inline bool Valid(const RegionVolume& V){
    return V.Definition&&V.Definition->Valid()&&std::isfinite(V.X)&&std::isfinite(V.Y)&&std::isfinite(V.InnerM)&&std::isfinite(V.OuterM)&&std::isfinite(V.EdgeJitterM)&&
        V.InnerM>=0.&&V.OuterM>=V.InnerM&&V.EdgeJitterM>=0.&&(V.Background||(V.OuterM>V.InnerM&&V.EdgeJitterM<=(V.OuterM-V.InnerM)*.5));
}
// Core stores a canonical recipe/definition identity before any population is
// generated. Stable input order, no pointer identity or player/camera state.
// A changed authored palette or spatial mask requires a fresh population revision.
inline std::optional<std::uint64_t> MapFingerprint(const TerrainRecipe& R,std::span<const RegionVolume> Volumes)
{
    if(!R.Valid()||Volumes.empty()||Volumes.size()>Eco::MaxRegions)return {};
    std::array<std::size_t,Eco::MaxRegions> Order{};unsigned Backgrounds=0;
    for(std::size_t N=0;N<Volumes.size();++N){if(!Valid(Volumes[N]))return {};Order[N]=N;Backgrounds+=unsigned(Volumes[N].Background);}
    if(Backgrounds!=1u)return {};
    std::sort(Order.begin(),Order.begin()+static_cast<std::ptrdiff_t>(Volumes.size()),[&](std::size_t A,std::size_t B){return Volumes[A].Definition->RegionId<Volumes[B].Definition->RegionId;});
    std::uint64_t H=Mix64(R.Seed^Eco::RecipeRevision);auto Add=[&](std::uint64_t V){H=Mix64(H^Mix64(V+UINT64_C(0x842196c7d9a3b1e7)));};
    auto AddDouble=[&](double V){Add(std::bit_cast<std::uint64_t>(V==0.?0.:V));};
    Add(R.Version);for(double V:{R.HalfExtentM,R.CellM,R.SeaLevelM,R.ReliefM,R.ChannelThresholdM2,R.MicroReliefM,R.FineReliefM})AddDouble(V);
    Add(Volumes.size());
    for(std::size_t I=0;I<Volumes.size();++I){const auto& V=Volumes[Order[I]];const auto& D=*V.Definition;
        if(I&&Volumes[Order[I-1]].Definition->RegionId==D.RegionId)return {};
        Add(D.RegionId);Add(V.Background);for(double X:{V.X,V.Y,V.InnerM,V.OuterM,V.EdgeJitterM,double(D.Normal.OffsetC),double(D.Normal.Rainfall),double(D.Normal.WindX),double(D.Normal.WindY),double(D.Normal.Storminess),double(D.Normal.TreelineM),D.Accent.ShareOfHardwood,D.Accent.MinTemperatureC,D.Accent.MaxTemperatureC,D.Accent.MinSoil})AddDouble(X);
        Add(D.Accent.LineageId);
        for(const auto& Row:D.Targets.Rows)for(auto X:{Row.Conifer,Row.Hardwood,Row.Pioneer,Row.Wetwood,Row.Age,Row.Density,Row.Closure,Row.Shrub,Row.Grass,Row.TuftHeight,Row.Litter,Row.Deadwood,Row.Moss})Add(X);
    }
    return H;
}
// Use continuous terrain climate fields, but actual mesh/physical contact for
// water admission. Studio does not yet own a surveyed soil profile. Its
// RockPotential is explicitly a substrate/soil proxy; no invented coast.
inline Eco::Sample SampleInland(const TerrainField& Field,double X,double Y,const TerrainSample& Physical,std::span<const RegionVolume> Volumes,std::optional<double> MeasuredCanopy={},std::uint32_t PhysicalMeadowRegion=0)
{
    if(!Physical.Valid||!std::isfinite(Physical.WaterDepthM)||Physical.WaterDepthM<0.)return {};
    if(Physical.Wet||Physical.Channel||Physical.Pond||Physical.WaterDepthM>.025){Eco::Sample Out;Out.State=Eco::Status::Water;return Out;}
    const auto Climate=Field.Sample(X,Y);if(!Climate.Valid||Climate.NormalZ<=0.||Volumes.empty()||Volumes.size()>Eco::MaxRegions)return {};
    const auto& R=Field.GetRecipe();Eco::Site S;S.WaterContact=Eco::Contact::Dry;S.SoilEvidence=Eco::SoilSource::Proxy;S.CoastEvidence=Eco::CoastSource::Inland;S.SubstrateProxy=true;
    S.ElevationM=Climate.HeightM-R.SeaLevelM;S.GradeX=-Climate.NormalX/Climate.NormalZ;S.GradeY=-Climate.NormalY/Climate.NormalZ;
    S.Moisture=Climate.Moisture;S.Exposure=Climate.Exposure;S.Rock=Climate.RockPotential;S.Soil=1.-Climate.RockPotential;S.DrainageDistanceM=Climate.DrainageDistanceM;S.FlowAreaM2=Climate.FlowAreaM2;
    std::array<Eco::Influence,Eco::MaxRegions> I{};std::size_t Background=Volumes.size(),Meadow=Volumes.size();double Largest=0.;
    for(std::size_t N=0;N<Volumes.size();++N){const auto& V=Volumes[N];if(!Valid(V))return {};if(PhysicalMeadowRegion&&V.Definition->RegionId==PhysicalMeadowRegion)Meadow=N;if(V.Background){if(Background!=Volumes.size())return {};Background=N;}
        const auto Seed=R.Seed^Mix64(std::uint64_t(V.Definition->RegionId)^Mix64(Eco::RecipeRevision)^UINT64_C(0x3e9c0134ab47d862));const auto& C=V.Definition->Normal;
        const double Edge=V.EdgeJitterM*Noise(Seed,X,Y,64.,901);const double Radius=std::hypot(X-V.X,Y-V.Y)+Edge;
        const double Weight=V.Background?0.:1.-Smooth(V.InnerM,V.OuterM,Radius);Largest=std::max(Largest,Weight);
        const double Drift=Noise(Seed,X,Y,43.,903),Patch=Noise(Seed,X+14.*Drift,Y-8.*Drift,26.,905);
        const double Along=X*C.WindX+Y*C.WindY,Across=Y*C.WindX-X*C.WindY;
        I[N]={V.Definition,Weight,{Noise(Seed,X,Y,163.,907),Drift,Patch,Noise(Seed,X,Y,62.,909),Noise(Seed,X,Y,37.,911),Noise(Seed,.29*Along,Across+6.*Patch,18.,913)}};
    }
    if(Background==Volumes.size())return {};
    I[Background].Weight=1.-Largest;
    // Only the explicit alternate Rosewater recipe gives an authored open
    // region priority over overlapping woodland, and only within its actual
    // physically graded dry shoulder. No map override on steep or wet ground.
    if(R.Version==RosewaterWideMeadowTerrainVersion&&PhysicalMeadowRegion){
        if(Meadow==Volumes.size()||Meadow==Background)return {};
        const auto& L=Field.GetRosewaterLayout();const auto P=L.Local(X,Y);
        const double W=Rosewater::WideMeadowWeight(L,P.X,P.Y)*(1.-Smooth(.16,.30,Physical.Slope))*Smooth(6.,12.,Physical.DrainageDistanceM);
        for(std::size_t N=0;N<Volumes.size();++N)if(N!=Meadow)I[N].Weight*=1.-W;
        I[Meadow].Weight=std::max(I[Meadow].Weight,W);
    }
    return Eco::Evaluate(S,std::span<const Eco::Influence>(I.data(),Volumes.size()),MeasuredCanopy);
}
}
