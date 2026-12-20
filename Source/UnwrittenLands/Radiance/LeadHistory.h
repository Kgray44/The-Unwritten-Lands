#pragma once

#include <array>
#include <cmath>
#include <cstdint>

#if defined(WITH_EDITOR) && WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "CoreMinimal.h"
#endif

namespace Radiance
{
// One fixed topology in a single game viewport. Frame identifies the
// presentation, never a solver step. Invalidate on a missed draw or camera cut.
struct FShapeSample
{
    std::uint64_t Frame;
    std::uint64_t Binding;
    std::uint32_t Id;
    std::uint32_t Mesh;
    bool bReset;
};

using FLeadSample = FShapeSample;
using FCapeSample = FShapeSample;

// Game thread only. Keep one history per binding, independent of array
// slots. No UObject or section pointers kept. Allocate large histories on
// the heap only for meshes admitted to a private motion experiment.
template<class Vector, class Transform, class UVArray, int Count>
class TShapeHistory
{
public:
    static_assert(Count > 0, "Expected a fixed nonempty section");
    static constexpr int VertexCount = Count;

    void Reset()
    {
        bHaveShape = false;
        bPaired = false;
        // Resetting CPU state does not clear the mesh's UV buffer.
    }

    bool NeedsFlush() const { return bDirty; }

    // Send must synchronously submit positions and both UV arrays together
    // and return true only on success. False leaves the last upload in place.
    template<class Positions, class Upload>
    bool Submit(FShapeSample Sample, const Positions& Points, const Transform& ToWorld, Upload&& Send)
    {
        if (Sample.bReset) Reset();
        if (!Sample.Binding || !Sample.Id || !Sample.Mesh || Points.Num() != VertexCount || !ToWorld.IsValid())
        {
            Reset();
            return false;
        }

        // A second successful update before this display replaces its first
        // shape. It still uses the frozen shape from the preceding display.
        const bool bReplace = bHaveShape && Sample.Frame == Last.Frame;
        const bool bSameSource = bHaveShape && Sample.Binding == Last.Binding &&
            Sample.Id == Last.Id && Sample.Mesh == Last.Mesh;
        const bool bPair = bSameSource && (bReplace ? bPaired :
            Sample.Frame > 0 && Sample.Frame - 1 == Last.Frame);
        const int Target = bReplace ? Latest : 1 - Latest;
        const FShape& Prior = Shapes[1 - Target];

        XY.SetNum(VertexCount);
        Z.SetNum(VertexCount);
        bool bMoving = false;
        for (int I = 0; I < VertexCount; ++I)
        {
            const auto& P = Points[I];
            if (!std::isfinite(P.X) || !std::isfinite(P.Y) || !std::isfinite(P.Z))
            {
                Reset();
                return false;
            }
            // The local VF already applies the previous primitive transform
            // to today's local vertex. Supply only the missing world-space
            // vector for the previous-frame WPO branch, in centimetres.
            const Vector D = bPair ? Prior.ToWorld.TransformVector(Prior.Local[I] - P)
                                   : Vector(0., 0., 0.);
            if (!FitsUV(D.X) || !FitsUV(D.Y) || !FitsUV(D.Z))
            {
                Reset();
                return false;
            }
            XY[I] = typename UVArray::ElementType(D.X, D.Y);
            Z[I] = typename UVArray::ElementType(D.Z, 0.);
            bMoving |= D.X != 0. || D.Y != 0. || D.Z != 0.;
        }

        if (!Send(static_cast<const UVArray&>(XY), static_cast<const UVArray&>(Z))) return false;
        FShape& Current = Shapes[Target];
        for (int I = 0; I < VertexCount; ++I) Current.Local[I] = Points[I];
        Current.ToWorld = ToWorld;
        Latest = Target;
        Last = Sample;
        bHaveShape = true;
        bPaired = bPair;
        bDirty = bMoving;
        return true;
    }

private:
    // Stock procedural mesh texture coordinates can be stored in binary16.
    static bool FitsUV(double Value) { return std::isfinite(Value) && std::abs(Value) <= 65504.; }
    struct FShape
    {
        std::array<Vector, VertexCount> Local;
        Transform ToWorld;
    };
    FShape Shapes[2];
    FShapeSample Last{};
    UVArray XY, Z;
    int Latest = 0;
    bool bHaveShape = false;
    bool bPaired = false;
    bool bDirty = false;
};

template<class V, class T, class UV>
using TLeadHistory = TShapeHistory<V, T, UV, 13 * 8>;
template<class V, class T, class UV>
using TCapeHistory = TShapeHistory<V, T, UV, 2139>;

#if defined(WITH_EDITOR) && WITH_EDITOR && UE_BUILD_DEVELOPMENT
using FLeadHistory = TLeadHistory<FVector, FTransform, TArray<FVector2D>>;
using FCapeHistory = TCapeHistory<FVector, FTransform, TArray<FVector2D>>;
#endif
}
