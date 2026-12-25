#pragma once
#include "CommunityComposition.h"
#include <initializer_list>
#include "../Journey.h"

namespace Verdant::Ecoregions
{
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

    const double Strand=(1.-Ramp(2.,14.,S.CoastM))*(1.-Ramp(1.,6.,Z));
    const double Cliff=Ramp(.14,.65,Stone+.58*Slope+.14*Exposure);
    return Compose({Temp,Rain,Exposure,Solar,Salt,Flood,Bank,Damp,High,Cold,Damage,Mature,Open,Grove,Flat,Succession,Basin,Drift,Depth,Stone,Slope,Z,CoastBand,Strand,Cliff},MeasuredCanopy,P,Nearby);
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
