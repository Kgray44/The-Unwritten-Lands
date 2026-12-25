#include "StudioShrubOpticalNative.h"
#include "StudioRoute.h"
#include "StudioShrubPopulationNative.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/OverlapResult.h"
#include "CollisionQueryParams.h"
#include "Materials/MaterialInterface.h"
#include "Misc/FileHelper.h"
#include "Misc/SecureHash.h"
#include "GameFramework/Actor.h"
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT && __has_include("StudioShrubOpticalPrivate.h")
#include "StudioShrubOpticalPrivate.h"
#define STUDIO_SHRUB_PIN 1
#else
#define STUDIO_SHRUB_PIN 0
#endif
namespace WildwoodStudio::ShrubOptical
{
namespace {
const FSource Sources[]={
{TEXT("/Game/Foundry/StudioBankBotanyCC0/shrub_03/StaticMeshes/SM_shrub_03_a.SM_shrub_03_a"),FVector(-0.1682319045,-0.0042928034,-0.1825715005),40.27838143706322,{FVector(-0.1682319045,-0.0042928034,-0.1825715005),FVector(-0.0794011205,-0.1253242940,-0.1748429537),FVector(-0.0793788731,0.1165474877,-0.1748429537),FVector(0.0900060460,-0.1254779249,-0.1601066738),FVector(0.0900287405,0.1163950339,-0.1601066738),FVector(0.1683739871,-0.0046032229,-0.1532913297)},FVector(-0.0212840430,-0.1718414249,1.1118659750),{FVector(-6.8090789020,0.7598273922,26.4807343483),FVector(12.6814082265,1.4604955912,33.6406975985)}},
{TEXT("/Game/Foundry/StudioBankBotanyCC0/shrub_03/StaticMeshes/SM_shrub_03_b.SM_shrub_03_b"),FVector(-0.1897150725,-0.0676778033,-0.0846053064),35.25038442015648,{FVector(-0.1897150725,-0.0676778033,-0.0846053064),FVector(-0.0950340852,0.0685758144,-0.0775710419),FVector(-0.0912324041,-0.2075072378,-0.0772041678),FVector(0.0894692913,0.0646666586,-0.0631665662),FVector(0.0927074254,-0.2114775330,-0.0627136976),FVector(0.1766484976,-0.0751211867,-0.0558916368)},FVector(0.1199913211,-0.3548612120,2.6754138991),{FVector(-8.9874722064,2.0201001316,24.5548307896),FVector(7.2021208704,-2.3356147110,28.7790328264)}},
{TEXT("/Game/Foundry/StudioBankBotanyCC0/shrub_03/StaticMeshes/SM_shrub_03_c.SM_shrub_03_c"),FVector(-0.1878463477,-0.0534724668,-0.0830987617),30.43947922438383,{FVector(-0.1878463477,-0.0534724668,-0.0830987617),FVector(-0.0932159275,0.0824765861,-0.0773473009),FVector(-0.0896530896,-0.1923771799,-0.0769761503),FVector(0.0909346193,0.0790481195,-0.0654935315),FVector(0.0939710736,-0.1962566674,-0.0650748760),FVector(0.1776416451,-0.0602797903,-0.0594602562)},FVector(0.0126783227,-0.1130961929,2.1975876763),{FVector(-3.3970560879,-5.2744340152,21.8209013343),FVector(2.9864387587,5.2262168378,23.7630248070)}},
{TEXT("/Game/Foundry/StudioBankBotanyCC0/shrub_03/StaticMeshes/SM_shrub_03_d.SM_shrub_03_d"),FVector(-0.2138430923,-0.0762851015,-0.0953651667),25.555122017860413,{FVector(-0.2138430923,-0.0762851015,-0.0953651667),FVector(-0.1071205810,0.0772972852,-0.0874364749),FVector(-0.1028354317,-0.2338980734,-0.0870232880),FVector(0.1008480117,0.0728909895,-0.0712003410),FVector(0.1044979468,-0.2383733392,-0.0706897303),FVector(0.1991147399,-0.0846751705,-0.0629995465)},FVector(0.1352518564,-0.3999925684,3.0156740919),{FVector(0.9238788858,0.4462530836,25.4597574472),FVector(5.2745737135,-3.2418508083,16.6503593326)}}
};
constexpr TCHAR MaterialPath[]=TEXT("/Game/Foundry/StudioBankBotanyCC0/shrub_03/Materials/M_shrub_03_RootWind.M_shrub_03_RootWind");
#if STUDIO_SHRUB_PIN
constexpr const TCHAR* PackageFiles[]={
TEXT("Content/Foundry/RuntimeFoliage/LivingGround/MPC_LivingGroundWind.uasset"),
TEXT("Content/Foundry/StudioBankBotanyCC0/shrub_03/Materials/M_shrub_03.uasset"),
TEXT("Content/Foundry/StudioBankBotanyCC0/shrub_03/Materials/M_shrub_03_RootWind.uasset"),
TEXT("Content/Foundry/StudioBankBotanyCC0/shrub_03/StaticMeshes/SM_shrub_03_a.uasset"),
TEXT("Content/Foundry/StudioBankBotanyCC0/shrub_03/StaticMeshes/SM_shrub_03_b.uasset"),
TEXT("Content/Foundry/StudioBankBotanyCC0/shrub_03/StaticMeshes/SM_shrub_03_c.uasset"),
TEXT("Content/Foundry/StudioBankBotanyCC0/shrub_03/StaticMeshes/SM_shrub_03_d.uasset"),
TEXT("Content/Foundry/StudioBankBotanyCC0/shrub_03/Textures/T_ARM.uasset"),
TEXT("Content/Foundry/StudioBankBotanyCC0/shrub_03/Textures/T_Alpha.uasset"),
TEXT("Content/Foundry/StudioBankBotanyCC0/shrub_03/Textures/T_Diffuse.uasset"),
TEXT("Content/Foundry/StudioBankBotanyCC0/shrub_03/Textures/T_NormalGL.uasset")
};
bool Match(const FString& Path,const TCHAR* Expected)
{
    TArray<uint8> Bytes;if(!Expected||FCString::Strlen(Expected)!=40||!FFileHelper::LoadFileToArray(Bytes,*Path)||Bytes.IsEmpty())return false;
    uint8 Digest[20];FSHA1::HashBuffer(Bytes.GetData(),Bytes.Num(),Digest);return BytesToHex(Digest,20).Equals(Expected,ESearchCase::IgnoreCase);
}
#endif
}
const FSource* Source(int32 Variant){return Variant>=0&&Variant<UE_ARRAY_COUNT(Sources)?&Sources[Variant]:nullptr;}
bool Scope(AActor& Owner,FString& Dir)
{
#if STUDIO_SHRUB_PIN
    const TCHAR* Args=FCommandLine::Get();if(!Owner.HasAuthority()||!Visiting(Owner.GetWorld())||LocalPreviewRequested()||!FApp::IsUnattended())return false;
    for(const TCHAR* F:{TEXT("StudioShrub03OpticalWitness"),TEXT("WildwoodStudioCoverage"),TEXT("StudioCC0Production"),TEXT("StudioSeatWitness"),TEXT("WildwoodStudioGroundTrial"),TEXT("StudioLightingReadback"),TEXT("StudioReferenceVolume"),TEXT("SaveToUserDir"),TEXT("WaymarkTest"),TEXT("RenderOffscreen"),TEXT("WayfinderReview")})if(!FParse::Param(Args,F))return false;
    for(const TCHAR* F:{TEXT("StudioBermudaNearTrial"),TEXT("StudioBermudaMicroPacking"),TEXT("StudioBermudaOrganicBeds"),TEXT("StudioBermudaFeatheredBeds"),TEXT("StudioOpenBladeGap"),TEXT("StudioBermudaMeasuredPacking"),TEXT("StudioBermudaOpticalWitness"),TEXT("StudioGroundArtTrial"),TEXT("StudioShrubPopulationTrial"),TEXT("StudioGroundArtVariations"),TEXT("StudioGroundAccentPositions"),TEXT("StudioGroundAccentMacro"),TEXT("StudioGroundAccentMotion"),TEXT("StudioMaterialMatched"),TEXT("StudioTemporal1600"),TEXT("StudioHydraulicWitness"),TEXT("StudioWaterGustSeries"),TEXT("StudioControlledGustFront"),TEXT("StudioControlledGustStrong"),TEXT("StudioControlledGustDetail"),TEXT("StudioGustSurfaceBuffer"),TEXT("StudioFernMotionBuffer"),TEXT("StudioTransportSequence"),TEXT("StudioTileableRockTrial"),TEXT("StudioShelfTileableRockPair"),TEXT("StudioTileableRockWitness"),TEXT("StudioRockShelfReliefTrial"),TEXT("StudioRockShelfSiteWitness"),TEXT("StudioSlopePockets"),TEXT("StudioMossColonies"),TEXT("StudioGrassSwardLush"),TEXT("StudioGrassSwardPilot"),TEXT("StudioCanopyTransect"),TEXT("StudioGroundEcologyV2"),TEXT("StudioGroundEcologyV3"),TEXT("StudioGroundWeightsA"),TEXT("StudioGroundWeightsB"),TEXT("StudioGroundWetFilmTrial"),TEXT("StudioGroundWetFilmWitness"),TEXT("StudioGroundMaterialPhysicsWitness"),TEXT("StudioFernTransmissionTrial"),TEXT("StudioFernTransmissionMotion"),TEXT("StudioDirectKeyWitness"),TEXT("StudioHighlightContrastWitness"),TEXT("StudioGroundTransmissionWitness"),TEXT("StudioLeafTintWitness"),TEXT("StudioSurfaceReadback"),TEXT("StudioBiomePopulationTrial"),TEXT("StudioWaterWeatherWitness"),TEXT("WildwoodStudioWaterOpticsTrial"),TEXT("WildwoodStudioWaterOpticsV2Trial"),TEXT("WildwoodStudioWaterOpticsV3Trial"),TEXT("WildwoodStudioWaterLocalAirTrial"),TEXT("WildwoodStudioWaterLocalAirSpectrumTrial"),TEXT("WildwoodStudioWaterPixelFootprintTrial")})if(FParse::Param(Args,F))return false;
    FString Transport,EV,DiagnosticBuffer,ShrubBuffer,StemBearing,PrecisionFov;double Fixed=0.;
    if(FParse::Param(Args,TEXT("StudioBermudaAlphaArm"))||FParse::Value(Args,TEXT("StudioBermudaAlphaArm="),DiagnosticBuffer)||FParse::Param(Args,TEXT("StudioBermudaAlphaBuffer"))||FParse::Value(Args,TEXT("StudioBermudaAlphaBuffer="),DiagnosticBuffer))return false;
    const bool HasShrubBuffer=FParse::Value(Args,TEXT("StudioShrubMotionBuffer="),ShrubBuffer),HasStemBearing=FParse::Value(Args,TEXT("StudioShrubStemBearing="),StemBearing);
    if((FParse::Param(Args,TEXT("StudioShrubMotionBuffer"))&&!HasShrubBuffer)||(HasShrubBuffer&&ShrubBuffer!=TEXT("BaseColor"))||(FParse::Param(Args,TEXT("StudioShrubStemBearing"))&&!HasStemBearing)||(HasStemBearing&&StemBearing!=TEXT("opposite")))return false;
    const bool HasPrecisionFov=FParse::Value(Args,TEXT("StudioShrubPrecisionFov="),PrecisionFov);
    if((FParse::Param(Args,TEXT("StudioShrubPrecisionFov"))&&!HasPrecisionFov)||(HasPrecisionFov&&(PrecisionFov!=TEXT("45")&&PrecisionFov!=TEXT("50"))))return false;
    if(HasPrecisionFov){int32 Variant=INDEX_NONE;if(!HasShrubBuffer||!HasStemBearing||!FParse::Value(Args,TEXT("StudioShrubVariant="),Variant)||Variant<1||Variant>3)return false;}
    if(FParse::Value(Args,TEXT("StudioGustSurfaceBuffer="),DiagnosticBuffer)||FParse::Value(Args,TEXT("StudioFernMotionBuffer="),DiagnosticBuffer))return false;
    if(!FParse::Value(Args,TEXT("StudioLightTransport="),Transport)||Transport!=TEXT("baseline")||!FParse::Value(Args,TEXT("StudioFixedEV="),EV)||!LexTryParseString(Fixed,*EV)||!FMath::IsNearlyEqual(Fixed,-4.614979,.0001))return false;
    if(!FParse::Value(Args,TEXT("UserDir="),Dir))return false;FPaths::NormalizeDirectoryName(Dir);
    return FPaths::IsSamePath(FPaths::GetPath(Dir),TEXT("D:/UnwrittenLands/Tests"))&&FPaths::GetCleanFilename(Dir).StartsWith(TEXT("WayfinderTest-Studio-Coverage-Shrub03Optical-"));
#else
    (void)Owner;(void)Dir;return false;
#endif
}
bool VerifyPrivateAssets(AActor& Owner)
{
#if STUDIO_SHRUB_PIN
    FString Dir;if((!Scope(Owner,Dir)&&!ShrubPopulation::Scope(Owner,Dir))||UE_ARRAY_COUNT(PackageFiles)!=UE_ARRAY_COUNT(ShrubOpticalPrivate::SHA1)||!Match(Dir/TEXT("StudioShrubOpticalReceipt.json"),ShrubOpticalPrivate::ReceiptSHA1))return false;
    for(int32 I=0;I<UE_ARRAY_COUNT(PackageFiles);++I)if(!Match(FPaths::ProjectDir()/PackageFiles[I],ShrubOpticalPrivate::SHA1[I]))return false;
    return true;
#else
    (void)Owner;return false;
#endif
}
bool ReadSpecimen(const UStaticMeshComponent& C,int32 Variant,const FVector& ExpectedRoot)
{
    const auto* S=Source(Variant);const UStaticMesh* M=C.GetStaticMesh().Get();const auto* Mat=C.GetMaterial(0);
    if(!S||!M||!Mat||M->GetPathName()!=S->Path||Mat->GetPathName()!=MaterialPath||!C.IsRegistered()||C.GetCollisionEnabled()!=ECollisionEnabled::NoCollision||C.GetGenerateOverlapEvents()||C.IsSimulatingPhysics()||C.CanEverAffectNavigation()||!C.bEvaluateWorldPositionOffset||!C.GetComponentScale().Equals(FVector::OneVector,.00001)||!C.GetComponentRotation().Equals(FRotator::ZeroRotator,.00001)||FVector::Dist(C.GetComponentTransform().TransformPosition(S->ActualRoot),ExpectedRoot)>.01)return false;
    const auto& CPD=C.GetCustomPrimitiveData().Data;const float Wanted[]={float(S->ActualRoot.Z),float(S->HeightCm),float(S->ActualRoot.X),float(S->ActualRoot.Y)};
    if(CPD.Num()<24)return false;for(int32 J=0;J<4;++J)if(FMath::Abs(CPD[20+J]-Wanted[J])>.0001f)return false;
    for(int32 J=0;J<ECC_MAX;++J)if(C.GetCollisionResponseToChannel(ECollisionChannel(J))!=ECR_Ignore)return false;
    const auto* World=C.GetWorld();if(!World)return false;TArray<FOverlapResult> Overlaps;
    FCollisionObjectQueryParams Objects(FCollisionObjectQueryParams::AllObjects);
    World->OverlapMultiByObjectType(Overlaps,ExpectedRoot+FVector(0,0,S->HeightCm*.5),FQuat::Identity,Objects,FCollisionShape::MakeSphere(30.));
    for(const auto& O:Overlaps)if(O.GetComponent()==&C)return false;
    return true;
}
UStaticMeshComponent* MakeSpecimen(AActor& Owner,int32 Variant,const FVector& Root)
{
    FString Dir;const auto* S=Source(Variant);if(!S||!Scope(Owner,Dir)||Root.ContainsNaN())return nullptr;
    auto* M=LoadObject<UStaticMesh>(nullptr,S->Path);auto* Mat=LoadObject<UMaterialInterface>(nullptr,MaterialPath);
    if(!M||!Mat||M->GetPathName()!=S->Path||Mat->GetPathName()!=MaterialPath||Mat->GetBlendMode()!=BLEND_Masked||!Mat->IsTwoSided()||M->GetStaticMaterials().Num()!=1)return nullptr;
    const FBox Box=M->GetBoundingBox();if(!Box.IsValid||FMath::Abs(Box.Min.Z-S->ActualRoot.Z)>.01||FMath::Abs(Box.GetSize().Z-S->HeightCm)>.01)return nullptr;
    TArray<FOverlapResult> Before,After;const FVector TestCenter=Root+FVector(0,0,S->HeightCm*.5);
    FCollisionObjectQueryParams Objects(FCollisionObjectQueryParams::AllObjects);
    Owner.GetWorld()->OverlapMultiByObjectType(Before,TestCenter,FQuat::Identity,Objects,FCollisionShape::MakeSphere(30.));
    auto* C=NewObject<UStaticMeshComponent>(&Owner,NAME_None,RF_Transient);if(!C)return nullptr;
    C->SetMobility(EComponentMobility::Movable);C->SetStaticMesh(M);C->SetMaterial(0,Mat);C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->SetCollisionResponseToAllChannels(ECR_Ignore);C->SetGenerateOverlapEvents(false);C->SetCanEverAffectNavigation(false);C->SetSimulatePhysics(false);C->SetEvaluateWorldPositionOffset(true);
    const float Values[]={float(S->ActualRoot.Z),float(S->HeightCm),float(S->ActualRoot.X),float(S->ActualRoot.Y)};for(int32 I=0;I<4;++I)C->SetCustomPrimitiveDataFloat(20+I,Values[I]);
    Owner.AddInstanceComponent(C);C->SetWorldLocationAndRotation(Root-S->ActualRoot,FRotator::ZeroRotator);C->RegisterComponent();
    Owner.GetWorld()->OverlapMultiByObjectType(After,TestCenter,FQuat::Identity,Objects,FCollisionShape::MakeSphere(30.));
    if(Before.Num()!=After.Num()||After.ContainsByPredicate([&](const FOverlapResult& A){return A.GetComponent()==C||!Before.ContainsByPredicate([&](const FOverlapResult& B){return A.GetComponent()==B.GetComponent();});})||!ReadSpecimen(*C,Variant,Root)){C->DestroyComponent();return nullptr;}
    UE_LOG(LogTemp,Display,TEXT("STUDIO_SHRUB_OPTICAL_COLLISION variant=%d before=%d after=%d specimen_hits=0 query_equal=1 no_physics=1 no_navigation=1"),Variant,Before.Num(),After.Num());
    return C;
}
void ReleaseShrub(TWeakObjectPtr<UStaticMeshComponent>& C){if(auto* Item=C.Get())Item->DestroyComponent();C.Reset();}
}
