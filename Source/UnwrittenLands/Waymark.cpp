#include "Horizon.h"
#include "Engine/Canvas.h"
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

namespace
{
AIsland* SoloIsland(AHorizonController* PC)
{
    if (!PC->IsLocalController() || !PC->GetLocalPlayer() || PC->GetNetMode()!=NM_Standalone || !IsValid(PC->GetCharacter())) return nullptr;
    TActorIterator<AIsland> It(PC->GetWorld());
    return It && It->Ready && It->WorldId.IsValid() && !It->IsShowcase() ? *It : nullptr;
}

FName RegionName(UWorld* World)
{
    return FName(*UGameplayStatics::GetCurrentLevelName(World,true));
}

FString Prefix()
{
    return FParse::Param(FCommandLine::Get(), TEXT("WaymarkTest")) ? TEXT("Probe_") : TEXT("Waymark_");
}

bool DryFooting(const ACharacter& Walker, const AIsland& Island)
{
    return Walker.GetCharacterMovement()->IsMovingOnGround() &&
        Walker.GetActorLocation().Z-Island.GetActorLocation().Z>=105.;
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
    Mark->Schema = 1;
    Mark->Region = RegionName(Island->GetWorld());
    Mark->AuthoredRevision = Island->AuthoredRevision;
    Mark->WorldId = Island->WorldId;
    Mark->Recipe = Island->Recipe;
    Mark->TerrainDigest = Island->Digest;
    return Mark;
}

bool Store(UWaymark* Mark, FString& Last)
{
    // Use a unique slot for every bookmark. A failed write cannot replace an earlier world.
    const FString Slot = Prefix()+LexToString(FDateTime::UtcNow().GetTicks())+TEXT("_")+FGuid::NewGuid().ToString();
    TArray<uint8> Data;
    if (UGameplayStatics::DoesSaveGameExist(Slot,0) ||
        !UGameplayStatics::SaveGameToMemory(Mark,Data) || Data.Num()>65536 ||
        !UGameplayStatics::SaveDataToSlot(Data,Slot,0)) return false;
    TArray<uint8> Check;
    if (!UGameplayStatics::LoadDataFromSlot(Check,Slot,0) || Check!=Data) return false;
    Last = Slot;
    return true;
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
    DrawText(TEXT("J   Hide"),Ink,X+218*Scale,Y+9*Scale,Font,Scale);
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

void AWaymarkHUD::DrawHUD()
{
    Super::DrawHUD();
    if (CleanView || CaptureFrame==GFrameCounter) return;
    if (!Canvas || !GEngine || Canvas->ClipX < 120.f || Canvas->ClipY < 90.f) return;
    if (ShowGusts) DrawGusts();
    const double Now = GetWorld()->GetTimeSeconds();
    const bool Intro = Caption.IsEmpty();
    const double Remaining = (Intro ? 7.0 : HideAt) - Now;
    if (Remaining <= 0.) return;

    // Fit two short rows independently of the aspect ratio. Keep the coast
    // visible and let the panel recede without an abrupt last frame.
    const FString Text = Intro
        ? TEXT("WASD  Move     Mouse  Look     Shift  Sprint\nSpace  Jump     V  View     Hold RMB  Focus     H  Help")
        : Caption;
    FString Top, Bottom;
    if (!Text.Split(TEXT("\n"), &Top, &Bottom)) Top = Text;
    UFont* Font = GEngine->GetMediumFont();
    float W1 = 0.f, H1 = 0.f, W2 = 0.f, H2 = 0.f;
    GetTextSize(Top,W1,H1,Font,1.f);
    if (!Bottom.IsEmpty()) GetTextSize(Bottom,W2,H2,Font,1.f);
    const float Width = FMath::Max(1.f,FMath::Max(W1,W2));
    const float Gap = Bottom.IsEmpty() ? 0.f : 4.f;
    const float Height = H1 + Gap + H2;
    const float Target = FMath::Clamp(Canvas->ClipY / 840.f,1.f,2.f);
    const float Scale = FMath::Min3(Target, (Canvas->ClipX - 48.f) / (Width + 26.f),
                                  (Canvas->ClipY - 40.f) / (Height + 16.f));
    const float Half = .5f * Canvas->ClipX;
    const float Y = Canvas->ClipY - FMath::Max(18.f,Canvas->ClipY*.045f) - (Height + 8.f)*Scale;
    const float Fade = FMath::Clamp(float(Remaining * 2.5),0.f,1.f);
    const FLinearColor Ink(.98f,.95f,.85f,Fade);
    DrawRect(FLinearColor(.008f,.021f,.024f,.92f*Fade),
             Half-(Width*.5f+13.f)*Scale,Y-8.f*Scale,(Width+26.f)*Scale,(Height+16.f)*Scale);
    DrawText(Top,Ink,Half-W1*.5f*Scale,Y,Font,Scale);
    if (!Bottom.IsEmpty())
        DrawText(Bottom,Ink,Half-W2*.5f*Scale,Y+(H1+Gap)*Scale,Font,Scale);
}

void AHorizonController::Notify(const FString& Message)
{
    if (auto* Overlay = Cast<AWaymarkHUD>(GetHUD())) Overlay->Notify(Message);
    UE_LOG(LogTemp,Display,TEXT("GENESIS_NOTICE %s"),*Message);
}

void AHorizonController::ShowControls()
{
    if (auto* Overlay=Cast<AWaymarkHUD>(GetHUD())) Overlay->CleanView=false;
    if (FParse::Param(FCommandLine::Get(),TEXT("FiveFaces")))
    {
        Notify(TEXT("1-5  Weather   R  Rain   Y  Calm or restore     [  ]  Wind speed     J  Gusts\nComma  Crosswind     Period  Next view     P  HUD     O  Photo"));
        return;
    }
    Notify(GetNetMode() == NM_Standalone
        ? TEXT("K  Save     L  Latest     B  Cycle saves     N  New island\nV  View    T  Sunset   Y  Wind   R  Rain   J  Gusts    G  Graphics    P  HUD    O  Photo")
        : TEXT("WASD  Move     Mouse  Look     Shift  Sprint     Space  Jump\nV  View     G  Graphics     J  Gusts     Host only    T  Sunset    Y  Wind    R  Rain"));
}

bool AIsland::Visit(const UWaymark& Destination, ACharacter* Walker, bool& Fallback)
{
    if (!Walker || GetNetMode()!=NM_Standalone || !HasAuthority() || Destination.Schema!=1 ||
        Destination.AuthoredRevision!=AuthoredRevision || Destination.Region!=RegionName(GetWorld()) ||
        !Destination.WorldId.IsValid() || Destination.Recipe.Version<1 || Destination.Recipe.Version>2 ||
        !FMath::IsWithinInclusive(Destination.Recipe.Radius,256.f,1024.f) ||
        !FMath::IsWithinInclusive(Destination.Recipe.Relief,10.f,150.f)) return false;
    const FIslandRecipe Previous=Recipe;
    // Only the first schema's fresh arrival marks lacked a grid digest. Version 1
    // uses the original quantized grid to validate these before travel.
    const uint32 Expected = Destination.TerrainDigest==0 && Destination.LocalPosition.IsZero()
        ? RecipeDigest(Destination.Recipe) : Destination.TerrainDigest;
    const bool Reuse = Ready && WorldId==Destination.WorldId && Expected==Digest &&
        Recipe.Seed==Destination.Recipe.Seed && Recipe.Version==Destination.Recipe.Version &&
        Recipe.Radius==Destination.Recipe.Radius && Recipe.Relief==Destination.Recipe.Relief;
    if (!Reuse)
    {
        Recipe=Destination.Recipe;
        Build();
    }
    auto Restore = [&](){ if (!Reuse) { Recipe=Previous; Build(); } return false; };
    if (!Ready || Digest!=Expected) return Restore();
    FVector Target;
    const FVector Local=Destination.LocalPosition;
    FCollisionQueryParams Params;
    Params.AddIgnoredActor(Walker);
    Fallback=false;
    auto Place = [&](FVector XY)
    {
        const FVector Origin=GetActorLocation()+FVector(XY.X,XY.Y,0.);
        FHitResult Hit;
        if (!GetWorld()->LineTraceSingleByChannel(Hit,Origin+FVector(0,0,25000),Origin,ECC_Visibility,Params)
            || Hit.GetComponent()!=Surface || Hit.ImpactNormal.Z<.74 || Hit.ImpactPoint.Z<Origin.Z+10.) return false;
        Target=Hit.ImpactPoint+FVector(0,0,112);
        return !GetWorld()->OverlapBlockingTestByChannel(Target,FQuat::Identity,ECC_Pawn,
            FCollisionShape::MakeCapsule(43.f,99.f),Params);
    };
    if (Local.ContainsNaN() || Local.Size2D()>=Recipe.Radius*98. || !Place(Local))
    {
        Fallback=true;
        if (!Place(FVector::ZeroVector)) return Restore();
    }
    if (!Walker->TeleportTo(Target,Walker->GetActorRotation())) return Restore();
    Walker->GetCharacterMovement()->StopMovementImmediately();
    ShoreTracks.Remove(Walker);
    WorldId=Destination.WorldId;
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
    Result.bWaymarks=Result.bSolo && !Result.bShowcase;
    Result.bCanSave=Result.bWaymarks && Result.CooldownSeconds<=0.f && DryFooting(*Walker,**It);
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
    AIsland* Island=SoloIsland(this);
    if (!Island) { JourneyResult(TEXT("Saving is available in solo play.")); return; }
    if (!DryFooting(*GetCharacter(),*Island))
    { JourneyResult(TEXT("Find dry ground to save.")); return; }
    if (GetWorld()->GetRealTimeSeconds()<NextVisit) { JourneyResult(TEXT("Give the journey a moment.")); return; }
    NextVisit=GetWorld()->GetRealTimeSeconds()+.75;
    UWaymark* Mark=Capture(Island);
    Mark->LocalPosition=GetCharacter()->GetActorLocation()-Island->GetActorLocation();
    Mark->View=GetControlRotation();
    const bool Saved=Store(Mark,LastSlot);
    JourneyResult(Saved ? TEXT("Saved this spot. Press L to return.") : TEXT("Could not verify save. Earlier saves kept."),Saved);
}

void AHorizonController::NewIsland()
{
    AIsland* Island=SoloIsland(this);
    if (!Island) { JourneyResult(TEXT("New islands are available in solo play.")); return; }
    if (GetWorld()->GetRealTimeSeconds()<NextVisit) { JourneyResult(TEXT("Give the journey a moment.")); return; }
    NextVisit=GetWorld()->GetRealTimeSeconds()+1.;
    UWaymark* Mark=Capture(Island);
    Mark->WorldId=FGuid::NewGuid();
    Mark->Recipe.Version=FMath::Clamp(Island->NewWorldVersion,1,2);
    Mark->Recipe.Seed=int32(Mark->WorldId.A);
    Mark->TerrainDigest=AIsland::RecipeDigest(Mark->Recipe);
    bool Fallback=false;
    if (!Store(Mark,LastSlot)) { JourneyResult(TEXT("Unable to save a new island. Staying here.")); return; }
    if (!Island->Visit(*Mark,GetCharacter(),Fallback)) { JourneyResult(TEXT("No safe landing. Staying here.")); return; }
    SetControlRotation(FRotator(0.,0.,0.));
    JourneyResult(TEXT("New island saved.\nK  Save this spot     B  Cycle saves"),true);
}

void AHorizonController::ContinueWalk() { ReadWaymark(false); }
void AHorizonController::EarlierWalk() { ReadWaymark(true); }

void AHorizonController::ReadWaymark(bool Earlier, const FString* Selected)
{
    AIsland* Island=SoloIsland(this);
    if (!Island) { JourneyResult(TEXT("Continue is available in solo play.")); return; }
    if (GetWorld()->GetRealTimeSeconds()<NextVisit) { JourneyResult(TEXT("Give the journey a moment.")); return; }
    NextVisit=GetWorld()->GetRealTimeSeconds()+.75;
    const auto Slots=WaymarkSlots();
    const FString Folder=FPaths::ProjectSavedDir()/TEXT("SaveGames");
    if (!Slots.Num()) { JourneyResult(TEXT("No saves yet. Press K on dry ground.")); return; }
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
    bool Fallback=false;
    if (!Mark || !Island->Visit(*Mark,GetCharacter(),Fallback))
    { JourneyResult(TEXT("Incompatible save kept. Press B to try an earlier one.")); return; }
    SetControlRotation(Mark->View.ContainsNaN() ? FRotator::ZeroRotator : Mark->View);
    const FString Label = Index == 0 ? FString(TEXT("Latest save"))
        : FString::Printf(TEXT("Save %d of %d, newest first"),Index+1,Slots.Num());
    JourneyResult(Label + (Fallback ? TEXT("   |   Moved to a safe landing.") : TEXT("   |   Back at your spot.")),true);
}
