#pragma once

#include "ExplorerDynamics.h"

namespace ExplorerDynamics
{
// A heel can be over wet sand without the leather touching the water.
// Clip the height against both the animated underside and its supporting
// surface. Only use measurements from a walkable patch in trace range.
inline double HeelDepth(bool Supported, bool Wet, double SurfaceZ, double FloorZ, double BaseZ)
{
    if (!Supported || !std::isfinite(FloorZ) || !std::isfinite(BaseZ) || std::abs(BaseZ-FloorZ)>6.)
        return -1.;
    return SoleDepth(Wet,SurfaceZ,std::max(FloorZ,BaseZ));
}

// The standing pose is a separate observation from a walking footfall.
// Negative depths mean that no reliable pair of supports is available.
// Zero is a measured dry support, including a rock above the water.
struct FBootStance
{
    double Left = -1., Right = -1.;
    double NextProbe = -1.;
    bool MovingWater = false;
    static constexpr double Cuff = 36.;

    bool BeginProbe(double Now, double Depth, bool Eligible, bool PoseChanged = false)
    {
        if (!Eligible || !std::isfinite(Now) || !std::isfinite(Depth) || Depth >= Cuff)
        {
            *this = {};
            return false;
        }
        // Recheck changed feet immediately. Clearing just the depths until
        // NextProbe would soak both boots from the centre during a turn.
        // Still at most one pair of traces per exposure update.
        if (!PoseChanged && Now < NextProbe) return false;
        Left = Right = -1.;
        MovingWater = false;
        NextProbe = Now + .35;
        return true;
    }

    // A dry footprint in the swash band can be covered again before
    // the next ground trace. Never slide the ground deadline forward
    // when updating only the water at the previous support points.
    bool NeedsWater() const { return MovingWater && Left >= 0. && Right >= 0.; }

    void UpdateWater(double L, double R)
    {
        if (!std::isfinite(L) || !std::isfinite(R) || L < 0. || R < 0.)
        {
            Left = Right = -1.;
            MovingWater = false;
            return;
        }
        Left = std::min(44., L);
        Right = std::min(44., R);
    }

    void Record(double Now, double Depth, double L, double R, bool Dynamic = false)
    {
        MovingWater = Dynamic;
        UpdateWater(L, R);
        if (Depth < -3. && Left == 0. && Right == 0.) NextProbe = Now + 1.;
    }

    float Sample(FBootPair& Touch, FWetLine& Line, float& L, float& R, double Depth,
                 double Rain, double Dt, double Uptake, double Drying, bool Pickup) const
    {
        const bool Resolved = Pickup && Left >= 0. && Right >= 0. && Depth < Cuff;
        // Advance the existing drying model and consume each plant once.
        // The capsule still supplies both boots during locomotion, deep
        // immersion and missing/unsupported poses.
        Line.Update(Touch, Resolved ? 0. : Depth, Dt, Drying, Pickup);
        if (!Resolved)
            return Touch.Sample(L, R, Depth >= -3. ? 1. : Rain, Dt,
                                Depth >= -3. ? 3. : Uptake, Drying, Pickup);

        Line.Left = std::max(Line.Left, Left);
        Line.Right = std::max(Line.Right, Right);
        auto Soak = [&](float Wet, double Cm, FBootContact& Plant)
        {
            const double Next = Wetness(Wet, Cm > 0. ? 1. : Rain, Dt, Cm > 0. ? 3. : Uptake, Drying);
            return float(Plant.Apply(Next, Dt));
        };
        L = Soak(L, Left, Touch.Left);
        R = Soak(R, Right, Touch.Right);
        return std::max(L,R);
    }
};
}
