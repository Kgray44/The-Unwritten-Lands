#pragma once

#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstdint>
#include <numbers>

namespace Ingenuity
{
enum class ACLayout { Single, Wye, Delta };

namespace ACDetail
{
// Test the binary64 exponent directly. Optimized game builds may assume
// floating point comparisons have no unordered case under /fp:fast.
inline bool Finite(double X)
{
    constexpr std::uint64_t Exponent=0x7ff0000000000000ull;
    return (std::bit_cast<std::uint64_t>(X)&Exponent)!=Exponent;
}
inline bool Within(double X,double Low,double High)
{
    return Finite(X) && X>=Low && X<=High;
}
}

// Educational steady-state fixture. A synchronous generator with regulated
// excitation feeds an ideal transformer. Three-phase mode uses an isolated
// balanced wye source with a wye or delta load. All voltage ratings are RMS
// line-to-line. Each load branch is a series R-L pair. No switching transients,
// magnetic storage history, unbalanced faults or parallel sources.
struct ACSpec
{
    ACLayout Layout=ACLayout::Single;
    int PolePairs=4;
    double GearRatio=10.; // rotor turns per input turn
    double PrimaryVPerHz=.24, MaxPrimaryV=12.;
    double TurnsRatio=2.; // secondary / primary, zero phase displacement
    double CopperOhm=.2; // secondary loop for single phase, per line for three
    double BranchOhm=9., BranchH=0.; // default pair of 18 ohm lamps in parallel
    double MaxLineA=5., MaxInputW=150.;
    double Efficiency=.85; // shaft to real primary power

    bool IsValid() const
    {
        using ACDetail::Within;
        return (Layout==ACLayout::Single || Layout==ACLayout::Wye || Layout==ACLayout::Delta) &&
            PolePairs>=1 && PolePairs<=32 && Within(GearRatio,1./64.,64.) &&
            Within(PrimaryVPerHz,.001,10.) && Within(MaxPrimaryV,1.,48.) &&
            Within(TurnsRatio,.125,8.) && TurnsRatio*MaxPrimaryV<=96. &&
            Within(CopperOhm,0.,20.) && Within(BranchOhm,.01,1000.) && Within(BranchH,0.,10.) &&
            Within(MaxLineA,.01,100.) && Within(MaxInputW,.01,10000.) && Within(Efficiency,.001,1.);
    }
};

// Signed instantaneous load readings. In three-phase mode the line voltages
// are AB, BC, CA. Line currents enter A, B, C. Branches are AN, BN, CN in wye
// and AB, BC, CA in delta. Count=0 indicates no available waveform.
struct ACInstant
{
    int Count=0;
    std::array<double,3> LineV{}, LineA{}, BranchV{}, BranchA{};
};

struct ACStep
{
    bool Valid=false, Energized=false;
    ACLayout Layout=ACLayout::Single;
    double Hz=0., EndPhaseRad=0., SourceLagRad=0.;
    double PrimaryV=0., PrimaryA=0., SecondaryV=0.; // before line loss
    double LineV=0., LineA=0., BranchV=0., BranchA=0.; // RMS at load
    double RealW=0., ReactiveVar=0., ApparentVA=0., PowerFactor=0.; // load totals
    double InputJ=0., UsefulJ=0., CopperJ=0., ConversionJ=0.;

    // Electrical angle of the generator's A-phase sine. Evaluate a graph at
    // chosen phase angles, independently of the game clock and its frame rate.
    ACInstant AtPhase(double ElectricalRad) const
    {
        ACInstant Out;
        if (!Valid || !Energized || !ACDetail::Finite(ElectricalRad)) return Out;
        constexpr double Pi=std::numbers::pi, Peak=std::numbers::sqrt2;
        const double Angle=std::remainder(ElectricalRad,2.*Pi);
        const bool Single=Layout==ACLayout::Single;
        const bool Delta=Layout==ACLayout::Delta;
        const double Shift=Single ? 0. : Pi/6.;
        // Terminal phase voltage leads line current by the load impedance
        // angle. The signed source lag also carries the shaft direction.
        const double Lag=std::copysign(std::atan2(ReactiveVar,RealW),SourceLagRad);
        Out.Count=Single ? 1 : 3;
        for (int K=0;K<Out.Count;++K)
        {
            const double I=Angle-K*(2.*Pi/3.)-SourceLagRad;
            const double V=I+Lag;
            Out.LineV[K]=Peak*LineV*std::sin(V+Shift);
            Out.LineA[K]=Peak*LineA*std::sin(I);
            Out.BranchV[K]=Peak*BranchV*std::sin(V+(Delta ? Shift : 0.));
            Out.BranchA[K]=Peak*BranchA*std::sin(I+(Delta ? Shift : 0.));
        }
        return Out;
    }
};

// Consume one finite mechanical offer. The caller retains the unaccepted
// joules or books them as braking if the shaft has already given up the work.
// Use measured travel over this interval, including acceleration and reversal
// between intervals. Power is the analytic cycle mean at that mean speed.
// Below 1e-10 J resolution, at stall and without an offer the source is off.
inline ACStep RunAC(double& AvailableJ,double StartRad,double EndRad,double Seconds,
                    const ACSpec& Spec={})
{
    using ACDetail::Within;
    if (!Spec.IsValid() || !Within(Seconds,1.e-6,1.) || !Within(AvailableJ,0.,10000.*Seconds) ||
        !Within(StartRad,-1.e10,1.e10) || !Within(EndRad,-1.e10,1.e10)) return {};
    constexpr double Tau=2.*std::numbers::pi;
    const double Speed=(EndRad-StartRad)/Seconds;
    const double Multiplier=Spec.GearRatio*Spec.PolePairs;
    const double Omega=std::abs(Speed)*Multiplier;
    if (std::abs(Speed)>100. || Omega>1000.*Tau) return {};
    ACStep R;
    R.Valid=true;
    R.Layout=Spec.Layout;
    if (AvailableJ<1.e-10 || Omega==0.) return R;

    // Delta to equivalent wye before adding each line resistance. Real
    // demand includes copper. Reactive VA affects current but is never spent.
    const bool Delta=Spec.Layout==ACLayout::Delta;
    const double Legs=Spec.Layout==ACLayout::Single ? 1. : 3.;
    const double Factor=std::sqrt(Legs);
    const double LoadR=Spec.BranchOhm/(Delta ? 3. : 1.);
    const double X=Omega*Spec.BranchH/(Delta ? 3. : 1.);
    const double TotalR=LoadR+Spec.CopperOhm;
    const double Z=std::sqrt(TotalR*TotalR+X*X);
    const double MaxV=Spec.TurnsRatio*std::min(Spec.MaxPrimaryV,Spec.PrimaryVPerHz*Omega/Tau);
    const double Amps=std::min(Spec.MaxLineA,MaxV/(Factor*Z));
    const double DemandW=Legs*Amps*Amps*TotalR/Spec.Efficiency;
    const double Debit=std::min(AvailableJ,std::min(DemandW,Spec.MaxInputW)*Seconds);
    if (Debit<1.e-10) return R;

    R.Energized=true;
    R.Hz=Omega/Tau;
    R.EndPhaseRad=std::remainder(EndRad*Multiplier,Tau);
    R.SourceLagRad=std::copysign(std::atan2(X,TotalR),Speed);
    R.InputJ=Debit;
    const double DeliveredJ=Debit*Spec.Efficiency;
    R.ConversionJ=Debit-DeliveredJ;
    R.UsefulJ=DeliveredJ*(LoadR/TotalR);
    R.CopperJ=DeliveredJ-R.UsefulJ;
    R.LineA=std::sqrt(DeliveredJ/(Seconds*Legs*TotalR));
    R.SecondaryV=Factor*R.LineA*Z;
    R.PrimaryV=R.SecondaryV/Spec.TurnsRatio;
    R.PrimaryA=R.LineA*Spec.TurnsRatio;
    const double LoadZ=std::sqrt(LoadR*LoadR+X*X);
    R.LineV=Factor*R.LineA*LoadZ;
    R.BranchV=Delta ? R.LineV : R.LineV/Factor;
    R.BranchA=Delta ? R.LineA/Factor : R.LineA;
    R.RealW=R.UsefulJ/Seconds;
    R.ReactiveVar=Legs*R.LineA*R.LineA*X;
    R.ApparentVA=Factor*R.LineV*R.LineA;
    R.PowerFactor=LoadR/LoadZ;
    AvailableJ-=Debit;
    return R;
}
}
