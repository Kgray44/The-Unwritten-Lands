#include "HornbeamCloseGameMode.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SkyLightComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Engine/SkyLight.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialParameterCollection.h"
#include "Materials/MaterialParameterCollectionInstance.h"
#include "AssetCompilingManager.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformMisc.h"
#include "HAL/PlatformTime.h"
#include "ImageCore.h"
#include "ImageUtils.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Modules/ModuleManager.h"
#include "PrimitiveSceneProxy.h"
#include "RenderingThread.h"
#include "UnrealClient.h"
IMPLEMENT_PRIMARY_GAME_MODULE(FDefaultGameModuleImpl,HornbeamCloseProof,"HornbeamCloseProof");
namespace {
constexpr const TCHAR* HornbeamClosePackages[]={TEXT("/Game/EuropeanHornbeam/Geometry/PivotPainter/SM_EuropeanHornbeam_Field_02_PP"),TEXT("/Game/EuropeanHornbeam/Geometry/PivotPainter/SM_EuropeanHornbeam_Forest_02_PP")};
constexpr const TCHAR* HornbeamCloseCollection=TEXT("/Game/MSPresets/MS_Foliage_Material/MaterialParameterCollection/MPC_GlobalFoliageActor");
constexpr int32 HornbeamCloseDimension=1536;
const FName HornbeamCloseWindKeys[]={FName(TEXT("Wind Strength")),FName(TEXT("Wind Speed")),FName(TEXT("Wind Noise")),FName(TEXT("Wind Direction"))};
}
AHornbeamCloseGameMode::AHornbeamCloseGameMode(){DefaultPawnClass=nullptr;HUDClass=nullptr;PrimaryActorTick.bCanEverTick=true;PrimaryActorTick.bStartWithTickEnabled=true;}
void AHornbeamCloseGameMode::BeginPlay(){Super::BeginPlay();BeginRealTime=FPlatformTime::Seconds();
    const TCHAR* Args=FCommandLine::Get();
    if(!FParse::Param(Args,TEXT("HornbeamCloseReadOnly"))||!FParse::Param(Args,TEXT("RenderOffscreen"))||!FParse::Param(Args,TEXT("unattended"))||IsRunningCommandlet()||!GetWorld()->IsGameWorld()){EndProof(2,TEXT("private real game viewport admission"));return;}
    TreeIndex=FParse::Param(Args,TEXT("HornbeamCloseForest"))?1:0;
    EvidenceDir=FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("HornbeamCloseProof"));
    if(IFileManager::Get().DirectoryExists(*EvidenceDir)){EndProof(3,TEXT("existing evidence"));return;}
    IFileManager::Get().MakeDirectory(*EvidenceDir,true);
}
void AHornbeamCloseGameMode::EndProof(int32 Code,const TCHAR* Reason){if(bStopped)return;bStopped=true;
    if(auto* VC=GetWorld()?GetWorld()->GetGameViewport():nullptr)VC->GetEngineShowFlags()->SetDynamicShadows(bOriginalShadows);
    UE_LOG(LogTemp,Display,TEXT("HORNBEAM_CLOSE_END code=%d reason=%s specimen=%d views=%d"),Code,Reason,TreeIndex,ViewIndex);
    FPlatformMisc::RequestExitWithStatus(false,uint8(Code));
}
bool AHornbeamCloseGameMode::SetupScene(APlayerController& PC){
    UWorld* W=GetWorld();auto* VC=W->GetGameViewport();if(!VC||!VC->Viewport||!PC.IsLocalController())return false;
    FVector2D ViewSize;VC->GetViewportSize(ViewSize);if(ViewSize.X!=HornbeamCloseDimension||ViewSize.Y!=HornbeamCloseDimension)return false;
    bOriginalShadows=VC->GetEngineShowFlags()->DynamicShadows;
    auto* Sun=W->SpawnActor<ADirectionalLight>(FVector::ZeroVector,FRotator(-24,132,0));
    auto* Sky=W->SpawnActor<ASkyLight>();auto* Air=W->SpawnActor<ASkyAtmosphere>();
    auto* Ground=W->SpawnActor<AStaticMeshActor>(FVector(0,0,-.5),FRotator::ZeroRotator);
    auto* Plane=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Plane.Plane"));
    auto* Neutral=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/EngineMaterials/DefaultMaterial.DefaultMaterial"));
    if(!Sun||!Sky||!Air||!Ground||!Plane||!Neutral)return false;
    auto* Key=Cast<UDirectionalLightComponent>(Sun->GetLightComponent());if(!Key)return false;
    Key->SetMobility(EComponentMobility::Movable);Key->SetIntensity(8.f);Key->SetUseTemperature(true);Key->SetTemperature(4900.f);Key->SetAtmosphereSunLight(true);
    auto* Fill=Sky->GetLightComponent();Fill->SetMobility(EComponentMobility::Movable);Fill->SetIntensity(1.f);Fill->SetRealTimeCaptureEnabled(true);
    auto* Floor=Ground->GetStaticMeshComponent();Floor->SetMobility(EComponentMobility::Movable);Floor->SetStaticMesh(Plane);Floor->SetMaterial(0,Neutral);Ground->SetActorScale3D(FVector(100,100,1));
    FixedCamera=W->SpawnActor<ACameraActor>();if(!FixedCamera)return false;auto* Lens=FixedCamera->GetCameraComponent();Lens->SetProjectionMode(ECameraProjectionMode::Perspective);Lens->SetFieldOfView(16.f);Lens->SetAspectRatio(1.f);Lens->SetConstraintAspectRatio(false);
    Lens->PostProcessSettings.bOverride_AutoExposureMinBrightness=true;Lens->PostProcessSettings.AutoExposureMinBrightness=0.f;Lens->PostProcessSettings.bOverride_AutoExposureMaxBrightness=true;Lens->PostProcessSettings.AutoExposureMaxBrightness=0.f;
    Lens->PostProcessSettings.bOverride_AutoExposureBias=true;Lens->PostProcessSettings.AutoExposureBias=.5f;Lens->PostProcessSettings.bOverride_MotionBlurAmount=true;Lens->PostProcessSettings.MotionBlurAmount=0.f;
    PC.SetViewTarget(FixedCamera);PC.SetIgnoreMoveInput(true);PC.SetIgnoreLookInput(true);PC.bShowMouseCursor=false;
    UE_LOG(LogTemp,Display,TEXT("HORNBEAM_CLOSE_VIEWPORT actual=%d,%d local=1 shadows=%d normal_key_lux=8 sky=1 fixed_exposure=1"),int32(ViewSize.X),int32(ViewSize.Y),int32(bOriginalShadows));
    return bOriginalShadows;
}
bool AHornbeamCloseGameMode::SetupTree(APlayerController& PC){
    UWorld* W=GetWorld();if(TreeIndex>=UE_ARRAY_COUNT(HornbeamClosePackages))return false;
    if(SpecimenActor){SpecimenActor->Destroy();SpecimenActor=nullptr;Specimen=nullptr;}
    auto* Mesh=LoadObject<UStaticMesh>(nullptr,HornbeamClosePackages[TreeIndex]);auto* MPC=LoadObject<UMaterialParameterCollection>(nullptr,HornbeamCloseCollection);if(!Mesh||!MPC)return false;
    FAssetCompilingManager::Get().FinishAllCompilation();if(Mesh->IsCompiling()||!Mesh->HasValidNaniteData())return false;
    const auto B=Mesh->GetBounds();BoundCenter=B.Origin;BoundExtent=B.BoxExtent;const double Height=2*B.BoxExtent.Z;
    if(Height<1400.||Height>1800.)return false;
    SpecimenActor=W->SpawnActor<AActor>();if(!SpecimenActor)return false;
    Specimen=NewObject<UInstancedStaticMeshComponent>(SpecimenActor);SpecimenActor->AddInstanceComponent(Specimen);SpecimenActor->SetRootComponent(Specimen);
    Specimen->SetMobility(EComponentMobility::Movable);Specimen->SetStaticMesh(Mesh);Specimen->SetCullDistances(0,0);Specimen->SetEvaluateWorldPositionOffset(true);Specimen->SetWorldPositionOffsetDisableDistance(0);Specimen->RegisterComponent();
    const double RootMin=B.Origin.Z-B.BoxExtent.Z;if(Specimen->AddInstance(FTransform(FVector(0,0,-RootMin)))!=0)return false;
    Specimen->UpdateBounds();W->SendAllEndOfFrameUpdates();FlushRenderingCommands();const auto* Proxy=Specimen->GetSceneProxy();if(!Proxy)return false;
    bool bNativeNanite=false,bNativeWPO=false;ENQUEUE_RENDER_COMMAND(HornbeamCloseActualProxy)([Proxy,&bNativeNanite,&bNativeWPO](FRHICommandListImmediate&){bNativeNanite=Proxy->IsNaniteMesh();bNativeWPO=Proxy->EvaluateWorldPositionOffset()&&Proxy->AnyMaterialHasWorldPositionOffset();});FlushRenderingCommands();
    const double Seat=Specimen->Bounds.Origin.Z-Specimen->Bounds.BoxExtent.Z;UE_LOG(LogTemp,Display,TEXT("HORNBEAM_CLOSE_PROXY specimen=%d asset=%s nanite=%d active_wpo=%d seat_cm=%.6f wpo_disable_cm=%d cull_end=%d"),TreeIndex,HornbeamClosePackages[TreeIndex],int32(bNativeNanite),int32(bNativeWPO),Seat,Specimen->WorldPositionOffsetDisableDistance,Specimen->InstanceEndCullDistance);
    if(!bNativeNanite||!bNativeWPO||FMath::Abs(Seat)>1.)return false;
    TSet<UTexture2D*> Textures;bool bPos=false,bDir=false;
    for(int32 Slot=0;Slot<Specimen->GetNumMaterials();++Slot){auto* M=Specimen->GetMaterial(Slot);if(!M)return false;TArray<UTexture*> Used;M->GetUsedTextures(Used);for(auto* T:Used)if(auto* Tex=Cast<UTexture2D>(T))Textures.Add(Tex);
        UE_LOG(LogTemp,Display,TEXT("HORNBEAM_CLOSE_SLOT specimen=%d slot=%d path=%s blend=%d"),TreeIndex,Slot,*M->GetPathName(),int32(M->GetBlendMode()));}
    for(auto* Tex:Textures){Tex->SetForceMipLevelsToBeResident(120);Tex->WaitForStreaming();const FString Name=Tex->GetName();bPos|=Name.Contains(TEXT("PosParent"));bDir|=Name.Contains(TEXT("DirLen"));const bool bReady=Tex->GetResource()!=nullptr&&!Tex->IsDefaultTexture()&&!Tex->IsCompiling()&&Tex->GetNumResidentMips()>0&&Tex->IsFullyStreamedIn();UE_LOG(LogTemp,Display,TEXT("HORNBEAM_CLOSE_TEXTURE specimen=%d path=%s resident=%d total=%d fully=%d"),TreeIndex,*Tex->GetPathName(),Tex->GetNumResidentMips(),Tex->GetNumMips(),int32(bReady));if(!bReady)return false;}
    if(!bPos||!bDir)return false;
    Wind=W->GetParameterCollectionInstance(MPC);if(!Wind)return false;
    for(int32 KeyIndex=0;KeyIndex<4;++KeyIndex){bool bFound=false;AuthoredDefaults[KeyIndex]=MPC->GetScalarParameterDefaultValue(HornbeamCloseWindKeys[KeyIndex],bFound);UE_LOG(LogTemp,Display,TEXT("HORNBEAM_CLOSE_DECL specimen=%d key=%d found=%d value=%.7f"),TreeIndex,KeyIndex,int32(bFound),AuthoredDefaults[KeyIndex]);if(!bFound||!FMath::IsFinite(AuthoredDefaults[KeyIndex]))return false;}
    if(AuthoredDefaults[0]<=0.f||AuthoredDefaults[1]<=0.f||AuthoredDefaults[2]<0.f)return false;
    const FVector Aim(B.Origin.X,B.Origin.Y,Height*.5);const double Distance=FMath::Max(Height,2.*B.BoxExtent.Y)*1.60+2.*B.BoxExtent.X;
    CameraLocation=Aim+FVector(Distance,0,0);WholeRotation=(Aim-CameraLocation).Rotation();
    ViewIndex=0;WindState=0;ShadowArm=0;SampleIndex=0;return SetView(PC);
}
// Exact source prior main-viewport image pixels identify visible trunk/wood
// regions. Keep the actual old camera origin and orientation-derived ray;
// narrow the square FOV, never move or deform the specimen. The later
// reviewer must visually attest woody features in each of the close images.
bool AHornbeamCloseGameMode::SetView(APlayerController& PC){
    // Original 1536px wide, 45-degree horizontal FOV, center (768,768).
    // Field02: actual root/low trunk and two visible branch junctions.
    // Forest02: same independent inspected prior visible regions.
    const FVector2D Picks[2][3]={{FVector2D(756,1063),FVector2D(630,824),FVector2D(908,668)},{FVector2D(810,1068),FVector2D(712,797),FVector2D(900,690)}};
    if(TreeIndex<0||TreeIndex>1||ViewIndex<0||ViewIndex>2)return false;
    const FVector2D Pick=Picks[TreeIndex][ViewIndex];const double Focal=768./FMath::Tan(FMath::DegreesToRadians(22.5));
    const FRotationMatrix Basis(WholeRotation);
    const FVector Ray=(Basis.GetUnitAxis(EAxis::X)+Basis.GetUnitAxis(EAxis::Y)*((Pick.X-768.)/Focal)+Basis.GetUnitAxis(EAxis::Z)*((768.-Pick.Y)/Focal)).GetSafeNormal();
    CloseAim=CameraLocation+Ray*1000.;CameraRotation=Ray.Rotation();FixedCamera->SetActorLocationAndRotation(CameraLocation,CameraRotation);PC.SetViewTarget(FixedCamera);
    UE_LOG(LogTemp,Display,TEXT("HORNBEAM_CLOSE_VIEW specimen=%d view=%d prior_px=%.3f,%.3f fov=16 square_unconstrained=1"),TreeIndex,ViewIndex,Pick.X,Pick.Y);
    return SetArm();
}
bool AHornbeamCloseGameMode::SetArm(){
    const float Values[]={WindState?AuthoredDefaults[0]:0.f,WindState?AuthoredDefaults[1]:0.f,WindState?AuthoredDefaults[2]:0.f,.35f};
    for(int32 KeyIndex=0;KeyIndex<4;++KeyIndex){float Read=0;const bool bSet=Wind->SetScalarParameterValue(HornbeamCloseWindKeys[KeyIndex],Values[KeyIndex]);const bool bRead=Wind->GetScalarParameterValue(HornbeamCloseWindKeys[KeyIndex],Read);UE_LOG(LogTemp,Display,TEXT("HORNBEAM_CLOSE_WIND specimen=%d view=%d state=%d shadow=%d key=%d set=%d read=%d requested=%.7f observed=%.7f"),TreeIndex,ViewIndex,WindState,ShadowArm,KeyIndex,int32(bSet),int32(bRead),Values[KeyIndex],Read);if(!bSet||!bRead||Read!=Values[KeyIndex])return false;}
    auto* VC=GetWorld()->GetGameViewport();if(!VC)return false;VC->GetEngineShowFlags()->SetDynamicShadows(ShadowArm==0?bOriginalShadows:false);
    NextAt=GetWorld()->GetTimeSeconds()+2.;return true;
}
bool AHornbeamCloseGameMode::RequestFrame(APlayerController& PC){
    FVector Eye;FRotator Aim;PC.GetPlayerViewPoint(Eye,Aim);if(PC.GetViewTarget()!=FixedCamera||!Eye.Equals(CameraLocation,.1)||!Aim.Equals(CameraRotation,.01))return false;
    auto* VC=GetWorld()->GetGameViewport();FVector2D ViewSize;VC->GetViewportSize(ViewSize);if(ViewSize.X!=HornbeamCloseDimension||ViewSize.Y!=HornbeamCloseDimension)return false;
    FVector2D Center;if(!PC.ProjectWorldLocationToScreen(CloseAim,Center)||!Center.Equals(FVector2D(768,768),2.))return false;
    PendingPath=FPaths::Combine(EvidenceDir,FString::Printf(TEXT("tree%d-view%d-state%d-frame%d-shadow%d.png"),TreeIndex,ViewIndex,WindState,SampleIndex,ShadowArm));if(IFileManager::Get().FileExists(*PendingPath)||FScreenshotRequest::IsScreenshotRequested())return false;
    const auto* Flags=VC->GetEngineShowFlags();if(Flags->DynamicShadows!=(ShadowArm==0))return false;
    UE_LOG(LogTemp,Display,TEXT("HORNBEAM_CLOSE_FRAME specimen=%d view=%d state=%d sample=%d shadow=%d size=%d,%d center=%.4f,%.4f eye=%.4f,%.4f,%.4f aim=%.4f,%.4f,%.4f fov=16 time=%.6f actual_frame=%llu ui=0 shadows=%d"),TreeIndex,ViewIndex,WindState,SampleIndex,ShadowArm,int32(ViewSize.X),int32(ViewSize.Y),Center.X,Center.Y,Eye.X,Eye.Y,Eye.Z,Aim.Pitch,Aim.Yaw,Aim.Roll,GetWorld()->GetTimeSeconds(),GFrameCounter,int32(Flags->DynamicShadows));
    CaptureFrame=GFrameCounter;FScreenshotRequest::RequestScreenshot(PendingPath,false,false,false,FIntRect(),true);bPending=true;return true;
}
bool AHornbeamCloseGameMode::ValidateFrame(){
    FImage Img;if(!FImageUtils::LoadImage(*PendingPath,Img)||Img.SizeX!=HornbeamCloseDimension||Img.SizeY!=HornbeamCloseDimension)return false;Img.ChangeFormat(ERawImageFormat::BGRA8,EGammaSpace::sRGB);
    uint64 Bright=0;uint8 Low=255,High=0;for(const FColor& Pixel:Img.AsBGRA8()){const uint8 V=FMath::Max3(Pixel.R,Pixel.G,Pixel.B);Low=FMath::Min(Low,V);High=FMath::Max(High,V);Bright+=V>10?1:0;}
    UE_LOG(LogTemp,Display,TEXT("HORNBEAM_CLOSE_IMAGE specimen=%d view=%d state=%d sample=%d shadow=%d min=%u max=%u visible_pixels=%llu completion_frame=%llu"),TreeIndex,ViewIndex,WindState,SampleIndex,ShadowArm,uint32(Low),uint32(High),Bright,GFrameCounter);
    return High-Low>20&&Bright>uint64(HornbeamCloseDimension*HornbeamCloseDimension/100);
}
void AHornbeamCloseGameMode::Tick(float DeltaSeconds){Super::Tick(DeltaSeconds);if(bStopped)return;
    if(FPlatformTime::Seconds()-BeginRealTime>600.){EndProof(4,TEXT("bounded viewport timeout"));return;}
    auto* PC=GetWorld()->GetFirstPlayerController();if(!PC||!GetWorld()->GetGameViewport())return;
    if(!bStarted){FVector2D InitialSize;GetWorld()->GetGameViewport()->GetViewportSize(InitialSize);if(FPlatformTime::Seconds()-BeginRealTime<3.||InitialSize.X<=0||InitialSize.Y<=0)return;if(!SetupScene(*PC)||!SetupTree(*PC)){EndProof(5,TEXT("actual viewport scene/tree admission"));return;}bStarted=true;return;}
    if(bPending){if(FScreenshotRequest::IsScreenshotRequested()||GFrameCounter<=CaptureFrame||!IFileManager::Get().FileExists(*PendingPath))return;
        if(!ValidateFrame()){EndProof(6,TEXT("black or invalid actual main viewport capture"));return;}bPending=false;
        if(++SampleIndex>=3){SampleIndex=0;if(++ShadowArm>=2){ShadowArm=0;if(++WindState>=2){WindState=0;if(++ViewIndex>=3){EndProof(0,TEXT("close capture complete, woody feature annotation required"));return;}if(!SetView(*PC)){EndProof(7,TEXT("next actual close view admission"));return;}return;}}if(!SetArm()){EndProof(8,TEXT("set actual native wind/shadow arm"));return;}}
        else NextAt=GetWorld()->GetTimeSeconds()+.65;
        return;
    }
    if(GetWorld()->GetTimeSeconds()>=NextAt&&!RequestFrame(*PC))EndProof(9,TEXT("fixed camera actual projection/screenshot admission"));
}
