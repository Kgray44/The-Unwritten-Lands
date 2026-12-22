#pragma once
#include "../Quartermaster/IndividualHistory.h"
#include <cmath>
#include <vector>
namespace Artisan {
struct WeavePoint {double X=0,Y=0,Z=0;};
enum class WeaveRole : std::uint8_t { Rib, Fiber, Rim };
struct WeaveStrand{WeaveRole Role=WeaveRole::Rib;double RadiusCm=0;std::vector<WeavePoint> Points;};
struct BasketWeave {bool Valid=false;std::uint64_t Item=0,Source=0,Twig=0;double DiameterCm=0,HeightCm=0;std::vector<WeaveStrand> Strands;};
// Read-only visual study of the exact selected practice basket. Does not mint
// material or invent engineering quantity claims. Native world owner decides placement.
inline BasketWeave PresentBasket(const Quartermaster::ItemHistory& B,std::span<const Quartermaster::ItemHistory> Archive)
{
    using namespace Quartermaster;constexpr double Pi=3.14159265358979323846;
    if(!ValidItemHistory(B)||B.Kind!=HistoryKind::Crafted||B.Context!=50||B.Material!=80||B.Count!=3)return {};
    const auto Origins=TraceOrigins(B,Archive,true);if(Origins.Status!=HistoryStatus::Complete)return {};
    const ItemHistory* Twig=nullptr;for(const auto& H:Origins.Origins)if(H.Material==70){if(Twig)return {};Twig=&H;}
    if(!Twig||!Twig->NaturalSource||!(Twig->Facts.Known&KnownLength))return {};
    BasketWeave M;M.Valid=true;M.Item=B.Item;M.Twig=Twig->Item;M.Source=Twig->NaturalSource;
    // Appearance responds to recorded source length; no real manufacturing/strength assertion.
    M.DiameterCm=std::clamp(Twig->Facts.LengthMm*.058,13.,22.);M.HeightCm=M.DiameterCm*.62;
    const int Ribs=10+2*int(Twig->NaturalSource%2);const double Top=M.DiameterCm*.5,Base=Top*.67;
    const auto Point=[&](double T,double A,double X){const double R=Base+(Top-Base)*T+.28*std::sin(Pi*T)+X;return WeavePoint{R*std::cos(A),R*std::sin(A),M.HeightCm*T};};
    for(int I=0;I<Ribs;++I){WeaveStrand S;S.Role=WeaveRole::Rib;S.RadiusCm=.22;const double A=2.*Pi*I/Ribs;for(int J=0;J<=20;++J)S.Points.push_back(Point(double(J)/20.,A,0));M.Strands.push_back(std::move(S));}
    // Alternating over/under crossings. Two visible strands wind upward, phase
    // offset one rib so the weave looks made rather than a solid printed surface.
    for(int I=0;I<2;++I){WeaveStrand S;S.Role=WeaveRole::Fiber;S.RadiusCm=.18;const int Turns=12,Steps=Turns*Ribs*4;
        for(int J=0;J<=Steps;++J){const double T=double(J)/Steps,A=2.*Pi*Turns*T+I*Pi;const double Weave=.29*std::cos(A*Ribs*.5+I*Pi);S.Points.push_back(Point(.015+.955*T,A,Weave));}M.Strands.push_back(std::move(S));}
    for(double T:{0.,1.}){WeaveStrand S;S.Role=WeaveRole::Rim;S.RadiusCm=.31;for(int I=0;I<=72;++I)S.Points.push_back(Point(T,I*2.*Pi/72.,0));M.Strands.push_back(std::move(S));}
    // Crossed base radial strands prevent a hollow unsupported bottom.
    for(int I=0;I<Ribs/2;++I){WeaveStrand S;S.Role=WeaveRole::Rib;S.RadiusCm=.22;const double A=2.*Pi*I/Ribs;S.Points={Point(0,A,0),{0,0,.3},Point(0,A+Pi,0)};M.Strands.push_back(std::move(S));}
    return M;
}
}
