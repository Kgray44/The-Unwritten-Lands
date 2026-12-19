#pragma once
#include "Profiles.h"
#include <initializer_list>
#include "../Journey.h"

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
inline bool Accepts(const Terra::Valley::World& W)
{
    return W.Valid() && W.Course.Count<=Coast::CreekRoute::Capacity &&
        CoveSelection::ForestSeed(W.Field.Seed) &&
        CoveSelection::MatchesProducer(W.Field,Terra::Valley::Recipe,W.Producer,W.Digest);
}

inline bool Fraction(double V) { return V>=0. && V<=1.; }
inline bool ValidSite(const Terra::Valley::Site& S)
{
    // Allow roundoff at unity on interpolated samples.
    auto Unit=[](double V){ return V>=0. && V<=1.0000001; };
    auto Distance=[](double V){ return V>=0. && V<=4096.; };
    return S.ElevationM>0. && S.ElevationM<=512. && Unit(S.Bedrock) && Unit(S.Hardness) &&
        Unit(S.Moisture) && Unit(S.Exposure) && Unit(S.Soil) && Distance(S.CoastM) &&
        Distance(S.ChannelM) && Distance(S.SedimentM) && Distance(S.ScourM) &&
        Distance(S.TalusM) && S.AreaM2>=0. && S.AreaM2<=2.e6 && std::isfinite(S.CurvaturePerM);
}

inline double Clamp(double V) { return std::clamp(V,0.,1.); }
inline float UnitFloat(double V) { return float(Clamp(V)); }

// Face normals jump across the 4 m diagonals. Interpolate centred gradients
// of the same immutable heights for a continuous climatic aspect instead.
struct Gradient { double X,Y; };
inline Gradient Grade(const Terra::Valley::World& W,double X,double Y)
{
    using namespace Terra::Valley;
    const double U=(X+Half)/Step,V=(Y+Half)/Step;
    const int I=std::min(int(U),Width-2),J=std::min(int(V),Width-2);
    auto At=[&](int A,int B){
        const int L=std::max(0,A-1),R=std::min(Width-1,A+1);
        const int D=std::max(0,B-1),T=std::min(Width-1,B+1);
        return Gradient{.01*(W.HeightCm(Index(R,B))-W.HeightCm(Index(L,B)))/((R-L)*Step),
                        .01*(W.HeightCm(Index(A,T))-W.HeightCm(Index(A,D)))/((T-D)*Step)};
    };
    const auto A=At(I,J),B=At(I+1,J),C=At(I,J+1),D=At(I+1,J+1);
    auto Blend=[&](double Gradient::*Member){
        return Coast::Mix(Coast::Mix(A.*Member,B.*Member,U-I),Coast::Mix(C.*Member,D.*Member,U-I),V-J);
    };
    return {Blend(&Gradient::X),Blend(&Gradient::Y)};
}

inline Community Evaluate(const Terra::Valley::World& W,double X,double Y,
                          const Terra::Valley::Site& S,std::optional<double> MeasuredCanopy,
                          const Profiles& P,const Community* Nearby=nullptr)
{
    using Coast::Ramp;
    const Climate& Region=W.Digest==CoveSelection::Wildwood.Digest ? P.Wildwood :
        W.Digest==CoveSelection::Corrie.Digest ? P.Corrie : P.Ridge;
    auto Field=W.Field;
    Field.Seed=Coast::Scramble(Coast::Scramble(Field.Seed^W.Producer)^W.Digest);
    // Domain-separated fields in metres. The community drift bends stand
    // boundaries, while independent wind-aligned swaths record old storms.
    const double ClimateBand=Field.Noise(X,Y,163.,0xec0101);
    const double Drift=Field.Noise(X,Y,43.,0xec0201);
    const double Patch=Field.Noise(X+14.*Drift,Y-8.*Drift,26.,0xec0202);
    const double Grove=Field.Noise(X,Y,62.,0xec0203);
    const double Succession=Field.Noise(X,Y,37.,0xec0301);
    const double Along=X*Region.WindX+Y*Region.WindY;
    const double Across=Y*Region.WindX-X*Region.WindY;
    const double Storm=Field.Noise(.29*Along,Across+6.*Patch,18.,0xec0401);

    const auto G=Grade(W,X,Y);
    const double Slope=std::sqrt(G.X*G.X+G.Y*G.Y);
    const double Windward=(Region.WindX*G.X+Region.WindY*G.Y)/(1.+Slope);
    const double Solar=Clamp(.54-.94*G.Y/(1.+Slope)+.15*S.Exposure);
    const double Exposure=Clamp(S.Exposure+.58*Windward+.16*Ramp(.25,.85,Slope));
    const double Z=S.ElevationM;
    const double CoastBand=(1.-Ramp(5.,54.,S.CoastM))*(1.-Ramp(4.,21.,Z));
    const double Salt=CoastBand*(.58+.42*Exposure);
    const double Bank=1.-Ramp(3.,24.,S.ChannelM);
    const double Rain=Clamp(Region.Rainfall+.17*ClimateBand+.43*Windward);
    const double Temp=13.+Region.OffsetC-.0065*Z+2.3*(Solar-.5)-1.7*Exposure+.9*ClimateBand;
    const double Stone=Clamp(.73*S.Bedrock+.15*S.Hardness+.19*Ramp(.01,.24,S.TalusM)
                           +.14*Ramp(.04,.32,S.ScourM));
    const double Fine=Ramp(.01,.2,S.SedimentM-S.TalusM);
    const double Depth=Clamp(.82*S.Soil+.22*Fine-.12*Stone);
    const double Basin=Ramp(-.008,.045,S.CurvaturePerM);
    const double Drain=Ramp(32.,1056.,S.AreaM2);
    const double Flat=1.-Ramp(.05,.34,Slope);
    // Flood susceptibility only. Elevation above mean sea level and
    // proximity to the fitted course never establish a water contact.
    const double Flood=Clamp(Flat*(.58*Bank+.38*Drain+.25*Basin+
                             .52*CoastBand*(1.-Ramp(.5,3.,Z))));
    const double Damp=Clamp(.72*S.Moisture+.19*Rain+.15*Flood+.09*Basin+
                            .06*Fine-.12*Exposure-.07*Solar);
    const double High=Z-Region.TreelineM+14.*Exposure+6.*ClimateBand;
    const double Cold=1.-Ramp(8.5,13.7,Temp);
    const double Damage=Ramp(.42,.87,Storm+.21*Exposure+.32*(Region.Storminess-.5));
    const double Mature=Ramp(-.56,.57,Succession+.22*Grove-.36*Damage);
    const double Open=Ramp(.17,.81,Patch+.48*Grove+.23*(Solar-.5)-.19*Damp);

    // Partition overlapping niches by habitat. Each split conserves mass,
    // leaving an explicit mixed-forest ecotone between the specialists.
    Community Out{};
    double Remaining=1.;
    auto Allocate=[&](Family F,double Suitability){
        const double Part=Remaining*Clamp(Suitability);
        Out.Weights[unsigned(F)]=float(Part);
        Remaining-=Part;
    };
    const double Strand=(1.-Ramp(2.,14.,S.CoastM))*(1.-Ramp(1.,6.,Z));
    const double Cliff=Ramp(.14,.65,Stone+.58*Slope+.14*Exposure);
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

// Metres in island coordinates. Pass only the exact W.At(X,Y) site from
// this immutable world. Absent means unsupported, invalid or below sea level.
inline std::optional<Community> Sample(const Terra::Valley::World& W,double X,double Y,
    const Terra::Valley::Site& S,std::optional<double> MeasuredCanopy={},const Profiles& P=Defaults)
{
    if (!Detail::Accepts(W) || !(std::abs(X)<=Terra::Valley::Half && std::abs(Y)<=Terra::Valley::Half) ||
        !Detail::ValidSite(S) || (MeasuredCanopy && !Detail::Fraction(*MeasuredCanopy)) ||
        (&P!=&Defaults && !P.Valid())) return {};
    return Detail::Evaluate(W,X,Y,S,MeasuredCanopy,P);
}

inline std::optional<Community> Sample(const Terra::Valley::World& W,double X,double Y,
    std::optional<double> MeasuredCanopy={},const Profiles& P=Defaults)
{
    if (!Detail::Accepts(W)) return {};
    const auto S=W.At(X,Y);
    if (!S) return {};
    return Sample(W,X,Y,*S,MeasuredCanopy,P);
}
}
