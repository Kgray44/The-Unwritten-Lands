#pragma once
#include "Profiles.h"
#include "../../CoastField.h"
#include <initializer_list>
#include <optional>

namespace Verdant::Ecoregions
{
// Unitless [0,1] suitability unless labelled. No tree, water, climate or
// collision authority. Only terrain and profile inputs affect the weights.
struct Community
{
    std::array<float,FamilyCount> Weights{};
    float TemperatureC,Rainfall,Humidity,Moisture,Exposure,Solar,Salt,Flood;
    float Conifer,Hardwood,Pioneer,Wetwood,Age,Disturbance,Density,Closure;
    float Canopy,Shrub,Grass,TuftHeight,Litter,Moss,Deadwood,Fungi;
    float Shelter,Insects,Rustle,Creak,Crunch,Mud;
    bool HasMeasuredCanopy;

    float Weight(Family F) const { return F<Family::Count ? Weights[unsigned(F)] : 0.f; }
    bool operator==(const Community&) const=default;
};
static_assert(sizeof(Community)<=192);

namespace Detail
{
inline double Clamp(double V) { return std::clamp(V,0.,1.); }
inline float UnitFloat(double V) { return float(Clamp(V)); }
// Inputs already derived by the terrain/climate owner. One family allocator
// and one profile/layer composition for every terrain producer. Physical water,
// collision, assets and occupied canopy remain separate authority.
struct CompositionDrivers
{
    double Temp,Rain,Exposure,Solar,Salt,Flood,Bank,Damp,High,Cold,Damage,Mature,Open,Grove,Flat,Succession,Basin,Drift,Depth,Stone,Slope,Z,CoastBand,Strand,Cliff;
};
inline Community Compose(const CompositionDrivers& Drivers,std::optional<double> MeasuredCanopy,
                         const Profiles& P,const Community* Nearby=nullptr)
{
    using Coast::Ramp;
    const auto& [Temp,Rain,Exposure,Solar,Salt,Flood,Bank,Damp,High,Cold,Damage,Mature,Open,Grove,Flat,Succession,Basin,Drift,Depth,Stone,Slope,Z,CoastBand,Strand,Cliff]=Drivers;
    // Partition overlapping niches by habitat. Each split conserves mass,
    // leaving an explicit mixed-forest ecotone between the specialists.
    Community Out{};
    double Remaining=1.;
    auto Allocate=[&](Family F,double Suitability){
        const double Part=Remaining*Clamp(Suitability);
        Out.Weights[unsigned(F)]=float(Part);
        Remaining-=Part;
    };
    Allocate(Family::RockyCoast,Strand*Cliff);
    // Both coast types together take precisely the strand fraction.
    const double Sand=Strand*(1.-Cliff);
    Out.Weights[unsigned(Family::Dune)]=float(Sand);
    Remaining=1.-Strand;
    Allocate(Family::Marsh,Ramp(.53,.85,Damp)*Ramp(.25,.78,Flood)*Flat);
    Allocate(Family::Riparian,Bank*(.72+.28*Depth)*(1.-.69*Ramp(.31,.95,Slope)));
    Allocate(Family::CoastalWood,CoastBand*(.77+.23*Exposure));
    Allocate(Family::Alpine,Ramp(-3.,17.,High));
    Allocate(Family::Subalpine,Ramp(-25.,1.,High)*(.75+.25*Cold));
    Allocate(Family::Mountain,Ramp(.27,.69,Stone+.24*Exposure+.31*Slope)*Ramp(5.,28.,Z));
    Allocate(Family::Meadow,Open*Ramp(-.42,.41,Grove+.25*Solar)*(.58+.42*Flat));
    Allocate(Family::Storm,Damage);
    Allocate(Family::Clearing,Open);
    Allocate(Family::Young,(1.-Mature)*Ramp(-.04,.58,-Succession+.26*Damage));
    Allocate(Family::Mossy,Ramp(.34,.66,Damp)*(.65+.35*Basin)*(.61+.39*Mature));
    Allocate(Family::OldGrowth,Mature*Ramp(.18,.81,Cold+.28*Drift+.23*Depth));
    Allocate(Family::Hardwood,(1.-Cold)*Ramp(-.42,.43,Drift+.41*Depth-.22*Exposure));
    Allocate(Family::Mixed,1.);

    if (Nearby)
    {
        // Neighbour support changes competition only within the same site
        // type. Preserve local shore, wetland, salt and treeline boundaries.
        // Zero suitability stays zero. No snapping to a winning family.
        auto Compete=[&](std::initializer_list<Family> Group)
        {
            double Mass=0.,Score=0.;
            for (Family F:Group)
            {
                const double Local=Out.Weight(F);
                Mass+=Local;
                const double Support=.14+Nearby->Weight(F);
                const double Value=Local*Support*Support;
                Out.Weights[unsigned(F)]=float(Value);
                Score+=Value;
            }
            if (Score>0.) for (Family F:Group)
                Out.Weights[unsigned(F)]=float(Out.Weight(F)*(Mass/Score));
        };
        Compete({Family::OldGrowth,Family::Hardwood,Family::Mixed,Family::Young,
                 Family::Mossy,Family::Storm,Family::Meadow,Family::Clearing});
        Compete({Family::Mountain,Family::Subalpine,Family::Alpine});
    }

    auto Blend=[&](std::uint8_t Profile::*Member){
        double Total=0.;
        for (unsigned I=0;I<FamilyCount;++I) Total+=Out.Weights[I]*(P.Rows[I].*Member);
        return UnitFloat(.01*Total);
    };
    Out.TemperatureC=float(Temp);
    Out.Rainfall=float(Rain);
    Out.Exposure=float(Exposure);
    Out.Solar=float(Solar);
    Out.Salt=float(Salt);
    Out.Flood=float(Flood);
    Out.Conifer=Blend(&Profile::Conifer);
    Out.Hardwood=Blend(&Profile::Hardwood);
    Out.Pioneer=Blend(&Profile::Pioneer);
    Out.Wetwood=Blend(&Profile::Wetwood);
    Out.Age=UnitFloat(Blend(&Profile::Age)*(.76+.24*Mature));
    Out.Disturbance=UnitFloat(Damage*(1.-Strand)*(1.-Out.Weight(Family::Alpine)));
    const double Roots=(1.-.78*Ramp(.42,.95,Slope))*(.72+.28*Depth);
    Out.Density=UnitFloat(Blend(&Profile::Density)*Roots);
    Out.Closure=UnitFloat(Blend(&Profile::Closure)*(.59+.41*Roots));

    // Measurements refine the floor, never the placement inputs above.
    Out.HasMeasuredCanopy=MeasuredCanopy.has_value();
    Out.Canopy=float(MeasuredCanopy.value_or(Out.Closure));
    const double Shade=Out.Canopy;
    Out.Moisture=UnitFloat(Damp+.13*Shade);
    Out.Humidity=UnitFloat(.33*Rain+.46*Out.Moisture+.14*Shade+.15*Bank-.13*Exposure);
    Out.Shrub=UnitFloat(Blend(&Profile::Shrub)*(1.-.31*Shade));
    Out.Grass=UnitFloat(Blend(&Profile::Grass)*(1.-.72*Shade));
    Out.TuftHeight=UnitFloat(Blend(&Profile::TuftHeight)*(1.-.38*Exposure));
    Out.Litter=UnitFloat(Blend(&Profile::Litter)*(.53+.47*Shade));
    Out.Moss=UnitFloat(Blend(&Profile::Moss)*(.24+.67*Out.Moisture+.26*Shade));
    Out.Deadwood=Blend(&Profile::Deadwood);
    Out.Fungi=UnitFloat(Out.Deadwood*Out.Moisture*(.32+.85*Shade));
    Out.Shelter=UnitFloat(.42*Shade+.42*Out.Shrub+.28*Out.Deadwood-.16*Exposure);
    Out.Insects=UnitFloat((.54*Out.Humidity+.26*Out.Grass+.25*Flood)*Ramp(4.,12.,Temp));
    Out.Rustle=UnitFloat(Shade*(1.-.79*Out.Conifer)+.42*Out.Grass+.24*Out.Shrub);
    Out.Creak=UnitFloat(Shade*Out.Age*(.51+.49*Out.Conifer)+.32*Out.Disturbance);
    Out.Crunch=UnitFloat(Out.Litter*(1.-.79*Out.Moisture)*(.63+.37*Out.Hardwood));
    Out.Mud=UnitFloat(Out.Moisture*(.62*Depth+.38*Flood));
    return Out;
}
}
}
