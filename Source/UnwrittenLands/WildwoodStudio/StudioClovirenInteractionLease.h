#pragma once
// Private native trial only. The vendor collection is shared per world;
// no new clock/weather owner, no per-camera center, no global CVar or asset edits.
#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Components/CapsuleComponent.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialParameterCollection.h"
#include "Materials/MaterialParameterCollectionInstance.h"

namespace WildwoodStudio
{
struct FStudioClovirenInteractionLease
{
    bool Active()const{return bActive;}
    bool Begin(AActor& Owner,UMaterialInterface& Original)
    {
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        if(bActive||!IsInGameThread()||!Owner.HasAuthority())return false;
        UWorld* W=Owner.GetWorld();if(!W||!W->IsGameWorld()||W->GetNetMode()!=NM_Standalone||!W->GetGameInstance()||W->GetGameInstance()->GetLocalPlayers().Num()!=1)return false;
        bool CharacterBranch=false,DistanceField=true;FGuid InteractionGuid,DFGuid;float Radius=0.f;
        if(!Original.GetStaticSwitchParameterValue(FHashedMaterialParameterInfo(TEXT("5 - Interaction")),CharacterBranch,InteractionGuid)||!Original.GetStaticSwitchParameterValue(FHashedMaterialParameterInfo(TEXT("1 - Enable DF Interaction (Heavy - Landscape DF must be disabled )")),DistanceField,DFGuid)||!CharacterBranch||DistanceField||!Original.GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("2 - Radius")),Radius)||!FMath::IsNearlyEqual(Radius,100.f,.001f))return false;
        static constexpr const TCHAR* Path=TEXT("/Game/NaniteFoliageGrass/Materials/MaterialParameterCollection/MPC_NaniteFoliageController.MPC_NaniteFoliageController");
        auto* Collection=LoadObject<UMaterialParameterCollection>(nullptr,Path);if(!Collection||Collection->GetPathName()!=Path)return false;
        auto* Actual=W->GetParameterCollectionInstance(Collection);if(!Actual||!ReadIdle(*Actual)||!Actual->GetVectorParameterValue(TEXT("PlayerPosition"),Prior)||!FMath::IsFinite(Prior.R)||!FMath::IsFinite(Prior.G)||!FMath::IsFinite(Prior.B)||!FMath::IsFinite(Prior.A))return false;
        World=W;Instance=Actual;Last=Prior;bActive=true;
        // Apply the actual current physical player endpoint before any tile is registered.
        if(!Advance()){End();return false;}
        UE_LOG(LogTemp,Display,TEXT("STUDIO_CLOVIREN_INTERACTION_LEASE admitted=1 world_collection=1 original_character_branch=1 original_df_branch=0 radius_cm=%.6f scalar_edit=0 optical_world_contact=0"),Radius);
        return true;
#else
        (void)Owner;(void)Original;return false;
#endif
    }
    bool Advance()
    {
        auto* W=World.Get();auto* M=Instance.Get();if(!bActive||!W||!M||!IsInGameThread()||!ReadIdle(*M))return false;
        FLinearColor Current;if(!M->GetVectorParameterValue(TEXT("PlayerPosition"),Current)||!Current.Equals(Last,.0001f))return false; // competing owner: fail closed, no overwrite
        if(!W->GetGameInstance()||W->GetGameInstance()->GetLocalPlayers().Num()!=1)return false;
        FLinearColor Target=NoCharacter();bool Grounded=false;
        if(auto* PC=W->GetFirstPlayerController()){
            if(!PC->IsLocalController())return false;
            if(auto* P=Cast<ACharacter>(PC->GetPawn())){
                const auto* Movement=P->GetCharacterMovement();const auto* Capsule=P->GetCapsuleComponent();
                if(Movement&&Capsule&&Movement->IsMovingOnGround()){
                    const FVector Foot=Capsule->GetComponentLocation()-FVector(0.,0.,Capsule->GetScaledCapsuleHalfHeight());
                    if(Foot.ContainsNaN()||FMath::Abs(Foot.X)>1.e6||FMath::Abs(Foot.Y)>1.e6||FMath::Abs(Foot.Z)>1.e6)return false;
                    Target=FLinearColor(float(Foot.X),float(Foot.Y),float(Foot.Z),0.f);Grounded=true;
                }
            }
        }
        if(!Current.Equals(Target,.0001f)&&!M->SetVectorParameterValue(TEXT("PlayerPosition"),Target))return false;
        if(!M->GetVectorParameterValue(TEXT("PlayerPosition"),Current)||!Current.Equals(Target,.0001f)||!ReadIdle(*M))return false;
        Last=Current;
        if(!bReported||bLastGrounded!=Grounded){UE_LOG(LogTemp,Display,TEXT("STUDIO_CLOVIREN_INTERACTION_POSITION grounded=%d actual_local_player=%d actual_mpc_readback=1 position_cm=%.6f,%.6f,%.6f status_unchanged=1 moving_unchanged=1 no_character_sentinel=%d optical_contact=0"),int32(Grounded),int32(Grounded),Last.R,Last.G,Last.B,int32(!Grounded));bReported=true;bLastGrounded=Grounded;}
        return true;
    }
    bool Read(FLinearColor& Position,bool& Grounded)const
    {
        auto* M=Instance.Get();if(!bActive||!M||!IsInGameThread()||!ReadIdle(*M)||!M->GetVectorParameterValue(TEXT("PlayerPosition"),Position)||!Position.Equals(Last,.0001f))return false;
        Grounded=bLastGrounded;return bReported;
    }
    void End()
    {
        if(!bActive)return;bool Restored=false;
        if(auto* M=Instance.Get();M&&IsInGameThread()){
            FLinearColor Current;
            // Don't overwrite a competing owner's later value or a scalar change.
            if(ReadIdle(*M)&&M->GetVectorParameterValue(TEXT("PlayerPosition"),Current)&&Current.Equals(Last,.0001f)){
                Restored=Current.Equals(Prior,.0001f)||M->SetVectorParameterValue(TEXT("PlayerPosition"),Prior);
                if(Restored)Restored=M->GetVectorParameterValue(TEXT("PlayerPosition"),Current)&&Current.Equals(Prior,.0001f);
            }
        }
        UE_LOG(LogTemp,Display,TEXT("STUDIO_CLOVIREN_INTERACTION_RELEASE restored=%d ownership_conflict=%d"),int32(Restored),int32(!Restored));
        bActive=false;bReported=false;World.Reset();Instance.Reset();
    }
private:
    static FLinearColor NoCharacter(){return FLinearColor(10000000.f,10000000.f,10000000.f,0.f);} // 100km, outside the admitted terrain and player bound
    static bool ReadIdle(const UMaterialParameterCollectionInstance& M){float Status=-1.f,Moving=-1.f;return M.GetScalarParameterValue(TEXT("Interaction Status"),Status)&&M.GetScalarParameterValue(TEXT("IsMoving"),Moving)&&FMath::IsNearlyZero(Status)&&FMath::IsNearlyZero(Moving);}
    TWeakObjectPtr<UWorld> World;TWeakObjectPtr<UMaterialParameterCollectionInstance> Instance;
    FLinearColor Prior,Last;bool bActive=false,bReported=false,bLastGrounded=false;
};
}
