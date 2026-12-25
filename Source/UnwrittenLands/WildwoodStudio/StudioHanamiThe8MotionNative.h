#pragma once
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "StudioHanamiThe8FloorNative.h"
#include "../Horizon.h"
#include "../Atmosphere/LivingField.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialParameterCollection.h"
#include "Materials/MaterialParameterCollectionInstance.h"
#include "PrimitiveSceneProxy.h"
#include "RenderingThread.h"
namespace WildwoodStudio::HanamiThe8FloorNative
{
// Only B/C original graph has independently proven active PP2 level1.
// This is a fixed-heading optical calibration, NOT an SI-amplitude map.
struct FMotionControl
{
    TWeakObjectPtr<UMaterialInstanceDynamic> Material;
    FVector2D Basis=FVector2D(1.,0.);
    bool Bound=false,ProxyProven=false;
    void Reset(){Material.Reset();Bound=ProxyProven=false;Basis=FVector2D(1.,0.);}
    static FVector2D RequestedWind(const FString& Arm){return Arm==TEXT("East")?FVector2D(3.,0.):Arm==TEXT("West")?FVector2D(-3.,0.):FVector2D::ZeroVector;}
    bool Observe(AIsland& Owner,UStaticMeshComponent& C,const FPlacement& P,const FString& Arm,bool First)
    {
        if(P.Variant<1||P.Variant>2||!Owner.HasAuthority()||Owner.GetNetMode()!=NM_Standalone||!C.IsRegistered())return false;
        const auto* S=Source(P.Variant);auto* Mesh=C.GetStaticMesh().Get();auto* Original=Mesh?Mesh->GetMaterial(0):nullptr;
        if(!S||!Mesh||!Original||Mesh->GetPathName()!=S->Mesh||Original->GetPathName()!=S->Material||!Original->IsTwoSided()||
           C.GetCollisionEnabled()!=ECollisionEnabled::NoCollision||C.GetGenerateOverlapEvents()||C.CanEverAffectNavigation()||
           !C.GetComponentTransform().Equals(P.ActualPose,.001))return false;
        const auto* Clock=Owner.GetWorld()->GetGameState();const double Now=Clock?Clock->GetServerWorldTimeSeconds():Owner.GetWorld()->GetTimeSeconds();
        const FVector2D Global=Owner.WindAt(Now);const auto Expected=RequestedWind(Arm);const bool Calm=Arm==TEXT("Calm");
        if((Calm&&Global.Size()>.03)||(!Calm&&(Global.Size()<.1||FVector2D::Distance(Global.GetSafeNormal(),Expected.GetSafeNormal())>.001)))return false;
        auto* MPC=FindObject<UMaterialParameterCollection>(nullptr,TEXT("/Game/Foundry/RuntimeFoliage/LivingGround/MPC_LivingGroundWind.MPC_LivingGroundWind"));auto* Live=MPC?Owner.GetWorld()->GetParameterCollectionInstance(MPC):nullptr;FLinearColor Provider;
        if(!Live||!Live->GetVectorParameterValue(FName(TEXT("WindVelocity")),Provider)||FVector2D::Distance(FVector2D(Provider.R,Provider.G),Global)>.03)return false;
        const auto Here=Owner.SampleEnvironment(P.Floor+FVector(0,0,12.));const auto Air=Owner.SampleAtmosphere(P.Floor+FVector(0,0,12.),Here);
        if(!Here.bValid||!Air.Valid||!FMath::IsNearlyEqual(Air.Seconds,Now,.05))return false;
        const FVector2D Local(Air.Wind.x,Air.Wind.y);
        if(Local.ContainsNaN()||(Calm&&Local.Size()>.03)||(!Calm&&Local.Size()<.1))return false;
        const auto Direction=Calm?FVector2D(1.,0.):Local.GetSafeNormal();
        const auto Scalar=[](UMaterialInterface* M,const TCHAR* Name,float& Out){return M->GetScalarParameterValue(FHashedMaterialParameterInfo(Name),Out);};
        const auto Vector=[](UMaterialInterface* M,const TCHAR* Name,FLinearColor& Out){return M->GetVectorParameterValue(FHashedMaterialParameterInfo(Name),Out);};
        const TCHAR* Rot[]={TEXT("Max Rotation 1"),TEXT("Max Rotation 2"),TEXT("Max Rotation 3"),TEXT("Max Rotation 4")};
        const float Authored[]={.03f,0.f,10.f,.009174f};
        float P1=0,P2=0;if(!Scalar(Original,TEXT("Wind Speed"),P1)||!Scalar(Original,TEXT("Wind Horizontal Speed "),P2)||!FMath::IsNearlyEqual(P1,.25f,.00001f)||!FMath::IsNearlyEqual(P2,0.f,.00001f))return false;
        for(int32 I=0;I<4;++I){float V=0;if(!Scalar(Original,Rot[I],V)||!FMath::IsNearlyEqual(V,Authored[I],.00001f))return false;}
        const TCHAR* Axis[]={TEXT("Normalized Wind Direction X Axis"),TEXT("Normalized Wind Direction Y Axis")};
        FLinearColor OldX,OldY;if(!Vector(Original,Axis[0],OldX)||!Vector(Original,Axis[1],OldY)||!OldX.Equals(FLinearColor(1,0,0,1),.00001f)||!OldY.Equals(FLinearColor(0,1,0,1),.00001f))return false;
        if(First){
            if(Bound||!Read(C,P))return false;
            Basis=Direction;auto* MID=UMaterialInstanceDynamic::Create(Original,&C);if(!MID)return false;
            Material=MID;MID->SetVectorParameterValue(Axis[0],FLinearColor(float(Basis.X),float(Basis.Y),OldX.B,OldX.A));
            MID->SetVectorParameterValue(Axis[1],FLinearColor(float(-Basis.Y),float(Basis.X),OldY.B,OldY.A));
            MID->SetScalarParameterValue(Rot[0],Calm?0.f:Authored[0]);
            C.SetMaterial(0,MID);C.SetEvaluateWorldPositionOffset(true);C.SetCastShadow(false);Bound=true;
        }
        auto* MID=Material.Get();if(!Bound||!MID||MID->Parent!=Original||C.GetMaterial(0)!=MID||!C.bEvaluateWorldPositionOffset||
           FVector2D::Distance(Direction,Basis)>.025||MID->GetBlendMode()!=Original->GetBlendMode()||MID->IsTwoSided()!=Original->IsTwoSided()||MID->GetShadingModels()!=Original->GetShadingModels())return false;
        float Phase=0,Horizontal=0;if(!Scalar(MID,TEXT("Wind Speed"),Phase)||!Scalar(MID,TEXT("Wind Horizontal Speed "),Horizontal)||!FMath::IsNearlyEqual(Phase,P1,.00001f)||!FMath::IsNearlyEqual(Horizontal,P2,.00001f))return false;
        FLinearColor X,Y;if(!Vector(MID,Axis[0],X)||!Vector(MID,Axis[1],Y)||!X.Equals(FLinearColor(float(Basis.X),float(Basis.Y),OldX.B,OldX.A),.00001f)||!Y.Equals(FLinearColor(float(-Basis.Y),float(Basis.X),OldY.B,OldY.A),.00001f))return false;
        for(int32 I=0;I<4;++I){float V=0;if(!Scalar(MID,Rot[I],V)||!FMath::IsNearlyEqual(V,I==0&&Calm?0.f:Authored[I],.00001f))return false;}
        if(!First&&!ProxyProven){
            C.UpdateBounds();Owner.GetWorld()->SendAllEndOfFrameUpdates();FlushRenderingCommands();const auto* Proxy=C.GetSceneProxy();if(!Proxy)return false;bool NativeWPO=false;
            ENQUEUE_RENDER_COMMAND(HanamiThe8GrassActualProxy)([Proxy,&NativeWPO](FRHICommandListImmediate&){NativeWPO=Proxy->EvaluateWorldPositionOffset()&&Proxy->AnyMaterialHasWorldPositionOffset();});FlushRenderingCommands();
            if(!NativeWPO)return false;ProxyProven=true;
        }
        UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_THE8_MOTION_CONTROL variant=%d arm=%s clock=%.6f owner_mps=%.6f,%.6f local_mps=%.6f,%.6f mpc_mps=%.6f,%.6f fixed_basis=%.6f,%.6f phase=%.6f,%.6f rotation1=%.6f actual_owner=1 proxy_wpo=%d source_static_pose=1 amplitude_si_calibrated=0"),
            P.Variant,*Arm,Now,Global.X,Global.Y,Local.X,Local.Y,double(Provider.R),double(Provider.G),Basis.X,Basis.Y,double(Phase),double(Horizontal),Calm?0.:double(Authored[0]),int32(ProxyProven));
        return true;
    }
};
}
#endif
