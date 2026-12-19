#pragma once
#include "Community.h"

namespace Verdant::Ecoregions::District
{
// Fresh 2 km edition only. The caller binds one immutable Chart and Ground
// to the same recipe. No chart generation, local tile seed or live weather.
inline constexpr unsigned Revision=3;
static_assert(FamilyCount==16);
struct Context
{
    std::array<double,FamilyCount> Affinity;
};

struct Site
{
    double X,Y,ElevationM,CoastM,ChannelM,BankM,LandscapeGrade;
    double Soil,Bedrock,Moisture,Exposure,Solar,Drainage;
    Context Region;
};

template<class GroundSite>
inline Site At(const GroundSite& S,const Context& Region)
{
    return {S.X,S.Y,S.ElevationM,S.CoastM,S.ChannelM,S.BankM,S.LandscapeGrade,
        S.Soil,S.Bedrock,S.Moisture,S.Exposure,S.Solar,S.Drainage,Region};
}

struct ClimateNormals
{
    double TemperatureC,Rainfall,TreelineM;
};

// Art-directed growing season equilibrium over compressed relief. Aspect,
// terrain shelter and maritime influence are continuous within a chart.
// No feedback from district labels, current storms or placed trees.
inline ClimateNormals Normals(const Site& S)
{
    using Coast::Ramp;
    const double Inland=Ramp(0.,240.,S.CoastM);
    const double High=Ramp(20.,142.,S.ElevationM);
    const double Solar=S.Solar-.5,Wind=S.Exposure-.5;
    return {14.1-.044*S.ElevationM+2.1*Solar-1.9*Wind-.48*Inland,
        Detail::Clamp(.64+.16*High+.12*Wind-.13*Inland-.08*Solar),
        115.+12.*Solar-16.*Wind-6.*Ramp(.32,.92,S.LandscapeGrade)-4.*S.Bedrock};
}

inline bool Valid(const Site& S)
{
    if (!(std::abs(S.X)<=1024. && std::abs(S.Y)<=1024. && S.ElevationM>0. &&
          S.ElevationM<=512. && S.CoastM>=0. && S.BankM>=0. && S.ChannelM>=0. &&
          S.LandscapeGrade>=0. && std::isfinite(S.CoastM+S.BankM+S.ChannelM+S.LandscapeGrade))) return false;
    for (double V:{S.Soil,S.Bedrock,S.Moisture,S.Exposure,S.Solar,S.Drainage})
        if (!(V>=0. && V<=1.0000001)) return false;
    double Sum=0.;
    for (double V:S.Region.Affinity)
    {
        if (!(V>=0. && V<=1.0000001)) return false;
        Sum+=V;
    }
    return std::abs(Sum-1.)<=1.e-5;
}

inline std::optional<Community> Sample(const Site& S,const Profiles& P=Defaults)
{
    using Detail::Clamp;
    using Detail::UnitFloat;
    using Coast::Ramp;
    using F=Family;
    if (!Valid(S) || (&P!=&Defaults && !P.Valid())) return {};
    const auto Climate=Normals(S);
    const double Z=S.ElevationM,G=S.LandscapeGrade;
    const double Flat=1.-Ramp(.06,.38,G);
    const double Shore=(1.-Ramp(6.,34.,S.CoastM))*(1.-Ramp(1.5,12.,Z));
    const double Maritime=(1.-Ramp(32.,124.,S.CoastM))*(1.-Ramp(12.,48.,Z));
    const double Salt=Maritime*(.28+.34*S.Exposure+.38*Shore);
    const double River=(1.-Ramp(3.,30.,S.BankM))*(1.-.8*Shore);
    // Terra's contributing area follows one receiver. On a low, damp
    // estuarine bench the adjacent soft soil also retains moisture.
    // Limit lateral storage to the final bank corridor and exclude the
    // active shore. This is suitability, never a new water surface.
    const double Mouth=(1.-Ramp(5.,10.,Z))*(1.-Ramp(90.,220.,S.CoastM));
    const double Retention=Ramp(.26,.49,S.Soil)*(1.-Ramp(.17,.40,S.Bedrock));
    // The signed moisture already includes a 24 m bank-distance fade.
    // Limit it by lateral reach instead of multiplying two distance fades.
    // At the single outlet the margin and centreline distances differ by
    // the channel half-width. Cap its effect at one extra 10 m shoulder.
    const double Shoulder=std::clamp(S.ChannelM-S.BankM,0.,10.);
    const double Reach=1.-Ramp(11.+Shoulder,22.+Shoulder,S.BankM);
    const double MoistSoil=Ramp(.32,.40,S.Moisture);
    const double Shelf=1.-Ramp(.18,.38,G);
    const double Bench=Mouth*Shelf*(1.-Shore)*Retention*std::min(Reach,MoistSoil);
    const double Flood=std::max(.92*Bench,Clamp(Flat*(.56*S.Drainage+.36*River+.17*S.Moisture)));
    const double Damp=Clamp(.58*S.Moisture+.21*Climate.Rainfall+.22*Flood+
        .15*S.Drainage-.12*S.Exposure-.08*S.Solar+.14*Bench);
    const double Deep=Ramp(.09,.76,S.Soil)*(1.-.68*S.Bedrock);
    const double Stone=Clamp(.70*S.Bedrock+.43*Ramp(.24,.84,G)+.13*S.Exposure);
    const double Height=Z-Climate.TreelineM;
    const double Cold=1.-Ramp(7.8,13.3,Climate.TemperatureC);
    const double Alpine=Ramp(-5.,17.,Height);
    const double Sub=Ramp(-43.,-9.,Height)*(1.-Alpine);
    const double Hill=Ramp(16.,72.,Z);
    const double Timber=(1.-Shore)*(1.-Ramp(-22.,7.,Height))*(1.-.83*Ramp(.56,1.22,G));
    const double OpenGround=(1.-Shore)*(1.-Ramp(-20.,8.,Height))*Flat;
    const double Forest=Timber*(.48+.52*Deep)*(1.-.62*River);
    const double Wetland=std::max(Bench,Flat*Ramp(.42,.76,Damp)*Ramp(.29,.77,Flood)*(1.-Shore));

    // Local environmental gates precede district competition. A strong
    // anchor cannot turn an inland summit into a dune or a dry rib into
    // marsh. Squared relative support sharpens interiors without a step
    // across ties. Faint tails retain an ordinary mixed-wood matrix.
    const auto& A=S.Region.Affinity;
    const double Peak=*std::max_element(A.begin(),A.end());
    std::array<double,FamilyCount> Raw{};
    auto Offer=[&](F Kind,double Suitability,double Background)
    {
        const unsigned I=unsigned(Kind);
        const double Support=A[I]/Peak;
        Raw[I]=Clamp(Suitability)*(Background+6.*Support*Support);
    };
    Offer(F::OldGrowth,Forest*(.4+.6*Cold)*(.56+.44*Deep),.28);
    Offer(F::Hardwood,Forest*(1.-.87*Cold)*(.27+.73*Deep),.39);
    Offer(F::Mixed,Forest,.62);
    Offer(F::Young,Timber*(.48+.52*S.Solar)*(1.-.71*River),.13);
    Offer(F::Mossy,Forest*Ramp(.25,.67,Damp)*(1.-.44*S.Exposure),.19);
    Offer(F::Meadow,OpenGround*(.32+.68*S.Solar)*(1.-.85*Wetland),.075);
    Offer(F::Clearing,Timber*(.17+.83*Flat)*(.4+.60*S.Solar),.055);
    Offer(F::Riparian,River*(.42+.58*Damp)*(1.-.75*Ramp(.35,.91,G)),2.6);
    Offer(F::Marsh,Wetland,3.1);
    Offer(F::Mountain,(1.-Shore)*(1.-Alpine)*Hill*(.28+.72*Stone),.32);
    Offer(F::Subalpine,Sub,1.6);
    Offer(F::Alpine,Alpine,3.6);
    Offer(F::Dune,Shore*(1.-Ramp(.12,.57,Stone))*(.2+.8*Flat),1.6);
    Offer(F::RockyCoast,Shore*(.08+.92*Ramp(.11,.58,Stone)),2.2);
    Offer(F::CoastalWood,Maritime*Timber*(1.-.73*River),1.6);
    Offer(F::Storm,Timber*(.21+.79*S.Exposure)*(1.-.66*River),.065);

    double Mass=0.;
    for (double V:Raw) Mass+=V;
    if (!(Mass>0.)) return {};
    Community C{};
    for (unsigned I=0;I<FamilyCount;++I) C.Weights[I]=float(Raw[I]/Mass);
    const auto Blend=[&](std::uint8_t Profile::*Metric)
    {
        double V=0.;
        for (unsigned I=0;I<FamilyCount;++I) V+=C.Weights[I]*(P.Rows[I].*Metric);
        return Clamp(.01*V);
    };
    C.TemperatureC=float(Climate.TemperatureC);
    C.Rainfall=float(Climate.Rainfall);
    C.Exposure=UnitFloat(S.Exposure);
    C.Solar=UnitFloat(S.Solar);
    C.Salt=UnitFloat(Salt);
    C.Flood=UnitFloat(Flood);
    C.Conifer=UnitFloat(Blend(&Profile::Conifer));
    C.Hardwood=UnitFloat(Blend(&Profile::Hardwood));
    C.Pioneer=UnitFloat(Blend(&Profile::Pioneer));
    C.Wetwood=UnitFloat(Blend(&Profile::Wetwood));
    C.Age=UnitFloat(Blend(&Profile::Age)*(.86+.14*Deep));
    C.Disturbance=UnitFloat(C.Weight(F::Storm)+.38*C.Weight(F::Young)+.21*C.Weight(F::Clearing));
    const double Roots=(.38+.62*Ramp(.015,.46,S.Soil))*(1.-Ramp(.65,1.32,G))*
        (1.-.78*Ramp(.56,.97,S.Bedrock))*(1.-Ramp(1.,17.,Height))*(1.-.79*Flood*Flood);
    C.Density=UnitFloat(Blend(&Profile::Density)*Roots);
    C.Closure=UnitFloat(Blend(&Profile::Closure)*Roots);
    C.Canopy=C.Closure;
    C.HasMeasuredCanopy=false;
    C.Moisture=UnitFloat(Damp+.09*C.Closure);
    C.Humidity=UnitFloat(.27*C.Rainfall+.54*C.Moisture+.14*C.Closure+.16*River-.10*S.Exposure);
    C.Shrub=UnitFloat(Blend(&Profile::Shrub)*(1.-.26*C.Closure));
    C.Grass=UnitFloat(Blend(&Profile::Grass)*(1.-.71*C.Closure));
    C.TuftHeight=UnitFloat(Blend(&Profile::TuftHeight)*(1.-.44*S.Exposure));
    C.Litter=UnitFloat(Blend(&Profile::Litter)*(.43+.57*C.Closure));
    C.Moss=UnitFloat(Blend(&Profile::Moss)*(.21+.66*C.Moisture+.24*C.Closure));
    C.Deadwood=UnitFloat(Blend(&Profile::Deadwood));
    C.Fungi=UnitFloat(C.Deadwood*C.Moisture*(.23+.77*C.Closure));
    C.Shelter=UnitFloat(.53*C.Closure+.28*C.Shrub+.21*(1.-S.Exposure)+.09*C.Deadwood);
    C.Insects=UnitFloat((.54*C.Humidity+.36*C.Grass+.24*Flood)*Ramp(5.,12.,C.TemperatureC));
    C.Rustle=UnitFloat(.68*C.Closure*(1.-.74*C.Conifer)+.44*C.Grass+.22*C.Shrub);
    C.Creak=UnitFloat(C.Closure*C.Age*(.54+.46*C.Conifer)+.39*C.Disturbance);
    C.Crunch=UnitFloat(C.Litter*(1.-.82*C.Moisture)*(.62+.38*C.Hardwood));
    C.Mud=UnitFloat(C.Moisture*(.58*Deep+.47*Flood));
    return C;
}

struct Stand
{
    double Enclosure,Open,Pioneer,Lee,Evergreen,Mature,Fallen,Density,Moisture;
};

// Pre-growth only. These are site preferences, never a right to plant.
// Keep an open shoulder above the treeline even under a forest district.
inline Stand Pressure(const Community& C)
{
    using Detail::Clamp;
    const double Alpine=C.Weight(Family::Alpine);
    const double Sedge=C.Weight(Family::Marsh);
    const double Coastline=C.Weight(Family::Dune)+C.Weight(Family::RockyCoast);
    const double Open=Clamp(C.Weight(Family::Meadow)+.80*C.Weight(Family::Clearing)+
        Alpine+Sedge+Coastline+.34*C.Weight(Family::Storm));
    const double Young=C.Weight(Family::Young);
    const double Broken=C.Weight(Family::Storm);
    const double Enclosure=Clamp((.61*C.Closure+.39*C.Density)*(1.-.83*Open));
    const double Mature=Clamp(C.Age*(1.-.82*C.Disturbance)*(1.-Open));
    const double Lee=Clamp(.52*C.Shelter+.37*(1.-C.Exposure)+.11*C.Moisture);
    return {Enclosure,Open,Clamp(C.Pioneer+.22*Young+.36*Broken),Lee,
        Clamp(C.Conifer+.08*C.Weight(Family::Subalpine)),Mature,
        Clamp(C.Deadwood*(.28+.51*Mature+.51*C.Disturbance)*(1.-.85*(Coastline+Alpine+Sedge))),
        C.Density,C.Moisture};
}

struct Plants
{
    double Fronds,Short,Bank,Thicket,Regrowth;
};

// Read the accepted floor only after the stand freezes. Preserve the open
// core of the meadow and mineral exposures even near an overhanging crown.
template<class Floor>
inline Plants Understory(const Community& C,const Floor& G)
{
    using Detail::Clamp;
    const double Gap=C.Weight(Family::Meadow)+C.Weight(Family::Clearing);
    const double Bank=C.Weight(Family::Riparian)+C.Weight(Family::Marsh);
    const double Low=C.Weight(Family::Alpine)+C.Weight(Family::Dune)+C.Weight(Family::RockyCoast);
    const double Room=(1.-Low)*(1.-.93*Gap);
    const double Mat=Clamp(.48*G.Duff+.34*G.Moss+.35*G.Leaves+.13*G.Needles);
    const double Fern=Room*C.Moisture*(.21+.79*G.Shade)*(.48+.70*Mat)*(1.-.57*C.Exposure);
    const double Opening=Clamp(.46*Gap+.57*Low+.63*C.Grass+.26*C.Exposure);
    const double Shrub=Room*(.64*C.Shrub+.35*G.Regrowth+.24*C.Weight(Family::Young));
    const double Renew=Room*(.34*G.Regrowth+.38*C.Disturbance+.63*C.Weight(Family::Young));
    return {Clamp(1.65*Fern),Clamp(Opening*(1.-.58*G.Shade)),
        Clamp(Bank*(.32+.88*C.Moisture)*(1.-C.Salt)),Clamp(Shrub*(1.-.34*G.Shade)),
        Clamp(Renew*(1.-.36*G.Shade))};
}
}
