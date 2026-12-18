#pragma once

#include <algorithm>
#include <cmath>

namespace Ingenuity
{
// Closed test rig, two vented 1 m² × 1 m stores. The names identify ports,
// not the current direction. No replenishment, live creek or pressure port.
struct FTanks
{
    double UpperM3=.9, LowerM3=.1;
    double UpperBaseM=1.5, LowerBaseM=0.;

    double HeadM() const { return (UpperBaseM-LowerBaseM)+(UpperM3-LowerM3); }
    bool Valid() const
    {
        return UpperM3>=0. && UpperM3<=1. && LowerM3>=0. && LowerM3<=1. &&
               UpperBaseM>=0. && UpperBaseM<=2.5 && LowerBaseM>=0. && LowerBaseM<=2.5;
    }
};

struct FWaterStep
{
    bool Valid=false;
    // Positive upper → lower. Head is the volume-weighted stage difference,
    // pressure its hydrostatic equivalent, not a pressure tap in the line.
    double FlowM3s=0., HeadM=0., NetHeadM=0., VelocityMs=0., PressurePa=0.;
    // PumpJ is debited work. ShaftJ is the maximum available to the drive.
    double ShaftJ=0., LossJ=0., PumpJ=0., DeltaPotentialJ=0.;
};

namespace WaterDetail
{
constexpr double G=9.80665, WeightNPerM3=1000.*G, PipeM2=.01;

inline bool ValidStep(const FTanks& T, double Seconds, double Setting)
{
    return T.Valid() && Seconds>0. && Seconds<=1. && Setting>=0. && Setting<=1.;
}

// Shared by every link. Solve links sequentially against updated stores in
// stable order. Only the passive branches must stop at stage equilibrium.
inline double RoomM3(const FTanks& T, bool Forward)
{
    return Forward ? std::min(T.UpperM3,1.-T.LowerM3) : std::min(T.LowerM3,1.-T.UpperM3);
}

inline bool ChangesBoth(const FTanks& T, double SignedM3)
{
    return T.UpperM3-SignedM3!=T.UpperM3 && T.LowerM3+SignedM3!=T.LowerM3;
}

inline FWaterStep Transfer(FTanks& T, double SignedM3, double Seconds, double AreaM2)
{
    FWaterStep R;
    R.Valid=true;
    // Do not issue work for a transfer too small to change both stores.
    if (!ChangesBoth(T,SignedM3)) SignedM3=0.;
    R.FlowM3s=SignedM3/Seconds;
    R.VelocityMs=AreaM2>0. ? R.FlowM3s/AreaM2 : 0.;
    R.HeadM=T.HeadM()-SignedM3; // Both stages change by |ΔV| / 1 m².
    R.PressurePa=WeightNPerM3*R.HeadM;
    R.DeltaPotentialJ=-SignedM3*R.PressurePa;
    T.UpperM3-=SignedM3;
    T.LowerM3+=SignedM3;
    return R;
}
}

inline double PotentialJ(const FTanks& T)
{
    return WaterDetail::WeightNPerM3*(T.UpperM3*(T.UpperBaseM+.5*T.UpperM3)+
                                      T.LowerM3*(T.LowerBaseM+.5*T.LowerM3));
}

// Primed reversible penstock, prescribed runner resistance. Split velocity
// head between pipe/exit (K=1), gate (K=2/open²) and runner (K=8). In this
// geometry H<=3.5 m implies |Q|<.025 m³/s. Unused shaft work must be braked.
inline FWaterStep Turbine(FTanks& T, double Opening, double Seconds, double Efficiency=.70)
{
    using namespace WaterDetail;
    if (!ValidStep(T,Seconds,Opening) || !(Efficiency>=0. && Efficiency<=1.)) return {};
    const double Head=T.HeadM();
    const double InvK=Opening*Opening/(9.*Opening*Opening+2.);
    const double Rate=PipeM2*std::sqrt(2.*G*InvK);
    // Q=Rate*sqrt(|H|), d|H|/dt=-2*|Q|. Integrate sqrt(|H|) exactly,
    // factoring the difference of squares to retain small transfers.
    const double Start=std::sqrt(std::abs(Head));
    const double Drop=std::min(Start,Rate*Seconds);
    const double Amount=std::min(RoomM3(T,Head>0.),Drop*(Start-.5*Drop));
    FWaterStep R=Transfer(T,std::copysign(Amount,Head),Seconds,PipeM2);
    if (R.FlowM3s!=0.) R.NetHeadM=R.HeadM*(8.*InvK);
    R.ShaftJ=-R.DeltaPotentialJ*(8.*InvK)*Efficiency;
    R.LossJ=-R.DeltaPotentialJ-R.ShaftJ;
    return R;
}

// Return line with a check valve, 15 L/s limit and K=2. Solve for the
// largest constant rate affordable over this step, charging rising stage,
// line friction and conversion loss. Return any unused work to the caller.
inline FWaterStep Pump(FTanks& T, double AvailableJ, double Seconds, double Efficiency=.75)
{
    using namespace WaterDetail;
    if (!ValidStep(T,Seconds,Efficiency) || !std::isfinite(AvailableJ) || AvailableJ<0.) return {};
    const double Head=T.HeadM();
    if (Head<0. || AvailableJ==0. || Efficiency==0.) return Transfer(T,0.,Seconds,PipeM2);
    auto WorkJ=[&](double V)
    {
        const double Speed=V/Seconds/PipeM2;
        return WeightNPerM3*V*(Head+V+Speed*Speed/G)/Efficiency;
    };
    double V=std::min(RoomM3(T,false),.015*Seconds);
    if (WorkJ(V)>AvailableJ)
    {
        double High=V;
        V=0.;
        for (int i=0;i<44;++i)
        {
            const double Mid=.5*(V+High);
            if (WorkJ(Mid)<=AvailableJ) V=Mid; else High=Mid;
        }
    }
    const double Debit=WorkJ(V);
    FWaterStep R=Transfer(T,-V,Seconds,PipeM2);
    if (R.FlowM3s!=0.)
    {
        R.PumpJ=Debit;
        R.LossJ=R.PumpJ-R.DeltaPotentialJ;
    }
    return R;
}

// Optional dissipative overflow/diversion. A rectangular crest between
// pools, integrated over horizontal strips at the beginning of the step.
// Free strips see local depth, drowned strips see the stage difference.
// A fixture rating only, with no reach inertia or flood routing.
inline FWaterStep Overflow(FTanks& T, double CrestM, double WidthM, double Seconds)
{
    using namespace WaterDetail;
    if (!ValidStep(T,Seconds,WidthM) || !(CrestM>=0. && CrestM<=3.5)) return {};
    const double Head=T.HeadM();
    const double Stage=std::max(T.UpperBaseM+T.UpperM3,T.LowerBaseM+T.LowerM3);
    const double Depth=std::max(0.,Stage-CrestM);
    const double Free=std::min(Depth,std::abs(Head));
    const double Rate=.6*WidthM*std::sqrt(2.*G*Free)*(Depth-Free/3.);
    const double Amount=std::min({RoomM3(T,Head>0.),.5*std::abs(Head),Depth,.025*Seconds,Rate*Seconds});
    FWaterStep R=Transfer(T,std::copysign(Amount,Head),Seconds,WidthM*Depth);
    R.LossJ=-R.DeltaPotentialJ;
    return R;
}
}
