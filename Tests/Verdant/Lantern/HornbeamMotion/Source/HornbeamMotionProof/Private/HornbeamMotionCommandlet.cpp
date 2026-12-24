#include "HornbeamMotionCommandlet.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Components/DirectionalLightComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/SceneCapture2D.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"
#include "Engine/Engine.h"
#include "Engine/StaticMeshActor.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialParameterCollection.h"
#include "Materials/MaterialParameterCollectionInstance.h"
#include "AssetCompilingManager.h"
#include "ImageUtils.h"
#include "ImageCore.h"
#include "RenderingThread.h"
#include "PrimitiveSceneProxy.h"
#include "HAL/IConsoleManager.h"
#include "HAL/FileManager.h"
#include "Misc/Paths.h"
#include "Modules/ModuleManager.h"
IMPLEMENT_MODULE(FDefaultModuleImpl,HornbeamMotionProof)
UHornbeamMotionCommandlet::UHornbeamMotionCommandlet(){IsClient=true;IsEditor=true;IsServer=false;LogToConsole=true;}
namespace {
constexpr const TCHAR* HornbeamMeshPackages[]={TEXT("/Game/EuropeanHornbeam/Geometry/PivotPainter/SM_EuropeanHornbeam_Forest_02_PP"),TEXT("/Game/EuropeanHornbeam/Geometry/PivotPainter/SM_EuropeanHornbeam_Field_02_PP"),TEXT("/Game/EuropeanHornbeam/Geometry/PivotPainter/SM_EuropeanHornbeam_Field_01_PP")};
constexpr const TCHAR* HornbeamWindCollection=TEXT("/Game/MSPresets/MS_Foliage_Material/MaterialParameterCollection/MPC_GlobalFoliageActor");
constexpr int32 HornbeamCaptureSize=1536;
bool SaveHornbeamCapture(USceneCaptureComponent2D* Cap,const FString& Path){Cap->CaptureScene();FlushRenderingCommands();FImage Img;return FImageUtils::GetRenderTargetImage(Cap->TextureTarget,Img)&&FImageUtils::SaveImageByExtension(*Path,Img);}
}
int32 UHornbeamMotionCommandlet::Main(const FString& Params){
    if(!Params.Contains(TEXT("HornbeamReadOnly"))||IsRunningCommandlet()==false)return 2;
    const FString Out=FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("HornbeamMotionProof"));
    if(IFileManager::Get().DirectoryExists(*Out))return 3;
    IFileManager::Get().MakeDirectory(*Out,true);
    UMaterialParameterCollection* MPC=LoadObject<UMaterialParameterCollection>(nullptr,HornbeamWindCollection);
    if(!MPC)return 4;
    const IConsoleVariable* Nanite=IConsoleManager::Get().FindConsoleVariable(TEXT("r.Nanite"));
    if(!Nanite||Nanite->GetInt()!=1)return 5;
    for(int32 Index=0;Index<UE_ARRAY_COUNT(HornbeamMeshPackages);++Index){
        UStaticMesh* Mesh=LoadObject<UStaticMesh>(nullptr,HornbeamMeshPackages[Index]);
        if(!Mesh)return 6;
        FAssetCompilingManager::Get().FinishAllCompilation();
        if(Mesh->IsCompiling()||!Mesh->HasValidNaniteData())return 7;
        const FBoxSphereBounds B=Mesh->GetBounds();
        const double Height=2*B.BoxExtent.Z;const double Width=2*B.BoxExtent.Y;
        if(Height<1400||Height>1800||Width<900)return 8;
        UWorld* World=UWorld::CreateWorld(EWorldType::Game,false);if(!World)return 9;
        GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
        const auto Finish= [&](){GEngine->DestroyWorldContext(World);World->DestroyWorld(false);};
        AActor* Owner=World->SpawnActor<AActor>();
        if(!Owner){Finish();return 10;}
        auto* Tree=NewObject<UInstancedStaticMeshComponent>(Owner);Owner->AddInstanceComponent(Tree);Owner->SetRootComponent(Tree);
        Tree->SetMobility(EComponentMobility::Movable);Tree->SetStaticMesh(Mesh);Tree->SetCullDistances(0,0);Tree->SetEvaluateWorldPositionOffset(true);Tree->SetWorldPositionOffsetDisableDistance(0);Tree->SetCollisionEnabled(ECollisionEnabled::NoCollision);Tree->RegisterComponent();
        const double RootMin=B.Origin.Z-B.BoxExtent.Z;const FTransform Seat(FVector(0,0,-RootMin));
        if(Tree->AddInstance(Seat)!=0||Tree->GetInstanceCount()!=1){Finish();return 11;}
        World->SendAllEndOfFrameUpdates();FlushRenderingCommands();const FPrimitiveSceneProxy* Proxy=Tree->GetSceneProxy();bool bNativeNanite=false,bNativeWPO=false;
        if(!Proxy){Finish();return 20;}
        ENQUEUE_RENDER_COMMAND(HornbeamActualProxy)([Proxy,&bNativeNanite,&bNativeWPO](FRHICommandListImmediate&){bNativeNanite=Proxy->IsNaniteMesh();bNativeWPO=Proxy->EvaluateWorldPositionOffset()&&Proxy->AnyMaterialHasWorldPositionOffset();});FlushRenderingCommands();
        UE_LOG(LogTemp,Display,TEXT("HORNBEAM_PROXY specimen=%d nanite=%d active_wpo=%d"),Index,int32(bNativeNanite),int32(bNativeWPO));if(!bNativeNanite||!bNativeWPO){Finish();return 21;}
        TSet<UTexture2D*> Textures;bool PPPos=false,PPDir=false;
        for(int32 Slot=0;Slot<Tree->GetNumMaterials();++Slot){
            auto* M=Tree->GetMaterial(Slot);if(!M){Finish();return 12;}
            TArray<UTexture*> Used;M->GetUsedTextures(Used);
            for(auto* T:Used)if(auto* Tex=Cast<UTexture2D>(T))Textures.Add(Tex);
            UE_LOG(LogTemp,Display,TEXT("HORNBEAM_SLOT specimen=%d slot=%d path=%s blend=%d"),Index,Slot,*M->GetPathName(),int32(M->GetBlendMode()));
        }
        for(auto* Tex:Textures){Tex->SetForceMipLevelsToBeResident(120);Tex->WaitForStreaming();const FString Name=Tex->GetName();PPPos|=Name.Contains(TEXT("PosParent"));PPDir|=Name.Contains(TEXT("DirLen"));
            const bool Ready=Tex->GetResource()!=nullptr&&!Tex->IsDefaultTexture()&&!Tex->IsCompiling()&&Tex->GetNumResidentMips()>0&&Tex->IsFullyStreamedIn();
            UE_LOG(LogTemp,Display,TEXT("HORNBEAM_TEXTURE specimen=%d path=%s resident=%d total=%d fully=%d"),Index,*Tex->GetPathName(),Tex->GetNumResidentMips(),Tex->GetNumMips(),int32(Ready));
            if(!Ready){Finish();return 13;}}
        if(!PPPos||!PPDir){Finish();return 14;}
        auto* Ground=World->SpawnActor<AStaticMeshActor>(FVector(0,0,-.5),FRotator::ZeroRotator);
        auto* Plane=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Plane.Plane"));if(!Ground||!Plane){Finish();return 19;}
        Ground->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);Ground->GetStaticMeshComponent()->SetStaticMesh(Plane);Ground->SetActorScale3D(FVector(60,60,1));
        auto* Light=World->SpawnActor<ADirectionalLight>(FVector::ZeroVector,FRotator(-35,150,0));
        if(!Light){Finish();return 22;}Light->GetComponent()->SetMobility(EComponentMobility::Movable);Light->GetComponent()->SetIntensity(6.0f);
        auto* Camera=World->SpawnActor<ASceneCapture2D>(FVector(4500,B.Origin.Y,Height*.5),FRotator(0,180,0));
        if(!Light||!Camera){Finish();return 22;}auto* Cap=Camera->GetCaptureComponent2D();Cap->ProjectionType=ECameraProjectionMode::Orthographic;Cap->OrthoWidth=float(FMath::Max(Height,Width)*1.18);Cap->bCaptureEveryFrame=false;Cap->bCaptureOnMovement=false;Cap->bAlwaysPersistRenderingState=true;
        Cap->CaptureSource=ESceneCaptureSource::SCS_FinalColorLDR;Cap->TextureTarget=NewObject<UTextureRenderTarget2D>(Camera);Cap->TextureTarget->InitAutoFormat(HornbeamCaptureSize,HornbeamCaptureSize);Cap->TextureTarget->UpdateResourceImmediate(true);
        Cap->PostProcessSettings.bOverride_AutoExposureMethod=true;Cap->PostProcessSettings.AutoExposureMethod=EAutoExposureMethod::AEM_Manual;Cap->PostProcessSettings.bOverride_AutoExposureBias=true;Cap->PostProcessSettings.AutoExposureBias=0;Cap->PostProcessSettings.bOverride_MotionBlurAmount=true;Cap->PostProcessSettings.MotionBlurAmount=0;
        auto* Wind=World->GetParameterCollectionInstance(MPC);if(!Wind){Finish();return 15;}
        // Paired normal and shadow-isolated diagnostic frames, same actual pose; no production show flag changes.
        Tree->UpdateBounds();const double Bottom=Tree->Bounds.Origin.Z-Tree->Bounds.BoxExtent.Z;
        UE_LOG(LogTemp,Display,TEXT("HORNBEAM_GEOMETRY specimen=%d path=%s height_cm=%f width_cm=%f root_min_cm=%f seated_bounds_cm=%f ortho_cm=%f center_y_cm=%f size=%d nanite=1 instances=1 wpo=%d wpo_disable_cm=%d cull_end=%d"),Index,HornbeamMeshPackages[Index],Height,Width,RootMin,Bottom,Cap->OrthoWidth,B.Origin.Y,HornbeamCaptureSize,int32(Tree->bEvaluateWorldPositionOffset),Tree->WorldPositionOffsetDisableDistance,Tree->InstanceEndCullDistance);
        if(FMath::Abs(Bottom)>1.){Finish();return 16;}
        // The actual authored vegetation material collection stores direction in
        // periodic scalar turns (confirmed by the existing original Alder owner
        // and native MPC declaration), not an RGB direction vector. Exercise
        // every actual scalar separately with readback; reject missing keys.
        const FName HornbeamNames[]={FName(TEXT("Wind Strength")),FName(TEXT("Wind Speed")),FName(TEXT("Wind Noise")),FName(TEXT("Wind Direction"))};
        float HornbeamDefaults[4]={};
        for(int32 Parameter=0;Parameter<4;++Parameter){bool bFound=false;HornbeamDefaults[Parameter]=MPC->GetScalarParameterDefaultValue(HornbeamNames[Parameter],bFound);
            UE_LOG(LogTemp,Display,TEXT("HORNBEAM_MPC_DECLARATION specimen=%d key=%d name=%s scalar_found=%d authored_default=%.7f"),Index,Parameter,*HornbeamNames[Parameter].ToString(),int32(bFound),HornbeamDefaults[Parameter]);
            if(!bFound||!FMath::IsFinite(HornbeamDefaults[Parameter])){Finish();return 17;}}
        if(HornbeamDefaults[0]<=0.f||HornbeamDefaults[1]<=0.f||HornbeamDefaults[2]<0.f){Finish();return 17;}
        // Match the existing source-owner authored-turn convention for +Y (bearing .25 turns).
        constexpr float HornbeamDirectionTurns=.35f;
        for(int32 State=0;State<2;++State){
            const float Requested[]={State?HornbeamDefaults[0]:0.f,State?HornbeamDefaults[1]:0.f,State?HornbeamDefaults[2]:0.f,HornbeamDirectionTurns};
            float Observed[4]={};
            for(int32 Parameter=0;Parameter<4;++Parameter){const bool bSet=Wind->SetScalarParameterValue(HornbeamNames[Parameter],Requested[Parameter]);
                const bool bRead=Wind->GetScalarParameterValue(HornbeamNames[Parameter],Observed[Parameter]);
                UE_LOG(LogTemp,Display,TEXT("HORNBEAM_MPC_SCALAR specimen=%d state=%d key=%d name=%s set=%d read=%d requested=%.7f observed=%.7f"),Index,State,Parameter,*HornbeamNames[Parameter].ToString(),int32(bSet),int32(bRead),Requested[Parameter],Observed[Parameter]);
                if(!bSet||!bRead||Observed[Parameter]!=Requested[Parameter]){Finish();return 17;}}
            UE_LOG(LogTemp,Display,TEXT("HORNBEAM_WIND specimen=%d state=%d strength=%.7f speed=%.7f noise=%.7f authored_direction_turns=%.7f"),Index,State,Observed[0],Observed[1],Observed[2],Observed[3]);
            for(int32 Frame=0;Frame<4;++Frame){for(int32 Step=0;Step<18;++Step)World->Tick(LEVELTICK_All,1.f/30.f);World->SendAllEndOfFrameUpdates();for(int32 Shadow=0;Shadow<2;++Shadow){Cap->ShowFlags.SetDynamicShadows(Shadow==0);Cap->ShowFlags.SetAntiAliasing(Shadow==0);const FString File=FPaths::Combine(Out,FString::Printf(TEXT("tree%d-state%d-frame%d-shadow%d.png"),Index,State,Frame,Shadow));if(!SaveHornbeamCapture(Cap,File)){Finish();return 18;}}}
        }
        Finish();
    }
    UE_LOG(LogTemp,Display,TEXT("HORNBEAM_NATIVE_CAPTURE COMPLETE specimens=3 frames=48 source_assets_unsaved=1 motion_review_required=1"));return 0;
}
