#pragma once
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "CoreMinimal.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "UnrealClient.h"

namespace WildwoodStudio
{
// Actual raster depth of the current world, including authored masked
// foliage. This is an independent opaque-ray angular visibility witness,
// NOT a calibrated radiance estimate or a production ambient multiplier.
// Bounded private 128x128 depth captures, outside performance sampling.
inline bool MeasureStudioSkyVisibility(AActor& Owner,AActor& Walker,const TCHAR* Stage)
{
    if(!FParse::Param(FCommandLine::Get(),TEXT("StudioSkyVisibility")))return true;
    constexpr int32 N=128;
    constexpr double Step=2./N,FarCm=60000.;
    auto* Target=NewObject<UTextureRenderTarget2D>(&Owner,NAME_None,RF_Transient|RF_DuplicateTransient);
    auto* Capture=NewObject<USceneCaptureComponent2D>(&Owner,NAME_None,RF_Transient|RF_DuplicateTransient);
    if(!Target||!Capture||!Owner.GetWorld())return false;
    Target->InitCustomFormat(N,N,PF_A32B32G32R32F,true);
    Target->UpdateResourceImmediate(true);
    Capture->TextureTarget=Target;Capture->CaptureSource=SCS_SceneDepth;
    Capture->FOVAngle=90.f;Capture->bCaptureEveryFrame=false;Capture->bCaptureOnMovement=false;
    Capture->bAlwaysPersistRenderingState=true;Capture->MaxViewDistanceOverride=65000.f;
    Capture->HiddenActors.Add(&Walker); // exclude the observing player, not native world assets
    Capture->RegisterComponentWithWorld(Owner.GetWorld());
    const auto Fail=[&](){Capture->DestroyComponent();return false;};
    if(!Capture->IsRegistered())return Fail();
    const auto Read=[&](const FVector& Origin,const FRotator& Rotation,TArray<FLinearColor>& Data){
        Capture->SetWorldLocationAndRotation(Origin,Rotation);
        Capture->CaptureScene(); // warm this face's exact native raster geometry
        Capture->CaptureScene(); // second capture, read actual rendered depth
        auto* Resource=Target->GameThread_GetRenderTargetResource();
        FReadSurfaceDataFlags Flags(RCM_MinMax);Flags.SetLinearToGamma(false);
        return Resource&&Resource->ReadLinearColorPixels(Data,Flags)&&Data.Num()==N*N;
    };
    // Check the actual scene's clear-depth encoding above the finite 512 m
    // Studio footprint. If the sky sentinel is not positive far depth, refuse.
    TArray<FLinearColor> Pixels;
    const FVector Origin=Walker.GetActorLocation();
    if(!Read(FVector(Origin.X,Origin.Y,100000.),FRotator(90,0,0),Pixels))return Fail();
    int32 Clear=0;
    for(const auto& P:Pixels)if(P.R>=FarCm)++Clear;
    UE_LOG(LogTemp,Display,TEXT("STUDIO_SKY_CALIBRATION stage=%s samples=%d clear=%d threshold_cm=%.1f"),Stage,Pixels.Num(),Clear,FarCm);
    if(Clear<.98*Pixels.Num())return Fail();
    const FRotator Faces[]={FRotator(90,0,0),FRotator(0,0,0),FRotator(0,90,0),FRotator(0,180,0),FRotator(0,270,0)};
    double Total=0.,Sky=0.,Near10=0.,Near30=0.,Near100=0.;
    int32 Rays=0;
    for(int32 Face=0;Face<UE_ARRAY_COUNT(Faces);++Face){
        if(!Read(Origin,Faces[Face],Pixels))return Fail();
        const FRotationMatrix M(Faces[Face]);
        const FVector F=M.GetUnitAxis(EAxis::X),R=M.GetUnitAxis(EAxis::Y),U=M.GetUnitAxis(EAxis::Z);
        double Weight=0.,Open=0.,Low10=0.,Low30=0.,Low100=0.;int32 Count=0;
        for(int32 Y=0;Y<N;++Y)for(int32 X=0;X<N;++X){
            const double A=-1.+(X+.5)*Step,B=1.-(Y+.5)*Step;
            const double Len=FMath::Sqrt(1.+A*A+B*B);
            const FVector Ray=(F+R*A+U*B)/Len;
            if(Ray.Z<=0.)continue;
            // Cube projection Jacobian times cosine incidence gives the
            // diffuse horizontal hemisphere projected solid angle.
            const double W=Ray.Z*Step*Step/(Len*Len*Len);
            const double Depth=Pixels[Y*N+X].R;
            if(FMath::IsNaN(Depth)||Depth<=0.)return Fail();
            const double Distance=Depth*Len;
            Weight+=W;++Count;
            if(Distance>=FarCm)Open+=W;
            else {if(Distance<=1000.)Low10+=W;if(Distance<=3000.)Low30+=W;if(Distance<=10000.)Low100+=W;}
        }
        if(Weight<=0.||Count<=0)return Fail();
        Total+=Weight;Sky+=Open;Near10+=Low10;Near30+=Low30;Near100+=Low100;Rays+=Count;
        UE_LOG(LogTemp,Display,TEXT("STUDIO_SKY_FACE stage=%s face=%d rays=%d projected=%.9f sky=%.9f blocked10=%.9f blocked30=%.9f blocked100=%.9f"),Stage,Face,Count,Weight,Open,Low10,Low30,Low100);
    }
    Capture->DestroyComponent();
    if(FMath::Abs(Total-UE_PI)>.01||Sky<0.||Sky>Total)return false;
    UE_LOG(LogTemp,Display,TEXT("STUDIO_SKY_VISIBILITY stage=%s origin=%s rays=%d hemisphere=%.9f sky_fraction=%.9f blocked10=%.9f blocked30=%.9f blocked100=%.9f actual_depth=1"),Stage,*Origin.ToCompactString(),Rays,Total,Sky/Total,Near10/Total,Near30/Total,Near100/Total);
    return true;
}
}
#endif
