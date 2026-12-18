#pragma once

#include "Hydraulics.h"

namespace Ingenuity
{
// Vented rectangular flume with a level sill on the tanks' common datum.
// Quasi-steady link only. No water in transit, pressure flow or reach inertia.
struct ChannelSpec
{
    double WidthM=.25, LengthM=20., InvertM=0., ManningN=.025;
    double GateRiseM=.1, LimitM3s=.025, GateCd=.6;

    bool Valid() const
    {
        return WidthM>=.01 && WidthM<=2. && LengthM>=1. && LengthM<=1000. &&
            InvertM>=0. && InvertM<=3.5 && ManningN>=.005 && ManningN<=.2 &&
            GateRiseM>=.001 && GateRiseM<=1. && LimitM3s>=0. && LimitM3s<=.1 &&
            GateCd>0. && GateCd<=1.;
    }
};

struct ChannelRequest
{
    bool Valid=false;
    double SignedM3s=0., AreaM2=0., HeadM=0., GateLossM=0., FrictionM=0.;
};

// Positive upper -> lower. Re-rate against current stores for each link in
// stable ID order. Core owns revision checks and paired commits. Set the
// request's efficiency to zero and pass no additional loss offset. Nothing
// generates power here. All released potential dissipates on accepted flow.
inline ChannelRequest RequestChannel(const FTanks& Tanks, double Opening, double Seconds,
                                     const ChannelSpec& Spec={})
{
    using namespace WaterDetail;
    if (!ValidStep(Tanks,Seconds,Opening) || Seconds<1.e-6 || !Spec.Valid()) return {};
    ChannelRequest R;
    R.Valid=true;
    const double Head=Tanks.HeadM();
    const bool Forward=Head>0.;
    const double Source=Forward ? Tanks.UpperBaseM+Tanks.UpperM3 : Tanks.LowerBaseM+Tanks.LowerM3;
    const double Depth=std::max(0.,Source-Spec.InvertM);
    // A free outfall cannot draw on the drop below the channel invert.
    const double Drive=std::min(Depth,std::abs(Head));
    R.HeadM=std::copysign(Drive,Head);
    if (Drive==0. || Opening==0.) return R;

    // Mean end depth estimates the wetted section. K and Gate are discharge
    // per sqrt(m) for Manning friction and a gated aperture respectively.
    // Add the quadratic losses in series, H=(Q/K)^2+(Q/Gate)^2.
    const double MeanDepth=Depth-.5*Drive;
    R.AreaM2=Spec.WidthM*MeanDepth;
    const double Radius=R.AreaM2/(Spec.WidthM+2.*MeanDepth);
    const double K=R.AreaM2*std::pow(Radius,2./3.)/(Spec.ManningN*std::sqrt(Spec.LengthM));
    const double Gap=std::min(Depth,Opening*Spec.GateRiseM);
    const double Gate=Spec.GateCd*Spec.WidthM*Gap*std::sqrt(2.*G);
    if (K==0. || Gate==0.) return R;
    const double Ratio=std::min(K,Gate)/std::max(K,Gate);
    const double Rate=std::min(K,Gate)*std::sqrt(Drive/(1.+Ratio*Ratio));
    // Unit-area stores approach each other by 2 m per m³ transferred.
    const double Volume=std::min({RoomM3(Tanks,Forward),Depth,.5*std::abs(Head)});
    double Q=std::min({Rate,Spec.LimitM3s,Volume/Seconds});
    if (Q*Seconds>Volume) Q=std::nextafter(Q,0.);
    R.SignedM3s=std::copysign(Q,Head);
    // Initial rating estimates only. Compute energy from the actual receipt.
    R.GateLossM=(Q/Gate)*(Q/Gate);
    R.FrictionM=(Q/K)*(Q/K);
    return R;
}
}
