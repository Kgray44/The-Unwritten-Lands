#include "IdentityFitting.h"
#include "../Horizon.h"
#include "../Character/ExplorerGear.h"
#include "Misc/PackageName.h"
#include "Misc/ScopeExit.h"
#include "../UI/WayfinderHUD.h"
#include "../UI/WayfinderPreferences.h"
#include "../Equipment/FieldCamera.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/LocalPlayer.h"
#include "Engine/StaticMesh.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Engine/Engine.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Net/UnrealNetwork.h"
#include "ProceduralMeshComponent.h"
#include "TimerManager.h"

void UIdentityWorld::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
#if WITH_EDITOR
    StartIdentityReview();
#endif
    if (GetWorld()->IsGameWorld() && !FParse::Param(FCommandLine::Get(),TEXT("FiveFaces")) &&
        !FParse::Param(FCommandLine::Get(),TEXT("Embodiment")) && !FParse::Param(FCommandLine::Get(),TEXT("StockWardrobe")))
        Started=APawn::OnPawnBeginPlay.AddUObject(this,&UIdentityWorld::Observe);
}

void UIdentityWorld::Deinitialize()
{
    APawn::OnPawnBeginPlay.Remove(Started);
    Super::Deinitialize();
}

void UIdentityWorld::Observe(APawn* Walker)
{
    if (!Walker || Walker->GetWorld()!=GetWorld() || !Walker->HasAuthority() || !Walker->IsA<ACharacter>()) return;
    GetWorld()->GetTimerManager().SetTimerForNextTick(FTimerDelegate::CreateWeakLambda(Walker,
        [Walker]{ UIdentityFitting::Install(Walker); }));
}

void UIdentityFitting::Install(APawn* Walker)
{
    if (IsValid(Walker) && Walker->HasAuthority() && Walker->FindComponentByClass<UExplorerAttire>() &&
        !Walker->FindComponentByClass<UIdentityFitting>())
        NewObject<UIdentityFitting>(Walker,NAME_None,RF_Transient)->RegisterComponent();
}

UIdentityFitting::UIdentityFitting()
{
    SetIsReplicatedByDefault(true);
    PrimaryComponentTick.bCanEverTick=true;
    PrimaryComponentTick.bStartWithTickEnabled=false;
    PrimaryComponentTick.bAllowTickOnDedicatedServer=false;
    PrimaryComponentTick.TickGroup=TG_PostUpdateWork;
}

void UIdentityFitting::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(UIdentityFitting,Trim);
}

void UIdentityFitting::BeginPlay()
{
    Super::BeginPlay();
    auto* Walker=Cast<APawn>(GetOwner());
    if (!Walker || GetNetMode()==NM_DedicatedServer) return;
    Walker->ReceiveControllerChangedDelegate.AddUniqueDynamic(this,&UIdentityFitting::ControllerChanged);
    Prepare();
}

void UIdentityFitting::EndPlay(const EEndPlayReason::Type Reason)
{
    ActiveCreator=nullptr;
    GetWorld()->GetTimerManager().ClearTimer(Retry);
    if (auto* Walker=Cast<APawn>(GetOwner()))
        Walker->ReceiveControllerChangedDelegate.RemoveDynamic(this,&UIdentityFitting::ControllerChanged);
    if (IsValid(Headwear)) Headwear->DestroyComponent();
    Super::EndPlay(Reason);
}

void UIdentityFitting::ControllerChanged(APawn*,AController*,AController*)
{
    ActiveCreator=nullptr;
    if (bEditing) Revert();
    LastAccepted=0;
    LastChange=-1.;
    Guest={};
    LocalOwner.Reset();
    bReadable=false;
    Local={};
    Original.Reset();
    Prepare();
}

bool UIdentityFitting::Ready() const
{
    return bPrepared && Dress.IsValid() && Attire.IsValid() && IsValid(Dress->Portrait) &&
        IsValid(Dress->Tunic) && IsValid(Dress->Boots) && IsValid(Dress->Cloak);
}

void UIdentityFitting::Prepare()
{
    auto* Walker=Cast<APawn>(GetOwner());
    if (!IsValid(Walker) || Walker->IsActorBeingDestroyed()) return;
    auto RetryLater=[this]{ GetWorld()->GetTimerManager().SetTimer(Retry,this,&UIdentityFitting::Prepare,.25f,false); };
    if (!bPrepared)
    {
        Attire=Walker->FindComponentByClass<UExplorerAttire>();
        Dress=Walker->FindComponentByClass<UExplorerWardrobe>();
        if (!Attire.IsValid() || !Dress.IsValid() || !Dress->HasBegunPlay())
        {
            // Dynamic components can arrive in separate replication frames.
            if (Dress.IsValid() || Walker->GetGameTimeSinceCreation()<10.) RetryLater();
            return;
        }
        if (!Dress->Portrait || !Dress->Tunic || !Dress->Boots || !Dress->Cloak) return;
        auto* Leather=Cast<UMaterialInstanceDynamic>(Dress->Boots->GetMaterial(0));
        auto* Cloth=Dress->Cloak->GetMaterial(0);
        auto* PortraitDye=Cast<UMaterialInstanceDynamic>(Dress->Portrait->GetMaterial(0));
        if (!Leather || !Cloth || !PortraitDye ||
            !PortraitDye->GetScalarParameterValue(FMaterialParameterInfo(TEXT("BrowHalfWidthCm")),BrowWidth) ||
            !PortraitDye->GetScalarParameterValue(FMaterialParameterInfo(TEXT("BrowDensity")),BrowDensity) ||
            !Leather->GetVectorParameterValue(FMaterialParameterInfo(TEXT("Oxhide")),BootDye) ||
            !Leather->GetVectorParameterValue(FMaterialParameterInfo(TEXT("Buffed leather")),Buff) ||
            !Cloth->GetVectorParameterValue(FMaterialParameterInfo(TEXT("Juniper")),CapeDye) ||
            !Cloth->GetVectorParameterValue(FMaterialParameterInfo(TEXT("Lining")),Lining)) return;
        const auto* Carrier=Walker->FindComponentByClass<UExplorerGear>();
        const auto* Body=CastChecked<ACharacter>(Walker)->GetMesh();
        bAuthoredPack=IsValid(Carrier) && IsValid(Carrier->Pack) && Carrier->Pack->IsRegistered();
        bPackReady=IsValid(Carrier) && Carrier->HasBegunPlay() && IsValid(Body) &&
            Body->GetBoneIndex(Carrier->Attachment)!=INDEX_NONE &&
            (IsValid(Carrier->PackMesh) ||
             (FPackageName::DoesPackageExist(TEXT("/Game/UnwrittenLands/Characters/SM_TrailPack")) &&
              FPackageName::DoesPackageExist(TEXT("/Game/UnwrittenLands/Characters/M_TrailCanvas"))));
        BaseLook=Dress->Appearance;
        BaseScale=Dress->Portrait->GetRelativeScale3D();
        bPrepared=true;
        // RepNotify can precede the local visual components. A zero payload
        // is a real request to remove a pack, including on initial bunches.
        if (Trim!=Identity::V1::Unselected) OnRep_Detail();
    }
    auto* PC=Cast<AHorizonController>(Walker->GetController());
    if (!PC || !PC->IsLocalController() || PC==LocalOwner.Get()) return;
    if (PC->GetPawn()!=Walker || !PC->GetLocalPlayer() || !PC->LocalWalkState().bReady)
    {
        RetryLater();
        return;
    }
    auto* Pref=PC->GetLocalPlayer()->GetSubsystem<UWayfinderPreferences>();
    if (!Pref || PC->LocalWalkState().bShowcase) return;
    LocalOwner=PC;
    Path=Pref->Directory()/TEXT("Wardrobe.txt");
    bReadable=Identity::FProfile::Load(Path,Local,Original);
    if (bReadable && Original.IsEmpty() && bAuthoredPack && Trim==Identity::V1::Unselected)
        Local.Active.Id[Identity::TrailPack]=1;
    TActorIterator<AIsland> Island(GetWorld());
    if (Island && bReadable && !Original.IsEmpty()) SubmitLook(Island->WorldId);
}

void UIdentityFitting::SubmitLook(const FGuid& WorldId)
{
    const uint32 Code=Local.Active.Pack();
    if (!GetOwner()->HasAuthority()) Guest.Submit(Code,FPlatformTime::Seconds());
    ServerDress(WorldId,Code);
}

Identity::FGuestFit::EState UIdentityFitting::FitStatus()
{
    using EState=Identity::FGuestFit::EState;
    if (!Guest.Code) return EState::Current;
    if (!Ready()) return EState::Applying;
    const auto& Selection=Attire->Fitting();
    const auto& Actual=Selection.Look;
    const auto Expected=Local.Active.Appearance(FExplorerAppearance{});
    const bool Matching=Selection.bCustom && Attire->Worn==Local.Active.Layers() &&
        Trim==Identity::V1::Detail(Local.Active.Id) && Actual.SkinTone==Expected.SkinTone &&
        Actual.HairColor==Expected.HairColor && Actual.IrisColor==Expected.IrisColor &&
        Actual.TipLengthCm==Expected.TipLengthCm;
    return Guest.Observe(FPlatformTime::Seconds(),Matching);
}

UIdentityFitting* UIdentityFitting::ForMenu(AHorizonController* PC)
{
    if (!PC || !PC->GetPawn() || PC->GetViewTarget()!=PC->GetPawn() || !PC->PlayerCameraManager) return nullptr;
    auto* Fit=PC->GetPawn()->FindComponentByClass<UIdentityFitting>();
    return Fit && Fit->Ready() && Fit->LocalOwner.Get()==PC ? Fit : nullptr;
}

static void FitLayers(UExplorerWardrobe& Outfit,uint8 Layers)
{
    const uint8 Visible=(Outfit.Tunic->IsVisible() ? 1 : 0) | (Outfit.Boots->IsVisible() ? 2 : 0) |
        (Outfit.Cloak->IsVisible() ? 4 : 0);
    if (Visible!=Layers) Outfit.ApplyClothes(Layers);
}

bool UIdentityFitting::FitPack(const Identity::FLook& Look)
{
    const bool Requested=Look.Id[Identity::TrailPack]!=0;
    auto* Carrier=GetOwner()->FindComponentByClass<UExplorerGear>();
    if (!IsValid(Carrier)) return !Requested;
    if (Requested ? IsValid(Carrier->Pack) && Carrier->Pack->IsRegistered() : !IsValid(Carrier->Pack)) return true;
    if (Requested && !bPackReady) return false;
    if (Carrier->SetTrailPack(Requested)) return true;
    bPackReady=false;
    return false;
}

bool UIdentityFitting::Preview(const Identity::FLook& Look,const Identity::FCreatorClaim* Claim)
{
    if (Claim!=ActiveCreator) return false;
    if (!Ready() || !LocalOwner.IsValid() || LocalOwner->GetPawn()!=GetOwner() || !FitPack(Look)) return false;
    bEditing=true;
    Dress->SetAppearance(Look.Appearance(BaseLook));
    FitLayers(*Dress,Look.Layers());
    Detail(Look);
    return true;
}

void UIdentityFitting::Revert(const Identity::FCreatorClaim* Claim)
{
    if (Claim!=ActiveCreator) return;
    bEditing=false;
    if (!Ready()) return;
    Dress->ApplyFitting(Attire->Fitting());
    FitLayers(*Dress,Attire->Worn);
    OnRep_Detail();
}

bool UIdentityFitting::Commit(Identity::FProfile Next,const Identity::FCreatorClaim* Claim)
{
    if (Claim!=ActiveCreator) return false;
    if (!bReadable || !Ready() || !LocalOwner.IsValid() || LocalOwner->GetPawn()!=GetOwner() ||
        FitStatus()==Identity::FGuestFit::EState::Applying ||
        Next.Player!=Local.Player || !LocalOwner->LocalWalkState().bReady ||
        (Next.Active.Id[Identity::TrailPack] && !bPackReady)) return false;
    TActorIterator<AIsland> Island(GetWorld());
    if (!Island || !Island->Ready || !Island->WorldId.IsValid() || Island->IsShowcase()) return false;
    Next.Remember(Local.Active);
    if (!Next.Store(Path,Original)) return false;
    Local=MoveTemp(Next);
    bEditing=false;
    SubmitLook(Island->WorldId);
    // An unchanged selection does not fire RepNotify, even after a local preview.
    if (GetOwner()->HasAuthority()) Revert(Claim);
    return true;
}

void UIdentityFitting::ServerDress_Implementation(FGuid WorldId,uint32 Code)
{
    if (!Accept(WorldId,Code)) ClientDeclined(Code);
}

void UIdentityFitting::ClientDeclined_Implementation(uint32 Code)
{
    if (Code!=Local.Active.Pack() || !LocalOwner.IsValid()) return;
    if (!GetOwner()->HasAuthority() && !Guest.Refuse(Code)) return;
    if (!bEditing) Revert(ActiveCreator);
    if (auto* HUD=Cast<AWaymarkHUD>(LocalOwner->GetHUD()))
        HUD->Notify(TEXT("Look saved locally. The host could not apply it here."));
}

bool UIdentityFitting::Accept(const FGuid& WorldId,uint32 Code)
{
    auto* Walker=Cast<APawn>(GetOwner());
    auto* PC=Walker ? Cast<AHorizonController>(Walker->GetController()) : nullptr;
    auto* State=Walker ? Walker->FindComponentByClass<UExplorerAttire>() : nullptr;
    Identity::FLook Look;
    if (!IsValid(PC) || !IsValid(State) || !Walker->HasAuthority() || Walker->IsActorBeingDestroyed() ||
        PC->GetPawn()!=Walker || (!PC->IsLocalController() && !PC->ClientReady) ||
        !Identity::FLook::Unpack(Code,Look)) return false;
    TActorIterator<AIsland> Island(GetWorld());
    if (!Island || !Island->Ready || !WorldId.IsValid() || WorldId!=Island->WorldId || Island->IsShowcase()) return false;
    // An authority-side Blueprint may have applied another valid face
    // under the same layers. Attire owns comparison of the actual values.
    const auto Requested=Look.Appearance(FExplorerAppearance{});
    if (LastAccepted==Code && State->Worn==Look.Layers() && State->Fitting().bCustom)
        return State->ChooseAppearance(PC,Requested);
    const double Now=GetWorld()->GetRealTimeSeconds();
    if (!PC->IsLocalController() && Now-LastChange<.15) return false;
    if (!State->ChooseAppearance(PC,Requested)) return false;
    const uint8 Mask=Look.Layers();
    if (!State->Wear(PC,Mask&1,Mask&2,Mask&4)) return false;
    LastAccepted=Code;
    LastChange=Now;
    using namespace Identity;
    Trim=V1::Detail(Look.Id);
    OnRep_Detail();
    Walker->ForceNetUpdate();
    return true;
}

void UIdentityFitting::OnRep_Detail()
{
    if (!Ready() || bEditing) return;
    using namespace Identity;
    FLook Look;
    if (Trim==V1::Unselected) Look.Id[TrailPack]=bAuthoredPack;
    else if (!V1::ReadDetail(Trim,Look.Id)) return;
    FitPack(Look);
    Detail(Look);
}

void UIdentityFitting::Detail(const Identity::FLook& Look)
{
    using namespace Identity;
    const uint8 Boot=Look.Id[Footwear], Cape=Look.Id[Mantle];
    Dress->Portrait->SetRelativeScale3D(BaseScale*FVector(1.,Options(Face)[Look.Id[Face]].Fit,1.));
    if (auto* PortraitDye=Cast<UMaterialInstanceDynamic>(Dress->Portrait->GetMaterial(0)))
    {
        const uint8 Brow=Look.Id[Brows];
        const auto& Arch=Options(Brows)[Brow];
        PortraitDye->SetScalarParameterValue(TEXT("BrowHalfWidthCm"),Brow ? Arch.Fit : BrowWidth);
        PortraitDye->SetScalarParameterValue(TEXT("BrowDensity"),Brow ? Arch.Density : BrowDensity);
    }
    if (auto* Leather=Cast<UMaterialInstanceDynamic>(Dress->Boots->GetMaterial(0)))
    {
        const auto Dye=Options(Footwear)[Boot].Tint;
        Leather->SetVectorParameterValue(TEXT("Oxhide"),Boot==2 ? Dye : BootDye);
        Leather->SetVectorParameterValue(TEXT("Buffed leather"),Boot==2 ? Dye*1.7f : Buff);
    }
    if (Cape>1 && !Wool) Wool=Dress->Cloak->CreateDynamicMaterialInstance(0);
    if (Wool)
    {
        const auto Dye=Options(Mantle)[Cape].Tint;
        Wool->SetVectorParameterValue(TEXT("Juniper"),Cape>1 ? Dye : CapeDye);
        Wool->SetVectorParameterValue(TEXT("Lining"),Cape>1 ? Dye*.64f : Lining);
    }
    Millinery(Look.Id[Hat]);
}

bool FIdentityInspection::Inspect(ACharacter* Walker,FMinimalViewInfo& View)
{
    const bool WasBlocked=Blocked;
    Blocked=true;
    ON_SCOPE_EXIT
    {
        if ((!Evaluated || WasBlocked!=Blocked) && OnObstructed) OnObstructed(Blocked);
        Evaluated=true;
    };
    if (!IsValid(Walker) || Walker!=Subject.Get() || Frame<0 || Frame>=4 || Bearing<0 || Bearing>=24) return false;
    auto* PC=Cast<AHorizonController>(Walker->GetController());
    const auto* HUD=PC ? Cast<AWayfinderHUD>(PC->GetHUD()) : nullptr;
    if (!Subject.IsValid() || !HUD || !PC->IsLocalController() || PC->FirstPersonWalk() || !HUD->IsFieldMenuOpen() || PC->GetPawn()!=Subject.Get() ||
        PC->GetViewTarget()!=Subject.Get()) return false;
    const auto* Outfit=Subject->FindComponentByClass<UExplorerWardrobe>();
    if (!Outfit || !Outfit->Portrait) return false;
    if (!PC->GetLocalPlayer() || !PC->GetLocalPlayer()->ViewportClient) return false;
    FVector2D Size=FVector2D::ZeroVector;
    PC->GetLocalPlayer()->ViewportClient->GetViewportSize(Size);
    const double Aspect=Size.X>0 && Size.Y>0 ? Size.X/Size.Y : 1.6;
    // Orbit the crown instead of the nose when a brim projects behind
    // the head. Keep the bare portrait close at all bearings.
    const FVector Body=Subject->GetActorLocation();
    const FVector Eyes=Outfit->Portrait->GetComponentTransform().TransformPosition(
        FVector(Frame==2 && FrameBrim ? 0. : 6.,0.,4.));
    const FVector Targets[]={Body,Eyes-FVector(0,0,22),Eyes,Body-FVector(0,0,61)};
    const double Heights[]={253.,116.,FrameBrim ? FMath::Clamp(90./Aspect,56.,72.) : 46.,92.};
    const FVector Centre=Targets[Frame];
    const FRotator Orbit(Frame==3 ? 12. : 2.,Subject->GetActorRotation().Yaw+Bearing*15.,0.);
    const double Range=Heights[Frame]*1.58;
    FVector To=Centre+Orbit.Vector()*Range;
    FHitResult Hit;
    if (Subject->GetWorld()->SweepSingleByChannel(Hit,Centre,To,FQuat::Identity,ECC_Camera,
        FCollisionShape::MakeSphere(6.f),FCollisionQueryParams(SCENE_QUERY_STAT(WardrobeView),false,Subject.Get())))
        To=Hit.Location;
    const double Distance=FVector::Dist(Centre,To);
    if (Distance<32.) return false;
    const double Half=Heights[Frame]*Aspect*.5;
    if (Hit.bStartPenetrating || !FMath::IsFinite(Distance) || !FMath::IsFinite(Half) ||
        Half>Distance*1.36 || To.ContainsNaN()) return false;
    // Also protect the corners of the offset near plane beside solid geometry.
    const double Near=FMath::Max(1.,double(GNearClippingPlane));
    const double Radius=Near*Half/Distance*FMath::Sqrt(1.+1./(Aspect*Aspect));
    FRotator Aim=(Centre-To).Rotation();
    Aim.Yaw-=FMath::RadiansToDegrees(FMath::Atan(.36*Half/Distance));
    if (Subject->GetWorld()->OverlapBlockingTestByChannel(To+Aim.Vector()*Near,
        FQuat::Identity,ECC_Camera,FCollisionShape::MakeSphere(float(Radius+1.)),
        FCollisionQueryParams(SCENE_QUERY_STAT(WardrobeCorners),false,Subject.Get()))) return false;
    View.Location=To;
    View.Rotation=Aim;
#if WITH_EDITOR
    LastFrame=GFrameCounter;
    SeenFrame=Frame;
    SeenBearing=Bearing;
#endif
    // Half already includes the live viewport aspect. A vertical axis
    // constraint would convert again using the camera's authored aspect,
    // pushing the offset brim out of frame on a 16:10 display.
    View.AspectRatioAxisConstraint=AspectRatio_MaintainXFOV;
    View.FOV=FMath::Clamp(float(FMath::RadiansToDegrees(2.*FMath::Atan(Half/Distance))),20.f,108.f);
    // The same daylight can bleach one cheek while the brim shades
    // both eyes. Compress only the close inspection frame, preserving
    // the player's own exposure setting and the night meter.
#if WITH_EDITOR
    SunWeight=BiasOffset=Highlights=Shadows=0.f;
#endif
    if (Frame==2 && Coast.IsValid())
    {
        auto& Grade=View.PostProcessSettings;
        if (Grade.bOverride_LocalExposureHighlightContrastScale &&
            Grade.bOverride_LocalExposureShadowContrastScale && Grade.bOverride_AutoExposureBias)
        {
            const float Sun=Coast->DaylightWeight();
            Grade.LocalExposureHighlightContrastScale*=1.f-.2f*Sun;
            Grade.LocalExposureShadowContrastScale*=1.f-.14f*Sun;
            Grade.AutoExposureBias-=.33f*Sun;
#if WITH_EDITOR
            SunWeight=Sun;
            BiasOffset=-.33f*Sun;
            Highlights=Grade.LocalExposureHighlightContrastScale;
            Shadows=Grade.LocalExposureShadowContrastScale;
#endif
        }
    }
    Blocked=false;
    return true;
}
