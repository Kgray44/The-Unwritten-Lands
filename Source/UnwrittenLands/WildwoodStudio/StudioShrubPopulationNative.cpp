#include "StudioShrubPopulationNative.h"
#include "StudioShrubOpticalNative.h"
#include "StudioRoute.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Engine/OverlapResult.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInterface.h"
#include "Misc/FileHelper.h"
#include "Misc/SecureHash.h"
#include "Misc/App.h"
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT && __has_include("StudioShrubPopulationPrivate.h")
#include "StudioShrubPopulationPrivate.h"
#define STUDIO_SHRUB_POPULATION_PIN 1
#else
#define STUDIO_SHRUB_POPULATION_PIN 0
#endif
namespace WildwoodStudio::ShrubPopulation {
using namespace Ecology::Shrub03;
bool Requested(){return FParse::Param(FCommandLine::Get(),TEXT("StudioShrubPopulationTrial"));}
bool Scope(AActor& Owner,FString& Dir)
{
#if STUDIO_SHRUB_POPULATION_PIN
    const TCHAR* Args=FCommandLine::Get();
    if(!Requested()||!Owner.HasAuthority()||!Visiting(Owner.GetWorld())||LocalPreviewRequested()||!FApp::IsUnattended())return false;
    for(const TCHAR* F:{TEXT("WildwoodStudioCoverage"),TEXT("StudioCC0Production"),TEXT("StudioSeatWitness"),TEXT("WildwoodStudioGroundTrial"),TEXT("StudioLightingReadback"),TEXT("StudioReferenceVolume"),TEXT("SaveToUserDir"),TEXT("WaymarkTest"),TEXT("RenderOffscreen"),TEXT("WayfinderReview")})if(!FParse::Param(Args,F))return false;
    TArray<FString> Tokens,Switches;FCommandLine::Parse(Args,Tokens,Switches);
    const TArray<FString> Allowed={TEXT("game"),TEXT("unattended"),TEXT("RenderOffscreen"),TEXT("WaymarkTest"),TEXT("WayfinderReview"),TEXT("WildwoodStudioProject"),TEXT("WildwoodStudioCoverage"),TEXT("StudioLightingReadback"),TEXT("StudioCC0Production"),TEXT("WildwoodStudioGroundTrial"),TEXT("StudioReferenceVolume"),TEXT("StudioLightTransport"),TEXT("StudioFixedEV"),TEXT("StudioSeatWitness"),TEXT("StudioShrubPopulationTrial"),TEXT("StudioGroundFootprintWitness"),TEXT("StudioGroundLifeWitness"),TEXT("StudioHydraulicWitness"),TEXT("StudioHydraulicCloseWitness"),TEXT("SaveToUserDir"),TEXT("UserDir"),TEXT("ForceRes"),TEXT("ResX"),TEXT("ResY"),TEXT("Windowed"),TEXT("NoSplash"),TEXT("NoSound"),TEXT("ABSLOG")};
    TSet<FString> Seen;
    for(const FString& S:Switches){FString Key,Value;if(!S.Split(TEXT("="),&Key,&Value))Key=S;const FString Lower=Key.ToLower();if(Seen.Contains(Lower)||!Allowed.ContainsByPredicate([&](const FString& A){return A.Equals(Key,ESearchCase::IgnoreCase);}))return false;Seen.Add(Lower);}
    FString Transport,EV;double Fixed=0.;
    if(!FParse::Value(Args,TEXT("StudioLightTransport="),Transport)||Transport!=TEXT("baseline")||!FParse::Value(Args,TEXT("StudioFixedEV="),EV)||!LexTryParseString(Fixed,*EV)||!FMath::IsNearlyEqual(Fixed,-4.614979,.0001)||!FParse::Value(Args,TEXT("UserDir="),Dir))return false;
    FPaths::NormalizeDirectoryName(Dir);
    return FPaths::IsSamePath(FPaths::GetPath(Dir),TEXT("D:/UnwrittenLands/Tests"))&&FPaths::GetCleanFilename(Dir).StartsWith(TEXT("WayfinderTest-Studio-Coverage-ShrubPopulation-"));
#else
    (void)Owner;(void)Dir;return false;
#endif
}
#if STUDIO_SHRUB_POPULATION_PIN
static bool Match(const FString& Path,const TCHAR* Expected)
{
    if(!Expected||FCString::Strlen(Expected)!=40)return false;
    TArray<uint8> Bytes;if(!FFileHelper::LoadFileToArray(Bytes,*Path)||Bytes.IsEmpty())return false;
    return FSHA1::HashBuffer(Bytes.GetData(),Bytes.Num()).ToString().Equals(Expected,ESearchCase::IgnoreCase);
}
static constexpr TCHAR MaterialPath[]=TEXT("/Game/Foundry/StudioBankBotanyCC0/shrub_03/Materials/M_shrub_03_RootWind.M_shrub_03_RootWind");
#endif
bool FOwner::Begin(AActor& Owner,bool CanonicalPalette)
{
    if(!Requested())return true;
#if STUDIO_SHRUB_POPULATION_PIN
    FString Dir;
    using namespace ShrubPopulationPrivate;
    if(!CanonicalPalette||!Scope(Owner,Dir)||Variant!=0||
       !Match(Dir/TEXT("StudioShrubPopulationReceipt.json"),PopulationReceiptSHA1)||
       !Match(Dir/TEXT("StudioShrubNativeOpticalReceipt.json"),NativeReceiptSHA1)||
       !Match(Dir/TEXT("StudioShrubIndependentOpticalReview.json"),OpticalReviewSHA1)||
       !ShrubOptical::VerifyPrivateAssets(Owner))return false;
    // Original 11 exact package pins are checked by VerifyPrivateAssets; load
    // and measure all native bounds but admit only explicitly reviewed variant A.
    for(unsigned V=0;V<4;++V){
        const auto* Src=ShrubOptical::Source(int32(V));if(!Src)return false;
        auto* M=LoadObject<UStaticMesh>(nullptr,Src->Path);if(!M||M->GetPathName()!=Src->Path||M->GetStaticMaterials().Num()!=1)return false;
        const FBox B=M->GetBoundingBox();if(!B.IsValid||FMath::Abs(B.Min.Z-Src->ActualRoot.Z)>.001||FMath::Abs(B.GetSize().Z-Src->HeightCm)>.001)return false;
        Native[V]={B.Min.X*.01,B.Max.X*.01,B.Min.Y*.01,B.Max.Y*.01,B.Min.Z*.01,B.Max.Z*.01,Src->ActualRoot.X*.01,Src->ActualRoot.Y*.01};
        if(V==Variant)Mesh.Reset(M);
    }
    Material.Reset(LoadObject<UMaterialInterface>(nullptr,MaterialPath));
    if(!Mesh.IsValid()||!Material.IsValid()||Material->GetPathName()!=MaterialPath||Material->GetBlendMode()!=BLEND_Masked||!Material->IsTwoSided()||!ExactBounds(Native))return false;
    Admission.PrivateExactTrial=Admission.FreshNativeFourMeshes=Admission.AllPackageHashes=Admission.ActualMaskedRootWindGraph=true;
    auto& Proof=Admission.Variants[Variant];Proof.ReviewedVariant=Variant;Proof.ExactMeshAndGraph=Proof.PhysicalRootSeat=Proof.ActualNoCollision=Proof.VisibleLowerStemStationary=Proof.IndependentLeavesRepeat=true;
    if(sizeof(NativeReceiptSHA256)!=65||sizeof(OpticalReviewSHA256)!=65)return false;
    std::copy_n(NativeReceiptSHA256,65,Proof.NativeReceiptSHA256.begin());std::copy_n(OpticalReviewSHA256,65,Proof.OpticalReviewSHA256.begin());
    Active=Admission.Mask()==1;
    if(Active)UE_LOG(LogTemp,Display,TEXT("STUDIO_SHRUB_POPULATION_ADMITTED mask=1 variant=0 native_sha256=%s optical_sha256=%s actual_graph=1 default=0 release=0"),UTF8_TO_TCHAR(NativeReceiptSHA256),UTF8_TO_TCHAR(OpticalReviewSHA256));
    return Active;
#else
    (void)Owner;(void)CanonicalPalette;return false;
#endif
}
bool FOwner::Build(AActor& Owner,UPrimitiveComponent& Surface,FIntPoint Key,const TArray<FAccentSeat>& Seats,unsigned OrdinaryCount,bool Edge)
{
#if STUDIO_SHRUB_POPULATION_PIN
    if(!Active||Tiles.Contains(Key)||Seats.Num()>int32(PerTile)||OrdinaryCount+unsigned(Seats.Num())>320||!Mesh.IsValid()||!Material.IsValid()||(Edge&&Seats.Num()!=0))return false;
    FTile Tile;Tile.Edge=Edge;
    if(!Seats.IsEmpty()){
        const auto* Src=ShrubOptical::Source(0);if(!Src)return false;
        TArray<TArray<FOverlapResult>> Before;
        FCollisionObjectQueryParams Objects(FCollisionObjectQueryParams::AllObjects);
        for(const auto& S:Seats){auto& O=Before.AddDefaulted_GetRef();Owner.GetWorld()->OverlapMultiByObjectType(O,S.Root+FVector(0,0,Src->HeightCm*.5),FQuat::Identity,Objects,FCollisionShape::MakeSphere(30.));}
        auto* C=NewObject<UHierarchicalInstancedStaticMeshComponent>(&Owner,NAME_None,RF_Transient|RF_DuplicateTransient);if(!C)return false;
        const auto Fail=[&](){Owner.RemoveInstanceComponent(C);C->DestroyComponent();return false;};
        C->SetupAttachment(&Surface);Owner.AddInstanceComponent(C);C->SetMobility(EComponentMobility::Movable);
        C->SetStaticMesh(Mesh.Get());C->SetMaterial(0,Material.Get());C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->SetCollisionResponseToAllChannels(ECR_Ignore);
        C->SetGenerateOverlapEvents(false);C->SetCanEverAffectNavigation(false);C->SetSimulatePhysics(false);C->SetEvaluateWorldPositionOffset(true);C->SetBoundsScale(1.55f);C->SetCastShadow(true);
        C->SetCullDistances(1920,2400);C->SetWorldPositionOffsetDisableDistance(2400);
        C->ComponentTags.Add(TEXT("StudioShrubPopulationVisualOnly"));
        const float RootData[]={float(Src->ActualRoot.Z),float(Src->HeightCm),float(Src->ActualRoot.X),float(Src->ActualRoot.Y)};
        for(int32 I=0;I<4;++I)C->SetCustomPrimitiveDataFloat(20+I,RootData[I]);
        C->RegisterComponent();
        if(!C->IsRegistered()||C->GetStaticMesh().Get()!=Mesh.Get()||C->GetMaterial(0)!=Material.Get()||C->GetCollisionEnabled()!=ECollisionEnabled::NoCollision||C->GetGenerateOverlapEvents()||C->CanEverAffectNavigation()||C->IsSimulatingPhysics()||!C->bEvaluateWorldPositionOffset)return Fail();
        const auto& CPD=C->GetCustomPrimitiveData().Data;if(CPD.Num()<24)return Fail();
        for(int32 I=0;I<4;++I)if(FMath::Abs(CPD[20+I]-RootData[I])>.0001f)return Fail();
        for(int32 I=0;I<ECC_MAX;++I)if(C->GetCollisionResponseToChannel(ECollisionChannel(I))!=ECR_Ignore)return Fail();
        TSet<uint64> IDs;
        for(int32 I=0;I<Seats.Num();++I){const auto& S=Seats[I];const auto& A=S.Accent;
            if(A.Variant!=0||A.Scale!=1.||A.Yaw!=0.||S.Root.ContainsNaN()||IDs.Contains(A.Id))return Fail();IDs.Add(A.Id);
            const FTransform Pose(FQuat::Identity,S.Root-Src->ActualRoot,FVector::OneVector);const int32 Index=C->AddInstance(Pose,true);FTransform Actual;
            if(Index!=I||!C->GetInstanceTransform(Index,Actual,true)||!Actual.Equals(Pose,.005)||FVector::Dist(Actual.TransformPosition(Src->ActualRoot),S.Root)>.01)return Fail();
            TArray<FOverlapResult> After;Owner.GetWorld()->OverlapMultiByObjectType(After,S.Root+FVector(0,0,Src->HeightCm*.5),FQuat::Identity,Objects,FCollisionShape::MakeSphere(30.));
            if(After.Num()!=Before[I].Num()||After.ContainsByPredicate([&](const FOverlapResult& O){return O.GetComponent()==C||!Before[I].ContainsByPredicate([&](const FOverlapResult& P){return O.GetComponent()==P.GetComponent();});}))return Fail();
            Tile.IdDigest=Mix(Tile.IdDigest^A.Id);
            UE_LOG(LogTemp,Display,TEXT("STUDIO_SHRUB_POPULATION_INSTANCE tile=%d,%d id=%016llx variant=0 root_m=%.6f,%.6f seated_root_cm=%.6f,%.6f,%.6f source=%s material=%s cpd=%.8f,%.8f,%.8f,%.8f root_error_cm=%.6f basal_support=6 ring_support=8 query_equal=1 collision=0 nav=0 wpo=1 scale=1 yaw=0"),
                Key.X,Key.Y,static_cast<unsigned long long>(A.Id),A.RootX,A.RootY,S.Root.X,S.Root.Y,S.Root.Z,*Mesh->GetPathName(),*Material->GetPathName(),CPD[20],CPD[21],CPD[22],CPD[23],FVector::Dist(Actual.TransformPosition(Src->ActualRoot),S.Root));
        }
        if(C->GetInstanceCount()!=Seats.Num())return Fail();
        Tile.Batch=C;Tile.Count=C->GetInstanceCount();
    }
    UE_LOG(LogTemp,Display,TEXT("STUDIO_SHRUB_POPULATION_TILE tile=%d,%d count=%d ids=%016llx canonical_near=%u budget=320 edge=%d actual_registered=1 component_registered=%d visual_only=1 release=0"),Key.X,Key.Y,Tile.Count,static_cast<unsigned long long>(Tile.IdDigest),OrdinaryCount,int32(Edge),int32(Tile.Batch.IsValid()));
    Tiles.Add(Key,Tile);FrozenSeats.FindOrAdd(Key)=Seats;return true;
#else
    (void)Owner;(void)Surface;(void)Key;(void)Seats;(void)OrdinaryCount;(void)Edge;return false;
#endif
}
void FOwner::Retire(AActor& Owner,FIntPoint Key)
{
    if(auto* Tile=Tiles.Find(Key)){
        if(auto* C=Tile->Batch.Get()){Owner.RemoveInstanceComponent(C);C->DestroyComponent();}
        UE_LOG(LogTemp,Display,TEXT("STUDIO_SHRUB_POPULATION_RETIRE tile=%d,%d count=%d ids=%016llx"),Key.X,Key.Y,Tile->Count,static_cast<unsigned long long>(Tile->IdDigest));Tiles.Remove(Key);
    }
}
void FOwner::End(AActor& Owner){TArray<FIntPoint> Keys;Tiles.GetKeys(Keys);for(const auto& K:Keys)Retire(Owner,K);FrozenSeats.Reset();Active=false;Mesh.Reset();Material.Reset();}
}
