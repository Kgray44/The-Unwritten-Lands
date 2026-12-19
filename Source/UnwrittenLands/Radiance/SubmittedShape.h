#pragma once

#include <array>
#include <cmath>

namespace Radiance
{
// CPU section values before vertex-buffer conversion. The offsets describe
// a previous-frame world-space correction, never a per-second velocity.
struct FShapeCheck
{
    double Submitted = 0.;
    double Expected = -1.;
    double Error = -1.;
    int Worst = -1;
    bool bFinite = true;
};

// Index by corresponding material vertices, independent of the mesh, sample
// footprint, chosen channels or anchor. Avoid cancellation across a fold.
template<class Vector, int Capacity>
struct TSubmittedShape
{
    std::array<Vector, Capacity> Local;
    std::array<Vector, Capacity> Offset;

    template<class Transform>
    FShapeCheck Compare(const TSubmittedShape* Prior, const Transform* PreviousTransform) const
    {
        FShapeCheck Result;
        for (int I = 0; I < Capacity; ++I)
        {
            const double Magnitude = Offset[I].Size();
            if (!std::isfinite(Magnitude)) { Result.bFinite = false; break; }
            if (Magnitude > Result.Submitted) Result.Submitted = Magnitude;
            if (!Prior || !PreviousTransform) continue;

            // Independent reference: difference two points in the previous
            // object frame. No current translation or camera jitter enters it.
            const Vector Expected = PreviousTransform->TransformPosition(Prior->Local[I])
                                  - PreviousTransform->TransformPosition(Local[I]);
            const double Reference = Expected.Size();
            const double Error = (Offset[I] - Expected).Size();
            if (!std::isfinite(Reference) || !std::isfinite(Error)) { Result.bFinite = false; break; }
            if (Reference > Result.Expected) Result.Expected = Reference;
            if (Error > Result.Error)
            {
                Result.Error = Error;
                Result.Worst = I;
            }
        }
        if (!Result.bFinite)
        {
            Result.Submitted = Result.Expected = Result.Error = -1.;
            Result.Worst = -1;
        }
        return Result;
    }
};
}
