#pragma once
#include "../Habitat.h"
#include "Terra/Valley.h"
#include "Arbor/Stand.h"
#include "Biosphere/Lineage.h"

namespace Verdant::Wildwood
{
// Stand gaps follow drainage and broken, wind-exposed ridges. Coherent
// recruitment patches determine the competition for light at tree scale.
inline Coast::Habitat Habitat(const Coast::Field& F,double X,double Y,double Z,double Grade,double Moisture)
{
    using Coast::Ramp;
    const double Drift=F.Noise(X,Y,38.,14130);
    const double Fold=F.Noise(X+19.*Drift,Y-12.*Drift,66.,14131);
    const double Opening=F.Noise(X,Y,13.,14132);
    const double Root=Ramp(1.36,4.8,Z)*(1.-Ramp(.22,.64,Grade));
    const double Water=Ramp(.17,.55,Moisture)*(1.-Ramp(.72,.98,Moisture));
    const double Trees=Root*Ramp(-.41,.34,Fold+.47*Drift+.32*Opening+.4*Water-.13)
        *(1.-Ramp(52.,88.,Z));
    const double Flowers=Root*(1.-Trees)*Ramp(-.56,.38,Opening+.35*Water);
    const double Tufts=Ramp(-.54,.38,F.Noise(X+2.*Opening,Y,2.4,14133));
    return {Trees,Flowers,Root*(.12+.67*Tufts+.29*Water+.24*Flowers)*(1.-.78*Trees),
            .46+.55*Tufts+.67*Flowers+.28*Moisture};
}

struct Stem
{
    std::uint64_t Id;
    unsigned Form;
    double X,Y,Z,Scale,Yaw;
};

// Display cues are only needed on acceptance. Keep them out of the
// persistent canopy snapshot and the competition and clearance passes.
struct DisplayGrowth
{
    double Exposure=0., Maturity=0.;
};

// Each tree is born from a signed cell. Priority removes close rivals across
// cells without using enumeration order or which area the player can see.
struct Seedling
{
    double X,Y,Priority;
};
inline Seedling Scatter(unsigned Seed,int I,int J)
{
    return {3.08*(I+.04+.92*Coast::Unit(Seed,I,J,14134)),
            3.08*(J+.04+.92*Coast::Unit(Seed,I,J,14135)),Coast::Unit(Seed,I,J,14136)};
}
constexpr int Limit=154;
template<bool Independent=false,class Clear>
inline std::optional<Stem> Grow(const Terra::Valley::World& W,int I,int J,double Density,const Clear& Free,
                                DisplayGrowth* Growth=nullptr)
{
    if (I< -Limit || I>=Limit || J< -Limit || J>=Limit || !W.Valid()) return {};
    namespace L=Biosphere::Lineage;
    if constexpr (Independent) if (!L::Eligible(W)) return {};
    const auto F=Independent ? L::EcologyField(W) : W.Field;
    const auto [X,Y,P]=Scatter(F.Seed,I,J);
    if (X*X+Y*Y<45. || (X>0. && X<68. && Y>-3.55 && Y<3.55) ||
        (X>43. && X<61. && Y>0. && Y<7.)) return {};
    const auto Rand=[&](int K){ return Coast::Unit(F.Seed,I,J,14137+K); };
    const auto Site=W.At(X,Y);
    if (!Site || Site->ElevationM<2.9 || Site->ElevationM>89. || Site->NormalZ<.97 ||
        Site->ChannelM<13. || Site->CoastM<5.) return {};
    const auto& S=*Site;
    auto H=Habitat(F,X,Y,S.ElevationM,std::tan(S.SlopeRad),S.Moisture);
    double Evergreen=0.;
    if constexpr (Independent)
    {
        const auto Profile=L::Pressure(W,X,Y,S);
        if (Profile.Open>.76) return {};
        H.Woods=L::Edge(H.Woods,Profile);
        Evergreen=Profile.Evergreen;
    }
    if (Rand(0)>=Density*(.138+1.56*H.Woods+.29*H.Meadow)*(1.-.77*S.Bedrock)) return {};
    for (int V=J-1;V<=J+1;++V)
    for (int U=I-1;U<=I+1;++U)
    {
        if (U==I && V==J) continue;
        const auto Q=Scatter(F.Seed,U,V);
        if ((X-Q.X)*(X-Q.X)+(Y-Q.Y)*(Y-Q.Y)<(5.76+2.65*(1.-H.Woods)) &&
            (P<Q.Priority || (P==Q.Priority && (V<J || (V==J && U<I))))) return {};
    }
    const double Age=F.Noise(X,Y,31.,14149)+.32*(Rand(1)-.5);
    const double Cool=Coast::Ramp(14.,58.,S.ElevationM)+S.Exposure*.55;
    const double Pioneer=F.Noise(X,Y,22.,14150)+.4*(Rand(2)-.5);
    const bool Young=Rand(3)<.07+.19*Coast::Ramp(.2,.64,-Age);
    unsigned Code;
    if (Rand(4)<(Independent ? .16+.32*Cool+.12*H.Woods-.24*Pioneer+.58*Evergreen :
                               .18+.46*Cool+.20*H.Woods-.36*Pioneer))
        Code=Rand(5)<.13 ? 103u : S.Exposure+.32*Rand(6)>.62 ? 102u : 101u;
    else if (Pioneer>.12 || S.Moisture>.61 || Age<-.3)
        Code=Young ? 301u : 302u;
    else Code=Young ? 201u : H.Woods>.53 ? 202u : 203u;
    const auto& A=*Arbor::Stand::Find(Code);
    const double Scale=.90+.16*(.72*Rand(7)+.28*Coast::Ramp(-.7,.7,Age));
    const double R=A.RootM*Scale+(Independent ? L::GuardM : 0.);
    if constexpr (Independent)
        if (std::hypot(X,Y)<6.71+R || (X> -R && X<68.+R && std::abs(Y)<3.55+R) ||
            (X>43.-R && X<61.+R && Y> -R && Y<7.+R)) return {};
    if (!Free(X,Y,R)) return {};
    // All triangles in the root footprint must fit, including across the
    // diagonal. The producer has a 4 m dry grid away from the fitted channel.
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    if (W.TrialFloor && !W.TrialFloor->Preserved(X,Y,R))
    {
        if (!W.TrialFloor->Roots(X,Y,R,A.ReliefM/A.RootM)) return {};
    }
    else
#endif
    for (int V=int(std::floor((Y-R)/4.));V<=int(std::floor((Y+R)/4.));++V)
    for (int U=int(std::floor((X-R)/4.));U<=int(std::floor((X+R)/4.));++U)
    {
        const int K=Terra::Valley::Index(U+128,V+128);
        const double H0=W.HeightCm(K),H1=W.HeightCm(K+1),H2=W.HeightCm(K+257),H3=W.HeightCm(K+258);
        const double M=400.*A.ReliefM/A.RootM;
        if ((X+Y-2.*R<=4.*(U+V+1) && std::hypot(H1-H0,H2-H0)>M) ||
            (X+Y+2.*R>=4.*(U+V+1) && std::hypot(H1-H3,H2-H3)>M)) return {};
    }
    const auto Id=(std::uint64_t(W.Field.Seed)<<32)|(std::uint64_t(J+Limit+1)<<16)|std::uint64_t(I+Limit+1);
    if (Growth) *Growth={S.Exposure,Coast::Ramp(-.7,.7,Age)};
    return Stem{Id,Code,X,Y,S.ElevationM,Scale,360.*Rand(8)};
}
}
