#include "Horizon.h"
#include "Character/ExplorerCrouch.h"
#include "Driftwood/Dugout.h"
#include "Spindrift.h"
#include "Camera/FreeGazeCamera.h"
#include "Equipment/FieldCamera.h"
#include "Engineering/WindwardWorkshop.h"
#include "Homestead/Homestead.h"
#include "UI/WayfinderHUD.h"
#if __has_include("Engineering/FieldDevices.h")
#include "Engineering/FieldDevices.h"
#endif
#include "CoastField.h"
#include "CompassNative/IslandSketch.h"
#include "Engine/GameInstance.h"
#include "Landscape/LivingLandscape.h"
#include "Verdant/CoveSelection.h"
#include "Verdant/ForestAssets.h"
#include "Verdant/LanternPalette.h"
#include "Verdant/LanternRules.h"
#include "Verdant/WoodlandDisplay.h"
#include "Async/Async.h"
#include "Engine/Canvas.h"
#include "Components/CapsuleComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/GameStateBase.h"
#include "Camera/PlayerCameraManager.h"
#include "HAL/FileManager.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/Paths.h"
#include "Misc/App.h"

namespace
{
// Retain the original offscreen route in its separate slot namespace.
bool CoveReturn()
{
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    const TCHAR* Line=FCommandLine::Get();
    if (!FParse::Param(Line,TEXT("ValleyReturn")) || !FApp::IsUnattended() ||
        FPlatformMisc::GetEnvironmentVariable(TEXT("UNWRITTEN_REVIEW_YIELD")).IsEmpty()) return false;
    for (const TCHAR* Option:{TEXT("WaymarkTest"),TEXT("VerdantGenesis"),TEXT("ValleyCove"),
         TEXT("ValleyFooting"),TEXT("ValleyPilot"),TEXT("ValleyForest"),TEXT("RenderOffscreen"),
         TEXT("ValleyWatershed"),TEXT("ValleyEscarpment"),TEXT("SaveToUserDir")})
        if (!FParse::Param(Line,Option)) return false;
    return true;
#else
    return false;
#endif
}

bool CoveRecipe(const FIslandRecipe& Recipe,uint32 Digest)
{
    return Recipe.Version==Terra::Valley::Recipe && Recipe.Radius==512.f &&
        Recipe.Relief==84.f && Verdant::CoveSelection::Matches(Recipe.Seed,Digest);
}

bool CompatibleForest(const UWaymark& Mark)
{
    const auto& R=Mark.Recipe;
    return Verdant::CoveSelection::ForestMark(Mark.Schema,R.ForestVersion,R.Version,R.Seed,Mark.TerrainDigest,R.BankEdition);
}

bool CoveReady(const AIsland& Island)
{
    if (Island.IsVerdantJourney()) return true;
    if (!CoveReturn() || !CoveRecipe(Island.Recipe,Island.Digest) || Island.AuthoredRevision!=1) return false;
    const auto* Grid=Island.ReadyValley();
    return Grid && Grid->Producer==Terra::Valley::CoveRevision;
}

bool CoveLanding(const FVector& Local)
{
    // This test must also clear the trees that arrive after the ground.
    // Both placement passes reserve the centre of the positive X track.
    return !Local.ContainsNaN() && Local.X>=0. && Local.X<=4800. && FMath::Abs(Local.Y)<=50.;
}

void TraceReturn(const TCHAR* Action,const UWaymark& Mark)
{
    if (!CoveReturn() && !FParse::Param(FCommandLine::Get(),TEXT("CoveMenuReview"))) return;
    UE_LOG(LogTemp,Display,TEXT("VALLEY_RETURN action=%s version=%d id=%s digest=%08x x=%.3f y=%.3f"),
        Action,Mark.Recipe.Version,*Mark.WorldId.ToString(EGuidFormats::Digits),Mark.TerrainDigest,
        Mark.LocalPosition.X,Mark.LocalPosition.Y);
}

AIsland* SoloIsland(AHorizonController* PC)
{
    if (PC->IsProvinceVisit(PC->GetCharacter())) return nullptr;
    if (!PC->IsLocalController() || !PC->GetLocalPlayer() || PC->GetNetMode()!=NM_Standalone || !IsValid(PC->GetCharacter())) return nullptr;
    TActorIterator<AIsland> It(PC->GetWorld());
    return It && It->Ready && It->WorldId.IsValid() && !It->IsShowcase() &&
        (It->Recipe.Version<=Coast::LatestRecipe || CoveReady(**It)) ? *It : nullptr;
}

FName RegionName(UWorld* World)
{
    return FName(*UGameplayStatics::GetCurrentLevelName(World,true));
}

FString Prefix()
{
    if (CoveReturn()) return TEXT("CoveProbe_");
    return FParse::Param(FCommandLine::Get(), TEXT("WaymarkTest")) ? TEXT("Probe_") : TEXT("Waymark_");
}

bool DryFooting(const ACharacter& Walker, const AIsland& Island)
{
    if (!Walker.GetCharacterMovement()->IsMovingOnGround()) return false;
    const FVector P=Walker.GetActorLocation();
    const double Z=P.Z-Island.GetActorLocation().Z;
    if (Z<105.) return false;
    if (Z>240. && !Island.CreekMaterial) return true;
    // Solo saves use the same current waterline as the walker's footfalls.
    const auto Contact=Island.SampleEnvironment(P);
    return Contact.bValid && !Contact.Water.Valid;
}

TArray<FString> WaymarkSlots()
{
    TArray<FString> Slots;
    const FString Folder=FPaths::ProjectSavedDir()/TEXT("SaveGames");
    IFileManager::Get().FindFiles(Slots,*(Folder/(Prefix()+TEXT("*.sav"))),true,false);
    Slots.Sort([](const FString& A,const FString& B){return A>B;});
    return Slots;
}

UWaymark* Capture(AIsland* Island)
{
    UWaymark* Mark = NewObject<UWaymark>();
    Mark->Schema = Island->Recipe.WaymarkSchema();
    Mark->Region = RegionName(Island->GetWorld());
    Mark->AuthoredRevision = Island->AuthoredRevision;
    Mark->WorldId = Island->WorldId;
    Mark->Recipe = Island->Recipe;
    Mark->TerrainDigest = Island->Digest;
    Mark->LanternComparison = Island->LanternComparison;
    return Mark;
}

bool StoreSlot(UWaymark* Mark,const FString& Slot,FString& Last)
{
    if (!Mark || !Verdant::Lantern::Rules::CanSave(Mark->LanternComparison)) return false;
    // Only fresh slots are admitted. The caller constructs names locally; no
    // imported paths and no overwrite on an uncertain or failed readback.
    TArray<uint8> Data;
    if (UGameplayStatics::DoesSaveGameExist(Slot,0) ||
        !UGameplayStatics::SaveGameToMemory(Mark,Data) || Data.Num()>65536 ||
        !UGameplayStatics::SaveDataToSlot(Data,Slot,0)) return false;
    TArray<uint8> Check;
    if (!UGameplayStatics::LoadDataFromSlot(Check,Slot,0) || Check!=Data) return false;
    TraceReturn(TEXT("saved"),*Mark);
    Last = Slot;
    return true;
}
bool Store(UWaymark* Mark,FString& Last)
{
    return StoreSlot(Mark,Prefix()+LexToString(FDateTime::UtcNow().GetTicks())+TEXT("_")+FGuid::NewGuid().ToString(),Last);
}
FString CompassArrivalSlot(const FGuid& Arrival,int64 Stamp)
{
    return Prefix()+LexToString(Stamp)+TEXT("_")+Arrival.ToString();
}
Compass::Creation::IslandRecipe CompassRecipe(const FIslandRecipe& Data)
{
    return {Data.Seed,Data.Radius,Data.Relief,Data.Version,Data.ForestVersion,Data.BankEdition};
}
}

void AWaymarkHUD::Notify(const FString& Message)
{
    Caption = Message;
    HideAt = GetWorld()->GetTimeSeconds() + (Caption.Contains(TEXT("\n")) ? 8.0 : 4.5);
}

void AWaymarkHUD::DrawGusts()
{
    if (!LocalWeather.IsValid())
    {
        TActorIterator<AIsland> It(GetWorld());
        if (!It) return;
        LocalWeather=*It;
    }
    auto* PC=GetOwningPlayerController();
    if (!PC || !PC->PlayerCameraManager || !LocalWeather->Ready) return;
    const auto* Camera=PC->PlayerCameraManager.Get();
    const auto* State=GetWorld()->GetGameState();
    const double Time=State ? State->GetServerWorldTimeSeconds() : GetWorld()->GetTimeSeconds();
    const FVector2D Wind=LocalWeather->WindAt(Time);
    const double Speed=Wind.Size();
    const FVector2D Dir=Wind.GetSafeNormal();
    const FVector Here=PC->GetPawn() && PC->GetViewTarget()==PC->GetPawn()
        ? PC->GetPawn()->GetActorLocation() : Camera->GetCameraLocation();
    const float Scale=FMath::Min(FMath::Clamp(Canvas->ClipY/840.f,1.f,2.f),Canvas->ClipX/330.f);
    const float X=22.f*Scale, Y=22.f*Scale;
    UFont* Font=GEngine->GetMediumFont();
    const FLinearColor Ink(.97f,.95f,.83f);
    const FLinearColor Seafoam(.33f,.87f,.76f);
    DrawRect(FLinearColor(.008f,.021f,.024f,.83f),X,Y,282*Scale,86*Scale);
    DrawText(FString::Printf(TEXT("Mean wind   %.1f m/s"),Speed),Ink,X+40*Scale,Y+9*Scale,Font,Scale);
    if (const auto* OwnerPC=Cast<AHorizonController>(PC))
        DrawText(OwnerPC->KeyLabel(EKeys::J)+TEXT("  Hide"),Ink,X+202*Scale,Y+9*Scale,Font,.9f*Scale);
    if (Speed>.01)
    {
        const double Angle=FMath::Atan2(Dir.Y,Dir.X)-FMath::DegreesToRadians(Camera->GetCameraRotation().Yaw);
        const FVector2D Along(FMath::Sin(Angle),-FMath::Cos(Angle)), Across(-Along.Y,Along.X);
        const FVector2D Mid(X+22*Scale,Y+18*Scale);
        const FVector2D Head=Mid+Along*(9*Scale);
        auto Line=[&](FVector2D A){ DrawLine(A.X,A.Y,Head.X,Head.Y,Seafoam,2*Scale); };
        Line(Mid-Along*(9*Scale));
        Line(Head-(Along+Across)*(5*Scale));
        Line(Head-(Along-Across)*(5*Scale));
    }
    // Three simultaneous samples of the shared gust envelope, not a forecast.
    const TCHAR* Labels[]={TEXT("15 m upwind"),TEXT("Gust here"),TEXT("15 m downwind")};
    for (int32 Index=0;Index<3;++Index)
    {
        const FVector Point=Here+FVector(Dir,0.)*(1500.*(Index-1));
        const float Fraction=Speed>.01 ? LocalWeather->GustAt(Point,Time) : 0.f;
        const float Left=X+(12+Index*88)*Scale;
        DrawText(Labels[Index],Ink,Left,Y+37*Scale,Font,.78f*Scale);
        DrawRect(FLinearColor(.13f,.19f,.20f,.9f),Left,Y+61*Scale,78*Scale,9*Scale);
        if (Fraction>0.f)
            DrawRect(Index==1 ? Ink : Seafoam,Left,Y+61*Scale,78*Scale*Fraction,9*Scale);
    }
}

void AHorizonController::Notify(const FString& Message)
{
    if (auto* Overlay = Cast<AWaymarkHUD>(GetHUD())) Overlay->Notify(Message);
    UE_LOG(LogTemp,Display,TEXT("GENESIS_NOTICE %s"),*Message);
}

// One request owns the handle and the dry numerical result. No actor, mark,
// prior-world buffers, streamable handles or UObjects enter the worker.
struct FWoodlandReturn
{
    TSharedPtr<FStreamableHandle> Assets;
    FGuid Target;
    double Started=FPlatformTime::Seconds();
    TFuture<TSharedPtr<Terra::Valley::World>> Dry;

    // A menu draft borrows nothing from a save. Bind the originating
    // session on the game thread so a late completion cannot switch pawns.
    TWeakObjectPtr<AHorizonController> Traveller;
    TWeakObjectPtr<AIsland> Source;
    TWeakObjectPtr<ACharacter> Walker;
    FGuid Departure;
    uint32 Seed=0,Signature=0;
    bool Submitted=false;

    FWoodlandReturn(TSharedPtr<FStreamableHandle> InAssets,const UWaymark& Mark)
        : Assets(MoveTemp(InAssets)),Target(Mark.WorldId)
    {
        Start({uint32(Mark.Recipe.Seed),Mark.Recipe.Radius,Mark.Recipe.Relief},Mark.TerrainDigest);
    }

    FWoodlandReturn(AHorizonController* PC,AIsland* Land,const Verdant::CoveSelection::FEntry& Entry,TSharedPtr<uint8> Slot)
        : Target(FGuid::NewGuid()),Traveller(PC),Source(Land),Walker(PC->GetCharacter()),Departure(Land->WorldId),Seed(Entry.Seed),Signature(Entry.Digest)
    {
        Start({Seed,512.,84.},Signature,MoveTemp(Slot));
    }

    void Start(Coast::Field Field,uint32 Requested,TSharedPtr<uint8> Slot={})
    {
        Dry=Async(EAsyncExecution::ThreadPool,[Field,Requested,KeepAlive=MoveTemp(Slot)]()
        {
            // A cancelled ticket cannot queue a second background generation
            // while this one still owns the single numerical work slot.
            (void)KeepAlive;
            return MakeShared<Terra::Valley::World>(Verdant::CoveSelection::ForestFor(Field,Requested)).ToSharedPtr();
        });
    }

    TSharedPtr<Terra::Valley::World> Take(const UWaymark& Mark)
    {
        if (!Dry.IsReady() || Mark.WorldId!=Target || !CoveRecipe(Mark.Recipe,Mark.TerrainDigest)) return {};
        auto Grid=Dry.Consume();
        if (!Grid || !Grid->Valid() || Grid->Field.Seed!=uint32(Mark.Recipe.Seed) ||
            Grid->Field.Radius!=Mark.Recipe.Radius || Grid->Field.Relief!=Mark.Recipe.Relief ||
            Grid->Digest!=Mark.TerrainDigest || !Verdant::CoveSelection::MatchesProducer(
                Grid->Field,Mark.Recipe.Version,Grid->Producer,Grid->Digest)) return {};
        return Grid;
    }
};

bool AIsland::Visit(const UWaymark& Destination, ACharacter* Walker, bool& Fallback,FWoodlandReturn* Pending)
{
    if (!Walker || ExplorerCrouch::Lowered(Walker) || Cast<ADugout>(Walker->GetAttachParentActor()) || GetNetMode()!=NM_Standalone ||
        !HasAuthority() || !CompatibleForest(Destination) ||
        (Destination.Recipe.ForestVersion && (TreeCover!=.64f || !Verdant::Wildwood::NewStand())) ||
        Destination.AuthoredRevision!=AuthoredRevision || Destination.Region!=RegionName(GetWorld()) ||
        !Destination.WorldId.IsValid() || Destination.Recipe.Version<1 ||
        // One live world cannot simultaneously identify two signed surveys.
        (Ready && WorldId==Destination.WorldId && Destination.Recipe.Version==Terra::Valley::Recipe &&
         (Digest!=Destination.TerrainDigest || Recipe.ForestVersion!=Destination.Recipe.ForestVersion ||
          Recipe.BankEdition!=Destination.Recipe.BankEdition)) ||
        (Destination.Recipe.Version==Terra::Valley::Recipe &&
         Verdant::CoveSelection::ForestSeed(uint32(Destination.Recipe.Seed)) &&
         (!(TreeCover>0.f) || !Spruce || !Boulder)) ||
        (Destination.Recipe.Version>Coast::LatestRecipe &&
            (AuthoredRevision!=1 || Destination.Region!=FName(TEXT("L_Windward")) ||
             !CoveRecipe(Destination.Recipe,Destination.TerrainDigest) ||
             (CoveReturn() && !CoveLanding(Destination.LocalPosition)))) ||
        !FMath::IsWithinInclusive(Destination.Recipe.Radius,256.f,1024.f) ||
        !FMath::IsWithinInclusive(Destination.Recipe.Relief,10.f,150.f)) return false;
    auto* Homes=FindComponentByClass<UHomestead>();
    if (!Homes || Homes->NeedsSave() || Destination.HomeData.Num()>8192) return false;
    if (AHorizonController::FieldTrial())
        if (auto* Kit=Walker->FindComponentByClass<UFieldCamera>()) Kit->Interrupt();
    if (auto* Gaze=UFreeGazeCamera::Find(Cast<APlayerController>(Walker->GetController())))
        Gaze->Discontinuity();
    const bool PreviousLantern=LanternComparison;
    if (Destination.LanternComparison && (!Verdant::Lantern::Rules::Control(Destination.Recipe.Seed,Destination.TerrainDigest,Destination.Recipe.ForestVersion,Destination.Recipe.BankEdition) || (!LanternComparison && !Verdant::Lantern::Validate()))) return false;
    const FIslandRecipe Previous=Recipe;
    const FGuid PreviousWorld=WorldId;
    const uint32 PreviousDigest=Digest;
    // Only the first schema's fresh arrival marks lacked a grid digest. Version 1
    // uses the original quantized grid to validate these before travel.
    const uint32 Expected = Destination.TerrainDigest==0 && Destination.LocalPosition.IsZero()
        ? RecipeDigest(Destination.Recipe) : Destination.TerrainDigest;
    const bool Reuse = Ready && LanternComparison==Destination.LanternComparison && WorldId==Destination.WorldId && Expected==Digest &&
        Recipe.ForestVersion==Destination.Recipe.ForestVersion && Recipe.BankEdition==Destination.Recipe.BankEdition &&
        Recipe.Seed==Destination.Recipe.Seed && Recipe.Version==Destination.Recipe.Version &&
        Recipe.Radius==Destination.Recipe.Radius && Recipe.Relief==Destination.Recipe.Relief;
    const bool ChangingValley=Previous.Version==Terra::Valley::Recipe ||
        Destination.Recipe.Version==Terra::Valley::Recipe;
    auto Rebuild=[&](const FIslandRecipe& Next,const FGuid& Id,uint32 Terrain,FWoodlandReturn* Arrival=nullptr)
    {
        // The generator captures its owner when Build starts. The prior
        // stand must also release its bodies before the landing sweep.
        if (ChangingValley)
        {
            if (auto* Layer=GetWorld()->GetSubsystem<ULivingLandscape>()) Layer->ReleaseIsland(*this);
            WorldId=Id;
        }
        Recipe=Next;
        // Only the requested landing can consume the draft. Rollback always rebuilds.
        Build(false,Arrival ? Arrival->Take(Destination) : nullptr,Terrain);
    };
    if (auto* PC=Cast<APlayerController>(Walker->GetController()))
    {
        if (auto* HUD=Cast<AWayfinderHUD>(PC->GetHUD())) HUD->CancelConstruction();
        if (auto* Builder=PC->FindComponentByClass<UHomeBuilder>()) Builder->Cancel();
    }
    const auto PreviousHomes=Homes->State();
    if (!Homes->ClearForTravel()) return false;
    // Only the outgoing session's boat can be suspended. A continue
    // into this same world must still respect its occupied water.
    auto* Moorings=GetWorld()->GetSubsystem<UDriftwoodTrial>();
    TWeakObjectPtr<ADugout> Outgoing=!Reuse && Moorings ? Moorings->Moored() : nullptr;
    const bool Blocking=Outgoing.IsValid() && Outgoing->GetActorEnableCollision();
    if (Blocking) Outgoing->SetActorEnableCollision(false);
    LanternComparison=Destination.LanternComparison;
    if (!Reuse) Rebuild(Destination.Recipe,Destination.WorldId,Expected,Pending);
    auto Restore = [&]()
    {
        Homes->ClearForTravel();
        WorldId=PreviousWorld;
        LanternComparison=PreviousLantern;
        if (!Reuse) Rebuild(Previous,PreviousWorld,PreviousDigest);
        Homes->Replace(PreviousHomes);
        if (Blocking && Outgoing.IsValid()) Outgoing->SetActorEnableCollision(true);
        ensureMsgf(Homes->CollisionReady(),TEXT("Failed to restore structure collision after travel"));
        return false;
    };
    if (!Ready || Digest!=Expected || (Recipe.Version==Terra::Valley::Recipe && !CoveReady(*this)))
        return Restore();
    WorldId=Destination.WorldId;
    if (!Homes->Restore(WorldId,Destination.HomeData)) return Restore();
    FVector Target;
    // A new Cove first lands at the protected origin. FinishCove reuses
    // this same sweep after the physical stand is registered.
    const bool Staging=IsVerdantJourney() && !Reuse;
    const FVector Local=Staging ? FVector::ZeroVector : Destination.LocalPosition;
    FCollisionQueryParams Params;
    Params.AddIgnoredActor(Walker);
    // The landing hoist is session equipment, never saved geography.
    // Only the sky-to-floor query may look through the beam. Still reject
    // any restored capsule that overlaps a real upright or deck.
    FCollisionQueryParams FloorParams=Params;
    if (AHorizonController::GrappleTrial())
        for (auto* Part:GetComponentsByTag(UPrimitiveComponent::StaticClass(),TEXT("TetherLandingHoist")))
            FloorParams.AddIgnoredComponent(CastChecked<UPrimitiveComponent>(Part));
    Fallback=false;
    auto Place = [&](FVector XY)
    {
        const FVector Origin=GetActorLocation()+FVector(XY.X,XY.Y,0.);
        FHitResult Hit;
        const bool Inside=!Destination.HomeData.IsEmpty() && !Fallback && !Staging &&
            FMath::IsWithinInclusive(XY.Z,50.,25000.);
        const double StartZ=Inside ? XY.Z : 25000.;
        if (!GetWorld()->LineTraceSingleByChannel(Hit,Origin+FVector(0,0,StartZ),Origin,ECC_Visibility,FloorParams)
            || (Hit.GetComponent()!=Surface && !Homes->Floor(Hit.GetComponent())) || Hit.ImpactNormal.Z<.74 || Hit.ImpactPoint.Z<Origin.Z+10.) return false;
        Target=Hit.ImpactPoint+FVector(0,0,112);
        float Radius=43.f, Half=99.f;
        if (IsVerdantJourney())
        {
            const auto* Capsule=Walker->GetCapsuleComponent();
            Radius=FMath::Max(Radius,Capsule->GetScaledCapsuleRadius());
            Half=FMath::Max(Half,Capsule->GetScaledCapsuleHalfHeight());
            const auto Contact=SampleEnvironment(Target);
            if (!Contact.bValid || Contact.Water.Valid) return false;
        }
        return !GetWorld()->OverlapBlockingTestByChannel(Target,FQuat::Identity,ECC_Pawn,
            FCollisionShape::MakeCapsule(Radius,Half),Params);
    };
    if (Local.ContainsNaN() || Local.Size2D()>=Recipe.Radius*98. || !Place(Local))
    {
        Fallback=true;
        bool Found=Place(FVector::ZeroVector);
        if (!Destination.HomeData.IsEmpty())
            for (int I=0;I<16 && !Found;++I)
                Found=Place(FRotator(0.,45.*I,0.).Vector()*(I<8 ? 500. : 1000.));
        if (!Found) return Restore();
    }
    if (!Walker->TeleportTo(Target,Walker->GetActorRotation())) return Restore();
    if (Outgoing.IsValid()) Outgoing->Destroy();
    Walker->GetCharacterMovement()->StopMovementImmediately();
    if (auto* Spray=ShoreSpray.Get()) Spray->CancelFootfall(*Walker);
    ShoreTracks.Remove(Walker);
#if __has_include("Engineering/FieldDevices.h")
    if (!Reuse)
        if (auto* OwnerPC=Cast<APlayerController>(Walker->GetController())) FFieldDevices::Retire(*OwnerPC);
#endif
    WorldId=Destination.WorldId;
    if (!Reuse)
        if (auto* Board=GetWorld()->GetSubsystem<UWindwardWorkshop>()) Board->RecheckSite();
    if (!Staging) TraceReturn(Fallback ? TEXT("fallback") : TEXT("visited"),Destination);
    return true;
}

FLocalWalkState AHorizonController::LocalWalkState() const
{
    FLocalWalkState Result;
    if (!IsLocalController() || !GetLocalPlayer() || !GetWorld()) return Result;
    Result.bLocal=true;
    Result.bSolo=GetNetMode()==NM_Standalone;
    Result.bJourneySucceeded=JourneySucceeded;
    Result.JourneyMessage=LastJourneyMessage;
    Result.CooldownSeconds=FMath::Max(0.,NextVisit-GetWorld()->GetRealTimeSeconds());
    if (const auto* Overlay=Cast<AWaymarkHUD>(GetHUD()))
        Result.bCleanView=Overlay->CleanView || Overlay->CaptureFrame==GFrameCounter;
    const ACharacter* Walker=GetCharacter();
    TActorIterator<AIsland> It(GetWorld());
    if (!It) return Result;
    Result.bShowcase=It->IsShowcase();
    Result.bReady=It->Ready && It->WorldId.IsValid() && IsValid(Walker);
    if (!Result.bReady) return Result;
    Result.bSprinting=Sprinting;
    Result.bFirstPerson=FirstPerson && Current.Get()==Walker && GetViewTarget()==Walker;
    Result.bWaymarks=Result.bSolo && !Result.bShowcase && !IsProvinceVisit(Walker);
    Result.bCanSave=!(*It)->LanternComparison && !CoveDestination && Result.bWaymarks && Result.CooldownSeconds<=0.f && DryFooting(*Walker,**It);
    return Result;
}

void AHorizonController::JourneyResult(const FString& Message, bool Success)
{
    LastJourneyMessage=Message;
    JourneySucceeded=Success;
    Notify(Message);
}

TArray<FWaymarkRow> AHorizonController::WaymarkPage(int32 Offset, int32 Count) const
{
    TArray<FWaymarkRow> Rows;
    if (Offset<0 || Count<=0 || !LocalWalkState().bWaymarks) return Rows;
    const auto Slots=WaymarkSlots();
    if (!Slots.IsValidIndex(Offset)) return Rows;
    const int32 Size=FMath::Min3(Count,12,Slots.Num()-Offset);
    Rows.Reserve(Size);
    for (int32 Index=Offset; Index<Offset+Size; ++Index)
    {
        FWaymarkRow& Row=Rows.AddDefaulted_GetRef();
        Row.Number=Index+1;
        Row.SlotId=FPaths::GetBaseFilename(Slots[Index]);
        Row.SavedUtc=IFileManager::Get().GetTimeStamp(*(FPaths::ProjectSavedDir()/TEXT("SaveGames")/Slots[Index]));
    }
    return Rows;
}

void AHorizonController::OpenWaymark(const FString& SlotId)
{
    ReadWaymark(false,&SlotId);
}

void AHorizonController::SaveWaymark()
{
    if (GetCharacter() && Cast<ADugout>(GetCharacter()->GetAttachParentActor()))
    { JourneyResult(TEXT("Step ashore before saving or travelling.")); return; }
    if (CoveDestination) { JourneyResult(TEXT("Finishing your landing.")); return; }
    AIsland* Island=SoloIsland(this);
    if (!Island) { JourneyResult(TEXT("Saving is available in solo play.")); return; }
    if (Island->LanternComparison) { JourneyResult(TEXT("This comparison does not save. Earlier journeys stay intact.")); return; }
    if (const auto* Foot=Cast<UPrimitiveComponent>(GetCharacter()->GetMovementBaseObject()); Foot && Foot->ComponentHasTag(TEXT("TetherLandingHoist")))
    { JourneyResult(TEXT("Step off the lift onto dry ground to save.")); return; }
    if (!DryFooting(*GetCharacter(),*Island))
    { JourneyResult(TEXT("Find dry ground to save.")); return; }
    if (GetWorld()->GetRealTimeSeconds()<NextVisit) { JourneyResult(TEXT("Give the journey a moment.")); return; }
    NextVisit=GetWorld()->GetRealTimeSeconds()+.75;
    UWaymark* Mark=Capture(Island);
    if (!BookmarkReel(*Mark)) { JourneyResult(TEXT("Check your reel before saving.")); return; }
    auto* Homes=Island->FindComponentByClass<UHomestead>();
    if (!Homes || !Homes->Store(Mark->HomeData))
    { JourneyResult(TEXT("Construction could not be saved. Earlier saves kept.")); return; }
    Mark->LocalPosition=GetCharacter()->GetActorLocation()-Island->GetActorLocation();
    if (CoveReturn() && Island->Recipe.Version==Terra::Valley::Recipe && !CoveLanding(Mark->LocalPosition))
    { JourneyResult(TEXT("Return to the opening path for this valley test.")); return; }
    Mark->View=GetControlRotation();
    const bool Saved=Store(Mark,LastSlot);
    if (Saved) Homes->MarkSaved();
    JourneyResult(Saved ? FString::Printf(TEXT("Waymark saved\nPress %s to return here."),*KeyLabel(EKeys::L)) : TEXT("Could not verify save. Earlier saves kept."),Saved);
}

bool AHorizonController::CanExploreCove() const
{
    TActorIterator<AIsland> It(GetWorld());
    const auto* Island=It ? *It : nullptr;
    return Island && !Island->LanternComparison && Island->Ready && Island->AuthoredRevision==1 && Island->NewWorldVersion==7 &&
        !Island->IsShowcase() && GetNetMode()==NM_Standalone && IsLocalController() &&
        RegionName(GetWorld())==FName(TEXT("L_Windward")) && !CoveDestination &&
        !FParse::Param(FCommandLine::Get(),TEXT("VerdantGenesis")) &&
        !FParse::Param(FCommandLine::Get(),TEXT("HomesteadTrial")) &&
        !FParse::Param(FCommandLine::Get(),TEXT("IngenuityField"));
}

TSharedPtr<FWoodlandReturn> AHorizonController::PrepareWoodland(ECoveRoute Route)
{
    check(IsInGameThread());
    if ((Route!=ECoveRoute::Wildwood && Route!=ECoveRoute::WildwoodLantern && Route!=ECoveRoute::Riverbank && Route!=ECoveRoute::Corrie && Route!=ECoveRoute::Ridge) || !CanExploreCove()) return {};
    auto* Land=SoloIsland(this);
    if (!Land || GetWorld()->GetRealTimeSeconds()<NextVisit) return {};
    if (const auto* Homes=Land->FindComponentByClass<UHomestead>(); Homes && Homes->NeedsSave()) return {};
    static TWeakPtr<uint8> InFlight;
    if (InFlight.IsValid()) return {};
    TSharedPtr<uint8> Slot=MakeShared<uint8>(0);
    InFlight=Slot;
    const auto& Entry=Route==ECoveRoute::Corrie ? Verdant::CoveSelection::Corrie :
        Route==ECoveRoute::Ridge ? Verdant::CoveSelection::Ridge : Verdant::CoveSelection::Wildwood;
    auto Ticket=MakeShared<FWoodlandReturn>(this,Land,Entry,MoveTemp(Slot));
    UE_LOG(LogTemp,Display,TEXT("WILDWOOD_ENTRY requested=1"));
    return Ticket;
}

bool AHorizonController::PreparingWoodland(const FWoodlandReturn& Draft) const
{
    return Draft.Traveller.Get()==this && !Draft.Submitted && Draft.Walker.Get()==GetCharacter() && Draft.Source.IsValid() &&
        Draft.Source->WorldId==Draft.Departure && !Draft.Dry.IsReady() &&
        FPlatformTime::Seconds()-Draft.Started<2.;
}

void AHorizonController::ExploreCove(ECoveRoute Route,FWoodlandReturn* Draft)
{
    if (ExplorerCrouch::Lowered(GetCharacter()))
    {
        ExplorerCrouch::Cancel(GetCharacter());
        JourneyResult(TEXT("Stand clear of cover, then try the journey again."));
        return;
    }
    if (GetCharacter() && Cast<ADugout>(GetCharacter()->GetAttachParentActor()))
    { JourneyResult(TEXT("Step ashore before saving or travelling.")); return; }
    auto* Island=SoloIsland(this);
    if (!Island || !CanExploreCove()) { JourneyResult(TEXT("The cove is unavailable in this world.")); return; }
    if (const auto* Homes=Island->FindComponentByClass<UHomestead>(); Homes && Homes->NeedsSave())
    { JourneyResult(TEXT("Save your construction changes before leaving.")); return; }
    if (GetWorld()->GetRealTimeSeconds()<NextVisit) { JourneyResult(TEXT("Give the journey a moment.")); return; }
    const double Requested=Draft ? Draft->Started : FPlatformTime::Seconds();
    auto* Mark=Capture(Island);
    if (!BookmarkReel(*Mark)) { JourneyResult(TEXT("Check your reel before saving.")); return; }
    Mark->WorldId=Draft ? Draft->Target : FGuid::NewGuid();
    Mark->Recipe.Version=Terra::Valley::Recipe;
    Mark->Recipe.Radius=512.f;
    Mark->Recipe.Relief=84.f;
    using namespace Verdant::CoveSelection;
    const FEntry* Entry=nullptr;
    switch (Route)
    {
    case ECoveRoute::Cove: Entry=&Published; break;
    case ECoveRoute::Birch: Entry=&Birch; break;
    case ECoveRoute::Bluff: Entry=&Bluff; break;
    case ECoveRoute::Shelf: Entry=&Shelf; break;
    case ECoveRoute::Sound: Entry=&Sound; break;
    case ECoveRoute::Gorge: Entry=&Gorge; break;
    case ECoveRoute::Corrie: Entry=&Verdant::CoveSelection::Corrie; break;
    case ECoveRoute::Riverbank:
    case ECoveRoute::WildwoodLantern:
    case ECoveRoute::Wildwood: Entry=&Verdant::CoveSelection::Wildwood; break;
    case ECoveRoute::Ridge: Entry=&Verdant::CoveSelection::Ridge; break;
    default: JourneyResult(TEXT("Unknown valley. Staying here.")); return;
    }
    if (Draft)
    {
        if (Draft->Submitted || Draft->Traveller.Get()!=this ||
            Draft->Source.Get()!=Island || !Draft->Walker.IsValid() || Draft->Walker.Get()!=GetCharacter() ||
            Draft->Departure!=Island->WorldId || Draft->Seed!=Entry->Seed || Draft->Signature!=Entry->Digest ||
            !Draft->Target.IsValid() || !Verdant::CoveSelection::ForestSeed(Entry->Seed))
        {
            JourneyResult(TEXT("Your departure changed. Choose the valley again."));
            return;
        }
        Draft->Submitted=true;
        UE_LOG(LogTemp,Display,TEXT("WILDWOOD_ENTRY ready=%d elapsed_ms=%.3f"),int(Draft->Dry.IsReady()),
            1000.*(FPlatformTime::Seconds()-Draft->Started));
    }
    Mark->Recipe.ForestVersion=ForestSeed(Entry->Seed) && Island->TreeCover==.64f &&
        Verdant::Wildwood::NewStand() ?
        (Verdant::Wildwood::ReviewLayer(TEXT("WoodlandBelt")) ? 1 : 2) : 0;
    Mark->Recipe.BankEdition=Mark->Recipe.ForestVersion==2 && Entry==&Verdant::CoveSelection::Wildwood &&
        (Route==ECoveRoute::Riverbank || Verdant::Wildwood::ReviewLayer(TEXT("WoodlandBankStand"))) ? 1 : 0;
    if (Route==ECoveRoute::Riverbank && (!Mark->Recipe.BankEdition || !Verdant::Wildwood::WoodyBanks() ||
        !Verdant::Wildwood::ShowMidstory()))
    { JourneyResult(TEXT("Riverbank forest unavailable. Staying here.")); return; }
    Mark->LanternComparison=Route==ECoveRoute::WildwoodLantern;
    if (Mark->LanternComparison && (Mark->Recipe.ForestVersion!=2 || Mark->Recipe.BankEdition!=0 || !Verdant::Lantern::Available()))
    { JourneyResult(TEXT("Lantern Hollow artwork is unavailable for this Wildwood revision. Staying here.")); return; }
    Mark->Schema=Mark->Recipe.WaymarkSchema();
    Mark->Recipe.Seed=int32(Entry->Seed);
    const auto* Place=Verdant::CoveSelection::Name(Mark->Recipe.Seed,Entry->Digest,Mark->Recipe.BankEdition);
    // Visit rebuilds and verifies this exact geography before saving.
    Mark->TerrainDigest=Entry->Digest;
    WoodlandInputTarget.Invalidate();
    WoodlandRequestTime=Requested;
    WoodlandRestoring=false;
    bool Fallback=false;
    if (!Island->Visit(*Mark,GetCharacter(),Fallback,Draft))
    { JourneyResult(FString::Printf(TEXT("No safe landing in %s. Staying here."),Place)); return; }
    SetControlRotation(FRotator::ZeroRotator);
    AwaitCove(Mark);
    if (Mark->LanternComparison)
    { JourneyResult(TEXT("Wildwood - Lantern Hollow. Comparison only; no journey saved."),true); return; }
    JourneyResult(Store(Mark,LastSlot) ? FString::Printf(TEXT("%s arrival saved. Return to the world to finish landing."),Place)
        : FString::Printf(TEXT("Arrived at %s. Save failed. Earlier waymarks kept."),Place),true);
}

void AHorizonController::AwaitCove(UWaymark* Mark)
{
    CoveDestination=Mark;
    CoveWalker=GetCharacter();
    LandingStarted=GetWorld()->GetTimeSeconds();
    CoveWalker->GetCharacterMovement()->DisableMovement();
}

bool AHorizonController::AwaitingMeadowView(const FGuid& Id) const
{
    // A saved valley remains in the old view during the asynchronous read.
    // Skip the landing frame too, before the camera manager has caught up.
    return (CoveDestination && !ReturningForest && CoveDestination->WorldId==Id) ||
        (MeadowLandingFrame==GFrameCounter && MeadowLandingId==Id);
}

void AHorizonController::FinishCove()
{
    auto* Island=SoloIsland(this);
    auto* Walker=CoveWalker.Get();
    if (ReturningForest)
    {
        // Only a fresh dry field can overlap asset loading. Visit still
        // performs the signed river, registration and landing checks.
        const bool Same=Island && Island==DepartureIsland.Get() && Island->WorldId==DepartureId &&
            Walker && Walker==GetCharacter() && Island->AuthoredRevision==CoveDestination->AuthoredRevision;
        // Asset streaming and the dry field run on wall time. A fixed-rate
        // world can finish a simulated second before either worker does.
        const bool Resident=ReturningForest->Assets->HasLoadCompleted();
        const double Elapsed=FPlatformTime::Seconds()-ReturningForest->Started;
        if (Same && ((!Resident && Elapsed<1.) || (!ReturningForest->Dry.IsReady() && Elapsed<2.))) return;
        // Retain both the asset handle and the reflected mark through Visit.
        // The successful path hands the mark to the existing body gate.
        auto Pending=MoveTemp(ReturningForest);
        DepartureIsland.Reset();
        DepartureId.Invalidate();
        if (!Same)
        {
            CoveDestination=nullptr;
            CoveWalker.Reset();
            JourneyResult(TEXT("The journey changed. Choose the save again."));
            return;
        }
        UE_LOG(LogTemp,Display,TEXT("WILDWOOD_RETURN resident=%d wait_ms=%.2f"),int(Resident),Elapsed*1000.);
        UE_LOG(LogTemp,Display,TEXT("WILDWOOD_DRAFT ready=%d elapsed_ms=%.2f"),int(Pending->Dry.IsReady()),Elapsed*1000.);
        CompleteWaymark(Island,CoveDestination.Get(),true,0,0,Pending.Get());
        return;
    }
    auto* Layer=GetWorld()->GetSubsystem<ULivingLandscape>();
    const bool Same=Walker && GetCharacter()==Walker && Island && Island->IsVerdantJourney() &&
        Island->WorldId==CoveDestination->WorldId;
    const double Elapsed=GetWorld()->GetTimeSeconds()-LandingStarted;
    const auto Bodies=Same && Layer ? Layer->CoveBodies(*Island) : TOptional<bool>(false);
    if (!Bodies.IsSet() && Elapsed<20.) return;
    if (!Bodies.IsSet()) Layer->CancelCoveBodies(*Island);
    bool Fallback=false;
    const bool Placed=Same && Bodies.Get(false) && Island->Visit(*CoveDestination,Walker,Fallback);
    WoodlandInputTarget.Invalidate();
    if (Placed && WoodlandRestoring) ReelEquipment=CoveDestination->Reel;
    if (Placed && !Fallback && Island->Recipe.ForestVersion==2 && Island->IsWildwood())
    {
        WoodlandInputTarget=Island->WorldId;
        UE_LOG(LogTemp,Display,TEXT("WOODLAND_LANDED id=%s restore=%d elapsed_ms=%.3f"),
            *WoodlandInputTarget.ToString(EGuidFormats::Digits),int(WoodlandRestoring),1000.*(FPlatformTime::Seconds()-WoodlandRequestTime));
    }
    if (Same)
    {
        MeadowLandingFrame=GFrameCounter;
        MeadowLandingId=Island->WorldId;
    }
    if (Walker && Walker->GetCharacterMovement()->MovementMode==MOVE_None)
        Walker->GetCharacterMovement()->SetMovementMode(MOVE_Falling);
    CoveDestination=nullptr;
    CoveWalker.Reset();
    UE_LOG(LogTemp,Display,TEXT("VERDANT_ARRIVAL placed=%d fallback=%d wait_s=%.3f"),int(Placed),int(Fallback),Elapsed);
    if (Same)
        JourneyResult(!Placed ? TEXT("Forest unavailable. Stayed at the valley entrance.") :
            Fallback ? TEXT("Waymark obstructed. Moved to the valley entrance.") : Island->LanternComparison ? TEXT("Wildwood \u2014 Lantern Hollow (no save)") : Verdant::CoveSelection::Name(Island->Recipe.Seed,Island->Digest,Island->Recipe.BankEdition),Placed);
}

void AHorizonController::NewIsland()
{
    if (auto* Active=SoloIsland(this); Active && Active->LanternComparison)
    { JourneyResult(TEXT("Return to Windward to begin a saved journey.")); return; }
    if (ExplorerCrouch::Lowered(GetCharacter()))
    {
        ExplorerCrouch::Cancel(GetCharacter());
        JourneyResult(TEXT("Stand clear of cover, then try the journey again."));
        return;
    }
    if (GetCharacter() && Cast<ADugout>(GetCharacter()->GetAttachParentActor()))
    { JourneyResult(TEXT("Step ashore before saving or travelling.")); return; }
    if (CoveDestination) { JourneyResult(TEXT("Finishing your landing.")); return; }
    AIsland* Island=SoloIsland(this);
    if (!Island) { JourneyResult(TEXT("New islands are available in solo play.")); return; }
    if (const auto* Homes=Island->FindComponentByClass<UHomestead>(); Homes && Homes->NeedsSave())
    { JourneyResult(TEXT("Save your construction changes before leaving.")); return; }
    if (GetWorld()->GetRealTimeSeconds()<NextVisit) { JourneyResult(TEXT("Give the journey a moment.")); return; }
    NextVisit=GetWorld()->GetRealTimeSeconds()+1.;
    UWaymark* Mark=Capture(Island);
    if (!BookmarkReel(*Mark)) { JourneyResult(TEXT("Check your reel before saving.")); return; }
    Mark->WorldId=FGuid::NewGuid();
    Mark->Recipe.Version=FMath::Clamp(Island->NewWorldVersion,1,Coast::LatestRecipe);
    Mark->Recipe.ForestVersion=0;
    Mark->Recipe.BankEdition=0;
    Mark->Schema=1;
    Mark->Recipe.Seed=int32(Mark->WorldId.A);
    Mark->TerrainDigest=AIsland::RecipeDigest(Mark->Recipe);
    bool Fallback=false;
    if (!Store(Mark,LastSlot)) { JourneyResult(TEXT("Unable to save a new island. Staying here.")); return; }
    if (!Island->Visit(*Mark,GetCharacter(),Fallback)) { JourneyResult(TEXT("No safe landing. Staying here.")); return; }
    SetControlRotation(FRotator(0.,0.,0.));
    JourneyResult(FString::Printf(TEXT("New island saved\n%s  Save here     %s  Earlier waymark"),*KeyLabel(EKeys::K),*KeyLabel(EKeys::F5)),true);
}

bool AHorizonController::CompassIslandSource(FGuid& Source,int32& Version,AIsland** SourceActor)
{
    if(!IsInGameThread()||!GetGameInstance()||GetGameInstance()->GetNumLocalPlayers()!=1||CoveDestination)return false;
    auto* Island=SoloIsland(this);
    if(!Island||Island->LanternComparison||!Island->HasAuthority()||!GetCharacter()||ExplorerCrouch::Lowered(GetCharacter())||
        Cast<ADugout>(GetCharacter()->GetAttachParentActor()))return false;
    const auto* Homes=Island->FindComponentByClass<UHomestead>();if(!Homes||Homes->NeedsSave())return false;
    Source=Island->WorldId;Version=FMath::Clamp(Island->NewWorldVersion,1,Coast::LatestRecipe);
    if(SourceActor)*SourceActor=Island;return true;
}
bool AHorizonController::CompassIslandReceipt(const FGuid& Arrival,int64 Stamp,const FIslandRecipe& Data,uint32 Terrain,FString& Slot)
{
    Slot.Reset();
    if(!IsInGameThread()||!IsLocalController()||!GetLocalPlayer()||GetNetMode()!=NM_Standalone||
        !GetGameInstance()||GetGameInstance()->GetNumLocalPlayers()!=1||!Arrival.IsValid()||Stamp<=0||!Terrain||
        !CompassNative::IslandCreation::Valid(CompassRecipe(Data)))return false;
    const FString Expected=CompassArrivalSlot(Arrival,Stamp);
    const FString File=FPaths::ProjectSavedDir()/TEXT("SaveGames")/(Expected+TEXT(".sav"));
    const int64 Size=IFileManager::Get().FileSize(*File);
    TArray<uint8> Bytes;
    if(Size<=0||Size>65536||!UGameplayStatics::LoadDataFromSlot(Bytes,Expected,0)||Bytes.Num()!=Size)return false;
    const auto* Record=Cast<UWaymark>(UGameplayStatics::LoadGameFromMemory(Bytes));
    const auto* Land=SoloIsland(this);
    if(!Land||Land->LanternComparison||!Record||Record->LanternComparison||Record->AuthoredRevision!=Land->AuthoredRevision||Record->WorldId!=Arrival||Record->Schema!=1||Record->TerrainDigest!=Terrain||
        Record->Region!=RegionName(GetWorld())||!Record->HomeData.IsEmpty()||!Record->LocalPosition.IsZero()||
        !CompassNative::IslandCreation::ExactRecipe(CompassRecipe(Record->Recipe),CompassRecipe(Data)))return false;
    Slot=Expected;return true;
}
bool AHorizonController::CreateCompassIsland(const FGuid& Source,const FGuid& Arrival,int64 Stamp,const FIslandRecipe& Data,
    uint32 Terrain,FString& Slot,FString& Note,bool& Entered)
{
    Slot.Reset();Entered=false;Note=TEXT("No world created. Original journey unchanged.");
    FGuid CurrentSource;int32 Version=0;
    // Admission is repeated at the save boundary, not just when opening the page.
    if(!CompassIslandSource(CurrentSource,Version)||CurrentSource!=Source||!Arrival.IsValid()||Arrival==Source||
        Stamp<=0||Stamp>FDateTime::UtcNow().GetTicks()||Data.Version!=Version||
        !CompassNative::IslandCreation::Valid(CompassRecipe(Data))||!Terrain||
        GetWorld()->GetRealTimeSeconds()<NextVisit)
    { Note=TEXT("The owner, journey, recipe or landing state changed. Reopen creation and try again.");return false; }
    const FString Expected=CompassArrivalSlot(Arrival,Stamp);
    if(UGameplayStatics::DoesSaveGameExist(Expected,0))
    {
        const bool Exact=CompassIslandReceipt(Arrival,Stamp,Data,Terrain,Slot);
        Note=Exact?TEXT("That arrival is already saved. Open it from the Journal; no duplicate was made."):
            TEXT("Arrival slot exists without an exact receipt. Original records preserved; no retry overwrite.");
        return Exact;
    }
    AIsland* Island=SoloIsland(this);
    if(!Island||AIsland::RecipeDigest(Data)!=Terrain){Note=TEXT("The generator no longer matches the reviewed terrain. Nothing saved.");return false;}
    UWaymark* Mark=Capture(Island);
    if(!BookmarkReel(*Mark)){Note=TEXT("Check your reel before starting a new journey.");return false;}
    Mark->WorldId=Arrival;Mark->Recipe=Data;Mark->Schema=1;Mark->TerrainDigest=Terrain;
    NextVisit=GetWorld()->GetRealTimeSeconds()+1.;
    FString Written;
    if(!StoreSlot(Mark,Expected,Written)||!CompassIslandReceipt(Arrival,Stamp,Data,Terrain,Slot))
    {Note=TEXT("Arrival save not confirmed. Existing waymarks preserved; do not overwrite or repeat this operation.");return false;}
    // Only after a durable unique arrival has been confirmed does the actual
    // native world owner attempt collision-tested travel with its rollback path.
    bool Fallback=false;
    Entered=Island->Visit(*Mark,GetCharacter(),Fallback);
    if(Entered)
    {
        LastSlot=Slot;SetControlRotation(FRotator(0.,0.,0.));
        Note=TEXT("New island saved and entered. Earlier journeys remain in your Journal.");
    }
    else Note=TEXT("New arrival saved, but no safe landing was confirmed. The original journey was restored; the arrival can be reopened from the Journal.");
    JourneyResult(Note,Entered);return true;
}

void AHorizonController::ContinueWalk() { ReadWaymark(false); }
void AHorizonController::EarlierWalk()
{
    if (EarlierHeld) return;
    EarlierHeld=true;
    ReadWaymark(true);
}

void AHorizonController::ReadWaymark(bool Earlier, const FString* Selected)
{
    if (auto* Active=SoloIsland(this); Active && Active->LanternComparison)
    { JourneyResult(TEXT("Return to Windward to open a saved journey.")); return; }
    if (ExplorerCrouch::Lowered(GetCharacter()))
    {
        ExplorerCrouch::Cancel(GetCharacter());
        JourneyResult(TEXT("Stand clear of cover, then try the journey again."));
        return;
    }
    if (GetCharacter() && Cast<ADugout>(GetCharacter()->GetAttachParentActor()))
    { JourneyResult(TEXT("Step ashore before saving or travelling.")); return; }
    if (CoveDestination) { JourneyResult(TEXT("Finishing your landing.")); return; }
    AIsland* Island=SoloIsland(this);
    if (!Island) { JourneyResult(TEXT("Continue is available in solo play.")); return; }
    if (const auto* Homes=Island->FindComponentByClass<UHomestead>(); Homes && Homes->NeedsSave())
    { JourneyResult(TEXT("Save your construction changes before leaving.")); return; }
    if (GetWorld()->GetRealTimeSeconds()<NextVisit) { JourneyResult(TEXT("Give the journey a moment.")); return; }
    const double Requested=FPlatformTime::Seconds();
    NextVisit=GetWorld()->GetRealTimeSeconds()+.75;
    const auto Slots=WaymarkSlots();
    const FString Folder=FPaths::ProjectSavedDir()/TEXT("SaveGames");
    if (!Slots.Num()) { JourneyResult(FString::Printf(TEXT("No waymarks yet\nPress %s on dry ground."),*KeyLabel(EKeys::K))); return; }
    int32 Index=Earlier ? (Slots.IndexOfByKey(LastSlot+TEXT(".sav"))+1)%Slots.Num() : 0;
    if (Selected)
    {
        // Always resolve against a fresh listing. A new save must not shift the
        // selected row, and arbitrary paths must never reach LoadGameFromSlot.
        Index=Slots.IndexOfByKey(*Selected+TEXT(".sav"));
        if (Index==INDEX_NONE) { JourneyResult(TEXT("That save is no longer available.")); return; }
    }
    LastSlot=FPaths::GetBaseFilename(Slots[Index]);
    const int64 Size=IFileManager::Get().FileSize(*(Folder/Slots[Index]));
    UWaymark* Mark=Size>0 && Size<=65536 ? Cast<UWaymark>(UGameplayStatics::LoadGameFromSlot(LastSlot,0)) : nullptr;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    // Compare the disk record before legacy migration or live inventory reconciliation.
    if (Mark && FApp::IsUnattended() && FParse::Param(FCommandLine::Get(),TEXT("WorkshopReview")))
    {
        const auto& Raw=Mark->Reel;
        const bool Exact=Raw.Format==1 && Raw.Items.Num()==9 &&
            FReelRecord::StaticStruct()->CompareScriptStruct(&Raw,&ReelEquipment,0);
        UE_LOG(LogTemp,Display,TEXT("REEL_DISK device=%llu revision=%llu parts=%d energy=%.5f exact=%d"),
            Raw.Device,Raw.Revision,Raw.Items.Num(),Raw.EnergyJ,int(Exact));
    }
#endif
    const bool Entering=Mark && Mark->Recipe.Version==Terra::Valley::Recipe && !CoveReturn() &&
        (Island->WorldId!=Mark->WorldId || !Island->IsVerdantJourney());
    if (Entering)
    {
        WoodlandInputTarget.Invalidate();
        WoodlandRequestTime=Requested;
        WoodlandRestoring=true;
    }
    // Field shortcuts can yield before travel. The paused menu still
    // requires an immediate receipt. Never restart a selected slot search.
    if (Entering && !Selected && !IsPaused() && CompatibleForest(*Mark) && Mark->AuthoredRevision==1 &&
        Island->AuthoredRevision==1 && Mark->Region==RegionName(GetWorld()) && Mark->WorldId.IsValid() &&
        Verdant::CoveSelection::ForestSeed(uint32(Mark->Recipe.Seed)) &&
        CoveRecipe(Mark->Recipe,Mark->TerrainDigest))
    {
        if (auto Assets=Verdant::Wildwood::PrefetchTrees())
        {
            ReturningForest=MakeShared<FWoodlandReturn>(MoveTemp(Assets),*Mark);
            DepartureId=Island->WorldId;
            DepartureIsland=Island;
            CoveDestination=Mark;
            CoveWalker=GetCharacter();
            JourneyResult(FString::Printf(TEXT("Loading %s…"),Verdant::CoveSelection::Name(Mark->Recipe.Seed,Mark->TerrainDigest,Mark->Recipe.BankEdition)));
            return;
        }
    }
    CompleteWaymark(Island,Mark,Entering,Index,Slots.Num());
}

void AHorizonController::CompleteWaymark(AIsland* Island,UWaymark* Mark,bool Entering,int32 Index, int32 Count,FWoodlandReturn* Pending)
{
    bool Fallback=false;
    if (!Mark || !CheckReelReturn(*Mark) || !Island->Visit(*Mark,GetCharacter(),Fallback,Pending))
    {
        CoveDestination=nullptr;
        CoveWalker.Reset();
        JourneyResult(FString::Printf(TEXT("Incompatible save kept\nPress %s to try an earlier one."),*KeyLabel(EKeys::F5)));
        return;
    }
    Grapple.Reset();
    if (!Entering)
    {
        ReelEquipment=Mark->Reel;
        if (ReelEquipment.Format)
            UE_LOG(LogTemp,Display,TEXT("REEL_RESTORE device=%llu revision=%llu energy=%.5f"),
                ReelEquipment.Device,ReelEquipment.Revision,ReelEquipment.EnergyJ);
    }
    SetControlRotation(Mark->View.ContainsNaN() ? FRotator::ZeroRotator : Mark->View);
    if (Entering)
    {
        AwaitCove(Mark);
        JourneyResult(FString::Printf(TEXT("%s. Return to the world to finish landing."),Verdant::CoveSelection::Name(Mark->Recipe.Seed,Mark->TerrainDigest,Mark->Recipe.BankEdition)),true);
        return;
    }
    const FString Label = Index == 0 ? FString(TEXT("Latest save"))
        : FString::Printf(TEXT("Save %d of %d, newest first"),Index+1,Count);
    JourneyResult(Label + (Fallback ? TEXT("\nMoved to a safe landing.") : TEXT("\nBack at your spot.")),true);
}
