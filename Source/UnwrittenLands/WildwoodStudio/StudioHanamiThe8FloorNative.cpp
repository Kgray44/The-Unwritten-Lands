#include "StudioHanamiThe8FloorNative.h"
#include "StudioRoute.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "GameFramework/Actor.h"
#include "Misc/FileHelper.h"
#include "Misc/SecureHash.h"
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT && __has_include("StudioHanamiThe8FloorPrivate.h")
#include "StudioHanamiThe8FloorPrivate.h"
#define STUDIO_THE8_GROUND_PIN 1
#else
#define STUDIO_THE8_GROUND_PIN 0
#endif
namespace WildwoodStudio::HanamiThe8FloorNative
{
namespace {
#if STUDIO_THE8_GROUND_PIN
bool Match(const FString& Path,const TCHAR* Expected)
{
    TArray<uint8> Bytes;if(!Expected||FCString::Strlen(Expected)!=40||!FFileHelper::LoadFileToArray(Bytes,*Path)||Bytes.IsEmpty())return false;
    uint8 Digest[20];FSHA1::HashBuffer(Bytes.GetData(),Bytes.Num(),Digest);return BytesToHex(Digest,20).Equals(Expected,ESearchCase::IgnoreCase);
}
#endif
}
bool Requested(){return FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiThe8FloorWitness"));}
bool Scope(AActor& Owner,FString& Dir)
{
#if STUDIO_THE8_GROUND_PIN
    const TCHAR* Args=FCommandLine::Get();
    if(!Requested()||!Owner.HasAuthority()||!Visiting(Owner.GetWorld())||!HanamiYoshinoCommandScope()||!HanamiMappedV7Requested()||LocalPreviewRequested()||!FApp::IsUnattended())return false;
    FString Value,Transport,EV;float Fixed=0.f;if(FParse::Value(Args,TEXT("StudioHanamiThe8FloorWitness="),Value)||!FParse::Param(Args,TEXT("StudioLightingReadback"))||!FParse::Value(Args,TEXT("StudioLightTransport="),Transport)||Transport!=TEXT("baseline")||!FParse::Value(Args,TEXT("StudioFixedEV="),EV)||!LexTryParseString(Fixed,*EV)||!FMath::IsNearlyEqual(Fixed,-4.614979f,.0001f)||!FParse::Value(Args,TEXT("UserDir="),Dir))return false;
    for(const auto* F:{TEXT("StudioHanamiPetalGroundTrial"),TEXT("StudioHanamiSpringFloorTrial"),TEXT("StudioHanamiBlossomfall"),TEXT("StudioGroundAccentMacro"),TEXT("StudioGroundAccentMotion"),TEXT("StudioShrub03OpticalWitness"),TEXT("StudioGroundArtTrial"),TEXT("StudioBermudaNearTrial"),TEXT("StudioMaterialMatched"),TEXT("StudioSurfaceReadback"),TEXT("StudioHanamiPrimaryDepth"),TEXT("StudioHanamiGeographySurvey")})if(FParse::Param(Args,F))return false;
    FPaths::NormalizeDirectoryName(Dir);
    const bool Motion=FParse::Param(Args,TEXT("StudioHanamiThe8MotionWitness"));FString MotionArm;
    if(Motion!=FParse::Value(Args,TEXT("StudioHanamiThe8MotionArm="),MotionArm)||(!Motion&&FParse::Param(Args,TEXT("StudioHanamiThe8MotionArm")))||(Motion&&(!FPaths::GetCleanFilename(Dir).Contains(TEXT("-Motion-"))||(MotionArm!=TEXT("Calm")&&MotionArm!=TEXT("East")&&MotionArm!=TEXT("West")))))return false;
    return FPaths::IsSamePath(FPaths::GetPath(Dir),TEXT("D:/UnwrittenLands/Tests"))&&FPaths::GetCleanFilename(Dir).StartsWith(TEXT("WayfinderTest-Studio-Coverage-Biome-HanamiNative-The8Floor-"));
#else
    (void)Owner;(void)Dir;return false;
#endif
}
bool VerifyPrivateAssets(AActor& Owner)
{
#if STUDIO_THE8_GROUND_PIN
    FString Dir;if(!Scope(Owner,Dir)||UE_ARRAY_COUNT(HanamiThe8FloorPrivate::Paths)!=42||UE_ARRAY_COUNT(HanamiThe8FloorPrivate::Paths)!=UE_ARRAY_COUNT(HanamiThe8FloorPrivate::SHA1)||
       !Match(Dir/TEXT("StudioHanamiThe8FloorReceipt.json"),HanamiThe8FloorPrivate::ReceiptSHA1))return false;
    for(int32 I=0;I<UE_ARRAY_COUNT(HanamiThe8FloorPrivate::Paths);++I)if(!Match(FPaths::ProjectDir()/HanamiThe8FloorPrivate::Paths[I],HanamiThe8FloorPrivate::SHA1[I]))return false;
    return true;
#else
    (void)Owner;return false;
#endif
}
bool Read(const UStaticMeshComponent& C,const FPlacement& P)
{
    const auto* S=Source(P.Variant);const auto* M=C.GetStaticMesh().Get();const auto* Mat=C.GetMaterial(0);
    if(!S||!M||!Mat||M->GetPathName()!=S->Mesh||Mat->GetPathName()!=S->Material||!Mat->IsTwoSided()||
       !C.IsRegistered()||C.GetCollisionEnabled()!=ECollisionEnabled::NoCollision||C.GetGenerateOverlapEvents()||C.IsSimulatingPhysics()||
       C.CanEverAffectNavigation()||C.bEvaluateWorldPositionOffset||!C.GetComponentTransform().Equals(P.ActualPose,.001)||
       !C.GetComponentScale().Equals(FVector(S->Scale),.00001)||P.ActualSupports!=S->SupportCount||P.MaxGapCm>S->GapCm||P.MaxBurialCm>S->BuryCm)return false;
    for(int32 Channel=0;Channel<ECC_MAX;++Channel)if(C.GetCollisionResponseToChannel(ECollisionChannel(Channel))!=ECR_Ignore)return false;
    return true;
}
UStaticMeshComponent* Make(AActor& Owner,const FPlacement& P)
{
    FString Dir;const auto* S=Source(P.Variant);if(!S||!Scope(Owner,Dir)||P.ActualSupports!=S->SupportCount)return nullptr;
    auto* M=LoadObject<UStaticMesh>(nullptr,S->Mesh);
    auto* Mat=M?M->GetMaterial(0):nullptr;
    if(!M||!Mat||M->IsCompiling()||M->GetStaticMaterials().Num()!=1||Mat->GetPathName()!=S->Material||!Mat->IsTwoSided()||
       !M->GetBoundingBox().Min.Equals(S->Min,.25)||!M->GetBoundingBox().Max.Equals(S->Max,.25))return nullptr;
    auto* C=NewObject<UStaticMeshComponent>(&Owner,NAME_None,RF_Transient);if(!C)return nullptr;
    C->SetMobility(EComponentMobility::Movable);C->SetStaticMesh(M);C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->SetCollisionResponseToAllChannels(ECR_Ignore);C->SetGenerateOverlapEvents(false);
    C->SetCanEverAffectNavigation(false);C->SetSimulatePhysics(false);C->SetEvaluateWorldPositionOffset(false);C->SetEvaluateWorldPositionOffsetInRayTracing(false);
    Owner.AddInstanceComponent(C);C->SetWorldTransform(P.ActualPose);C->RegisterComponent();
    if(!Read(*C,P)){C->DestroyComponent();return nullptr;}
    UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_THE8_FLOOR_INSTANCE variant=%d source=%s id=%u scale=%.6f supports=%d slope=%.6f max_gap_cm=%.6f max_bury_cm=%.6f actual_pose=1 no_query=1 no_nav=1 wpo=0 fixture_only=1 cohort_stock=0"),P.Variant,S->Mesh,C->GetUniqueID(),S->Scale,P.ActualSupports,P.Slope,P.MaxGapCm,P.MaxBurialCm);
    return C;
}
void Release(TWeakObjectPtr<UStaticMeshComponent>& Component){if(auto* Item=Component.Get())Item->DestroyComponent();Component.Reset();}
}
