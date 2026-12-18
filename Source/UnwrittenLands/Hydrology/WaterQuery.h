#pragma once

#include "../Horizon.h"

namespace Confluence
{
enum class EBody : uint8 { Outside, Dry, Channel, Coast };

// Query v1. World-space SI. Absent fields are unknown, including on dry
// land. The current recipe has at most one channel per island.
struct FWaterQuery
{
    FGuid World;
    EBody Body=EBody::Outside;
    double ServerSeconds=0., BedM=0., DepthM=0.;
    double Wetness=0., Rain=0., Gust=0.;
    FVector2D WindMps=FVector2D::ZeroVector;
    TOptional<double> MeanSurfaceM, SurfaceM;
    TOptional<FVector> Normal;
    TOptional<FVector2D> DepthMeanEstimateMps, SurfaceDriftEstimateMps;
    TOptional<FVector> CombinedParticleMps, WaveOrbitalMps;
    TOptional<double> AlongMps, AcrossMps, DischargeM3s, Turbulence, Aeration;
    // Index into TraceCreekCourse within this world and terrain revision.
    // A sample in the submerged extension uses the last fitted reach.
    TOptional<int32> Reach;
};

// Consume one existing environment sample. No new clock, surface search
// or implied net transport from oscillating coastal water.
inline FWaterQuery FromEnvironment(FGuid World,const FIslandSample& Sample,
                                   TOptional<FVector2D> Downstream={})
{
    if (!Sample.bValid || !World.IsValid() || !FMath::IsFinite(Sample.ServerSeconds) ||
        !FMath::IsFinite(Sample.FloorZ) || Sample.Wind.ContainsNaN() ||
        !FMath::IsFinite(Sample.Wetness) || !FMath::IsFinite(Sample.Rain) ||
        !FMath::IsFinite(Sample.Gust)) return {};
    FWaterQuery Out;
    Out.World=World;
    Out.ServerSeconds=Sample.ServerSeconds;
    Out.BedM=Sample.FloorZ*.01;
    Out.Wetness=Sample.Wetness;
    Out.Rain=Sample.Rain;
    Out.Gust=Sample.Gust;
    Out.WindMps=Sample.Wind;
    Out.Body=EBody::Dry;
    const auto& W=Sample.Water;
    if (!W.Valid) return Out;
    if (!FMath::IsFinite(W.SurfaceZ) || W.SurfaceZ<Sample.FloorZ ||
        W.Normal.ContainsNaN() || W.ParticleVelocity.ContainsNaN()) return {};
    Out.Body=W.IsCreek ? EBody::Channel : EBody::Coast;
    Out.SurfaceM=W.SurfaceZ*.01;
    Out.DepthM=(W.SurfaceZ-Sample.FloorZ)*.01;
    Out.Normal=W.Normal;
    Out.CombinedParticleMps=W.ParticleVelocity*.01;
    if (!W.IsCreek && Sample.HasCoastalDrift)
    {
        // Only the outlet adds horizontal transport here. Vertical velocity
        // includes local runup and crest interference. Never infer discharge.
        const FVector2D Drift=Sample.CoastalDriftMps;
        if (Drift.ContainsNaN()) return {};
        const FVector Wave=*Out.CombinedParticleMps-FVector(Drift,0.);
        if (Wave.ContainsNaN()) return {};
        Out.SurfaceDriftEstimateMps=Drift;
        Out.WaveOrbitalMps=Wave;
    }
    if (W.IsCreek)
    {
        const FVector2D Flow(W.ParticleVelocity.X*.01,W.ParticleVelocity.Y*.01);
        Out.DepthMeanEstimateMps=Flow;
        Out.SurfaceDriftEstimateMps=Flow;
        if (Downstream.IsSet() && !Downstream->ContainsNaN() && !Downstream->IsNearlyZero())
        {
            const FVector2D Axis=Downstream->GetSafeNormal();
            Out.AlongMps=Axis.X*Flow.X+Axis.Y*Flow.Y;
            Out.AcrossMps=Axis.X*Flow.Y-Axis.Y*Flow.X;
        }
    }
    return Out;
}

inline FWaterQuery At(const AIsland& Island,const FVector& WorldCm)
{
    return FromEnvironment(Island.WorldId,Island.SampleEnvironment(WorldCm));
}

// Opt in to the channel projection only when a section rate is needed.
// This is the modeled net flow across the reach, not local velocity
// times point depth. No extraction, ledger mutation or orbital credit.
inline FWaterQuery AtReach(const AIsland& Island,const FVector& WorldCm,FVector* LocalNormal=nullptr)
{
    FWaterQuery Q=FromEnvironment(Island.WorldId,Island.SampleContact(WorldCm,LocalNormal));
    if (Q.Body==EBody::Channel)
    {
        FVector2D Axis=FVector2D::ZeroVector;
        int32 Segment=INDEX_NONE;
        Q.DischargeM3s=Island.FittedSupply(WorldCm,Q.Wetness,&Axis,&Segment);
        if (Q.DischargeM3s.IsSet() && Q.DepthMeanEstimateMps.IsSet() && !Axis.IsNearlyZero())
        {
            Q.Reach=Segment;
            const auto& V=*Q.DepthMeanEstimateMps;
            Q.AlongMps=Axis.X*V.X+Axis.Y*V.Y;
            Q.AcrossMps=Axis.X*V.Y-Axis.Y*V.X;
        }
    }
    return Q;
}
}
