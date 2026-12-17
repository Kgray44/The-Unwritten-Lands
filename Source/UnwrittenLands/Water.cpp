#include "Horizon.h"
#include "CoastSwash.h"
#include "CoastRill.h"

TArray<FVector> AIsland::TraceCreekCourse() const
{
    TArray<FVector> Path;
    if (!Ready || !Surface || Recipe.Version!=3) return Path;
    const FProcMeshSection* Section=Surface->GetProcMeshSection(0);
    if (!Section || Section->ProcVertexBuffer.Num()<257*257) return Path;
    if (!ChannelPath.IsEmpty())
    {
        for (const auto& P:ChannelPath) Path.Add(GetActorTransform().TransformPosition(P));
        return Path;
    }
    const auto& Points=Section->ProcVertexBuffer;
    const Coast::Field Field{uint32(Recipe.Seed),FMath::Clamp(Recipe.Radius,256.f,1024.f),
                             FMath::Clamp(Recipe.Relief,10.f,150.f)};
    const auto Route=Coast::TraceCreek(Field,Recipe.Version,true,[&](int K){return Points[K].Position.Z;});
    Path.Reserve(Route.Count);
    for (int I=0; I<Route.Count; ++I)
    {
        const auto& Step=Route.Points[I];
        FVector P=Points[Step.Index].Position;
        if (I && Step.Fraction<1.)
            P=FMath::Lerp(Points[Route.Points[I-1].Index].Position,P,Step.Fraction);
        Path.Add(GetActorTransform().TransformPosition(P));
    }
    return Path;
}

bool AIsland::BedAt(const FVector& Local,double& Height) const
{
    if (CreekPitch<=0. || !CreekBounds.IsInside(FVector2D(Local))) return false;
    const auto F=Coast::RillFace(Local.X/CreekPitch,Local.Y/CreekPitch);
    auto* A=CreekNodes.Find(FIntPoint(F.X,F.Y));
    if (!A) return false;
    auto* B=CreekNodes.Find(FIntPoint(F.X+F.Step,F.Y));
    auto* C=CreekNodes.Find(FIntPoint(F.X,F.Y+F.Step));
    if (!B || !C) return false;
    Height=F.At(A->W-A->X,B->W-B->X,C->W-C->X);
    return true;
}

bool AIsland::FloorAt(const FVector& WorldPosition, double& Height) const
{
    return SampleFloor(WorldPosition,Height,nullptr);
}

bool AIsland::SampleFloor(const FVector& WorldPosition,double& Height,double* OceanFloor) const
{
    if (!Ready || !Surface || WorldPosition.ContainsNaN()) return false;
    // The gameplay domain ends before the horizon skirt. Interpolate the same
    // triangle as the walker to distinguish shallow wet points from dry sand.
    const FProcMeshSection* Section=Surface->GetProcMeshSection(0);
    if (!Section || Section->ProcVertexBuffer.Num()<257*257) return false;
    const FVector Local=GetActorTransform().InverseTransformPosition(WorldPosition);
    const double Cell=FMath::Clamp(Recipe.Radius,256.f,1024.f)*100./128.;
    const double X=Local.X/Cell+128., Y=Local.Y/Cell+128.;
    if (X<8. || X>=248. || Y<8. || Y>=248.) return false;
    const bool Carved=BedAt(Local,Height);
    if (Carved && !OceanFloor) return true;
    const int32 I=int32(X), J=int32(Y), K=J*257+I;
    const double U=X-I, V=Y-J;
    auto Z=[Section,K](int32 Offset){return Section->ProcVertexBuffer[K+Offset].Position.Z;};
    const double Original=U+V<=1. ? Z(0)*(1.-U-V)+Z(1)*U+Z(257)*V
                              : Z(258)*(U+V-1.)+Z(1)*(1.-V)+Z(257)*(1.-U);
    if (!Carved) Height=Original;
    if (OceanFloor) *OceanFloor=Original;
    return true;
}

FCoastalWater AIsland::WaterAt(FVector WorldPosition, double ServerSeconds) const
{
    FCoastalWater Sample;
    double Height,OceanFloor;
    if (!FMath::IsFinite(ServerSeconds) || !SampleFloor(WorldPosition,Height,&OceanFloor)) return Sample;
    const auto Stream=CreekAt(WorldPosition,ServerSeconds);
    if (Height>=120. || (Height>=0. && (!HasSwell || SwashReach<=0.f))) return Stream;
    Sample.MeanDepth=FMath::Max(0.,-Height);
    const auto S=Coast::ShorePoint(WorldPosition.X*.01,WorldPosition.Y*.01,ServerSeconds,
                                -OceanFloor*.01,HasSwell ? SwellAt(ServerSeconds) : 0.,Choppiness,HasSpectrum,SwashReach,
                                (OceanFloor-Height)*.01);
    Sample.Valid=OceanFloor==Height ? S.Wet : 100.*S.Height>Height;
    Sample.HasSwell=HasSwell;
    Sample.SurfaceZ=GetActorLocation().Z+100.*S.Height;
    Sample.Normal=FVector(-S.SlopeX,-S.SlopeY,1.).GetSafeNormal();
    Sample.ParticleVelocity=FVector(S.VX,S.VY,S.VZ)*100.;
    if (Stream.Valid && (!Sample.Valid || Stream.SurfaceZ>Sample.SurfaceZ)) return Stream;
    return Sample;
}
