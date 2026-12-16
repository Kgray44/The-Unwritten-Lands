#include "Horizon.h"
#include "CoastSwell.h"
#include "Materials/MaterialInstanceDynamic.h"

void AIsland::ApplyWaves()
{
    if (!Water || !HasSwell) return;
    Water->SetScalarParameterValue(TEXT("SwellGain"),FMath::Clamp(SwellGain,0.f,2.f));
    Water->SetScalarParameterValue(TEXT("Choppiness"),FMath::Clamp(Choppiness,0.f,1.f));
}

FCoastalWater AIsland::WaterAt(FVector WorldPosition, double ServerSeconds) const
{
    FCoastalWater Sample;
    if (!Ready || !Surface || WorldPosition.ContainsNaN() || !FMath::IsFinite(ServerSeconds)) return Sample;
    // The gameplay domain ends before the horizon skirt. Interpolate the same
    // triangle as the walker to distinguish shallow wet points from dry sand.
    const FProcMeshSection* Section=Surface->GetProcMeshSection(0);
    if (!Section || Section->ProcVertexBuffer.Num()!=257*257) return Sample;
    const FVector Local=GetActorTransform().InverseTransformPosition(WorldPosition);
    const double Cell=FMath::Clamp(Recipe.Radius,256.f,1024.f)*100./128.;
    const double X=Local.X/Cell+128., Y=Local.Y/Cell+128.;
    if (X<8. || X>=248. || Y<8. || Y>=248.) return Sample;
    const int32 I=int32(X), J=int32(Y), K=J*257+I;
    const double U=X-I, V=Y-J;
    auto Z=[Section,K](int32 Offset){return Section->ProcVertexBuffer[K+Offset].Position.Z;};
    const double Height=U+V<=1. ? Z(0)*(1.-U-V)+Z(1)*U+Z(257)*V
                              : Z(258)*(U+V-1.)+Z(1)*(1.-V)+Z(257)*(1.-U);
    if (Height>=0.) return Sample;
    Sample.MeanDepth=-Height;
    const auto S=Coast::AtPoint(WorldPosition.X*.01,WorldPosition.Y*.01,ServerSeconds,
                                -Height*.01,HasSwell ? SwellGain : 0.,Choppiness);
    Sample.Valid=S.Wet;
    Sample.HasSwell=HasSwell;
    Sample.SurfaceZ=GetActorLocation().Z+100.*S.Height;
    Sample.Normal=FVector(-S.SlopeX,-S.SlopeY,1.).GetSafeNormal();
    Sample.ParticleVelocity=FVector(S.VX,S.VY,S.VZ)*100.;
    return Sample;
}
