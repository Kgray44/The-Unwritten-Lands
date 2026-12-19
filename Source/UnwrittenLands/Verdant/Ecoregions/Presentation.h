#pragma once
#include "Neighbourhood.h"
#include "Verdant/Biosphere/Woodland.h"
#include "Verdant/WoodlandSound.h"

namespace Verdant::Ecoregions
{
// Stateless targets. Use Core's existing time filters and environmental
// clock. Never feed these presentation weights into physical placement.
struct LocalPatches
{
    float Mossy,Opening,Windthrow,WetMargin;
};

struct Soundscape
{
    // Multipliers on existing targets before Core's fades. Preserve nearby
    // breakers. Other fields are optional sends for genuinely available
    // voices, never instructions to synthesize water or wildlife.
    float GroundWind=1.f,DistantSurf=1.f;
    float Conifer=0,Hardwood=0,Grass=0,Reeds=0,Insects=0,Creak=0;
    float SurfAt(float Beach) const
    {
        return std::lerp(DistantSurf,1.f,std::clamp(Beach,0.f,1.f));
    }
};

struct Presentation
{
    Sound::Mix Voices{};
    LocalPatches Patches{};
    Soundscape Audio{};
    float Shrub=0,Grass=0,Fern=0,Shelter=0,Interception=0,SkyAccess=0;
    float Humidity=0,Insects=0,Exposure=0,TemperatureC=0,OpticalShade=0;
    std::optional<float> ProjectedCover;
};

struct Air
{
    double WindX,WindY; // downwind velocity m/s in the island frame
    double Wet;         // existing local rain/film response, 0..1
};

// Optional projected coverage must describe this stand and location.
// Provide the same view-independent spatial filter as the optical samples.
// An absent field explicitly selects the frozen optical canopy estimate.
struct Projection
{
    std::uint32_t Digest;
    std::uint64_t Parents;
    double X,Y,Cover;
};

inline std::optional<Presentation> Present(const Terra::Valley::World& W,
    const Biosphere::Woodland::Canopy& T,double X,double Y,Air A,
    const Profiles& P=Defaults,std::optional<Projection> Measured={},bool Grouped=false)
{
    if (!T.Current(W) || !T.Count() || !Detail::Accepts(W) || !Detail::Fraction(A.Wet) ||
        !std::isfinite(A.WindX) || !std::isfinite(A.WindY)) return {};
    if (Measured && (Measured->Digest!=W.Digest || Measured->Parents!=T.Snapshot() ||
        Measured->X!=X || Measured->Y!=Y || !Detail::Fraction(Measured->Cover))) return {};

    // A symmetric compact kernel follows the listener. Unlike grid-cell
    // lookups it does not change cohorts when a tile boundary is crossed.
    struct Tap { double U,V,Mass; };
    constexpr Tap Kernel[]={{0,0,4},{2,0,1},{-2,0,1},{0,2,1},{0,-2,1},
                            {3,3,.5},{3,-3,.5},{-3,3,.5},{-3,-3,.5}};
    const auto Center=W.At(X,Y);
    if (!Center || !Detail::ValidSite(*Center)) return {};
    const double Speed=std::hypot(A.WindX,A.WindY);
    if (!std::isfinite(Speed)) return {};
    const double Scale=std::max(1.,Speed);
    double Shade=0.,Needles=0.,Leaves=0.,Moss=0.,Sun=0.,Lee=0.,Total=0.;
    for (const auto& K:Kernel)
    {
        const double U=X+K.U,V=Y+K.V;
        const auto F=T.At(W,U,V);
        const auto S=W.At(U,V);
        if (!F || !S) return {};
        // Fade seaward taps without treating ocean as a patch of grass.
        const double Weight=K.Mass*Coast::Ramp(0.,1.,S->ElevationM);
        const double Upwind=std::max(0.,-(K.U*(A.WindX/Scale)+K.V*(A.WindY/Scale)));
        const double Rise=Coast::Ramp(.15,2.,S->ElevationM-Center->ElevationM);
        Lee+=Weight*Upwind*(.54*F->Shade+.46*Rise);
        Shade+=Weight*F->Shade;
        Needles+=Weight*F->Needles;
        Leaves+=Weight*F->Leaves;
        Moss+=Weight*F->Moss;
        Sun+=Weight*F->Sun;
        Total+=Weight;
    }
    if (!(Total>0.)) return {};
    Shade/=Total;
    const double Cover=Measured ? Measured->Cover : Shade;
    // Preserve public Sample's measured-canopy semantics. Here the output
    // explicitly records optical provenance and never exports a false flag.
    const auto C=Grouped ? Neighbourhood(W,X,Y,*Center,Cover,P) : Sample(W,X,Y,*Center,Cover,P);
    if (!C) return {};
    Presentation Out;
    Out.OpticalShade=Detail::UnitFloat(Shade);
    if (Measured) Out.ProjectedCover=float(Cover);
    Out.Shrub=C->Shrub;
    Out.Grass=C->Grass;
    Out.Fern=Detail::UnitFloat((.31+.69*C->Moisture)*(.25+.75*Cover)*
        (.25*C->Shrub+.35*C->Moss+.40*Moss/Total));
    Out.Shelter=Detail::UnitFloat(.43*Cover+.19*C->Shrub+.19*(1.-C->Exposure)+.34*Lee/Total);
    Out.Interception=Detail::UnitFloat(Cover*(.72+.28*C->Conifer));
    Out.SkyAccess=Detail::UnitFloat((1.-Cover)*(.58+.42*C->Solar));
    Out.Humidity=C->Humidity;
    Out.Insects=C->Insects;
    Out.Exposure=C->Exposure;
    Out.TemperatureC=C->TemperatureC;
    const Sound::Habitat Ear{Cover,Needles/Total,Leaves/Total,Moss/Total,
        std::max(.55*Center->Moisture,A.Wet),C->Exposure,Center->ElevationM,
        C->Grass*(.45+.55*Sun/Total)};
    Out.Voices=Sound::Listen(Ear,*C);
    const double Riparian=C->Weight(Family::Riparian),Marsh=C->Weight(Family::Marsh);
    const double Wet=Riparian+Marsh;
    const double Open=C->Weight(Family::Meadow)+C->Weight(Family::Clearing);
    const double Damage=C->Weight(Family::Storm);
    const double Mossy=C->Weight(Family::Mossy);
    Out.Patches={Detail::UnitFloat(Mossy*(.4+.6*Moss/Total)),
                 Detail::UnitFloat(Open*(1.-Cover)),
                 Detail::UnitFloat(Damage*C->Disturbance),Detail::UnitFloat(Wet*C->Moisture)};
    const double Timber=Cover*(.5+.5*Out.Shelter);
    Out.Audio.GroundWind=Detail::UnitFloat(1.-.42*Out.Shelter*(1.-.52*C->Exposure));
    Out.Audio.DistantSurf=Detail::UnitFloat(1.-.47*Timber*(1.-C->Salt));
    if (Grouped)
    {
        // Only existing timber can temper the sound. Keep exposed storm
        // openings brighter than dense mature stands at the same wind.
        const double Baffle=Cover*C->Closure*(.4+.6*C->Age)*(1.-.83*Damage);
        Out.Audio.GroundWind=Detail::UnitFloat(Out.Audio.GroundWind*(1.-.26*Baffle));
        Out.Audio.DistantSurf=Detail::UnitFloat(Out.Audio.DistantSurf*(1.-.34*Baffle*(1.-C->Salt)));
    }
    Out.Audio.Conifer=Detail::UnitFloat(Cover*Needles/Total*(.54+.46*C->Conifer));
    Out.Audio.Hardwood=Detail::UnitFloat(Out.Voices.Broadleaf*(.62+.38*C->Hardwood));
    Out.Audio.Grass=Detail::UnitFloat(Out.Voices.Grass*(.50+.50*Open));
    Out.Audio.Reeds=Detail::UnitFloat(Wet*C->Grass*C->Moisture*(1.-C->Salt));
    Out.Audio.Insects=Detail::UnitFloat(C->Insects*(.29+.71*(Wet+Open))*(1.-.65*A.Wet));
    Out.Audio.Creak=Detail::UnitFloat(Cover*C->Creak*(.61+.39*Damage));
    return Out;
}
}
