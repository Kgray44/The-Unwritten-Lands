#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace FieldKit
{
enum class Phase : uint8_t { Stowed, Equipping, Held, Raising, Viewing, Focusing, Capturing, Lowering, Stowing };
enum class Intent : uint8_t { Stowed, Held, Raised };

// Never process replayed equipment keys on the return from another window.
struct ForegroundGate
{
    enum class Decision { Process, Cancel, Ignore };
    bool AwaitNeutral=false;
    Decision Sample(bool Foreground,bool CommandDown)
    {
        if (!Foreground)
        {
            const bool FirstLoss=!AwaitNeutral;
            AwaitNeutral=true;
            return FirstLoss ? Decision::Cancel : Decision::Ignore;
        }
        if (!AwaitNeutral) return Decision::Process;
        AwaitNeutral=CommandDown;
        return Decision::Ignore;
    }
};

// Reversals change the destination, never the current transform. The upper
// segment cannot move until the instrument clears the chest.
struct Mechanism
{
    double Lift = 0., Eye = 0.;
    Intent Goal = Intent::Stowed;
    Phase State = Phase::Stowed;
    uint32_t Ticket = 0;

    bool Set(Intent Next)
    {
        if (Next > Intent::Raised) return false;
        if (Goal == Next) return true;
        Goal = Next;
        ++Ticket;
        State = Eye > 0. ? Phase::Lowering : Phase::Stowed;
        Advance(0.);
        return true;
    }

    void Advance(double Dt, bool Instant=false)
    {
        if (!std::isfinite(Dt) || Dt < 0.) return;
        if (State == Phase::Capturing || State == Phase::Focusing) return;
        double Remaining = Instant ? 1. : std::min(Dt,1.);
        auto Move = [&](double& Position, double Target, double Duration)
        {
            const double Used = std::min(Remaining, std::abs(Target-Position)*Duration);
            Position = std::clamp(Position + (Target > Position ? Used : -Used)/Duration,0.,1.);
            Remaining -= Used;
            if (std::abs(Position-Target)<1.e-7) Position = Target;
            return Position == Target;
        };
        if (Goal != Intent::Raised && !Move(Eye,0.,.26)) State = Phase::Lowering;
        else if (Goal == Intent::Stowed) State = Move(Lift,0.,.34) ? Phase::Stowed : Phase::Stowing;
        else if (!Move(Lift,1.,.34)) State = Phase::Equipping;
        else if (Goal == Intent::Held) State = Phase::Held;
        else State = Move(Eye,1.,.26) ? Phase::Viewing : Phase::Raising;
    }

    uint32_t Start(Phase Operation)
    {
        if (State != Phase::Viewing || (Operation != Phase::Capturing && Operation != Phase::Focusing)) return 0;
        State = Operation;
        if (!++Ticket) ++Ticket;
        return Ticket;
    }

    bool Finish(uint32_t Id)
    {
        if (!Id || Id != Ticket || (State != Phase::Capturing && State != Phase::Focusing)) return false;
        State = Phase::Viewing;
        return true;
    }
    void Interrupt() { Set(Intent::Stowed); Advance(0.,true); }
};

// Manual guidance stays quiet during a pan. Resetting the anchor
// invalidates the previous reading without buying an extra trace.
struct RingMeter
{
    enum class Step { Anchor, Hide, Measure, Hold };
    double Last=-1.,Since=0.,Next=0.;
    bool Ready=false;
    void Invalidate() { Last=-1.; Ready=false; }
    Step Update(double Now,bool Aligned)
    {
        if (!std::isfinite(Now)) { Invalidate(); return Step::Hide; }
        const bool Reset=!Aligned || Last<0. || Now<Last || Now-Last>.2;
        Last=Now;
        if (Reset)
        {
            Since=Now;
            Ready=false;
            return Step::Anchor;
        }
        if (Now-Since<.15) return Step::Hide;
        if (Now<Next) return Ready ? Step::Hold : Step::Hide;
        Next=Now+.125;
        Ready=true;
        return Step::Measure;
    }
};

struct Optics
{
    static constexpr double SensorMm = 36.;
    // A 50 mm lens at f/4 with a 0.03 mm circle of confusion has
    // a hyperfocal distance of about 21 m. Leave margin for distant sea.
    static constexpr double LandscapeCm = 2500.;
    double Mm = 50., FStop = 4., FocusCm = LandscapeCm, Bias = 0.;
    int Kelvin = 0;
    // When the centre ray misses sky or open water, keep infinity blur
    // below a 0.03 mm circle of confusion even at the longest focal length.
    double DistantCm() const { return std::max(LandscapeCm,.125*(Mm*Mm/(FStop*.03)+Mm)); }
    // Thin-lens estimate using the same 30 micron circle as landscape AF.
    // A zero far limit denotes infinity. These bounds are for composition,
    // not a prediction of the renderer's kernel or upscaler.
    struct Limits { double NearCm, FarCm; };
    Limits FocusRange() const
    {
        const double Ratio=FStop*.03*(10.*FocusCm-Mm)/(Mm*Mm);
        return {FocusCm/(1.+Ratio), Ratio>=1. ? 0. : FocusCm/(1.-Ratio)};
    }
    // Suggest a single ring step only for a measured centre subject.
    // Prefer the ordinary step unless it would put the subject beyond
    // the opposite depth limit. No suggestion implies no promise of detail.
    enum class Correction { None, Nearer, Farther, FineNearer, FineFarther };
    static constexpr double RingRatio=1.4;
    Correction Assist(double TargetCm) const
    {
        if (!Valid() || !(TargetCm>=30. && TargetCm<=1000000.)) return Correction::None;
        const auto Range=FocusRange();
        Optics Next=*this;
        if (TargetCm<Range.NearCm)
        {
            Next.FocusCm=std::max(30.,FocusCm/RingRatio);
            const double Far=Next.FocusRange().FarCm;
            return Far>0. && TargetCm>Far ? Correction::FineNearer : Correction::Nearer;
        }
        if (Range.FarCm>0. && TargetCm>Range.FarCm)
        {
            Next.FocusCm=std::min(1000000.,FocusCm*RingRatio);
            return TargetCm<Next.FocusRange().NearCm ? Correction::FineFarther : Correction::Farther;
        }
        return Correction::None;
    }
    // One fine detent moves roughly half the estimated depth to the
    // near or far limit. At distance keep the familiar 2.5% travel.
    // Integrate both rates on one continuous scale, so reversing the
    // ring returns to the same setting even across the change of rate.
    static constexpr double FineRatio=1.025;
    void FineFocus(double Steps)
    {
        if (!Valid() || !std::isfinite(Steps) || Steps==0.) return;
        const double Rate=std::log(FineRatio);
        const double Narrow=FStop*.015/Mm;
        const double Join=Mm*(1.+Rate/Narrow);
        const double Here=FocusCm*10.;
        // For the near branch, d(log(1-f/s))/ds = f / (s*(s-f)).
        // Both branches have slope 1/(Join*Rate) in detents per mm at Join.
        const double Zero=std::log1p(-Mm/Join);
        const double From=Here>=Join ? std::log(Here/Join)/Rate :
            (std::log1p(-Mm/Here)-Zero)/Narrow;
        const double To=From+Steps;
        const double Target=To>=0. ? Join*std::exp(To*Rate) : -Mm/std::expm1(Zero+To*Narrow);
        FocusCm=std::clamp(Target*.1,30.,1000000.);
    }
    double Degrees() const { return 114.59155902616465 * std::atan(SensorMm/(2.*Mm)); }
    bool Valid() const
    {
        return Mm>=24. && Mm<=200. && FStop>=1.8 && FStop<=16. && FocusCm>=30. && FocusCm<=1000000.
            && Bias>=-5. && Bias<=5. && (!Kelvin || (Kelvin>=2000 && Kelvin<=12000));
    }
};
}
