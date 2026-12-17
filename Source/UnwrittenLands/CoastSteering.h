#pragma once

#include <cmath>

namespace Coast
{
// One instance per local controller. Work in input space so turning the
// camera never introduces a second, delayed change of movement direction.
struct KeyboardDirection
{
    double Forward = 0.;
    double Right = 0.;
};

class KeyboardSteering
{
public:
    void Reset()
    {
        Heading = {};
        Target = {};
        Gap = false;
    }

    // Never emit movement on an empty sample. Remember the direction for
    // one missing callback at a chord boundary, then forget it entirely.
    void EmptySample()
    {
        if (Gap) Reset();
        else Gap = true;
    }

    bool HasHeading() const { return Target.Forward!=0. || Target.Right!=0.; }

    // On release only the previous full digital diagonal can still be in
    // the movement buffer. Hold its heading once, never synthesize a step.
    bool HoldDiagonal(double Forward, double Right, KeyboardDirection& Out)
    {
        if (Gap || Target.Forward==0. || Target.Right==0. ||
            !(std::abs(Forward-std::copysign(1.,Target.Forward))<.0001 &&
              std::abs(Right-std::copysign(1.,Target.Right))<.0001)) return false;
        Gap=true;
        Out=Heading;
        return true;
    }

    // Signed digital axes (W-S, D-A). Leave speed and braking to movement.
    KeyboardDirection Step(int Forward, int Right, double DeltaSeconds)
    {
        if ((!Forward && !Right) || Forward < -1 || Forward > 1 || Right < -1 || Right > 1)
        {
            Reset();
            return {};
        }

        constexpr double Diagonal = .7071067811865475244;
        const double Scale = Forward && Right ? Diagonal : 1.;
        const KeyboardDirection Next{Forward*Scale, Right*Scale};
        Gap = false;
        // Compare raw intents too. A reversal mid-arc must never invent
        // a sideways turn while the filtered heading is catching up.
        const bool Starting = !Target.Forward && !Target.Right;
        const double PreviousDot = Target.Forward*Next.Forward + Target.Right*Next.Right;
        Target = Next;
        const double Dot = Heading.Forward*Next.Forward + Heading.Right*Next.Right;
        if (Starting || PreviousDot < 0. || Dot < -0.5 ||
            (Heading.Forward == Next.Forward && Heading.Right == Next.Right))
            return Heading = Next;
        if (!(DeltaSeconds > 0.) || !std::isfinite(DeltaSeconds)) return Heading;

        // Exponential decay of the signed shortest angle, independent of
        // update cadence. Settle below a quarter degree to skip idle trig.
        const double Cross = Heading.Forward*Next.Right - Heading.Right*Next.Forward;
        const double Remaining = std::atan2(Cross, Dot)*std::exp(-DeltaSeconds/.060);
        if (std::abs(Remaining) < .004) return Heading = Next;
        const double Cos = std::cos(Remaining), Sin = std::sin(Remaining);
        Heading = {Next.Forward*Cos + Next.Right*Sin, Next.Right*Cos - Next.Forward*Sin};
        return Heading;
    }

private:
    KeyboardDirection Heading;
    KeyboardDirection Target;
    bool Gap = false;
};
}
