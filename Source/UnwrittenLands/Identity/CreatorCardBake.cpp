// Editor authoring only. Use a separate admitted authoring session with
// -unattended -IdentityBakeCards and the Identity.BakeCards console command.
// An existing package is never regenerated. Review all renders before cooking.
#if WITH_EDITOR

#include "CreatorCardRecipe.h"
#include "PortraitForms.h"
#include "AssetCompilingManager.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/PackageName.h"
#include "PreviewScene.h"
#include "ProceduralMeshComponent.h"
#include "UObject/Package.h"
#include "UObject/SavePackage.h"
#include "UObject/StrongObjectPtr.h"
#include "Misc/Parse.h"

namespace Identity::Cards
{
void BuildFelt(UProceduralMeshComponent& Mesh,uint8 Style);

namespace
{
template<class T> T* Original(const TCHAR* Name)
{
    const FString Path=FString(TEXT("/Game/UnwrittenLands/Characters/"))+Name;
    auto* Object=LoadObject<T>(nullptr,*Path);
    return IsValid(Object) && Object->GetPathName()==Path ? Object : nullptr;
}

bool ValidPixels(UTexture2D* Image,ESlot Slot)
{
    TArray64<uint8> Raw;
    if (!Image || Image->Source.GetSizeX()!=Pixels || Image->Source.GetSizeY()!=Pixels ||
        !Image->Source.GetMipData(Raw,0) || Raw.Num()!=4*Pixels*Pixels) return false;
    int Coloured=0,Coverage=0;
    int Lo=255,Hi=0;
    for (int I=0; I<Raw.Num(); I+=4)
    {
        const int Min=FMath::Min3(Raw[I],Raw[I+1],Raw[I+2]);
        const int Max=FMath::Max3(Raw[I],Raw[I+1],Raw[I+2]);
        const int Luma=(Raw[I]+2*Raw[I+1]+Raw[I+2])/4;
        Lo=FMath::Min(Lo,Luma);
        Hi=FMath::Max(Hi,Luma);
        if (Luma>10) ++Coverage;
        if (Max-Min>5) ++Coloured;
    }
    return Hi-Lo>=24 && Coverage>Pixels*Pixels/40 && (Slot==Footwear || Coloured>Pixels*Pixels/100);
}

struct FBooth
{
    FPreviewScene Scene;
    USceneCaptureComponent2D* Lens=nullptr;
    TArray<UPrimitiveComponent*> Parts;

    FBooth():Scene(FPreviewScene::ConstructionValues().SetCreatePhysicsScene(false)
        .SetCreateDefaultLighting(false).SetTransactional(false).SetForceMipsResident(true))
    {
        auto Light=[&](FRotator Angle,float Lux)
        {
            auto* Lamp=NewObject<UDirectionalLightComponent>(GetTransientPackage(),NAME_None,RF_Transient);
            Lamp->SetMobility(EComponentMobility::Movable);
            Lamp->SetIntensity(Lux);
            Lamp->SetCastShadows(false);
            Scene.AddComponent(Lamp,FTransform(Angle));
        };
        Light(FRotator(-32.,149.,0.),4.6f);
        Light(FRotator(-12.,-113.,0.),2.4f);
        Light(FRotator(-20.,20.,0.),3.1f);

        Lens=NewObject<USceneCaptureComponent2D>(GetTransientPackage(),NAME_None,RF_Transient);
        Lens->bCaptureEveryFrame=false;
        Lens->bCaptureOnMovement=false;
        Lens->CaptureSource=SCS_FinalColorLDR;
        Lens->FOVAngle=27.f;
        Lens->PostProcessBlendWeight=1.f;
        Lens->ShowFlags.SetMotionBlur(false);
        Lens->ShowFlags.SetTemporalAA(false);
        Lens->ShowFlags.SetBloom(false);
        auto& Grade=Lens->PostProcessSettings;
        Grade.bOverride_AutoExposureMethod=true;
        Grade.AutoExposureMethod=AEM_Manual;
        Grade.bOverride_AutoExposureApplyPhysicalCameraExposure=true;
        Grade.AutoExposureApplyPhysicalCameraExposure=false;
        Grade.bOverride_AutoExposureBias=true;
        Grade.AutoExposureBias=0.f;

        auto* Target=NewObject<UTextureRenderTarget2D>(Lens,NAME_None,RF_Transient);
        Target->RenderTargetFormat=RTF_RGBA8_SRGB;
        Target->ClearColor=FLinearColor::Black;
        Target->InitAutoFormat(Pixels,Pixels);
        Target->UpdateResourceImmediate(true);
        Lens->TextureTarget=Target;
        Scene.AddComponent(Lens,FTransform::Identity);
    }

    void Place(UPrimitiveComponent* Part,const FTransform& Pose=FTransform::Identity)
    {
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetGenerateOverlapEvents(false);
        Part->SetCanEverAffectNavigation(false);
        Scene.AddComponent(Part,Pose);
        Parts.Add(Part);
    }

    void Aim(FVector Focus,FVector Direction,double Span)
    {
        const FVector Offset=Direction.GetSafeNormal()*(.5*Span/FMath::Tan(FMath::DegreesToRadians(13.5)));
        Lens->SetWorldLocationAndRotation(Focus+Offset,(-Offset).Rotation());
    }

    bool PortraitView(const FRecipe& Card)
    {
        const FLook& Look=Card.Look;
        const TCHAR* Path=Portrait::Source(Portrait::Model(Look));
        auto* Mesh=Path ? LoadObject<UStaticMesh>(nullptr,Path) : nullptr;
        auto* Finish=Original<UMaterialInterface>(TEXT("Portrait/M_ChestnutFace.M_ChestnutFace"));
        if (!Mesh || !Finish || Mesh->GetPathName()!=Path || (Portrait::Model(Look) && Mesh->GetMaterial(0)!=Finish)) return false;
        auto* Head=NewObject<UStaticMeshComponent>(GetTransientPackage(),NAME_None,RF_Transient);
        Head->SetStaticMesh(Mesh);
        Head->SetForcedLodModel(1);
        auto* Surface=Head->CreateDynamicMaterialInstance(0,Finish);
        if (!Surface) return false;
        const auto A=Look.Appearance(FExplorerAppearance{});
        const auto& Arch=Options(Brows)[Look.Id[Brows]];
        Surface->SetVectorParameterValue(TEXT("SkinTone"),A.SkinTone);
        Surface->SetVectorParameterValue(TEXT("IrisColor"),A.IrisColor);
        Surface->SetVectorParameterValue(TEXT("HairColor"),A.HairColor);
        Surface->SetVectorParameterValue(TEXT("Gaze"),FLinearColor(0,0,0,0));
        Surface->SetScalarParameterValue(TEXT("TipLengthCm"),A.TipLengthCm);
        Surface->SetScalarParameterValue(TEXT("UseHairFlow"),0.f);
        Surface->SetScalarParameterValue(TEXT("HairWetness"),0.f);
        Surface->SetScalarParameterValue(TEXT("JawContact"),1.f);
        Surface->SetScalarParameterValue(TEXT("BrowHalfWidthCm"),Arch.Fit);
        Surface->SetScalarParameterValue(TEXT("BrowDensity"),Arch.Density);
        const FTransform Pose(FQuat::Identity,FVector::ZeroVector,FVector(1.,Options(Face)[Look.Id[Face]].Fit,1.));
        Place(Head,Pose);
        if (const uint8 Style=Look.Id[Hat])
        {
            auto* Wool=Original<UMaterialInterface>(TEXT("M_SaltWool.M_SaltWool"));
            if (!Wool) return false;
            auto* Brim=NewObject<UProceduralMeshComponent>(GetTransientPackage(),NAME_None,RF_Transient);
            Brim->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            BuildFelt(*Brim,Style);
            auto* Felt=Brim->CreateDynamicMaterialInstance(0,Wool);
            if (!Felt) return false;
            const auto Dye=Options(Hat)[Style].Tint;
            Felt->SetVectorParameterValue(TEXT("Juniper"),Dye);
            Felt->SetVectorParameterValue(TEXT("Lining"),Dye*.79f);
            Felt->SetVectorParameterValue(TEXT("Patinated brass"),Style==1 ?
                FLinearColor(.012f,.006f,.003f) : FLinearColor(.19f,.103f,.038f));
            FLinearColor Outer,Inner;
            if (!Felt->GetVectorParameterValue(FMaterialParameterInfo(TEXT("Juniper")),Outer) ||
                !Felt->GetVectorParameterValue(FMaterialParameterInfo(TEXT("Lining")),Inner) ||
                !Outer.Equals(Dye) || !Inner.Equals(Dye*.79f)) return false;
            Place(Brim,Pose);
            Aim(FVector(0,0,5),FVector(1,.44,.15),55.);
        }
        else if (Card.Slot==Brows) Aim(FVector(8,0,5),FVector(1,0,0),18.);
        else if (Card.Slot==Cut) Aim(FVector(0,0,2),FVector(.36,1,.04),40.);
        else Aim(FVector(2,0,3),FVector(1,.26,.03),39.);
        return true;
    }

    bool GearView(const FRecipe& Card)
    {
        if (Card.Slot==TrailPack)
        {
            auto* Mesh=Original<UStaticMesh>(TEXT("SM_TrailPack.SM_TrailPack"));
            auto* Canvas=Original<UMaterialInterface>(TEXT("M_TrailCanvas.M_TrailCanvas"));
            if (!Mesh || !Canvas || Mesh->GetMaterial(0)!=Canvas) return false;
            auto* Bag=NewObject<UStaticMeshComponent>(GetTransientPackage(),NAME_None,RF_Transient);
            Bag->SetStaticMesh(Mesh);
            auto* Surface=Bag->CreateDynamicMaterialInstance(0,Canvas);
            if (!Surface) return false;
            Surface->SetScalarParameterValue(TEXT("FabricWetness"),0.f);
            Surface->SetVectorParameterValue(TEXT("StrapOffset"),FLinearColor::Black);
            Place(Bag);
            const auto Bounds=Mesh->GetBounds();
            Aim(Bounds.Origin,FVector(-1,.42,.34),Bounds.SphereRadius*2.35);
            return true;
        }
        const bool Boots=Card.Slot==Footwear;
        auto* Mesh=Original<USkeletalMesh>(Boots ? TEXT("Tailor/SK_HillBoots.SK_HillBoots") :
            TEXT("Tailor/SK_RidgeTunic.SK_RidgeTunic"));
        auto* Finish=Original<UMaterialInterface>(Boots ? TEXT("Tailor/M_WeltLeather.M_WeltLeather") :
            TEXT("Tailor/M_HillCloth.M_HillCloth"));
        if (!Mesh || !Finish) return false;
        auto* Piece=NewObject<USkeletalMeshComponent>(GetTransientPackage(),NAME_None,RF_Transient);
        Piece->SetSkeletalMeshAsset(Mesh);
        Piece->SetForcedLOD(1);
        auto* Fabric=Piece->CreateDynamicMaterialInstance(0,Finish);
        if (!Fabric) return false;
        if (Boots && Card.Item==2)
        {
            const auto Dye=Options(Footwear)[Card.Item].Tint;
            Fabric->SetVectorParameterValue(TEXT("Oxhide"),Dye);
            Fabric->SetVectorParameterValue(TEXT("Buffed leather"),Dye*1.7f);
        }
        Place(Piece);
        const auto Bounds=Mesh->GetImportedBounds();
        Aim(Bounds.Origin,Boots ? FVector(.78,1,.43) : FVector(.3,1,.12),Bounds.SphereRadius*2.35);
        return true;
    }

    UTexture2D* Render(const FRecipe& Card,UPackage* Package)
    {
        for (auto* Part:Parts) Scene.RemoveComponent(Part);
        Parts.Reset();
        const bool Gear=Card.Slot==TrailPack || Card.Slot==Footwear || Card.Slot==Coat;
        if (!(Gear ? GearView(Card) : PortraitView(Card))) return nullptr;
        FAssetCompilingManager::Get().FinishAllCompilation();
        Scene.GetWorld()->SendAllEndOfFrameUpdates();
        // A skipped capture must never pass off the last item as the new one.
        Lens->TextureTarget->UpdateResourceImmediate(true);
        Lens->CaptureScene();
        const FString Name=FPackageName::GetShortName(Package->GetName());
        auto* Image=Lens->TextureTarget->ConstructTexture2D(Package,Name,RF_Public|RF_Standalone,CTF_Default|CTF_ForceOpaque);
        if (!Image) return nullptr;

        if (!ValidPixels(Image,Card.Slot)) return nullptr;
        Image->LODGroup=TEXTUREGROUP_UI;
        Image->CompressionSettings=TC_EditorIcon;
        Image->NeverStream=true;
        Image->SRGB=true;
        Image->PostEditChange();
        return Image;
    }
};

FString Filename(const FString& Package)
{
    return FPackageName::LongPackageNameToFilename(Package,FPackageName::GetAssetPackageExtension());
}

bool FreeToCreate(const FString& Package)
{
    return !FPackageName::DoesPackageExist(Package) && !IFileManager::Get().FileExists(*Filename(Package)) &&
        !FindPackage(nullptr,*Package);
}

void Bake()
{
    const auto* Args=FCommandLine::Get();
    if (!GIsEditor || IsRunningCommandlet() || !FApp::CanEverRender() || !IsInGameThread() ||
        !FParse::Param(Args,TEXT("unattended")) || !FParse::Param(Args,TEXT("IdentityBakeCards")))
    {
        UE_LOG(LogTemp,Error,TEXT("Identity cards require a dedicated unattended rendering editor"));
        return;
    }
    // A Wren-only project can bake its own set. Author the optional set
    // separately, after all five new meshes are available.
    const bool Extra=FParse::Param(Args,TEXT("IdentitySculptCards"));
    if (Extra)
    {
        for (int Model=1; Model<6; ++Model)
        {
            const FSoftObjectPath Path(Portrait::Source(Model));
            if (!FPackageName::DoesPackageExist(Path.GetLongPackageName()))
            {
                UE_LOG(LogTemp,Error,TEXT("Missing Identity portrait %s"),*Path.ToString());
                return;
            }
        }
    }
    TArray<FRecipe> Work;
    Visit([&](int,ESlot Slot,int Item)
    {
        FRecipe Card(Slot,Item);
        if (bool(Portrait::Model(Card.Look))==Extra) Work.Add(Card);
    });
    if (Work.IsEmpty()) return;
    const bool Resume=FParse::Param(Args,TEXT("ResumeIdentityBake"));
    for (int I=Work.Num()-1; I>=0; --I)
    {
        const auto& Card=Work[I];
        const FString Package=Card.Package();
        if (FreeToCreate(Package)) continue;
        const FString Object=Package+TEXT(".")+FPackageName::GetShortName(Package);
        if (Resume && IFileManager::Get().FileExists(*Filename(Package)))
        {
            auto* Prior=LoadObject<UTexture2D>(nullptr,*Object);
            if (Prior && Prior->GetPathName()==Object && !Prior->GetOutermost()->IsDirty() &&
                Prior->LODGroup==TEXTUREGROUP_UI && ValidPixels(Prior,Card.Slot))
            {
                UE_LOG(LogTemp,Display,TEXT("Preserved existing card %s"),*Package);
                Work.RemoveAt(I);
                continue;
            }
        }
        UE_LOG(LogTemp,Error,TEXT("Refusing to replace existing card %s"),*Package);
        return;
    }
    if (Work.IsEmpty()) return;

    FBooth Booth;
    TArray<TStrongObjectPtr<UTexture2D>> Results;
    for (const auto& Card:Work)
    {
        const FString Name=Card.Package();
        auto* Package=CreatePackage(*Name);
        if (!Package) return;
        auto* Image=Booth.Render(Card,Package);
        if (!Image)
        {
            UE_LOG(LogTemp,Error,TEXT("Card capture failed before save %s"),*Name);
            return;
        }
        Results.Emplace(Image);
    }
    FAssetCompilingManager::Get().FinishAllCompilation();
    FSavePackageArgs Save;
    Save.TopLevelFlags=RF_Public|RF_Standalone;
    for (const auto& Result:Results)
    {
        auto* Package=Result->GetOutermost();
        const FString Name=Package->GetName();
        const FString File=Filename(Name);
        if (FPackageName::DoesPackageExist(Name) || IFileManager::Get().FileExists(*File) ||
            !UPackage::SavePackage(Package,Result.Get(),*File,Save))
        {
            UE_LOG(LogTemp,Error,TEXT("Stopped saving cards at %s. Preserve earlier files."),*Name);
            return;
        }
    }
    UE_LOG(LogTemp,Display,TEXT("Identity cards saved %d revision %s. Visual review pending."),Results.Num(),Revision);
}

// No player command, game startup work, renderer or world hook.
const TUniquePtr<FAutoConsoleCommand> BakeCommand=
    FParse::Param(FCommandLine::Get(),TEXT("IdentityBakeCards")) && FParse::Param(FCommandLine::Get(),TEXT("unattended")) ?
        MakeUnique<FAutoConsoleCommand>(TEXT("Identity.BakeCards"),TEXT("Author the approved Identity comparison textures."),
            FConsoleCommandDelegate::CreateStatic(&Bake)) : nullptr;
}
}
#endif
