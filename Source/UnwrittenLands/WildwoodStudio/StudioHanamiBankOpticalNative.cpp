#include "StudioHanamiBankOpticalNative.h"
#include "StudioHanamiPreview02Native.h"
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "Components/SceneCaptureComponent2D.h"
#include "Components/PrimitiveComponent.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "ImageUtils.h"
#include "UnrealClient.h"

namespace WildwoodStudio::BankOpticalNative {
bool Measure(AActor& Owner,UPrimitiveComponent& Tree,UPrimitiveComponent& Terrain,UPrimitiveComponent& Water,
    uint64 ExactId,const FVector& Root,double RootRadiusM,const FBox& TreeWorldBounds,const TArray<FBox>& OtherInstanceBounds,
    TFunctionRef<FPhysicalPixel(const FVector&)> Physical)
{
    // Double linear sampling; preserve original physical connected
    // area (16 * (20/256)^2 m2), not merely its original pixel count.
    constexpr int32 N=512,Count=N*N,MinCrownPixels=64,MinControlPixels=64;
    constexpr double Width=2000.,MinClearanceCm=50.,DepthToleranceCm=5.;
    const auto Hold=[&](const TCHAR* Why){UE_LOG(LogTemp,Warning,TEXT("STUDIO_HANAMI_BANK_OPTICAL_HOLD id=%016llx cause=%s branch_material_id=0 release=0"),ExactId,Why);return false;};
    if(!IsInGameThread()||!Owner.GetWorld()||!Tree.IsRegistered()||!Terrain.IsRegistered()||!Water.IsRegistered()||
       Tree.GetOwner()!=&Owner||Terrain.GetOwner()!=&Owner||Water.GetOwner()!=&Owner||!TreeWorldBounds.IsValid||
       Root.ContainsNaN()||!FMath::IsFinite(RootRadiusM)||RootRadiusM<=0.)return Hold(TEXT("native_owner_identity"));
    // Bounded fixed nadir projection uses actual root, no player-camera change.
    const FVector Eye=Root+FVector(0,0,3000.);
    const FRotator Aim(-90.,0.,0.);const FRotationMatrix Rotation(Aim);
    const FVector Right=Rotation.GetUnitAxis(EAxis::Y),Up=Rotation.GetUnitAxis(EAxis::Z);
    const uint64 Frame=GFrameCounter;
    auto* Target=NewObject<UTextureRenderTarget2D>(&Owner,NAME_None,RF_Transient|RF_DuplicateTransient);
    auto* Capture=NewObject<USceneCaptureComponent2D>(&Owner,NAME_None,RF_Transient|RF_DuplicateTransient);
    if(!Target||!Capture)return Hold(TEXT("transient_capture_allocation"));
    Target->InitCustomFormat(N,N,PF_A32B32G32R32F,true);Target->UpdateResourceImmediate(true);
    Capture->TextureTarget=Target;Capture->CaptureSource=SCS_SceneDepth;
    Capture->ProjectionType=ECameraProjectionMode::Orthographic;Capture->OrthoWidth=float(Width);
    Capture->bAutoCalculateOrthoPlanes=false;Capture->bUpdateOrthoPlanes=false;
    Capture->bCaptureEveryFrame=false;Capture->bCaptureOnMovement=false;Capture->bAlwaysPersistRenderingState=false;
    Capture->MaxViewDistanceOverride=65000.f;Capture->ShowFlags.SetTemporalAA(false);Capture->ShowFlags.SetMotionBlur(false);
    Capture->SetWorldLocationAndRotation(Eye,Aim);Capture->RegisterComponentWithWorld(Owner.GetWorld());
    struct FCleanup{USceneCaptureComponent2D* Capture;~FCleanup(){if(Capture)Capture->DestroyComponent();}} Cleanup{Capture};
    if(!Capture->IsRegistered())return Hold(TEXT("transient_capture_registration"));
    const auto Read=[&](UPrimitiveComponent* Only,TArray<FLinearColor>& Data){
        Capture->ClearShowOnlyComponents();Capture->PrimitiveRenderMode=Only?ESceneCapturePrimitiveRenderMode::PRM_UseShowOnlyList:ESceneCapturePrimitiveRenderMode::PRM_RenderScenePrimitives;
        if(Only)Capture->ShowOnlyComponent(Only);
        Capture->CaptureScene();Capture->CaptureScene();
        auto* R=Target->GameThread_GetRenderTargetResource();FReadSurfaceDataFlags Flags(RCM_MinMax);Flags.SetLinearToGamma(false);
        return R&&R->ReadLinearColorPixels(Data,Flags)&&Data.Num()==Count&&GFrameCounter==Frame;
    };
    TArray<FLinearColor> FullA,TreeDepth,HydroDepth,TerrainDepth,FullB;
    if(!Read(nullptr,FullA)||!Read(&Tree,TreeDepth)||!Read(&Water,HydroDepth)||!Read(&Terrain,TerrainDepth)||!Read(nullptr,FullB))return Hold(TEXT("actual_depth_readback"));
    // Save the real full-scene lit orthographic still, independent of depth classification.
    auto* Lit=NewObject<UTextureRenderTarget2D>(&Owner,NAME_None,RF_Transient|RF_DuplicateTransient);
    if(!Lit)return Hold(TEXT("lit_target"));
    Lit->InitCustomFormat(N,N,PF_B8G8R8A8,false);Lit->UpdateResourceImmediate(true);
    Capture->ClearShowOnlyComponents();Capture->PrimitiveRenderMode=ESceneCapturePrimitiveRenderMode::PRM_RenderScenePrimitives;
    // UE5.9 CalculateFixedAutoExposure and CalculateManualAutoExposure
    // both call EV100ToLuminance using lens attenuation. Reproduce the
    // exact normalized main survey reference using local physical camera
    // settings, compensation neutral, not a gameplay or global cvar change.
    const float ReferenceEV=HanamiPreview02ReferenceEV();
    if(HanamiPreview02PhotometricArm()!=2||!FMath::IsFinite(ReferenceEV))return Hold(TEXT("exact_photometric_reference"));
    auto& Grade=Capture->PostProcessSettings;
    Grade.bOverride_AutoExposureMethod=true;Grade.AutoExposureMethod=AEM_Manual;
    Grade.bOverride_AutoExposureApplyPhysicalCameraExposure=true;Grade.AutoExposureApplyPhysicalCameraExposure=true;
    Grade.bOverride_AutoExposureBias=true;Grade.AutoExposureBias=0.f;
    Grade.bOverride_AutoExposureBiasCurve=true;Grade.AutoExposureBiasCurve=nullptr;
    Grade.bOverride_DepthOfFieldFstop=true;Grade.DepthOfFieldFstop=4.f;
    Grade.bOverride_CameraISO=true;Grade.CameraISO=100.f;
    Grade.bOverride_CameraShutterSpeed=true;Grade.CameraShutterSpeed=FMath::Exp2(ReferenceEV)/16.f;
    Capture->PostProcessBlendWeight=1.f;
    Capture->bAlwaysPersistRenderingState=true;
    Capture->TextureTarget=Lit;Capture->CaptureSource=SCS_FinalColorLDR;Capture->CaptureScene();Capture->CaptureScene();
    auto* LR=Lit->GameThread_GetRenderTargetResource();TArray<FColor> LitPixels;
    if(!LR||!LR->ReadPixels(LitPixels)||LitPixels.Num()!=Count||GFrameCounter!=Frame)return Hold(TEXT("actual_lit_readback"));
    TArray64<uint8> Png;FImageUtils::PNGCompressImageArray(N,N,TArrayView64<const FColor>(LitPixels.GetData(),LitPixels.Num()),Png);
    if(Png.Num()<512)return Hold(TEXT("actual_lit_png"));
    TArray<uint8> Luma;Luma.Reserve(Count);int32 ClippedWhite=0,ClippedBlack=0;
    for(const auto& C:LitPixels){
        Luma.Add(uint8((54*int32(C.R)+183*int32(C.G)+19*int32(C.B))/256));
        ClippedWhite+=C.R>=250&&C.G>=250&&C.B>=250;
        ClippedBlack+=C.R<=5&&C.G<=5&&C.B<=5;
    }
    Luma.Sort();const int32 P05=Luma[Count/20],P95=Luma[(Count*19)/20];
    const bool LitUsable=ClippedWhite*100<Count*95&&ClippedBlack*100<Count*95&&P95-P05>=24;
    UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_BANK_OPTICAL_LIT reference_ev=%.6f shutter_inverse=%.6f p05=%d p95=%d white=%d black=%d count=%d lit_usable=%d capture_local=1 actual_exposure_readback=0 release=0"),
        ReferenceEV,Grade.CameraShutterSpeed,P05,P95,ClippedWhite,ClippedBlack,Count,int32(LitUsable));

    const auto Hit=[](double Z){return FMath::IsFinite(Z)&&Z>0.&&Z<60000.;};
    const auto Clear=[](double Z){return FMath::IsFinite(Z)&&Z>=60000.;};
    const auto Same=[](double A,double B){return FMath::Abs(A-B)<=DepthToleranceCm;};
    TArray<float> Raw;Raw.Reserve(Count*9);TArray<uint8> Labels,Positive;Labels.SetNumZeroed(Count);Positive.SetNumZeroed(Count);
    int32 TerrainTrials=0,TerrainMatch=0,WetTrials=0,WetMatch=0,TreeClear=0,RockControl=0,Crown=0;
    for(int32 Y=0;Y<N;++Y)for(int32 X=0;X<N;++X){
        const int32 I=Y*N+X;
        const FVector World=Eye+Right*((double(X)+.5)/N-.5)*Width+Up*(.5-(double(Y)+.5)/N)*Width;
        const auto P=Physical(World);const double Distance=FVector::Dist2D(World,Root)*.01;
        const double T=TreeDepth[I].R,W=HydroDepth[I].R,G=TerrainDepth[I].R,A=FullA[I].R,B=FullB[I].R;
        const double ExpectedGround=P.Valid?Eye.Z-P.GroundZ:-1.,ExpectedWater=P.Valid&&P.Wet?Eye.Z-P.WaterZ:-1.;
        const auto XYInside=[&](const FBox& Box){return World.X>=Box.Min.X&&World.X<=Box.Max.X&&World.Y>=Box.Min.Y&&World.Y<=Box.Max.Y;};
        bool Foreign=false;for(const auto& Other:OtherInstanceBounds)if(XYInside(Other)){Foreign=true;break;}
        const bool TargetOnly=XYInside(TreeWorldBounds)&&!Foreign;
        const bool GroundOK=P.Valid&&Hit(G)&&Same(G,ExpectedGround);
        const bool WaterOK=P.Valid&&P.Wet&&Hit(W)&&Same(W,ExpectedWater);
        if(P.Valid&&Hit(ExpectedGround)){++TerrainTrials;TerrainMatch+=GroundOK;}
        if(P.Valid&&P.Wet&&Hit(ExpectedWater)){++WetTrials;WetMatch+=WaterOK;}
        if(!TargetOnly&&!Foreign&&Clear(T))++TreeClear;
        // Actual render-positive crown pixels only over calibrated wet water,
        // excluding every other instance's conservative projected bound.
        const bool Yes=TargetOnly&&Distance>RootRadiusM&&WaterOK&&Hit(T)&&Hit(A)&&Hit(B)&&
            T+MinClearanceCm<=W&&Same(A,T)&&Same(B,T);
        if(Yes){Positive[I]=1;++Crown;}
        // Physically dry rocky substrate, actual terrain visible in the
        // same full scene and no rendered tree or water in this control.
        const bool Control=P.Valid&&!P.Wet&&P.Rock>=.55&&GroundOK&&Hit(A)&&Hit(B)&&Same(A,G)&&Same(B,G)&&Clear(T)&&Clear(W);
        RockControl+=Control;
        Labels[I]=uint8((P.Valid?1:0)|(P.Wet?2:0)|(TargetOnly?4:0)|(Yes?8:0)|(Control?16:0)|(GroundOK?32:0)|(WaterOK?64:0));
        for(double Z:{T,W,G,A,B,ExpectedGround,ExpectedWater,Distance,P.Rock})Raw.Add(float(Z));
    }
    // Four-connected crown count rejects isolated noisy pixels.
    int32 Largest=0;TArray<int32> Queue;Queue.Reserve(Count);
    for(int32 I=0;I<Count;++I)if(Positive[I]){
        Queue.Reset();Queue.Add(I);Positive[I]=0;
        for(int32 Q=0;Q<Queue.Num();++Q){const int32 P=Queue[Q];const int32 X=P%N,Y=P/N;
            const auto Join=[&](int32 K){if(Positive[K]){Positive[K]=0;Queue.Add(K);}};
            if(X>0)Join(P-1);if(X<N-1)Join(P+1);if(Y>0)Join(P-N);if(Y<N-1)Join(P+N);
        }Largest=FMath::Max(Largest,Queue.Num());
    }
    const bool Calibrated=TerrainTrials>=512&&TerrainMatch*100>=TerrainTrials*90&&WetTrials>=64&&WetMatch>=64&&TreeClear>=64;
    const bool CrownPass=Calibrated&&Largest>=MinCrownPixels&&RockControl>=MinControlPixels;
    const FString Dir=FPaths::ProjectSavedDir()/TEXT("BankOpticalWitness");
    const FString DepthPath=Dir/TEXT("depth-and-physical.f32"),LabelPath=Dir/TEXT("labels.u8"),LitPath=Dir/TEXT("actual-lit.png"),InfoPath=Dir/TEXT("receipt.txt");
    auto& FM=IFileManager::Get();
    if(FM.FileExists(*DepthPath)||FM.FileExists(*LabelPath)||FM.FileExists(*LitPath)||FM.FileExists(*InfoPath)||!FM.MakeDirectory(*Dir,true))return Hold(TEXT("fresh_private_output"));
    const auto Save=[&](const void* Data,int64 Bytes,const FString& Path){return FFileHelper::SaveArrayToFile(TArrayView64<const uint8>(reinterpret_cast<const uint8*>(Data),Bytes),*Path);};
    if(!Save(Raw.GetData(),Raw.Num()*sizeof(float),DepthPath)||!Save(Labels.GetData(),Labels.Num(),LabelPath)||!Save(Png.GetData(),Png.Num(),LitPath))return Hold(TEXT("actual_output_write"));
    const FString Receipt=FString::Printf(TEXT("id=%016llx width=%d height=%d view_width_cm=%.3f eye_cm=%.6f,%.6f,%.6f root_cm=%.6f,%.6f,%.6f root_radius_m=%.6f frame=%llu tree_depth,water_depth,terrain_depth,full_before,full_after,physical_ground,physical_water,distance_m,rock_proxy; f32 native LE; label bits=valid,wet,target,positive,control,terrain_match,water_match; calibrated=%d crown_pixels=%d largest=%d open_rock_control=%d crown_pass=%d min_crown_pixels=64 min_control_pixels=64 reference_ev=%.6f lit_usable=%d actual_exposure_readback=0 woody_branch_material_hold=1\n"),
        ExactId,N,N,Width,Eye.X,Eye.Y,Eye.Z,Root.X,Root.Y,Root.Z,RootRadiusM,Frame,int32(Calibrated),Crown,Largest,RockControl,int32(CrownPass),ReferenceEV,int32(LitUsable));
    if(!FFileHelper::SaveStringToFile(Receipt,*InfoPath))return Hold(TEXT("actual_receipt_write"));
    UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_BANK_OPTICAL_RESULT id=%016llx same_capture_view=1 game_frame=%llu actual_tree_depth=1 actual_water_depth_pass=1 actual_terrain_depth=1 terrain_match=%d terrain_trials=%d wet_match=%d wet_trials=%d clear_tree=%d crown_pixels=%d largest=%d open_rock_control=%d control_substrate_proxy=1 calibrated=%d crown_over_water=%d branch_material_id=0 woody_branch_review_hold=1 player_camera_changed=0 scene_visibility_mutated=0 post_performance=1 release=0"),
        ExactId,Frame,TerrainMatch,TerrainTrials,WetMatch,WetTrials,TreeClear,Crown,Largest,RockControl,int32(Calibrated),int32(CrownPass));
    return CrownPass;
}
}
#endif
